#ifndef PANTALLAS_H
#define PANTALLAS_H

// ============================================================================
// PANTALLAS - 5 MAX7219 en cadena (40 digitos de 7 segmentos).
//   * 19 "ventanas" de 2 digitos, una por casilla (0..18): muestran su numero.
//     El desierto (numero 0) queda apagado.
//   * 1 ventana de 2 digitos (la numero 19) para la tirada de dados (2..12).
//   19 + 1 = 20 ventanas x 2 digitos = 40 digitos = 5 chips x 8 digitos.
// Requiere la libreria LedControl (platformio.ini: lib_deps = wayoda/LedControl@^1.0.6).
// Depende solo de mapa.h (lee casillas[]). No depende del juego.
// ============================================================================
#include <Arduino.h>
#include "mapa.h"

// --- Pines de la cadena (DIN del primer chip; el DOUT de cada uno va al DIN del siguiente)
// Antes estaban en 20, 21 y 22: el 20 y el 21 son el I2C del Mega (SDA y SCL), que ahora
// usa la pantalla LCD (la maneja un UNO, ver pantalla_lcd.h). La LCD ya no esta en el Mega,
// asi que los pines 8, 9 y 10 quedaron libres.
#define PIN_MAX_DIN   8
#define PIN_MAX_CLK   9
#define PIN_MAX_CS    10
#define NUM_MAX7219   5

#define BRILLO_PANTALLAS  8     // 0 (minimo) a 15 (maximo)

// Display del dado: 0 = no se usa (mostrarDado() no hace nada). Lo sacamos porque los
// digitos 4 y 5 del ultimo MAX7219 no andan y la casilla 18 paso a los digitos 6 y 7.
#ifndef USAR_DISPLAY_DADO
#define USAR_DISPLAY_DADO  0
#endif

// Ventana de la tirada de dados (las 19 casillas usan las ventanas 0..18)
#define VENTANA_DADO  19
#define NUM_VENTANAS  20

// --- Que digito fisico es cada ventana ---------------------------------------
// Digito global g = chip * 8 + digito del chip (0..39): g 0..7 es el primer chip,
// 8..15 el segundo, etc. Cada fila es { decenas, unidades } de esa ventana.
// Por defecto es secuencial (ventana p = digitos 2p y 2p+1). Si en tu montaje un
// numero sale al reves o en otra casilla, cambia SOLO esta tabla.
const uint8_t DIGITOS_VENTANA[NUM_VENTANAS][2] PROGMEM = {
    { 0,  1}, { 2,  3}, { 4,  5}, { 6,  7},    // ventanas 0..3   (chip 0)
    { 8,  9}, {10, 11}, {12, 13}, {14, 15},    // ventanas 4..7   (chip 1)
    {16, 17}, {18, 19}, {20, 21}, {22, 23},    // ventanas 8..11  (chip 2)
    {24, 25}, {36, 37}, {28, 29}, {30, 31},    // ventanas 12..15: la 13 esta cableada al ULTIMO chip, DIG4-DIG5
    {32, 33}, {34, 35}, {38, 39},              // ventanas 16..18 (chip 4): la 18 en DIG6-DIG7
    {26, 27}                                   // dado (chip 3, DIG2-DIG3: sin display, sin usar)
};

// Ventana (par de digitos de DIGITOS_VENTANA) que tiene cada casilla. Indice = casilla en
// espiral (0 = arriba a la izquierda, 18 = centro), la MISMA numeracion que usan las tiras de
// LEDs; pero el orden de los displays es independiente del de los LEDs (GRUPO_DE_CASILLA).
// Valor = numero que mostro la prueba_max en esa casilla, menos 1.
// Sacado de la foto del 11/12 (prueba_max). El display de la casilla 2 (el "14" de la prueba)
// esta cableado al DIG4-DIG5 del ultimo chip (ver DIGITOS_VENTANA).
// DISPLAYS_GIRO_180 = 1 si la foto estaba al reves (el tablero girado media vuelta).
#ifndef DISPLAYS_GIRO_180
#define DISPLAYS_GIRO_180  0
#endif

const uint8_t VENTANA_DE_CASILLA[NUM_CASILLAS] PROGMEM = {
#if !DISPLAYS_GIRO_180
    //  c0  c1  c2  c3  c4  c5  c6  c7  c8  c9 c10 c11      (anillo de afuera)
         0, 18, 13, 17, 16, 11, 10,  9,  8,  3,  2,  1,
    // c12 c13 c14 c15 c16 c17                              (anillo del medio)
         4, 15, 12,  7,  6,  5,
    // c18                                                  (centro)
        14
#else
        10,  9,  8,  3,  2,  1,  0, 18, 13, 17, 16, 11,
         7,  6,  5,  4, 15, 12,
        14
#endif
};

void inicializarPantallas();                // una vez en setup(): enciende los chips y apaga todo
void setBrilloPantallas(uint8_t brillo);    // 0..15

// Muestra en cada casilla su numero (casillas[c].numero). Desierto = apagada.
// Llamar despues de generarTablero().
void mostrarNumeros();
void mostrarNumeroCasilla(uint8_t casilla);   // refresca una sola casilla
void escribirNumeroCasilla(uint8_t casilla, uint8_t numero);  // cualquier numero (0 = apagado), para animaciones
void ocultarNumeroCasilla(uint8_t casilla);   // apaga su ventana (para el titileo del ladron)

// Muestra la tirada en la ventana del dado (2..12). Con 0 la apaga.
void mostrarDado(uint8_t tirada);

void apagarPantallas();                     // apaga todos los digitos

// --- Reconfiguracion periodica (por si los MAX7219 se prendieron despues que el Arduino
// o tuvieron un corte de tension: en ese caso arrancan apagados y no muestran nada).
// Se hace de a un paso por vez para no tener ocupado al Mega mucho tiempo seguido
// (asi no se pierden datos del USB). Pasos 0..PASOS_RECONFIGURAR-1: registros de control
// de los 5 chips. Despues hay que volver a escribir los digitos (lo hace receptor.cpp).
#define PASOS_RECONFIGURAR  5
void reconfigurarPantallas(uint8_t paso);
void apagarVentanasSinUso();                // apaga los digitos que no son de ninguna casilla

#endif
