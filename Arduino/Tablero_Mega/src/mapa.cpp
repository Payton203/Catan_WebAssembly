#include "mapa.h"

// Estado dinamico en RAM (la geometria esta en Flash, ver mapa_datos.h)
EstadoVertice  vertices[NUM_VERTICES];
EstadoArista   aristas[NUM_ARISTAS];
EstadoCasilla  casillas[NUM_CASILLAS];
uint8_t        casillaLadron = 255;

// Pone la siguiente ficha en la casilla; el desierto no lleva ficha (ahi arranca el ladron).
static void ponerFicha(uint8_t casilla, uint8_t &ficha) {
    if (casillas[casilla].recurso == DESIERTO) {
        casillaLadron = casilla;
        return;
    }
    casillas[casilla].numero = pgm_read_byte(&FICHAS_NUMEROS[ficha++]);
}

uint8_t generarTablero() {
    // 1) Recursos: 4 madera, 3 ladrillo, 4 oveja, 4 trigo, 3 mineral y 1 desierto,
    //    mezclados al azar (Fisher-Yates).
    uint8_t mazo[NUM_CASILLAS];
    uint8_t k = 0;
    for (uint8_t i = 0; i < 4; i++) mazo[k++] = MADERA;
    for (uint8_t i = 0; i < 3; i++) mazo[k++] = LADRILLO;
    for (uint8_t i = 0; i < 4; i++) mazo[k++] = OVEJA;
    for (uint8_t i = 0; i < 4; i++) mazo[k++] = TRIGO;
    for (uint8_t i = 0; i < 3; i++) mazo[k++] = MINERAL;
    mazo[k++] = DESIERTO;

    for (uint8_t i = NUM_CASILLAS - 1; i > 0; i--) {
        uint8_t j = random(i + 1);
        uint8_t tmp = mazo[i]; mazo[i] = mazo[j]; mazo[j] = tmp;
    }
    for (uint8_t c = 0; c < NUM_CASILLAS; c++) {
        casillas[c].recurso = (TipoRecurso)mazo[c];
        casillas[c].numero = 0;
    }

    // 2) Lo unico que se sortea es la casilla exterior de inicio: su lugar (0..11) en el
    //    anillo exterior, contando en sentido horario desde la esquina CASILLA_ANILLO_EXT_INICIO.
    uint8_t fase = random(12);
    uint8_t ficha = 0;

    // Casilla de inicio: caminar 'fase' pasos desde la esquina
    uint8_t c = CASILLA_ANILLO_EXT_INICIO;
    for (uint8_t i = 0; i < fase; i++)
        c = vecinoDeCasilla(c, pgm_read_byte(&PASOS_ANILLO_EXT[i]));
    uint8_t inicio = c;

    // 3) Anillo exterior: las 12 casillas, desde el inicio, en sentido horario
    for (uint8_t t = 0; t < 12; t++) {
        ponerFicha(c, ficha);
        c = vecinoDeCasilla(c, pgm_read_byte(&PASOS_ANILLO_EXT[(fase + t) % 12]));
    }

    // 4) Anillo interior: se entra por la casilla que sigue "adelante" de la ultima exterior
    uint8_t ultima = (fase + 11) % 12;               // lugar de la ultima casilla exterior
    uint8_t faseInt = ((ultima + 1) / 2) % 6;
    c = CASILLA_ANILLO_INT_INICIO;
    for (uint8_t i = 0; i < faseInt; i++)
        c = vecinoDeCasilla(c, pgm_read_byte(&PASOS_ANILLO_INT[i]));
    for (uint8_t t = 0; t < 6; t++) {
        ponerFicha(c, ficha);
        c = vecinoDeCasilla(c, pgm_read_byte(&PASOS_ANILLO_INT[(faseInt + t) % 6]));
    }

    // 5) Centro
    ponerFicha(CASILLA_CENTRO, ficha);

    return inicio;
}

// ---------------------------------------------------------------------------
// RUTA MAS LARGA
// ---------------------------------------------------------------------------
static uint8_t puenteUsado[(NUM_ARISTAS + 7) / 8];     // 1 bit por arista: ya esta en el camino

static bool usado(uint8_t e)      { return puenteUsado[e >> 3] &  (1 << (e & 7)); }
static void marcar(uint8_t e)     { puenteUsado[e >> 3] |=  (1 << (e & 7)); }
static void desmarcar(uint8_t e)  { puenteUsado[e >> 3] &= ~(1 << (e & 7)); }

// Busqueda en profundidad: largo maximo que se puede seguir desde 'v' con puentes sin usar.
static uint8_t seguirRuta(uint8_t v, int8_t jugador, bool esInicio) {
    if (!esInicio && bloqueadoPorRival(v, jugador)) return 0;   // la aldea rival corta el camino

    uint8_t mejor = 0;
    for (uint8_t i = 0; i < 3; i++) {
        uint8_t e = aristaDeVertice(v, i);
        if (e == 255 || usado(e)) continue;
        if (!aristas[e].ocupada || aristas[e].jugador != jugador) continue;

        marcar(e);
        uint8_t largo = 1 + seguirRuta(vecinoDeVertice(v, i), jugador, false);
        desmarcar(e);
        if (largo > mejor) mejor = largo;
    }
    return mejor;
}

uint8_t rutaMasLarga(int8_t jugador) {
    for (uint8_t b = 0; b < sizeof(puenteUsado); b++) puenteUsado[b] = 0;

    uint8_t mejor = 0;
    for (uint8_t v = 0; v < NUM_VERTICES; v++) {
        if (!tengoPuenteEn(v, jugador)) continue;              // solo arrancar donde hay un puente propio
        uint8_t largo = seguirRuta(v, jugador, true);
        if (largo > mejor) mejor = largo;
    }
    return mejor;
}
