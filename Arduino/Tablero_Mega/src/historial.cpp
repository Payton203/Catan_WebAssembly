#include "historial.h"

#if HISTORIAL_ACTIVO

// ---------------------------------------------------------------------------
// Escritor de JSON minimo: arma la linea pieza por pieza, sin guardarla en RAM.
// Los textos van con F() para que queden en la Flash.
// ---------------------------------------------------------------------------
static int8_t jugadorActual = -1;

static void abrir(const __FlashStringHelper *tipo, int8_t jugador) {
    jugadorActual = jugador;
    Serial.print(F("{\"Tipo\":\""));
    Serial.print(tipo);
    Serial.print(F("\",\"Jugador\":\""));
    Serial.print((int)jugador);
    Serial.print(F("\""));
}

static void clave(const __FlashStringHelper *nombre) {
    Serial.print(F(",\""));
    Serial.print(nombre);
    Serial.print(F("\":"));
}

static void entero(const __FlashStringHelper *nombre, int valor) {
    clave(nombre);
    Serial.print(valor);
}

static void texto(const __FlashStringHelper *nombre, const __FlashStringHelper *valor) {
    clave(nombre);
    Serial.print(F("\""));
    Serial.print(valor);
    Serial.print(F("\""));
}

static void jugadorTexto(const __FlashStringHelper *nombre, int8_t jugador) {
    clave(nombre);
    Serial.print(F("\""));
    Serial.print((int)jugador);
    Serial.print(F("\""));
}

// Nombres del enum ResourceType de la pagina (indice = TipoRecurso de mapa.h)
static const __FlashStringHelper *nombreRecurso(uint8_t r) {
    switch (r) {
        case MADERA:   return F("Wood");
        case LADRILLO: return F("Brick");
        case TRIGO:    return F("Wheat");
        case OVEJA:    return F("Sheep");
        default:       return F("Rock");      // MINERAL
    }
}

// Nombres del enum TiposCartasDesarrollo (indice = TipoCarta de jugador.h)
static const __FlashStringHelper *nombreCarta(uint8_t c) {
    switch (c) {
        case CARTA_CABALLERO:      return F("Caballero");
        case CARTA_PUNTO_VICTORIA: return F("Punto_Victoria");
        case CARTA_CARRETERAS:     return F("Carreteras");
        case CARTA_ABUNDANCIA:     return F("Invento");
        default:                   return F("Monopolio");
    }
}

// {"Wood":1,"Rock":2} con los recursos que no son cero
static void recursos(const __FlashStringHelper *nombre, const uint8_t r[NUM_TIPOS_RECURSO]) {
    clave(nombre);
    Serial.print(F("{"));
    bool primero = true;
    for (uint8_t i = 1; i < NUM_TIPOS_RECURSO; i++) {
        if (r[i] == 0) continue;
        if (!primero) Serial.print(F(","));
        Serial.print(F("\""));
        Serial.print(nombreRecurso(i));
        Serial.print(F("\":"));
        Serial.print((int)r[i]);
        primero = false;
    }
    Serial.print(F("}"));
}

static void cerrar() {
    if (jugadorActual >= 0) entero(F("Puntos_Victoria"), puntosVictoria(jugadorActual));
    Serial.println(F("}"));
}

static bool hayAlguno(const uint8_t r[NUM_TIPOS_RECURSO]) {
    for (uint8_t i = 1; i < NUM_TIPOS_RECURSO; i++) if (r[i]) return true;
    return false;
}

// ---------------------------------------------------------------------------
// EVENTOS
// ---------------------------------------------------------------------------
void histEstructura(int8_t jugador, uint8_t vertice, uint8_t tipoEdificio) {
    abrir(F("Construccion_Estructura"), jugador);
    entero(F("Id_Posicion_construccion"), vertice);
    texto(F("Estructura_Vertice"), tipoEdificio == CIUDAD ? F("City") : F("Settlement"));
    cerrar();
}

void histCarretera(int8_t jugador, uint8_t arista) {
    abrir(F("Construccion_Carretera"), jugador);
    entero(F("Id_Posicion_construccion"), arista);
    cerrar();
}

void histTiradaDados(int8_t jugador, uint8_t dado) {
    abrir(F("Tirada_Dados"), jugador);
    entero(F("Resultado_Dados"), dado);
    cerrar();
}

void histProduccion(int8_t jugador, const uint8_t recibidos[NUM_TIPOS_RECURSO], uint8_t dado) {
    if (!hayAlguno(recibidos)) return;
    abrir(F("Produccion_Recursos"), jugador);
    if (dado) entero(F("Resultado_Dados"), dado);
    recursos(F("Recursos_Recibidos"), recibidos);
    cerrar();
}

void histFinTurno(int8_t jugador) {
    abrir(F("Fin_De_Turno"), jugador);
    cerrar();
}

void histComercioBanca(int8_t jugador, uint8_t doy, uint8_t cantidad, uint8_t recibo) {
    uint8_t entrega[NUM_TIPOS_RECURSO] = {0};
    uint8_t recibe[NUM_TIPOS_RECURSO]  = {0};
    entrega[doy] = cantidad;
    recibe[recibo] = 1;
    abrir(F("Comercio_Banca"), jugador);
    recursos(F("Recursos_Ofrecidos"), entrega);
    recursos(F("Recursos_Recibidos"), recibe);
    cerrar();
}

void histComercioJugadores(int8_t jugador, int8_t otro,
                           const uint8_t entrega[NUM_TIPOS_RECURSO],
                           const uint8_t recibe[NUM_TIPOS_RECURSO]) {
    abrir(F("Comercio_Jugadores"), jugador);
    jugadorTexto(F("Jugador_Objetivo"), otro);
    recursos(F("Recursos_Ofrecidos"), entrega);
    recursos(F("Recursos_Recibidos"), recibe);
    cerrar();
}

void histMoverLadron(int8_t jugador, uint8_t casilla) {
    abrir(F("Mover_Ladron"), jugador);
    entero(F("Id_Posicion_construccion"), casilla);
    cerrar();
}

void histRobo(int8_t jugador, int8_t victima, uint8_t recurso) {
    uint8_t r[NUM_TIPOS_RECURSO] = {0};
    if (recurso >= 1 && recurso < NUM_TIPOS_RECURSO) r[recurso] = 1;
    abrir(F("Robar_Recurso"), jugador);
    jugadorTexto(F("Jugador_Objetivo"), victima);
    recursos(F("Recursos_Recibidos"), r);
    cerrar();
}

void histDescarte(int8_t jugador, const uint8_t descartados[NUM_TIPOS_RECURSO]) {
    if (!hayAlguno(descartados)) return;
    abrir(F("Descarte_Por_Siete"), jugador);
    recursos(F("Recursos_Ofrecidos"), descartados);
    cerrar();
}

void histCompraCarta(int8_t jugador, uint8_t tipoCarta) {
    abrir(F("Comprar_Carta_Desarrollo"), jugador);
    texto(F("Tipo_Carta_Desarrollo"), nombreCarta(tipoCarta));
    cerrar();
}

void histJugarCarta(int8_t jugador, uint8_t tipoCarta, const uint8_t recibidos[NUM_TIPOS_RECURSO]) {
    abrir(F("Jugar_Carta_Desarrollo"), jugador);
    texto(F("Tipo_Carta_Desarrollo"), nombreCarta(tipoCarta));
    if (recibidos) recursos(F("Recursos_Recibidos"), recibidos);
    cerrar();
}

void histGranRuta(int8_t jugador) {
    abrir(F("Obtener_Gran_Ruta"), jugador);
    cerrar();
}

void histEjercito(int8_t jugador) {
    abrir(F("Obtener_Ejercito"), jugador);
    cerrar();
}

void histVictoria(int8_t jugador) {
    abrir(F("Victoria"), jugador);
    cerrar();
}

#else   // HISTORIAL_ACTIVO == 0: no manda nada

void histEstructura(int8_t, uint8_t, uint8_t) {}
void histCarretera(int8_t, uint8_t) {}
void histTiradaDados(int8_t, uint8_t) {}
void histProduccion(int8_t, const uint8_t[NUM_TIPOS_RECURSO], uint8_t) {}
void histFinTurno(int8_t) {}
void histComercioBanca(int8_t, uint8_t, uint8_t, uint8_t) {}
void histComercioJugadores(int8_t, int8_t, const uint8_t[NUM_TIPOS_RECURSO], const uint8_t[NUM_TIPOS_RECURSO]) {}
void histMoverLadron(int8_t, uint8_t) {}
void histRobo(int8_t, int8_t, uint8_t) {}
void histDescarte(int8_t, const uint8_t[NUM_TIPOS_RECURSO]) {}
void histCompraCarta(int8_t, uint8_t) {}
void histJugarCarta(int8_t, uint8_t, const uint8_t[NUM_TIPOS_RECURSO]) {}
void histGranRuta(int8_t) {}
void histEjercito(int8_t) {}
void histVictoria(int8_t) {}

#endif
