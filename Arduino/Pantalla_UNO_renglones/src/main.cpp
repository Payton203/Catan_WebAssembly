#include <Arduino.h>
// PASO 5 - ESCLAVO (UNO): pantalla de 8 renglones manejada por I2C.
// Mensaje que manda el Mega: [numero de renglon 0..7][texto]
// El renglon 0 es el titulo (letra grande); los demas, letra chica.
#include <Wire.h>
#include <U8g2lib.h>

const uint8_t DIRECCION = 0x08;
const uint8_t RENGLONES = 8;
const uint8_t LARGO_MAX = 31;   // 32 bytes por mensaje - 1 byte de renglon

//                                       D0-D3        D4-D7     WR  CE  C/D RST
U8G2_T6963_240X128_1_8080 display(U8G2_R0, 8, 9, 10, 11, 4, 5, 6, 7, A3, A0, A1, A2);

char renglon[RENGLONES][LARGO_MAX + 1];  // el texto de cada renglon
volatile bool hayCambios = true;         // true para dibujar al arrancar

// Interrupcion: guarda el texto DIRECTO en su renglon. Si llegan varios
// mensajes mientras se dibuja, cada uno queda en su lugar y no se pierde.
void alRecibir(int cantidad) {
  if (cantidad < 1) return;
  uint8_t r = Wire.read();               // primer byte: numero de renglon
  if (r >= RENGLONES) {                  // renglon invalido: descartar
    while (Wire.available()) Wire.read();
    return;
  }
  uint8_t i = 0;
  while (Wire.available()) {
    char c = Wire.read();
    if (i < LARGO_MAX) renglon[r][i++] = c;
  }
  renglon[r][i] = '\0';
  hayCambios = true;
}

void setup() {
  Serial.begin(115200);
  pinMode(13, OUTPUT);
  strcpy(renglon[0], "Esperando al Mega...");
  display.begin();
  Wire.begin(DIRECCION);                 // con direccion = ESCLAVO
  Wire.onReceive(alRecibir);
  Serial.println("Esclavo de renglones listo en 0x08");
}

void loop() {
  if (!hayCambios) return;
  hayCambios = false;    // si llega algo mientras dibujamos, se vuelve a dibujar
  digitalWrite(13, !digitalRead(13));

  display.firstPage();
  do {
    display.drawFrame(0, 0, 240, 128);
    display.setFont(u8g2_font_helvB14_tr);
    display.drawStr(6, 19, renglon[0]);                 // titulo
    display.drawHLine(0, 24, 240);
    display.setFont(u8g2_font_6x10_tr);
    for (uint8_t r = 1; r < RENGLONES; r++) {
      display.drawStr(6, 24 + r * 13, renglon[r]);      // renglones 1..7
    }
  } while (display.nextPage());
}
