#ifndef ENTRADA_H
#define ENTRADA_H

// ============================================================================
// ENTRADA - un joystick (EM9450N, ejes X e Y) y dos botones POR JUGADOR.
// Cada funcion recibe el jugador y lee SOLO sus controles: si es el turno del
// jugador 2, lo que hagan los demas se ignora.
// Ajusta los pines y valores de abajo a tu cableado real.
// ============================================================================
#include <Arduino.h>
#include "jugador.h"      // MAX_JUGADORES

// --- Joysticks: X e Y de cada jugador en A0..A7 -------------------------------
const uint8_t PIN_JOY_X[MAX_JUGADORES] = {A0, A2, A4, A6};
const uint8_t PIN_JOY_Y[MAX_JUGADORES] = {A1, A3, A5, A7};

#define JOY_CENTRO       512   // lectura del joystick en reposo
#define JOY_ZONA_MUERTA  150   // por debajo de esto se considera "sin inclinar"
#define JOY_INVERTIR_Y   0     // pone 1 si "arriba" te da el angulo contrario (en todos)

// Cada jugador se sienta en un lado distinto de la mesa: para que "empujar hacia
// adelante" sea siempre "alejarse de mi", se gira su joystick estos grados
// (antihorario). Ejemplo: el que esta enfrente, 180; los de los costados, 90 y 270.
const int16_t ROTACION_JOYSTICK[MAX_JUGADORES] = {0, 0, 0, 0};

// --- Botones: 2 por jugador (8 en total) ---------------------------------------
// Al apretarlos el pin se pone en HIGH. OJO: con este cableado cada pin necesita una
// resistencia de pull-down (10k a GND); sin ella el pin queda "flotando" y aparecen
// pulsaciones fantasma.
const uint8_t PIN_BOTON_CONFIRMAR[MAX_JUGADORES] = {38, 40, 42, 44};
const uint8_t PIN_BOTON_CANCELAR[MAX_JUGADORES]  = {39, 41, 43, 45};
#define NIVEL_BOTON_APRETADO  HIGH

void inicializarEntrada();   // llamar una vez en setup()

// Devuelve true UNA sola vez por inclinacion (hace falta volver al centro para otro
// evento). El angulo va de 0 a 359 sobre el TABLERO: 0 = derecha, 90 = arriba, antihorario
// (ya corregido con ROTACION_JOYSTICK).
bool joystickInclinado(int8_t jugador, int16_t &angulo);

// true una sola vez por pulsacion (con antirrebote).
bool botonConfirmarPresionado(int8_t jugador);
bool botonCancelarPresionado(int8_t jugador);

// Aviso del cursor sobre una casilla. Por ahora escribe por Serial; reemplazalo
// por tus LEDs o displays cuando los tengas.
void resaltarCasilla(uint8_t casilla);

// Aviso de jugada invalida. Por ahora escribe por Serial; es el lugar donde
// enganchar un buzzer o un LED rojo.
void indicarError();

#endif
