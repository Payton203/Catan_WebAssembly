#include "acciones.h"
//JSON #include "historial.h"

static uint8_t numJugadores = 2;
static int8_t  turno = 0;
static bool    tiroDados = false;
static uint8_t tirada = 0;
static int8_t  quienGano = -1;

const char *textoResultado(ResultadoAccion r) {
    switch (r) {
        case ACCION_OK:                return "Listo";
        case ACCION_CANCELADA:         return "Cancelado";
        case ACCION_SIN_RECURSOS:      return "No te alcanzan las cartas";
        case ACCION_SIN_PIEZAS:        return "No te quedan piezas de ese tipo";
        case ACCION_SIN_LUGAR:         return "No hay lugar donde construir";
        case ACCION_PRIMERO_DADOS:     return "Primero tira los dados";
        case ACCION_YA_TIRO:           return "Ya tiraste los dados";
        case ACCION_SIN_CARTA:         return "No tenes esa carta para usar";
        case ACCION_YA_JUGO_CARTA:     return "Ya usaste una carta este turno";
        case ACCION_MAZO_VACIO:        return "No quedan cartas de desarrollo";
        case ACCION_PARAMETRO:         return "Opcion invalida";
        case ACCION_TIEMPO_AGOTADO:    return "Se acabo el tiempo";
        case ACCION_PARTIDA_TERMINADA: return "La partida termino";
    }
    return "";
}

// Traducciones de los resultados de los otros modulos
static ResultadoAccion desdeConstruccion(ResultadoConstruccion r) {
    switch (r) {
        case CONSTRUCCION_OK:        return ACCION_OK;
        case ERROR_LIMITE:           return ACCION_SIN_PIEZAS;
        case ERROR_RECURSOS:         return ACCION_SIN_RECURSOS;
        case CONSTRUCCION_CANCELADA: return ACCION_CANCELADA;
        default:                     return ACCION_SIN_LUGAR;   // ERROR_REGLA / ERROR_SIN_PUENTE
    }
}

static ResultadoAccion desdeCarta(ResultadoCarta r) {
    switch (r) {
        case CARTA_OK:               return ACCION_OK;
        case CARTA_ERROR_RECURSOS:   return ACCION_SIN_RECURSOS;
        case CARTA_ERROR_MAZO_VACIO: return ACCION_MAZO_VACIO;
        case CARTA_ERROR_YA_JUGO:    return ACCION_YA_JUGO_CARTA;
        case CARTA_ERROR_PARAMETRO:  return ACCION_PARAMETRO;
        default:                     return ACCION_SIN_CARTA;   // NO_TIENE / NO_JUGABLE
    }
}

// Despues de cada accion: si el del turno llego a 10, gano (en Catan se gana en tu turno)
static ResultadoAccion revisarGanador(ResultadoAccion r) {
    if (quienGano == -1 && haGanado(turno)) {
        quienGano = turno;
        Serial.print("GANO el jugador ");
        Serial.println(turno);
        //JSON histVictoria(turno);
    }
    return r;
}

static bool recursoValido(uint8_t r) { return r >= 1 && r < NUM_TIPOS_RECURSO; }

// ---------------------------------------------------------------------------
// PARTIDA Y TURNO
// ---------------------------------------------------------------------------
void iniciarPartida(uint8_t cantidadJugadores) {
    if (cantidadJugadores < 2) cantidadJugadores = 2;
    if (cantidadJugadores > MAX_JUGADORES) cantidadJugadores = MAX_JUGADORES;
    numJugadores = cantidadJugadores;
    turno = 0;
    tiroDados = false;
    tirada = 0;
    quienGano = -1;
}

int8_t  jugadorDelTurno()     { return turno; }
uint8_t cantidadDeJugadores() { return numJugadores; }
bool    dadosTirados()        { return tiroDados; }
uint8_t ultimaTirada()        { return tirada; }
int8_t  ganador()             { return quienGano; }

ResultadoAccion accionTerminarTurno() {
    if (quienGano != -1) return ACCION_PARTIDA_TERMINADA;
    if (!tiroDados) return ACCION_PRIMERO_DADOS;

    finalizarTurnoCartas(turno);
    revisarGanador(ACCION_OK);
    if (quienGano != -1) return ACCION_OK;

    //JSON histFinTurno(turno);
    turno = (turno + 1) % numJugadores;
    tiroDados = false;
    tirada = 0;
    mostrarDado(0);                                    // display del dado apagado hasta la proxima tirada
    return ACCION_OK;
}

// ---------------------------------------------------------------------------
// DADOS
// ---------------------------------------------------------------------------
ResultadoAccion accionTirarDados(uint8_t &resultado) {
    if (quienGano != -1) return ACCION_PARTIDA_TERMINADA;
    if (tiroDados) return ACCION_YA_TIRO;

    randomSeed(random(0x7FFF) ^ micros());             // el momento de elegir la opcion suma azar
    tirada = tirarDados();
    tiroDados = true;
    procesarTirada(tirada, turno);
    resultado = tirada;
    return ACCION_OK;
}

// ---------------------------------------------------------------------------
// CONSTRUIR Y MEJORAR
// ---------------------------------------------------------------------------
ResultadoAccion accionConstruirPuente() {
    if (quienGano != -1) return ACCION_PARTIDA_TERMINADA;
    if (!tiroDados) return ACCION_PRIMERO_DADOS;
    return revisarGanador(desdeConstruccion(construirPuenteConJoystick(turno)));
}

// Traduce lo que devuelven esperarAldea / esperarCiudad
static ResultadoAccion desdeEspera(int16_t r, const uint8_t costo[NUM_TIPOS_RECURSO]) {
    if (r >= 0)  return ACCION_OK;
    if (r == -1) return ACCION_TIEMPO_AGOTADO;
    if (r == -3) return ACCION_CANCELADA;
    return tieneRecursos(turno, costo) ? ACCION_SIN_PIEZAS : ACCION_SIN_RECURSOS;   // -2
}

ResultadoAccion accionConstruirAldea(unsigned long timeoutMs) {
    if (quienGano != -1) return ACCION_PARTIDA_TERMINADA;
    if (!tiroDados) return ACCION_PRIMERO_DADOS;
    return revisarGanador(desdeEspera(esperarAldea(turno, timeoutMs), COSTO_ALDEA));
}

ResultadoAccion accionMejorarCiudad(unsigned long timeoutMs) {
    if (quienGano != -1) return ACCION_PARTIDA_TERMINADA;
    if (!tiroDados) return ACCION_PRIMERO_DADOS;
    return revisarGanador(desdeEspera(esperarCiudad(turno, timeoutMs), COSTO_CIUDAD));
}

ResultadoAccion accionComprarCarta(uint8_t &cartaObtenida) {
    if (quienGano != -1) return ACCION_PARTIDA_TERMINADA;
    if (!tiroDados) return ACCION_PRIMERO_DADOS;
    return revisarGanador(desdeCarta(comprarCartaDesarrollo(turno, cartaObtenida)));   // un punto de victoria puede hacerte ganar
}

// ---------------------------------------------------------------------------
// CARTAS DE DESARROLLO
// ---------------------------------------------------------------------------
ResultadoAccion accionJugarCaballero() {
    if (quienGano != -1) return ACCION_PARTIDA_TERMINADA;
    return revisarGanador(desdeCarta(jugarCaballero(turno)));       // puede darle el Ejercito mas grande
}

ResultadoAccion accionJugarCarreteras() {
    if (quienGano != -1) return ACCION_PARTIDA_TERMINADA;
    return revisarGanador(desdeCarta(jugarCarreteras(turno)));      // puede darle la Ruta mas larga
}

ResultadoAccion accionJugarMonopolio(uint8_t recurso, uint8_t &recibidas) {
    if (quienGano != -1) return ACCION_PARTIDA_TERMINADA;
    return desdeCarta(jugarMonopolio(turno, recurso, recibidas));
}

ResultadoAccion accionJugarAbundancia(uint8_t recurso1, uint8_t recurso2) {
    if (quienGano != -1) return ACCION_PARTIDA_TERMINADA;
    return desdeCarta(jugarAbundancia(turno, recurso1, recurso2));
}

// ---------------------------------------------------------------------------
// COMERCIO
// ---------------------------------------------------------------------------
ResultadoAccion accionComerciarBanco(uint8_t doy, uint8_t recibo) {
    if (quienGano != -1) return ACCION_PARTIDA_TERMINADA;
    if (!tiroDados) return ACCION_PRIMERO_DADOS;
    if (!recursoValido(doy) || !recursoValido(recibo) || doy == recibo) return ACCION_PARAMETRO;
    uint8_t tasa = tasaComercio(turno, doy);
    if (jugadores[turno].recursos[doy] < tasa) return ACCION_SIN_RECURSOS;

    jugadores[turno].recursos[doy] -= tasa;
    jugadores[turno].recursos[recibo]++;
    //JSON histComercioBanca(turno, doy, tasa, recibo);
    return ACCION_OK;
}

uint8_t tasaDelTurno(uint8_t recurso) {
    return recursoValido(recurso) ? tasaComercio(turno, recurso) : TASA_SIN_PUERTO;
}

static void imprimirCartas(const uint8_t cartas[NUM_TIPOS_RECURSO]) {
    static const char *const NOMBRES[NUM_TIPOS_RECURSO] = {"", "madera", "ladrillo", "trigo", "oveja", "mineral"};
    bool primera = true;
    for (uint8_t r = 1; r < NUM_TIPOS_RECURSO; r++) {
        if (cartas[r] == 0) continue;
        if (!primera) Serial.print(", ");
        Serial.print(cartas[r]);
        Serial.print(" ");
        Serial.print(NOMBRES[r]);
        primera = false;
    }
    if (primera) Serial.print("nada");
}

ResultadoAccion accionIntercambiar(int8_t otroJugador,
                                   const uint8_t ofrezco[NUM_TIPOS_RECURSO],
                                   const uint8_t pido[NUM_TIPOS_RECURSO],
                                   bool esperarRespuesta) {
    if (quienGano != -1) return ACCION_PARTIDA_TERMINADA;
    if (!tiroDados) return ACCION_PRIMERO_DADOS;
    if (otroJugador < 0 || otroJugador >= numJugadores || otroJugador == turno) return ACCION_PARAMETRO;

    // Las reglas no dejan regalar: tiene que haber algo de los dos lados
    uint16_t totalOfrezco = 0, totalPido = 0;
    for (uint8_t r = 1; r < NUM_TIPOS_RECURSO; r++) { totalOfrezco += ofrezco[r]; totalPido += pido[r]; }
    if (totalOfrezco == 0 || totalPido == 0) return ACCION_PARAMETRO;

    for (uint8_t r = 1; r < NUM_TIPOS_RECURSO; r++) {
        if (jugadores[turno].recursos[r] < ofrezco[r])     return ACCION_SIN_RECURSOS;   // al que propone no le alcanza
        if (jugadores[otroJugador].recursos[r] < pido[r])  return ACCION_SIN_RECURSOS;   // al otro no le alcanza
    }

    if (esperarRespuesta) {
        Serial.print("Jugador ");
        Serial.print(otroJugador);
        Serial.print(": el jugador ");
        Serial.print(turno);
        Serial.print(" te da ");
        imprimirCartas(ofrezco);
        Serial.print(" a cambio de ");
        imprimirCartas(pido);
        Serial.println(". Confirmar = acepto, cancelar = no");

        while (true) {
            if (botonConfirmarPresionado(otroJugador)) break;
            if (botonCancelarPresionado(otroJugador)) return ACCION_CANCELADA;
            if (botonCancelarPresionado(turno)) return ACCION_CANCELADA;     // el que propuso se arrepintio
            delay(5);
        }
    }

    for (uint8_t r = 1; r < NUM_TIPOS_RECURSO; r++) {
        jugadores[turno].recursos[r]       -= ofrezco[r];
        jugadores[turno].recursos[r]       += pido[r];
        jugadores[otroJugador].recursos[r] -= pido[r];
        jugadores[otroJugador].recursos[r] += ofrezco[r];
    }
    //JSON histComercioJugadores(turno, otroJugador, ofrezco, pido);
    return ACCION_OK;
}
