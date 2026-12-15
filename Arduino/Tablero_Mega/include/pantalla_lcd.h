#ifndef PANTALLA_LCD_H
#define PANTALLA_LCD_H

// ============================================================================
// PANTALLA LCD 240x128 - la maneja un Arduino UNO (esclavo I2C, direccion 0x08).
// El Mega (maestro) le manda renglones de texto: [numero de renglon 0..7][texto].
//
// PANTALLA_LCD_PASO elige que programa tiene el UNO (y que se le manda):
//   6 = cartel "REPLAY" (carpeta Pantalla_UNO): solo el renglon 0, en letra grande y
//       centrado. Se muestra "REPLAY" mientras la pagina esta en modo Replay; si no, en blanco.
//   5 = renglones de la partida (carpeta Pantalla_UNO_renglones): titulo, jugadores,
//       ultimo evento, dados y ladron, comentario.
//
// Conexion: Mega 20 (SDA) -> UNO A4,  Mega 21 (SCL) -> UNO A5,  GND con GND.
// (por eso los MAX7219 se pasaron a los pines 8, 9 y 10, ver pantallas.h)
//
// Este modulo guarda una copia de los 8 renglones y solo manda los que cambiaron.
// Si el UNO no contesta (desconectado o todavia arrancando), los renglones quedan
// pendientes y se reintentan con el siguiente mensaje de la pagina.
// ============================================================================
#include <Arduino.h>

#ifndef PANTALLA_LCD_PASO
#define PANTALLA_LCD_PASO 6
#endif

#define DIRECCION_LCD     0x08
#define RENGLONES_LCD     8
#define LARGO_RENGLON     31        // 32 bytes por mensaje I2C - 1 byte de renglon
#define LCD_I2C_HZ        50000     // con pull-ups de 4.7k se puede subir a 100000
#define LCD_TIMEOUT_US    25000     // si el bus se traba, Wire se destraba solo
#define LCD_REENVIO_MS    1000      // el renglon 0 se reenvia cada 1 s (si el UNO se reinicia, se recupera)

#if PANTALLA_LCD_PASO == 6
#define RENGLONES_EN_USO  0x01      // solo el renglon 0
#else
#define RENGLONES_EN_USO  0xFF      // los 8
#endif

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
// Si el UNO no contestaba, prueba con un renglon: si vuelve a contestar, manda todo.
// (No se reintenta "en el aire" desde el loop: si el I2C se trabara justo cuando llega
// un mensaje de la pagina, se perderian datos del USB.)
void lcdEnviarPendientes();

bool lcdResponde();                              // el UNO contesto la ultima vez

#endif
