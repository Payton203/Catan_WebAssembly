#ifndef MAPA_H
#define MAPA_H

#include <Arduino.h>
#include "mapa_datos.h"   // geometria fija, vive en Flash

// ---------------------------------------------------------------------------
// ESTADO DINAMICO (RAM): solo lo que cambia durante la partida
// ---------------------------------------------------------------------------
enum TipoEdificio : uint8_t { NINGUNO, ALDEA, CIUDAD };
enum TipoRecurso  : uint8_t { DESIERTO, MADERA, LADRILLO, TRIGO, OVEJA, MINERAL };

struct EstadoVertice  { TipoEdificio tipo; int8_t jugador; };   // 2 bytes
struct EstadoArista   { bool ocupada;      int8_t jugador; };   // 2 bytes
struct EstadoCasilla  { TipoRecurso recurso; uint8_t numero; }; // 2 bytes

extern EstadoVertice vertices[NUM_VERTICES];
extern EstadoArista  aristas[NUM_ARISTAS];
extern EstadoCasilla casillas[NUM_CASILLAS];

// Casilla donde esta el ladron (255 = todavia no esta colocado).
// Normalmente arranca en el desierto, al armar el tablero.
extern uint8_t casillaLadron;

// ---------------------------------------------------------------------------
// LECTURA DE LA GEOMETRIA (Flash)
// ---------------------------------------------------------------------------
inline uint8_t verticeDeCasilla(uint8_t casilla, uint8_t i) {
    return pgm_read_byte(&CASILLA_VERTICES[casilla][i]);          // i = 0..5
}
inline uint8_t extremoArista(uint8_t arista, uint8_t lado) {
    return pgm_read_byte(&ARISTA_EXTREMOS[arista][lado]);         // lado = 0 o 1
}
inline uint8_t vecinoDeVertice(uint8_t vertice, uint8_t i) {
    return pgm_read_byte(&VERTICE_VECINOS[vertice][i]);           // 255 = no existe
}
inline int16_t anguloAVecino(uint8_t vertice, uint8_t i) {
    return (int16_t)pgm_read_word(&VERTICE_ANGULOS[vertice][i]);
}
inline uint8_t aristaDeVertice(uint8_t vertice, uint8_t i) {
    return pgm_read_byte(&VERTICE_ARISTAS[vertice][i]);           // 255 = no existe
}

// Casilla vecina en la direccion k (0..5 = 0, 60, 120, 180, 240, 300 grados); 255 = borde del tablero
inline uint8_t vecinoDeCasilla(uint8_t casilla, uint8_t k) {
    return pgm_read_byte(&CASILLA_VECINOS[casilla][k]);
}

// Arista que une dos vertices vecinos, o 255 si no son vecinos (ya no hace falta recorrer las 72)
inline uint8_t buscarArista(uint8_t vA, uint8_t vB) {
    for (uint8_t i = 0; i < 3; i++)
        if (vecinoDeVertice(vA, i) == vB) return aristaDeVertice(vA, i);
    return 255;
}

// ---------------------------------------------------------------------------
// INICIALIZACION: solo se limpia el estado, la geometria ya esta en Flash
// ---------------------------------------------------------------------------
inline void inicializarMapa() {
    for (uint8_t v = 0; v < NUM_VERTICES; v++) { vertices[v].tipo = NINGUNO; vertices[v].jugador = -1; }
    for (uint8_t a = 0; a < NUM_ARISTAS;  a++) { aristas[a].ocupada = false; aristas[a].jugador = -1; }
    for (uint8_t c = 0; c < NUM_CASILLAS; c++) { casillas[c].recurso = DESIERTO; casillas[c].numero = 0; }
    casillaLadron = 255;
}

// Mueve el ladron a otra casilla (la casilla que bloquea no produce recursos)
inline void moverLadron(uint8_t casilla) {
    casillaLadron = casilla;
}

// Arma un tablero nuevo al azar: reparte los recursos de las 19 casillas, elige una casilla
// exterior como inicio y coloca las fichas A..R en espiral (saltando el desierto).
// El ladron queda en el desierto. Devuelve la casilla de inicio (ficha A).
// Llamar despues de inicializarMapa(), y con randomSeed() ya hecho en setup().
uint8_t generarTablero();

// ---------------------------------------------------------------------------
// REGLAS (misma logica de antes, ahora leyendo vecinos desde Flash)
// ---------------------------------------------------------------------------
inline bool puedeColocarAldea(uint8_t v) {
    if (vertices[v].tipo != NINGUNO) return false;
    for (uint8_t i = 0; i < 3; i++) {
        uint8_t w = vecinoDeVertice(v, i);
        if (w != 255 && vertices[w].tipo != NINGUNO) return false;  // regla de distancia
    }
    return true;
}

inline bool bloqueadoPorRival(uint8_t v, int8_t jugador) {
    return vertices[v].tipo != NINGUNO && vertices[v].jugador != jugador;
}

inline bool tengoPuenteEn(uint8_t v, int8_t jugador) {
    for (uint8_t i = 0; i < 3; i++) {
        uint8_t e = aristaDeVertice(v, i);
        if (e != 255 && aristas[e].ocupada && aristas[e].jugador == jugador) return true;
    }
    return false;   // solo revisa las 3 aristas del vertice, no las 72
}

inline bool puedeColocarPuente(uint8_t e, int8_t jugador) {
    if (aristas[e].ocupada) return false;
    for (uint8_t lado = 0; lado < 2; lado++) {
        uint8_t v = extremoArista(e, lado);
        if (vertices[v].tipo != NINGUNO && vertices[v].jugador == jugador) return true;
        if (tengoPuenteEn(v, jugador) && !bloqueadoPorRival(v, jugador)) return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// RUTA MAS LARGA
// ---------------------------------------------------------------------------
// Cantidad de puentes del camino mas largo del jugador: no repite puentes (puede
// cerrar un circulo) y no puede pasar a traves de una aldea o ciudad rival, aunque
// si puede terminar en ella. Va recorriendo solo sus puentes (como mucho 15).
uint8_t rutaMasLarga(int8_t jugador);

#endif
