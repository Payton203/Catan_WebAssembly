#include "desarrollo.h"
//JSON #include "historial.h"

static uint8_t mazo[NUM_CARTAS_MAZO];   // TipoCarta de cada carta, ya barajadas
static uint8_t siguiente = 0;           // indice de la proxima carta a repartir
static bool    cartaUsadaEsteTurno = false;

void inicializarDesarrollo() {
    uint8_t k = 0;
    for (uint8_t i = 0; i < 14; i++) mazo[k++] = CARTA_CABALLERO;
    for (uint8_t i = 0; i < 5;  i++) mazo[k++] = CARTA_PUNTO_VICTORIA;
    for (uint8_t i = 0; i < 2;  i++) mazo[k++] = CARTA_CARRETERAS;
    for (uint8_t i = 0; i < 2;  i++) mazo[k++] = CARTA_ABUNDANCIA;
    for (uint8_t i = 0; i < 2;  i++) mazo[k++] = CARTA_MONOPOLIO;

    for (uint8_t i = NUM_CARTAS_MAZO - 1; i > 0; i--) {     // Fisher-Yates
        uint8_t j = random(i + 1);
        uint8_t t = mazo[i]; mazo[i] = mazo[j]; mazo[j] = t;
    }
    siguiente = 0;
    cartaUsadaEsteTurno = false;
}

uint8_t cartasRestantesMazo() {
    return NUM_CARTAS_MAZO - siguiente;
}

ResultadoCarta comprarCartaDesarrollo(int8_t jugador, uint8_t &obtenida) {
    if (siguiente >= NUM_CARTAS_MAZO) return CARTA_ERROR_MAZO_VACIO;

    if (!tieneRecursos(jugador, COSTO_DESARROLLO)) return CARTA_ERROR_RECURSOS;
    pagarRecursos(jugador, COSTO_DESARROLLO);

    Jugador &p = jugadores[jugador];

    uint8_t tipo = mazo[siguiente++];
    if (tipo == CARTA_PUNTO_VICTORIA) p.cartas[tipo]++;     // los puntos cuentan desde ya
    else                              p.cartasNuevas[tipo]++;

    obtenida = tipo;
    //JSON histCompraCarta(jugador, tipo);
    return CARTA_OK;
}

ResultadoCarta usarCarta(int8_t jugador, uint8_t tipo) {
    if (tipo >= NUM_TIPOS_CARTA) return CARTA_ERROR_PARAMETRO;
    if (tipo == CARTA_PUNTO_VICTORIA) return CARTA_ERROR_NO_JUGABLE;
    if (cartaUsadaEsteTurno) return CARTA_ERROR_YA_JUGO;

    Jugador &p = jugadores[jugador];
    if (p.cartas[tipo] == 0) return CARTA_ERROR_NO_TIENE;

    p.cartas[tipo]--;
    cartaUsadaEsteTurno = true;

    if (tipo == CARTA_CABALLERO) {
        p.caballerosJugados++;
        actualizarEjercito(jugador);
    }
    return CARTA_OK;
}

ResultadoCarta jugarMonopolio(int8_t jugador, uint8_t recurso, uint8_t &recibidas) {
    recibidas = 0;
    if (recurso < 1 || recurso >= NUM_TIPOS_RECURSO) return CARTA_ERROR_PARAMETRO;   // 0 = desierto

    ResultadoCarta r = usarCarta(jugador, CARTA_MONOPOLIO);
    if (r != CARTA_OK) return r;

    for (uint8_t j = 0; j < MAX_JUGADORES; j++) {
        if (j == jugador) continue;
        recibidas += jugadores[j].recursos[recurso];
        jugadores[jugador].recursos[recurso] += jugadores[j].recursos[recurso];
        jugadores[j].recursos[recurso] = 0;
    }
    //JSON uint8_t cartas[NUM_TIPOS_RECURSO] = {0};
    //JSON cartas[recurso] = recibidas;
    //JSON histJugarCarta(jugador, CARTA_MONOPOLIO, cartas);
    return CARTA_OK;
}

ResultadoCarta jugarAbundancia(int8_t jugador, uint8_t recurso1, uint8_t recurso2) {
    if (recurso1 < 1 || recurso1 >= NUM_TIPOS_RECURSO) return CARTA_ERROR_PARAMETRO;
    if (recurso2 < 1 || recurso2 >= NUM_TIPOS_RECURSO) return CARTA_ERROR_PARAMETRO;

    ResultadoCarta r = usarCarta(jugador, CARTA_ABUNDANCIA);
    if (r != CARTA_OK) return r;

    jugadores[jugador].recursos[recurso1]++;
    jugadores[jugador].recursos[recurso2]++;
    //JSON uint8_t cartas[NUM_TIPOS_RECURSO] = {0};
    //JSON cartas[recurso1]++;
    //JSON cartas[recurso2]++;
    //JSON histJugarCarta(jugador, CARTA_ABUNDANCIA, cartas);
    return CARTA_OK;
}

void finalizarTurnoCartas(int8_t jugador) {
    Jugador &p = jugadores[jugador];
    for (uint8_t k = 0; k < NUM_TIPOS_CARTA; k++) {
        p.cartas[k] += p.cartasNuevas[k];
        p.cartasNuevas[k] = 0;
    }
    cartaUsadaEsteTurno = false;
}
