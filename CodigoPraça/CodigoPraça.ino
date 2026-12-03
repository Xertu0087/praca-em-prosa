#include <SoftwareSerial.h>
#include "HX711.h"

// Comandos enviados ao módulo MP3
#define CMD_PLAY_W_INDEX 0x03
#define CMD_SET_VOLUME   0x06
#define CMD_SEL_DEV      0x09
#define DEV_TF           0x02

// Códigos recebidos do módulo MP3
#define RESP_TF_FINISHED 0x3D  // faixa do cartão TF terminou
#define RESP_ERROR       0x40  // módulo reportou erro

#define ARDUINO_RX 7  // liga ao TX do módulo MP3
#define ARDUINO_TX 6  // liga ao RX do módulo MP3

SoftwareSerial mp3(ARDUINO_RX, ARDUINO_TX);

// Configuração do HX711
const uint8_t HX711_DT  = 8;
const uint8_t HX711_SCK = 9;

HX711 balanca;

// Ajuste conforme a calibração da sua célula de carga
long offsetSemPeso   = 0;      // Valor bruto ("raw") quando a célula está sem peso
float fatorEscala    = 420.0;  // Ajuste conforme sua calibração
float pesoReferencia = 0;        // leitura com o telefone no gancho (medida no boot)
const float QUEDA_MINIMA = 100.0; // quanto a leitura precisa mudar para contar como "retirado"

unsigned long ultimoPrint = 0;
const unsigned long INTERVALO_PRINT_MS = 500;  // imprime a cada 500 ms

const uint8_t NUM_BUTTONS = 1;
const uint8_t buttonPins[NUM_BUTTONS] = {2};  // botão i -> faixa i+1
const unsigned long DEBOUNCE_MS = 40;

bool stableState[NUM_BUTTONS];
bool lastReading[NUM_BUTTONS];
unsigned long lastChange[NUM_BUTTONS];

bool playing = false;
uint16_t currentTrack = 0;

bool foneRetirado();

float unidades = 99;

void setup() {
  Serial.begin(9600);
  mp3.begin(9600);

  for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
    pinMode(buttonPins[i], INPUT_PULLUP);
    stableState[i] = HIGH;
    lastReading[i] = HIGH;
    lastChange[i] = 0;
  }

  // Inicializa o HX711 sem tare() no setup, pois o projeto começa com peso
  balanca.begin(HX711_DT, HX711_SCK);
  balanca.set_offset(offsetSemPeso);
  balanca.set_scale(fatorEscala);
  // sem tare()

  delay(1000);  // deixa a leitura estabilizar
  if (balanca.wait_ready_timeout(2000)) {
    pesoReferencia = balanca.get_units(10);  // média de 10 leituras
  }
  Serial.print(F("Peso de referencia (telefone): "));
  Serial.println(pesoReferencia, 2);

  delay(500);                        // aguarda a inicialização do chip MP3
  mp3_command(CMD_SEL_DEV, DEV_TF);  // seleciona o cartão TF
  delay(200);
  mp3_command(CMD_SET_VOLUME, 30);   // volume de 0 a 30
  delay(100);

  Serial.println(F("Sistema pronto. Retire o peso primeiro e depois pressione um botao."));
}

void loop() {
  readMp3Feedback();
  imprimirLeituraHX711();

  for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
    if (buttonPressed(i)) {
      handleButton(i);
    }
  }
}

void imprimirLeituraHX711() {
  if (millis() - ultimoPrint < INTERVALO_PRINT_MS) return;
  ultimoPrint = millis();

  if (!balanca.is_ready()) {
    Serial.println(F("HX711 nao esta pronto (verifique ligacoes)."));
    return;
  }

  long bruto = balanca.read();          // valor bruto (raw)
  unidades = balanca.get_units(3); // valor já com offset e escala

  Serial.print(F("Raw: "));
  Serial.print(bruto);
  Serial.print(F(" | Unidades: "));
  Serial.println(unidades, 2);
}

void handleButton(uint8_t i) {
  uint16_t track = i + 1;

  if (playing) {
    Serial.print(F("Botao "));
    Serial.print(track);
    Serial.print(F(" ignorado: faixa "));
    Serial.print(currentTrack);
    Serial.println(F(" ainda em reproducao."));
    return;
  }

  // Exige que o peso já tenha sido retirado (sensor em 0) antes de aceitar o botão
  if (!foneRetirado()) {
    Serial.print(F("Botao "));
    Serial.print(track);
    Serial.println(F(" ignorado: retire o fone do gancho primeiro."));
    return;
  }

  mp3_command(CMD_PLAY_W_INDEX, track);
  playing = true;
  currentTrack = track;

  Serial.print(F("Peso zerado e botao pressionado. Tocando faixa "));
  Serial.println(track);
}

bool foneRetirado() {
  if (!balanca.wait_ready_timeout(1000)) {
    Serial.println(F("HX711 nao respondeu."));
    return false;  // na dúvida, não toca
  }
  float atual = balanca.get_units(3);
  return fabs(atual - pesoReferencia) > QUEDA_MINIMA;
}

// Retorna true uma única vez a cada pressionamento (com debounce)
bool buttonPressed(uint8_t i) {
  bool reading = digitalRead(buttonPins[i]);
  bool pressed = false;

  if (reading != lastReading[i]) {
    lastReading[i] = reading;
    lastChange[i] = millis();
  }

  if ((millis() - lastChange[i]) > DEBOUNCE_MS && reading != stableState[i]) {
    stableState[i] = reading;
    if (reading == LOW) pressed = true;  // INPUT_PULLUP: pressionado = LOW
  }
  return pressed;
}

// Monta os quadros enviados pelo módulo (começam em 0x7E e terminam em 0xEF)
void readMp3Feedback() {
  static uint8_t buf[10];
  static uint8_t len = 0;

  while (mp3.available()) {
    uint8_t b = mp3.read();

    if (len == 0 && b != 0x7E) continue;  // descarta lixo antes do início
    buf[len++] = b;

    if (b == 0xEF && len >= 8) {
      processFrame(buf);
      len = 0;
    } else if (len >= sizeof(buf)) {
      len = 0;  // quadro inválido: recomeça
    }
  }
}

void processFrame(const uint8_t *f) {
  uint8_t cmd = f[3];
  uint16_t param = ((uint16_t)f[5] << 8) | f[6];

  if (cmd == RESP_TF_FINISHED && playing) {  // "&& playing" descarta duplicatas
    Serial.print(F("Terminou a faixa "));
    Serial.println(param);
    playing = false;
  } else if (cmd == RESP_ERROR) {
    Serial.print(F("Erro do modulo, codigo: "));
    Serial.println(param);
    playing = false;  // evita travar o sistema
  }
}

void mp3_command(uint8_t command, uint16_t dat) {
  uint8_t frame[8];
  frame[0] = 0x7E;
  frame[1] = 0xFF;
  frame[2] = 0x06;
  frame[3] = command;
  frame[4] = 0x00;           // sem feedback de confirmação
  frame[5] = dat >> 8;
  frame[6] = dat & 0xFF;
  frame[7] = 0xEF;
  for (uint8_t i = 0; i < 8; i++) mp3.write(frame[i]);
}