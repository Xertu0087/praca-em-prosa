#include <SoftwareSerial.h>
#include "HX711.h"

// Comandos enviados ao módulo MP3
#define CMD_PLAY_W_INDEX 0x03
#define CMD_SET_VOLUME   0x06
#define CMD_SEL_DEV      0x09
#define DEV_TF           0x02
#define CMD_STOP_PLAY    0x16  // para a reprodução
#define CMD_QUERY_STATUS   0x42  // pergunta se está tocando/parado
#define CMD_QUERY_TF_FILES 0x48  // pergunta quantos arquivos há no cartão TF

// Códigos recebidos do módulo MP3
#define RESP_TF_FINISHED 0x3D  // faixa do cartão TF terminou
#define RESP_ERROR       0x40  // módulo reportou erro
#define RESP_STATUS      0x42  // resposta da consulta de status
#define RESP_TF_FILES    0x48  // resposta da contagem de arquivos do cartão TF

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
const float QUEDA_MINIMA = 50.0; // quanto a leitura precisa mudar para contar como "retirado"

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

const unsigned long INTERVALO_GANCHO_MS = 150;  // confere o gancho a cada 150 ms enquanto toca
const uint8_t LEITURAS_PARA_PARAR = 3;          // leituras seguidas "no gancho" para parar o áudio
unsigned long ultimaChecagemGancho = 0;
uint8_t leiturasNoGancho = 0;

int16_t totalArquivos = -1;  // -1 = ainda sem resposta do módulo
int8_t estadoModulo   = -1;  // -1 = sem resposta; 0 parado, 1 tocando, 2 pausado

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

  delay(500);  // dá tempo ao módulo de montar o cartão
  verificarCartao();

  Serial.println(F("Sistema pronto. Retire o peso primeiro e depois pressione um botao."));
}

void loop() {
  readMp3Feedback();
  imprimirLeituraHX711();
  verificarFoneRecolocado();

  // Diagnóstico pelo Serial Monitor: 'c' = checar cartão, 's' = checar se está tocando
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'c') verificarCartao();
    else if (c == 's') verificarStatus();
  }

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

// Enquanto o áudio toca, detecta o fone voltando ao gancho e para a reprodução
void verificarFoneRecolocado() {
  if (!playing) {
    leiturasNoGancho = 0;
    return;
  }
  if (millis() - ultimaChecagemGancho < INTERVALO_GANCHO_MS) return;
  ultimaChecagemGancho = millis();

  if (!balanca.is_ready()) return;  // sem leitura nova agora: tenta de novo depois

  float atual = balanca.get_units(1);
  bool noGancho = fabs(atual - pesoReferencia) <= QUEDA_MINIMA;

  if (noGancho) {
    leiturasNoGancho++;
  } else {
    leiturasNoGancho = 0;
  }

  if (leiturasNoGancho >= LEITURAS_PARA_PARAR) {
    mp3_command(CMD_STOP_PLAY, 0);
    playing = false;
    leiturasNoGancho = 0;
    Serial.println(F("Fone recolocado no gancho: audio parado."));
  }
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

const __FlashStringHelper* descreverErro(uint16_t codigo) {
  switch (codigo) {
    case 1: return F("modulo ocupado / cartao nao encontrado");
    case 2: return F("modulo em modo sleep");
    case 3: return F("erro de recepcao serial");
    case 4: return F("erro de checksum");
    case 5: return F("indice da faixa fora do limite");
    case 6: return F("faixa nao encontrada");
    case 7: return F("erro de insercao");
    case 8: return F("falha ao ler o cartao SD");
    case 9: return F("modulo entrou em sleep");
    default: return F("desconhecido");
  }
}

void processFrame(const uint8_t *f) {
  uint8_t cmd = f[3];
  uint16_t param = ((uint16_t)f[5] << 8) | f[6];

  // Debug: mostra todo quadro recebido do módulo
  Serial.print(F("[MP3] cmd=0x"));
  Serial.print(cmd, HEX);
  Serial.print(F(" param="));
  Serial.println(param);

  if (cmd == RESP_TF_FILES) {
    totalArquivos = param;
  } else if (cmd == RESP_STATUS) {
    estadoModulo = param & 0xFF;
  } else if (cmd == RESP_TF_FINISHED && playing) {  // "&& playing" descarta duplicatas
    Serial.print(F("Terminou a faixa "));
    Serial.println(param);
    playing = false;
  } else if (cmd == RESP_ERROR) {
    Serial.print(F("Erro do modulo, codigo: "));
    Serial.print(param);
    Serial.print(F(" -> "));
    Serial.println(descreverErro(param));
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

// Pergunta ao módulo quantos arquivos ele enxerga no cartão TF
void verificarCartao() {
  totalArquivos = -1;

  for (uint8_t t = 0; t < 3 && totalArquivos < 0; t++) {
    mp3_command(CMD_QUERY_TF_FILES, 0);
    unsigned long inicio = millis();
    while (millis() - inicio < 700 && totalArquivos < 0) {
      readMp3Feedback();
    }
  }

  if (totalArquivos < 0) {
    Serial.println(F("Cartao: SEM RESPOSTA do modulo (verifique TX/RX, 5V e GND)."));
  } else if (totalArquivos == 0) {
    Serial.println(F("Cartao: modulo responde, mas nao ve nenhum arquivo (FAT32? arquivos na raiz?)."));
  } else {
    Serial.print(F("Cartao OK: "));
    Serial.print(totalArquivos);
    Serial.println(F(" arquivo(s) encontrado(s)."));
  }
}

// Pergunta ao módulo se ele está realmente tocando
void verificarStatus() {
  estadoModulo = -1;

  for (uint8_t t = 0; t < 2 && estadoModulo < 0; t++) {
    mp3_command(CMD_QUERY_STATUS, 0);
    unsigned long inicio = millis();
    while (millis() - inicio < 700 && estadoModulo < 0) {
      readMp3Feedback();
    }
  }

  if (estadoModulo < 0) {
    Serial.println(F("Status: sem resposta do modulo."));
  } else if (estadoModulo == 1) {
    Serial.println(F("Status: TOCANDO."));
  } else if (estadoModulo == 2) {
    Serial.println(F("Status: PAUSADO."));
  } else {
    Serial.println(F("Status: PARADO."));
  }
}