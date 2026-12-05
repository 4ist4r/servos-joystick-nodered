// Control de servos por puerto serie. Protocolo: "M <pin> <grados>\n"  y  "?\n" -> "PROYECTO2"
#include <Servo.h>

const uint8_t N = 2;
const uint8_t PIN[N]   = {9, 10};     // pines de señal de los servos
const int MINA[N]      = {0, 0};      // límite mínimo (ajusta a tu mecánica)
const int MAXA[N]      = {180, 180};  // límite máximo
const int REPOSO[N]    = {90, 90};    // posición inicial
const float VEL        = 120.0;       // velocidad máxima en grados/s

Servo sv[N];
float act[N];
int obj[N];
char buf[24];
uint8_t n = 0;
unsigned long ult = 0;

void setup() {
  Serial.begin(115200);
  for (uint8_t i = 0; i < N; i++) {
    act[i] = obj[i] = REPOSO[i];
    sv[i].write(REPOSO[i]);   // escribir ANTES de attach: evita el salto inicial
    sv[i].attach(PIN[i]);
  }
  ult = millis();
}

void procesar(char *l) {
  if (l[0] == 'M') {
    int pin, g;
    if (sscanf(l + 1, "%d %d", &pin, &g) == 2) {
      for (uint8_t i = 0; i < N; i++)
        if (PIN[i] == pin) obj[i] = constrain(g, MINA[i], MAXA[i]);
    }
  } else if (l[0] == '?') {
    Serial.println("PROYECTO2");
  }
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') { buf[n] = 0; if (n) procesar(buf); n = 0; }
    else if (c != '\r' && n < sizeof(buf) - 1) buf[n++] = c;
  }
  unsigned long ahora = millis();
  if (ahora - ult >= 10) {
    float paso = VEL * (ahora - ult) / 1000.0;
    ult = ahora;
    for (uint8_t i = 0; i < N; i++) {
      float d = obj[i] - act[i];
      if (d > paso) d = paso;
      if (d < -paso) d = -paso;
      if (d != 0) { act[i] += d; sv[i].write((int)(act[i] + 0.5)); }
    }
  }
}
