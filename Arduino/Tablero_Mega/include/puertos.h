#ifndef PUERTOS_H
#define PUERTOS_H

// ============================================================================
// PUERTOS - los 9 puertos de la costa y la tasa de cambio con el banco.
//   * Puerto 3:1 (generico): 3 cartas iguales de cualquier recurso por 1.
//   * Puerto 2:1 de un recurso: 2 de ESE recurso por 1.
// Un jugador usa un puerto si tiene una aldea o ciudad en uno de sus 2 vertices.
// Donde esta cada puerto: PUERTO_ARISTA en mapa_datos.h (generado).
// De que tipo es cada uno: la tabla de abajo (tiene que coincidir con tu marco).
// Depende de: mapa.h y jugador.h.
// ============================================================================
#include <Arduino.h>
#include "mapa.h"
#include "jugador.h"

#define PUERTO_3A1     0      // generico; 1..5 = puerto 2:1 de ese recurso (MADERA..MINERAL)
#define TASA_SIN_PUERTO 4
#define TASA_GENERICO   3
#define TASA_ESPECIAL   2

// 0 = cada puerto tiene el tipo de la tabla (marco fijo, con los dibujos impresos).
// 1 = los tipos se mezclan al azar en cada partida (salen por Serial al arrancar).
#ifndef PUERTOS_AL_AZAR
#define PUERTOS_AL_AZAR 0
#endif

// Tipo de cada puerto, en el mismo orden que PUERTO_ARISTA (horario desde arriba a la
// izquierda). Son 4 genericos y uno 2:1 de cada recurso, como en el Catan. Cambialo para
// que coincida con tu tablero.
const uint8_t PUERTO_TIPO_FIJO[NUM_PUERTOS] PROGMEM = {
    PUERTO_3A1,   // puerto 0
    OVEJA,        // puerto 1
    PUERTO_3A1,   // puerto 2
    PUERTO_3A1,   // puerto 3
    LADRILLO,     // puerto 4
    MADERA,       // puerto 5
    PUERTO_3A1,   // puerto 6
    TRIGO,        // puerto 7
    MINERAL,      // puerto 8
};

// Llamar en setup() despues de randomSeed(). Carga los tipos (o los mezcla si
// PUERTOS_AL_AZAR es 1) y los muestra por Serial.
void inicializarPuertos();

uint8_t tipoPuerto(uint8_t puerto);            // PUERTO_3A1 o el recurso del 2:1

// Mejor tasa que tiene el jugador para entregar 'recurso': 4, 3 o 2.
uint8_t tasaComercio(int8_t jugador, uint8_t recurso);

// Para depurar: lista cada puerto con su tipo y sus 2 vertices.
void imprimirPuertos();

#endif
