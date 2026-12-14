#ifndef PANTALLA_LCD_H
#define PANTALLA_LCD_H

// ============================================================================
// PANTALLA LCD 240x128 - la maneja un Arduino UNO (esclavo I2C, direccion 0x08).
// El Mega (maestro) le manda renglones de texto: [numero de renglon 0..7][texto].
// El renglon 0 es el titulo (letra grande) y los demas van en letra chica.
// Programa del UNO: carpeta Pantalla_UNO.
//
// Conexion: Mega 20 (SDA) -> UNO A4,  Mega 21 (SCL) -> UNO A5,  GND con GND.
// (por eso los MAX7219 se pasaron a los pines 8, 9 y 10, ver pantallas.h)
//
// Este modulo guarda una copia de los 8 renglones y solo manda los que cambiaron.
// Si el UNO no contesta (desconectado o todavia arrancando), los renglones quedan
// pendientes y se reintentan solos.
// ============================================================================
#include <Arduino.h>

#define DIRECCION_LCD     0x08
#define RENGLONES_LCD     8
#define LARGO_RENGLON     31        // 32 bytes por mensaje I2C - 1 byte de renglon
#define LCD_I2C_HZ        50000     // con pull-ups de 4.7k se puede subir a 100000
#define LCD_TIMEOUT_US    25000     // si el bus se traba, Wire se destraba solo
#define LCD_REINTENTO_MS  1000      // cada cuanto se reintenta si el UNO no contesta

void inicializarLcd();                           // en setup(): arranca el I2C como maestro

// Cambia el texto de un renglon (solo en la copia; se manda despues).
// Convierte las letras con tilde y la enie a letras simples (la fuente del UNO es ASCII).
void lcdEscribir(uint8_t renglon, const char *texto);

// Copia 'origen' en 'destino' (hasta 'largo' letras + '\0') pasando el UTF-8 a ASCII.
void lcdAscii(char *destino, const char *origen, uint8_t largo);

void lcdMarcarParaReenviar(uint8_t renglon);     // lo vuelve a mandar aunque no haya cambiado
void lcdMarcarTodoParaReenviar();

// Manda ya todos los renglones pendientes. Usar SOLO cuando la pagina esta esperando
// una respuesta (antes del "OK"), porque mientras dura no se lee el USB.
// Si el UNO no contesta, no hace nada (lo reintenta lcdPaso()).
void lcdEnviarPendientes();

// Para el loop: manda como mucho UN renglon pendiente (unos 6 ms). Devuelve true si
// uso el bus (para no hacer otra cosa larga en la misma vuelta).
bool lcdPaso();

bool lcdResponde();                              // el UNO contesto la ultima vez

#endif
