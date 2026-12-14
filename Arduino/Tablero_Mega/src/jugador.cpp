#include "jugador.h"

Jugador jugadores[MAX_JUGADORES];

int8_t  duenoEjercito = -1;
int8_t  duenoRuta     = -1;
uint8_t longitudRuta  = 0;

void inicializarJugadores() {
    for (uint8_t j = 0; j < MAX_JUGADORES; j++) {
        for (uint8_t r = 0; r < NUM_TIPOS_RECURSO; r++) jugadores[j].recursos[r] = 0;
        jugadores[j].aldeas = 0;
        jugadores[j].ciudades = 0;
        jugadores[j].puentes = 0;
        for (uint8_t k = 0; k < NUM_TIPOS_CARTA; k++) {
            jugadores[j].cartas[k] = 0;
            jugadores[j].cartasNuevas[k] = 0;
        }
        jugadores[j].caballerosJugados = 0;
    }
    duenoEjercito = -1;
    duenoRuta = -1;
    longitudRuta = 0;
}

uint16_t totalRecursos(int8_t jugador) {
    uint16_t total = 0;
    for (uint8_t r = 1; r < NUM_TIPOS_RECURSO; r++) total += jugadores[jugador].recursos[r];
    return total;
}

uint16_t totalCartasDesarrollo(int8_t jugador) {
    uint16_t total = 0;
    for (uint8_t k = 0; k < NUM_TIPOS_CARTA; k++)
        total += jugadores[jugador].cartas[k] + jugadores[jugador].cartasNuevas[k];
    return total;
}

bool tieneRecursos(int8_t jugador, const uint8_t costo[NUM_TIPOS_RECURSO]) {
    for (uint8_t r = 1; r < NUM_TIPOS_RECURSO; r++)
        if (jugadores[jugador].recursos[r] < costo[r]) return false;
    return true;
}

void pagarRecursos(int8_t jugador, const uint8_t costo[NUM_TIPOS_RECURSO]) {
    for (uint8_t r = 1; r < NUM_TIPOS_RECURSO; r++) jugadores[jugador].recursos[r] -= costo[r];
}

uint8_t puntosVictoria(int8_t jugador) {
    const Jugador &p = jugadores[jugador];
    uint8_t puntos = p.aldeas + 2 * p.ciudades;
    puntos += p.cartas[CARTA_PUNTO_VICTORIA] + p.cartasNuevas[CARTA_PUNTO_VICTORIA];
    if (duenoEjercito == jugador) puntos += 2;
    if (duenoRuta == jugador)     puntos += 2;
    return puntos;
}

bool haGanado(int8_t jugador) {
    return puntosVictoria(jugador) >= PUNTOS_PARA_GANAR;
}

void actualizarEjercito(int8_t jugador) {
    uint8_t n = jugadores[jugador].caballerosJugados;
    if (n < CABALLEROS_PARA_EJERCITO) return;
    if (duenoEjercito == -1 || (duenoEjercito != jugador && n > jugadores[duenoEjercito].caballerosJugados))
        duenoEjercito = jugador;       // empate: se queda el que ya lo tenia
}

void asignarRutaMasLarga(const uint8_t longitudes[MAX_JUGADORES]) {
    // Ruta mas larga entre todos y cuantos la tienen
    uint8_t maximo = 0, conMaximo = 0;
    int8_t  quien = -1;
    for (uint8_t j = 0; j < MAX_JUGADORES; j++) {
        if (longitudes[j] > maximo)       { maximo = longitudes[j]; conMaximo = 1; quien = j; }
        else if (longitudes[j] == maximo) { conMaximo++; }
    }

    // El dueno actual la conserva si sigue arriba del minimo y nadie lo supera (empatar no alcanza)
    if (duenoRuta != -1 && longitudes[duenoRuta] >= RUTA_MINIMA && longitudes[duenoRuta] == maximo) {
        longitudRuta = maximo;
        return;
    }

    // Si no: se la lleva el unico que tenga la mas larga (con el minimo), o nadie
    if (maximo >= RUTA_MINIMA && conMaximo == 1) {
        duenoRuta = quien;
        longitudRuta = maximo;
    } else {
        duenoRuta = -1;
        longitudRuta = 0;
    }
}
