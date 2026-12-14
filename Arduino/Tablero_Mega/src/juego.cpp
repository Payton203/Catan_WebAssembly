#include "juego.h"
//JSON #include "historial.h"

// ---------------------------------------------------------------------------
// CONSTRUIR (con limites de estructuras)
// ---------------------------------------------------------------------------
ResultadoConstruccion construirAldea(uint8_t vertice, int8_t jugador, bool faseInicial) {
    if (jugadores[jugador].aldeas >= MAX_ALDEAS) return ERROR_LIMITE;
    if (!puedeColocarAldea(vertice)) return ERROR_REGLA;                 // ocupado o regla de distancia
    if (!faseInicial && !tengoPuenteEn(vertice, jugador)) return ERROR_SIN_PUENTE;
    if (!faseInicial && !tieneRecursos(jugador, COSTO_ALDEA)) return ERROR_RECURSOS;

    if (!faseInicial) pagarRecursos(jugador, COSTO_ALDEA);
    vertices[vertice].tipo = ALDEA;
    vertices[vertice].jugador = jugador;
    jugadores[jugador].aldeas++;
    //JSON histEstructura(jugador, vertice, ALDEA);
    actualizarRutaMasLarga();          // la aldea puede cortar la ruta de otro
    return CONSTRUCCION_OK;
}

ResultadoConstruccion construirCiudad(uint8_t vertice, int8_t jugador) {
    if (vertices[vertice].tipo != ALDEA || vertices[vertice].jugador != jugador) return ERROR_REGLA;
    if (jugadores[jugador].ciudades >= MAX_CIUDADES) return ERROR_LIMITE;
    if (!tieneRecursos(jugador, COSTO_CIUDAD)) return ERROR_RECURSOS;

    pagarRecursos(jugador, COSTO_CIUDAD);
    vertices[vertice].tipo = CIUDAD;
    jugadores[jugador].aldeas--;       // la aldea libera su lugar
    jugadores[jugador].ciudades++;
    //JSON histEstructura(jugador, vertice, CIUDAD);
    return CONSTRUCCION_OK;
}

ResultadoConstruccion construirPuente(uint8_t arista, int8_t jugador, bool faseInicial) {
    if (jugadores[jugador].puentes >= MAX_PUENTES) return ERROR_LIMITE;
    if (!puedeColocarPuente(arista, jugador)) return ERROR_REGLA;
    if (!faseInicial && !tieneRecursos(jugador, COSTO_PUENTE)) return ERROR_RECURSOS;

    if (!faseInicial) pagarRecursos(jugador, COSTO_PUENTE);
    aristas[arista].ocupada = true;
    aristas[arista].jugador = jugador;
    jugadores[jugador].puentes++;
    mostrarPuente(arista);             // enciende su LED con el color del jugador
    //JSON histCarretera(jugador, arista);
    actualizarRutaMasLarga();
    return CONSTRUCCION_OK;
}

ResultadoConstruccion construirPuenteConJoystick(int8_t jugador, bool faseInicial, uint8_t verticeInicial) {
    if (jugadores[jugador].puentes >= MAX_PUENTES) return ERROR_LIMITE;
    if (!faseInicial && !tieneRecursos(jugador, COSTO_PUENTE)) return ERROR_RECURSOS;

    uint8_t obligado = faseInicial ? verticeInicial : 255;
    int16_t e = elegirPuente(jugador, obligado);
    if (e == -1) return CONSTRUCCION_CANCELADA;
    if (e < 0)   return ERROR_REGLA;                    // no habia ningun lugar valido

    return construirPuente((uint8_t)e, jugador, faseInicial);
}

uint8_t darRecursosIniciales(uint8_t vertice, int8_t jugador) {
    uint8_t recibidas = 0;
    //JSON uint8_t cartas[NUM_TIPOS_RECURSO] = {0};
    for (uint8_t c = 0; c < NUM_CASILLAS; c++) {
        if (casillas[c].recurso == DESIERTO) continue;
        for (uint8_t i = 0; i < 6; i++) {
            if (verticeDeCasilla(c, i) != vertice) continue;
            jugadores[jugador].recursos[casillas[c].recurso]++;
            //JSON cartas[casillas[c].recurso]++;
            recibidas++;
        }
    }
    //JSON histProduccion(jugador, cartas, 0);
    return recibidas;
}

void actualizarRutaMasLarga() {
    uint8_t longitudes[MAX_JUGADORES];
    for (uint8_t j = 0; j < MAX_JUGADORES; j++) longitudes[j] = rutaMasLarga(j);
    //JSON int8_t antes = duenoRuta;
    asignarRutaMasLarga(longitudes);
    //JSON if (duenoRuta != antes && duenoRuta != -1) histGranRuta(duenoRuta);
}

// ---------------------------------------------------------------------------
// REPARTO DE RECURSOS
// ---------------------------------------------------------------------------
uint8_t repartirRecursos(uint8_t numeroDado) {
    if (numeroDado == 7) return 0;                  // el 7 no reparte

    uint8_t repartidas = 0;
    //JSON uint8_t recibidas[MAX_JUGADORES][NUM_TIPOS_RECURSO] = {{0}};   // para el historial

    for (uint8_t c = 0; c < NUM_CASILLAS; c++) {
        if (casillas[c].numero != numeroDado) continue;
        if (casillas[c].recurso == DESIERTO) continue;
        if (c == casillaLadron) continue;           // bloqueada por el ladron

        for (uint8_t i = 0; i < 6; i++) {
            uint8_t v = verticeDeCasilla(c, i);
            if (vertices[v].tipo == NINGUNO) continue;

            uint8_t cantidad = (vertices[v].tipo == CIUDAD) ? 2 : 1;
            jugadores[vertices[v].jugador].recursos[casillas[c].recurso] += cantidad;
            //JSON recibidas[vertices[v].jugador][casillas[c].recurso] += cantidad;
            repartidas += cantidad;
        }
    }
    //JSON for (uint8_t j = 0; j < MAX_JUGADORES; j++) histProduccion(j, recibidas[j], numeroDado);
    return repartidas;
}

// ---------------------------------------------------------------------------
// LADRON: robo
// ---------------------------------------------------------------------------
uint8_t robarRecursoAleatorio(int8_t victima, int8_t ladron) {
    uint16_t total = totalRecursos(victima);
    if (total == 0) return 255;

    uint16_t k = random(total);                     // 0 .. total-1
    for (uint8_t r = 1; r < NUM_TIPOS_RECURSO; r++) {
        if (k < jugadores[victima].recursos[r]) {
            jugadores[victima].recursos[r]--;
            jugadores[ladron].recursos[r]++;
            return r;
        }
        k -= jugadores[victima].recursos[r];
    }
    return 255;
}

// ---------------------------------------------------------------------------
// LADRON: elegir casilla con el joystick
// ---------------------------------------------------------------------------
static uint8_t elegirCasillaLadron(int8_t jugador) {
    uint8_t cursor = (casillaLadron == 255) ? 0 : casillaLadron;
    resaltarCasilla(cursor);

    while (true) {
        int16_t angulo;
        if (joystickInclinado(jugador, angulo)) {
            uint8_t k = ((angulo + 30) / 60) % 6;   // direccion mas cercana (0..5)
            uint8_t siguiente = vecinoDeCasilla(cursor, k);
            if (siguiente != 255) {                 // si es el borde, no se mueve
                cursor = siguiente;
                resaltarCasilla(cursor);
            }
        }
        if (botonConfirmarPresionado(jugador)) {
            if (cursor != casillaLadron) return cursor;
            Serial.println("El ladron tiene que moverse a OTRA casilla");
        }
        delay(5);
    }
}

// ---------------------------------------------------------------------------
// LADRON: a quien robar
// ---------------------------------------------------------------------------
// Jugadores (distintos del actual) con edificio en la casilla y al menos 1 carta.
static uint8_t buscarVictimas(uint8_t casilla, int8_t jugadorActual, int8_t victimas[]) {
    uint8_t n = 0;
    for (uint8_t i = 0; i < 6; i++) {
        uint8_t v = verticeDeCasilla(casilla, i);
        if (vertices[v].tipo == NINGUNO) continue;

        int8_t dueno = vertices[v].jugador;
        if (dueno == jugadorActual) continue;
        if (totalRecursos(dueno) == 0) continue;

        bool repetido = false;
        for (uint8_t j = 0; j < n; j++) if (victimas[j] == dueno) repetido = true;
        if (!repetido) victimas[n++] = dueno;
    }
    return n;
}

// Si hay varias victimas posibles, cada inclinacion del joystick pasa a la siguiente
// y el boton confirma.
static int8_t elegirVictima(int8_t jugador, int8_t victimas[], uint8_t n) {
    uint8_t indice = 0;
    Serial.print("Robar a jugador ");
    Serial.println(victimas[indice]);

    while (true) {
        int16_t angulo;
        if (joystickInclinado(jugador, angulo)) {
            indice = (indice + 1) % n;
            Serial.print("Robar a jugador ");
            Serial.println(victimas[indice]);
        }
        if (botonConfirmarPresionado(jugador)) return victimas[indice];
        delay(5);
    }
}

// ---------------------------------------------------------------------------
// LADRON: flujo completo del 7
// ---------------------------------------------------------------------------
uint8_t resolverSiete(int8_t jugadorActual) {
    uint8_t destino = elegirCasillaLadron(jugadorActual);
    moverLadron(destino);
    //JSON histMoverLadron(jugadorActual, destino);

    int8_t victimas[MAX_JUGADORES];
    uint8_t n = buscarVictimas(destino, jugadorActual, victimas);

    if (n == 0) {
        Serial.println("Nadie para robar en esa casilla");
        return 255;
    }

    int8_t victima = (n == 1) ? victimas[0] : elegirVictima(jugadorActual, victimas, n);
    uint8_t robado = robarRecursoAleatorio(victima, jugadorActual);
    //JSON if (robado != 255) histRobo(jugadorActual, victima, robado);

    Serial.print("Jugador ");
    Serial.print(jugadorActual);
    Serial.print(" le robo un recurso (tipo ");
    Serial.print(robado);
    Serial.print(") al jugador ");
    Serial.println(victima);
    return robado;
}

// ---------------------------------------------------------------------------
// COLOCAR UNA ALDEA CON LOS SENSORES
// ---------------------------------------------------------------------------
static void avisarError(ResultadoConstruccion r, uint8_t v) {
    switch (r) {
        case ERROR_LIMITE:     Serial.print("Sin aldeas disponibles"); break;
        case ERROR_SIN_PUENTE: Serial.print("La aldea tiene que tocar un puente tuyo"); break;
        case ERROR_RECURSOS:   Serial.print("No te alcanzan las cartas"); break;
        default:               Serial.print("Lugar no permitido (muy cerca de otra aldea)"); break;
    }
    if (v != 255) {
        Serial.print(" (vertice ");
        Serial.print(v);
        Serial.print(")");
    }
    Serial.println("");
    indicarError();
}

static int16_t esperarAldeaComun(int8_t jugador, bool faseInicial, unsigned long timeoutMs) {
    // Si no puede construir en ningun lado, no tiene sentido esperar
    if (jugadores[jugador].aldeas >= MAX_ALDEAS) { avisarError(ERROR_LIMITE, 255); return -2; }
    if (!faseInicial && !tieneRecursos(jugador, COSTO_ALDEA)) { avisarError(ERROR_RECURSOS, 255); return -2; }

    sincronizarSensores();                 // solo cuentan piezas colocadas desde ahora
    unsigned long inicio = millis();

    while (true) {
        if (timeoutMs && millis() - inicio > timeoutMs) return -1;
        if (botonCancelarPresionado(jugador)) return -3;

        actualizarSensores();

        uint8_t v;
        bool presente;
        while (siguienteCambio(v, presente)) {
            if (!presente) continue;                       // pieza retirada
            if (vertices[v].tipo != NINGUNO) continue;     // ya registrada

            ResultadoConstruccion r = construirAldea(v, jugador, faseInicial);
            if (r == CONSTRUCCION_OK) return v;
            avisarError(r, v);
        }
        delay(5);
    }
}

int16_t esperarAldea(int8_t jugador, unsigned long timeoutMs) {
    return esperarAldeaComun(jugador, false, timeoutMs);
}

int16_t esperarAldeaInicial(int8_t jugador, unsigned long timeoutMs) {
    return esperarAldeaComun(jugador, true, timeoutMs);
}

// ---------------------------------------------------------------------------
// MEJORAR A CIUDAD CON LOS SENSORES: levantar la aldea propia y poner la ciudad ahi
// ---------------------------------------------------------------------------
int16_t esperarCiudad(int8_t jugador, unsigned long timeoutMs) {
    if (jugadores[jugador].aldeas == 0) {
        Serial.println("No tenes aldeas para mejorar");
        indicarError();
        return -2;
    }
    if (jugadores[jugador].ciudades >= MAX_CIUDADES) { avisarError(ERROR_LIMITE, 255); return -2; }
    if (!tieneRecursos(jugador, COSTO_CIUDAD))      { avisarError(ERROR_RECURSOS, 255); return -2; }

    Serial.println("Levanta la aldea que queres mejorar y pone la ciudad en el mismo lugar");
    sincronizarSensores();
    unsigned long inicio = millis();
    uint8_t levantada = 255;                               // ultima aldea propia que se saco

    while (true) {
        if (timeoutMs && millis() - inicio > timeoutMs) return -1;
        if (botonCancelarPresionado(jugador)) return -3;

        actualizarSensores();

        uint8_t v;
        bool presente;
        while (siguienteCambio(v, presente)) {
            bool esAldeaPropia = (vertices[v].tipo == ALDEA && vertices[v].jugador == jugador);
            if (!presente) {
                if (esAldeaPropia) {
                    levantada = v;
                    Serial.print("Aldea levantada en el vertice ");
                    Serial.print(v);
                    Serial.println(": ahora pone la ciudad ahi");
                }
                continue;
            }
            if (v == levantada && construirCiudad(v, jugador) == CONSTRUCCION_OK) return v;
            if (v != levantada && vertices[v].tipo == NINGUNO) {
                Serial.println("La ciudad va en el lugar de una aldea tuya (levantala primero)");
                indicarError();
            }
        }
        delay(5);
    }
}

// ---------------------------------------------------------------------------
// DESCARTE CON EL 7
// ---------------------------------------------------------------------------
static const char *const NOMBRE_RECURSO[NUM_TIPOS_RECURSO] = {
    "desierto", "madera", "ladrillo", "trigo", "oveja", "mineral"
};

// Siguiente recurso (en la direccion 'paso' = +1 o -1) que el jugador tenga en la mano
static uint8_t siguienteRecursoConCartas(int8_t jugador, uint8_t desde, int8_t paso) {
    uint8_t r = desde;
    for (uint8_t i = 0; i < NUM_TIPOS_RECURSO - 1; i++) {
        r = (paso > 0) ? (r % (NUM_TIPOS_RECURSO - 1)) + 1                    // 1..5 dando la vuelta
                       : ((r + NUM_TIPOS_RECURSO - 3) % (NUM_TIPOS_RECURSO - 1)) + 1;
        if (jugadores[jugador].recursos[r] > 0) return r;
    }
    return desde;
}

static void mostrarCursorDescarte(int8_t jugador, uint8_t recurso, uint16_t faltan) {
    Serial.print("Jugador ");
    Serial.print(jugador);
    Serial.print(": descarta ");
    Serial.print(faltan);
    Serial.print(" mas. Elegido: ");
    Serial.print(NOMBRE_RECURSO[recurso]);
    Serial.print(" (tenes ");
    Serial.print(jugadores[jugador].recursos[recurso]);
    Serial.println(")");
}

static void descartarJugador(int8_t jugador, uint16_t cantidad) {
#if DESCARTE_ALEATORIO
    for (uint16_t i = 0; i < cantidad; i++) {
        uint16_t k = random(totalRecursos(jugador));        // misma idea que el robo
        for (uint8_t r = 1; r < NUM_TIPOS_RECURSO; r++) {
            if (k < jugadores[jugador].recursos[r]) { jugadores[jugador].recursos[r]--; break; }
            k -= jugadores[jugador].recursos[r];
        }
    }
#else
    // Joystick a la derecha / arriba: siguiente recurso. A la izquierda / abajo: anterior.
    // Boton: descarta una carta del recurso elegido.
    uint8_t cursor = siguienteRecursoConCartas(jugador, NUM_TIPOS_RECURSO - 1, +1);
    uint16_t faltan = cantidad;
    mostrarCursorDescarte(jugador, cursor, faltan);

    while (faltan > 0) {
        int16_t angulo;
        if (joystickInclinado(jugador, angulo)) {
            int8_t paso = (angulo > 135 && angulo < 315) ? -1 : +1;
            cursor = siguienteRecursoConCartas(jugador, cursor, paso);
            mostrarCursorDescarte(jugador, cursor, faltan);
        }
        if (botonConfirmarPresionado(jugador) && jugadores[jugador].recursos[cursor] > 0) {
            jugadores[jugador].recursos[cursor]--;
            faltan--;
            if (jugadores[jugador].recursos[cursor] == 0)
                cursor = siguienteRecursoConCartas(jugador, cursor, +1);
            if (faltan > 0) mostrarCursorDescarte(jugador, cursor, faltan);
        }
        delay(5);
    }
#endif
}

uint16_t descartarPorSiete() {
    uint16_t total = 0;
    for (uint8_t j = 0; j < MAX_JUGADORES; j++) {
        uint16_t mano = totalRecursos(j);
        if (mano <= LIMITE_MANO_SIETE) continue;

        uint16_t cantidad = mano / 2;                         // la mitad, redondeando para abajo
        Serial.print("Jugador ");
        Serial.print(j);
        Serial.print(" tiene ");
        Serial.print(mano);
        Serial.print(" cartas: descarta ");
        Serial.println(cantidad);

        //JSON uint8_t antes[NUM_TIPOS_RECURSO];
        //JSON for (uint8_t r = 0; r < NUM_TIPOS_RECURSO; r++) antes[r] = jugadores[j].recursos[r];
        descartarJugador(j, cantidad);
        //JSON for (uint8_t r = 0; r < NUM_TIPOS_RECURSO; r++) antes[r] -= jugadores[j].recursos[r];   // lo descartado
        //JSON histDescarte(j, antes);
        total += cantidad;
    }
    return total;
}

// ---------------------------------------------------------------------------
// DADOS
// ---------------------------------------------------------------------------
uint8_t tirarDados() {
    for (uint8_t i = 0; i < 12; i++) {                      // animacion: numeros al azar cada vez mas lento
        mostrarDado(random(2, 13));
        delay(30 + i * 10);
    }
    uint8_t dado = random(1, 7) + random(1, 7);             // dos dados, no un numero 2..12 parejo
    mostrarDado(dado);
    return dado;
}

uint8_t turnoDeDados(int8_t jugadorActual) {
    Serial.print("Jugador ");
    Serial.print(jugadorActual);
    Serial.println(": apreta el boton para tirar los dados");
    while (!botonConfirmarPresionado(jugadorActual)) delay(5);

    randomSeed(random(0x7FFF) ^ micros());                  // el momento en que aprieta suma azar real

    uint8_t dado = tirarDados();
    Serial.print("Salio ");
    Serial.println(dado);
    procesarTirada(dado, jugadorActual);
    return dado;
}

// ---------------------------------------------------------------------------
// CARTA DE CARRETERAS
// ---------------------------------------------------------------------------
ResultadoCarta jugarCarreteras(int8_t jugador) {
    ResultadoCarta r = usarCarta(jugador, CARTA_CARRETERAS);
    if (r != CARTA_OK) return r;
    //JSON histJugarCarta(jugador, CARTA_CARRETERAS);

    for (uint8_t i = 0; i < 2; i++) {
        if (jugadores[jugador].puentes >= MAX_PUENTES) break;
        int16_t e = elegirPuente(jugador);              // gratis, pero conectado como siempre
        if (e < 0) break;
        construirPuente((uint8_t)e, jugador, true);
    }
    return CARTA_OK;
}

// ---------------------------------------------------------------------------
// CARTA DE CABALLERO
// ---------------------------------------------------------------------------
ResultadoCarta jugarCaballero(int8_t jugador) {
    //JSON int8_t antes = duenoEjercito;
    ResultadoCarta r = usarCarta(jugador, CARTA_CABALLERO);
    if (r != CARTA_OK) return r;
    //JSON histJugarCarta(jugador, CARTA_CABALLERO);
    //JSON if (duenoEjercito != antes) histEjercito(duenoEjercito);
    resolverSiete(jugador);
    return r;
}

// ---------------------------------------------------------------------------
// TIRADA
// ---------------------------------------------------------------------------
void procesarTirada(uint8_t dado, int8_t jugadorActual) {
    //JSON histTiradaDados(jugadorActual, dado);
    if (dado == 7) {
        descartarPorSiete();               // primero descartan los que tienen mas de 7
        resolverSiete(jugadorActual);      // despues se mueve el ladron y se roba
    } else {
        repartirRecursos(dado);
    }
}
