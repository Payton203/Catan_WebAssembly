#ifndef SENSORES_H
#define SENSORES_H

// ============================================================================
// SENSORES - lectura de la matriz de sensores Hall (A3144).
// Una fila se alimenta por vez (2N7000) y se leen las 8 columnas. Cada sensor se
// filtra con debounce y se informa solo cuando una pieza se coloca o se retira.
// Pines, polaridad y mapa vertice<->sensor: ver cableado.h.
// No depende del mapa ni del juego (solo del cableado).
// ============================================================================
#include <Arduino.h>
#include "cableado.h"

// Llamar una vez en setup(), con Serial.begin() ya hecho. Configura los pines,
// arma el mapa sensor->vertice y toma el estado inicial (las piezas que ya estaban
// puestas no cuentan como nuevas). Devuelve false si el cableado esta mal
// (dos vertices con el mismo sensor); el detalle sale por Serial.
bool inicializarSensores();

// Un escaneo completo (todas las filas) con debounce. Llamar seguido, en el loop().
void actualizarSensores();

// Toma el estado actual como el "de partida", sin generar eventos. Sirve para
// descartar lo que paso mientras nadie estaba escuchando.
void sincronizarSensores();

// Devuelve los cambios confirmados de a uno. true = habia un cambio pendiente:
// 'vertice' es el vertice y 'presente' dice si ahora hay pieza (true) o se retiro (false).
bool siguienteCambio(uint8_t &vertice, bool &presente);

// Estado confirmado (con debounce) del sensor de ese vertice. false si no tiene sensor.
bool piezaEn(uint8_t vertice);

// Sensor (0..NUM_SENSORES-1) que corresponde al vertice, o 255 si no tiene.
uint8_t sensorDeVertice(uint8_t vertice);

// Para depurar el cableado: hace un escaneo y muestra la grilla cruda por Serial
// (1 = iman detectado en esa fila y columna).
void imprimirMatrizSensores();

#endif
