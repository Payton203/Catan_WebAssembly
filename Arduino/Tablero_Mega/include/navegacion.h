#ifndef NAVEGACION_H
#define NAVEGACION_H

// ============================================================================
// NAVEGACION - elegir un puente (arista) con el joystick del jugador.
// El cursor salta al puente mas cercano en la direccion en que se inclina el
// joystick, usando la posicion real de cada arista (ARISTA_CENTRO de mapa_datos.h).
// Se ve en la tira de LEDs de los puentes. No construye nada: solo elige.
// Depende de: mapa.h, entrada.h, leds.h.
// ============================================================================
#include <Arduino.h>
#include "mapa.h"
#include "entrada.h"
#include "leds.h"

// 1 = el cursor solo se mueve entre los lugares validos, que se encienden en verde tenue.
// 0 = el cursor recorre todo el tablero y titila en VERDE si ahi se puede, ROJO si no.
#ifndef NAVEGAR_SOLO_VALIDOS
#define NAVEGAR_SOLO_VALIDOS  1
#endif

#define PARPADEO_MS  250        // medio periodo del titileo del cursor

// Colores (R, G, B)
#define COLOR_OPCION         0,  35,   0    // lugar valido (modo 1)
#define COLOR_CURSOR_OK      0, 255,   0    // cursor sobre un lugar valido
#define COLOR_CURSOR_NO    255,   0,   0    // cursor sobre un lugar invalido (modo 0)

// Lugares donde el jugador puede poner un puente. Con verticeObligado != 255 solo
// cuentan los que tocan ese vertice (fase inicial: el puente sale de la aldea recien puesta).
bool puentePermitido(uint8_t arista, int8_t jugador, uint8_t verticeObligado = 255);
uint8_t contarPuentesPermitidos(int8_t jugador, uint8_t verticeObligado = 255);

// El jugador mueve el cursor con SU joystick y confirma con SU boton. Con el boton de
// cancelar sale sin elegir. Devuelve la arista elegida, -1 si cancelo, o -2 si no hay
// ningun lugar valido. Al salir deja la tira como estaba. Es bloqueante.
int16_t elegirPuente(int8_t jugador, uint8_t verticeObligado = 255);

#endif
