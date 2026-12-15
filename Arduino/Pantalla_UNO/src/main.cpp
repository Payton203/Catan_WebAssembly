#include <Arduino.h>
// PASO 6 - ESCLAVO (UNO): muestra UN mensaje en letra grande y centrado.
// Mismo formato de mensaje que el paso 5: [numero de renglon][texto]
// Este esclavo solo usa el renglon 0 (los demas se ignoran).
// Si llega texto vacio (""), la pantalla queda en blanco.
#include <Wire.h>
#include <U8g2lib.h>

const uint8_t DIRECCION = 0x08;
const uint8_t LARGO_MAX = 31;

//                                       D0-D3        D4-D7     WR  CE  C/D RST
U8G2_T6963_240X128_1_8080 display(U8G2_R0, 8, 9, 10, 11, 4, 5, 6, 7, A3, A0, A1, A2);

char mensaje[LARGO_MAX + 1] = "";
volatile bool hayCambios = true;

// Interrupcion: llega un mensaje del Mega
void alRecibir(int cantidad) {
  if (cantidad < 1) return;
  uint8_t r = Wire.read();               // numero de renglon
  if (r != 0) {                          // solo nos interesa el renglon 0
    while (Wire.available()) Wire.read();
    return;
  }
  uint8_t i = 0;
  while (Wire.available()) {
    char c = Wire.read();
    if (i < LARGO_MAX) mensaje[i++] = c;
  }
  mensaje[i] = '\0';
  hayCambios = true;
}

// Elige la letra mas grande en la que el texto entra a lo ancho
void elegirFuente(const char *texto) {
  display.setFont(u8g2_font_logisoso42_tr);          // 42 px de alto
  if (display.getStrWidth(texto) <= 228) return;
  display.setFont(u8g2_font_logisoso24_tr);          // 24 px
  if (display.getStrWidth(texto) <= 228) return;
  display.setFont(u8g2_font_6x10_tr);                // chica (textos largos)
}

void setup() {
  Serial.begin(115200);
  pinMode(13, OUTPUT);
  display.begin();
  display.setFontPosCenter();            // la 'y' del texto es su centro vertical
  Wire.begin(DIRECCION);                 // con direccion = ESCLAVO
  Wire.onReceive(alRecibir);
  Serial.println("Esclavo REPLAY listo en 0x08");
}

void loop() {
  if (!hayCambios) return;

  // Copiar el mensaje sin que la interrupcion lo cambie a la mitad
  char texto[LARGO_MAX + 1];
  noInterrupts();
  strcpy(texto, mensaje);
  hayCambios = false;
  interrupts();

  digitalWrite(13, !digitalRead(13));
  Serial.print("Mostrando: \""); Serial.print(texto); Serial.println("\"");

  display.firstPage();
  do {
    if (texto[0] != '\0') {              // si el texto esta vacio, pantalla en blanco
      elegirFuente(texto);
      int x = (240 - display.getStrWidth(texto)) / 2;   // centrado horizontal
      display.drawStr(x, 64, texto);                    // centrado vertical
      display.drawFrame(0, 0, 240, 128);                // marco
      display.drawFrame(3, 3, 234, 122);                // doble marco
    }
  } while (display.nextPage());
}
