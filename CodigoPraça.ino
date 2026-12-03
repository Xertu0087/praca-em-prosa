#include <SoftwareSerial.h>

// Comandos enviados ao módulo
#define CMD_PLAY_W_INDEX 0x03
#define CMD_SET_VOLUME   0x06
#define CMD_SEL_DEV      0x09
#define DEV_TF           0x02

// Códigos recebidos do módulo
#define RESP_TF_FINISHED 0x3D  // faixa do cartão TF terminou
#define RESP_ERROR       0x40  // módulo reportou erro

#define ARDUINO_RX 7  // liga ao TX do módulo
#define ARDUINO_TX 6  // liga ao RX do módulo

SoftwareSerial mp3(ARDUINO_RX, ARDUINO_TX);

const uint8_t NUM_BUTTONS = 4;
const uint8_t buttonPins[NUM_BUTTONS] = {2, 3, 4, 5};  // botão i -> faixa i+1
const unsigned long DEBOUNCE_MS = 40;

bool stableState[NUM_BUTTONS];
bool lastReading[NUM_BUTTONS];
unsigned long lastChange[NUM_BUTTONS];

bool playing = false;
uint16_t currentTrack = 0;

void setup() {
  Serial.begin(9600);
  mp3.begin(9600);

  for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
    pinMode(buttonPins[i], INPUT_PULLUP);
    stableState[i] = HIGH;
    lastReading[i] = HIGH;
    lastChange[i] = 0;
  }

  delay(500);                        // aguarda a inicialização do chip
  mp3_command(CMD_SEL_DEV, DEV_TF);  // seleciona o cartão TF
  delay(200);
  mp3_command(CMD_SET_VOLUME, 30);   // volume de 0 a 30
  delay(100);

  Serial.println(F("Sistema pronto. Aguardando botoes..."));
}

void loop() {
  readMp3Feedback();

  for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
    if (buttonPressed(i)) {
      handleButton(i);
    }
  }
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

  mp3_command(CMD_PLAY_W_INDEX, track);
  playing = true;
  currentTrack = track;

  Serial.print(F("Iniciou a faixa "));
  Serial.println(track);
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