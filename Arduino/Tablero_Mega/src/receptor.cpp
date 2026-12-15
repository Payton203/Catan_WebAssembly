#include "receptor.h"
#include <ArduinoJson.h>
#include <string.h>
#include <ctype.h>

// ---------------------------------------------------------------------------
// ESTADO
// ---------------------------------------------------------------------------
#define LARGO_NOMBRE 24

static char     linea[LARGO_MAX_LINEA + 1];
static uint16_t largo = 0;
static bool     desbordada = false;

static char     nombres[MAX_JUGADORES][LARGO_NOMBRE + 1];   // nombres que mando la pagina
static uint8_t  ladronInicial = 255;                       // a donde vuelve con "Reiniciar"

// Nombres que se usan hasta que la pagina mande el mensaje "Tablero" (los de Jugador_Class).
// Si cambian los nombres en la pagina, cambialos aca o manda el mensaje "Tablero".
static const char NOMBRES_POR_DEFECTO[MAX_JUGADORES][LARGO_NOMBRE + 1] PROGMEM = {
    "Affre", "Gimenez", "Monteagudo", "Macheta"
};

static bool          numeroLadronVisible = true;
static unsigned long ultimoParpadeo = 0;

// Reconfiguracion periodica de los MAX7219 (ver reconfigurarPantallas en pantallas.h)
#define REFRESCO_INACTIVO  255
static uint8_t       pasoRefresco = REFRESCO_INACTIVO;
static unsigned long ultimoRefresco = 0;

// Ultimo byte recibido por el USB: una linea a medias que queda quieta mas de
// LINEA_ABANDONADA_MS se descarta (es basura, por ejemplo del reinicio al conectar), si no
// el Mega se quedaria esperando su '\n' y no haria el refresco de las pantallas.
static unsigned long ultimoByte = 0;

// Casillas que titilan con la tirada de dados (0 = ninguna)
static uint8_t       dadosTitilando = 0;
static bool          dadosApagadas = false;
static unsigned long ultimoCambioDados = 0;

// Para de titilar y deja las casillas normales
static void pararTitileo() {
    if (!dadosTitilando) return;
    dadosTitilando = 0;
    mostrarTablero();
}

// ---------------------------------------------------------------------------
// Campo del mensaje: "Tipo" o "tipo" (por si la pagina serializa en camelCase)
// ---------------------------------------------------------------------------
static JsonVariantConst campo(JsonObjectConst m, PGM_P nombre) {
    char k[28];
    strncpy_P(k, nombre, sizeof(k) - 1);
    k[sizeof(k) - 1] = '\0';
    JsonVariantConst v = m[k];
    if (!v.isNull()) return v;
    k[0] = (char)tolower(k[0]);
    return m[k];
}
#define CAMPO(m, nombre) campo((m), PSTR(nombre))

// ---------------------------------------------------------------------------
// Ids de casilla de la pagina -> casilla del tablero fisico
// La pagina numera las celdas 1..19 FILA POR FILA (1,2,3 / 4..7 / 8..12 / 13..16 / 17..19).
// El tablero esta cableado en ESPIRAL (0 = primera de arriba, sentido horario, 18 = centro).
// ---------------------------------------------------------------------------
static const uint8_t ESPIRAL_DE_ID_WEB[NUM_CASILLAS + 1] PROGMEM = {
    255,                  // Id 0: no existe
     0,  1,  2,           // fila 1: Id 1..3
    11, 12, 13,  3,       // fila 2: Id 4..7
    10, 17, 18, 14,  4,   // fila 3: Id 8..12 (el 10 es el centro)
     9, 16, 15,  5,       // fila 4: Id 13..16
     8,  7,  6            // fila 5: Id 17..19
};

static uint8_t casillaDeIdWeb(int id) {
    return (id >= 1 && id <= NUM_CASILLAS) ? pgm_read_byte(&ESPIRAL_DE_ID_WEB[id]) : 255;
}

// ---------------------------------------------------------------------------
// RESPUESTAS
// ---------------------------------------------------------------------------
static void actualizarLcd();       // mas abajo: arma los renglones y los manda

// La pantalla se actualiza ANTES de contestar: la pagina no manda el siguiente mensaje
// hasta recibir la respuesta, asi el I2C no hace perder datos del USB.
static bool ok() {
    actualizarLcd();
    Serial.println(F("OK"));
    return true;
}

static bool error(const __FlashStringHelper *motivo) {
    actualizarLcd();
    Serial.print(F("ERROR "));
    Serial.println(motivo);
    return false;
}

// ---------------------------------------------------------------------------
// TIPOS DE MENSAJE
// ---------------------------------------------------------------------------
// Mismo orden que el enum TipoEvento de la pagina (por si "Tipo" llega como numero)
enum CodigoMensaje : int8_t {
    EV_ESTRUCTURA, EV_CARRETERA, EV_DADOS, EV_PRODUCCION, EV_FIN_TURNO,
    EV_COMERCIO_BANCA, EV_COMERCIO_JUGADORES, EV_MOVER_LADRON, EV_ROBAR, EV_DESCARTE,
    EV_COMPRAR_CARTA, EV_JUGAR_CARTA, EV_GRAN_RUTA, EV_EJERCITO, EV_VICTORIA,
    NUM_EVENTOS,
    MSG_TABLERO = 100, MSG_REINICIAR, MSG_GENERAR, MSG_MODO, MSG_FIN_PRODUCCION, MSG_DESCONOCIDO = -1
};

static const char N00[] PROGMEM = "Construccion_Estructura";
static const char N01[] PROGMEM = "Construccion_Carretera";
static const char N02[] PROGMEM = "Tirada_Dados";
static const char N03[] PROGMEM = "Produccion_Recursos";
static const char N04[] PROGMEM = "Fin_De_Turno";
static const char N05[] PROGMEM = "Comercio_Banca";
static const char N06[] PROGMEM = "Comercio_Jugadores";
static const char N07[] PROGMEM = "Mover_Ladron";
static const char N08[] PROGMEM = "Robar_Recurso";
static const char N09[] PROGMEM = "Descarte_Por_Siete";
static const char N10[] PROGMEM = "Comprar_Carta_Desarrollo";
static const char N11[] PROGMEM = "Jugar_Carta_Desarrollo";
static const char N12[] PROGMEM = "Obtener_Gran_Ruta";
static const char N13[] PROGMEM = "Obtener_Ejercito";
static const char N14[] PROGMEM = "Victoria";
static const char *const NOMBRES_EVENTO[NUM_EVENTOS] PROGMEM = {
    N00, N01, N02, N03, N04, N05, N06, N07, N08, N09, N10, N11, N12, N13, N14
};

static int8_t codigoDeTipo(JsonVariantConst tipo) {
    if (tipo.is<int>()) {
        int n = tipo.as<int>();
        return (n >= 0 && n < NUM_EVENTOS) ? (int8_t)n : (int8_t)MSG_DESCONOCIDO;
    }
    const char *s = tipo.as<const char *>();
    if (!s) return MSG_DESCONOCIDO;
    if (strcmp_P(s, PSTR("Tablero")) == 0)   return MSG_TABLERO;
    if (strcmp_P(s, PSTR("Reiniciar")) == 0) return MSG_REINICIAR;
    if (strcmp_P(s, PSTR("Modo")) == 0)      return MSG_MODO;
    if (strcmp_P(s, PSTR("Fin_Produccion")) == 0) return MSG_FIN_PRODUCCION;
    if (strcmp_P(s, PSTR("Generar")) == 0)   return MSG_GENERAR;
    for (uint8_t i = 0; i < NUM_EVENTOS; i++)
        if (strcmp_P(s, (const char *)pgm_read_ptr(&NOMBRES_EVENTO[i])) == 0) return (int8_t)i;
    return MSG_DESCONOCIDO;
}

// ---------------------------------------------------------------------------
// AYUDAS
// ---------------------------------------------------------------------------
// Numero de jugador a partir del nombre (sin importar mayusculas) o de "0".."3"; -1 si no esta
static int8_t buscarJugador(const char *s) {
    if (!s || !s[0]) return -1;
    size_t n = strlen(s);
    for (uint8_t j = 0; j < MAX_JUGADORES; j++) {
        if (!nombres[j][0]) continue;
        if (strncasecmp(nombres[j], s, LARGO_NOMBRE) == 0 &&
            (n >= LARGO_NOMBRE || n == strlen(nombres[j]))) return (int8_t)j;
    }
    if (n == 1 && s[0] >= '0' && s[0] < '0' + MAX_JUGADORES) return (int8_t)(s[0] - '0');
    return -1;
}

// "Wood", "Brick"... o el numero del enum ResourceType (Wood, Brick, Sheep, Wheat, Rock)
static TipoRecurso recursoDe(JsonVariantConst v) {
    if (v.is<int>()) {
        switch (v.as<int>()) {
            case 0: return MADERA;
            case 1: return LADRILLO;
            case 2: return OVEJA;
            case 3: return TRIGO;
            case 4: return MINERAL;
            default: return DESIERTO;
        }
    }
    const char *s = v.as<const char *>();
    if (!s) return DESIERTO;
    if (strcasecmp_P(s, PSTR("Wood")) == 0)  return MADERA;
    if (strcasecmp_P(s, PSTR("Brick")) == 0) return LADRILLO;
    if (strcasecmp_P(s, PSTR("Sheep")) == 0) return OVEJA;
    if (strcasecmp_P(s, PSTR("Wheat")) == 0) return TRIGO;
    if (strcasecmp_P(s, PSTR("Rock")) == 0)  return MINERAL;
    return DESIERTO;
}

// Id de la pieza (Id_Posicion_pieza, o el nombre viejo Id_Posicion_construccion); -1 si falta
static int idDePieza(JsonObjectConst msg) {
    JsonVariantConst v = CAMPO(msg, "Id_Posicion_pieza");
    if (v.isNull()) v = CAMPO(msg, "Id_Posicion_construccion");
    return v.is<int>() ? v.as<int>() : -1;
}

// ---------------------------------------------------------------------------
// PANTALLA LCD: que se muestra en cada renglon
// ---------------------------------------------------------------------------
#define LARGO_EVENTO 48
static int8_t  lcdJugador = -1;                       // jugador del ultimo evento (-1 = ninguno)
static int     lcdTurno = -1;                         // -1 = no vino "Turno"
static char    lcdEvento[LARGO_EVENTO + 1];           // "Affre: construye camino"
static char    lcdDados[12];                          // "3+5=8", "8" o "" (todavia no se tiro)
static char    lcdComentario[LARGO_RENGLON + 1];      // ya en ASCII y recortado
#if PANTALLA_LCD_PASO != 6
static uint8_t lcdRotativo = 0;                       // renglon que se reenvia por las dudas
#endif
static bool    modoReplay = false;                    // la pagina esta en modo Replay (cartel)
static unsigned long ultimoReenvioLcd = 0;

static void lcdBorrarEstado() {
    lcdJugador = -1;
    lcdTurno = -1;
    lcdEvento[0] = '\0';
    lcdDados[0] = '\0';
    lcdComentario[0] = '\0';
}

#if PANTALLA_LCD_PASO != 6
// Id de la pagina (1..19) de una casilla del tablero; 0 = ninguna
static uint8_t idWebDeCasilla(uint8_t c) {
    for (uint8_t id = 1; id <= NUM_CASILLAS; id++)
        if (casillaDeIdWeb(id) == c) return id;
    return 0;
}
#endif

static void actualizarLcd() {
#if PANTALLA_LCD_PASO == 6
    // Cartel: "REPLAY" en modo Replay, si no la pantalla en blanco
    char r[8];
    if (modoReplay) strcpy_P(r, PSTR("REPLAY"));
    else            r[0] = '\0';
    lcdEscribir(0, r);
    lcdMarcarParaReenviar(0);                             // por si el UNO se reinicio
    lcdEnviarPendientes();
    ultimoReenvioLcd = millis();
#else
    char r[LARGO_EVENTO + 1];

    if (lcdTurno >= 0) snprintf_P(r, sizeof(r), PSTR("CATAN   Turno %d"), lcdTurno);
    else               strcpy_P(r, PSTR("CATAN"));
    lcdEscribir(0, r);

    for (uint8_t j = 0; j < MAX_JUGADORES; j++) {         // renglones 1..4: jugadores
        if (nombres[j][0]) snprintf_P(r, sizeof(r), PSTR("%s%s"), (j == lcdJugador) ? "> " : "  ", nombres[j]);
        else               r[0] = '\0';
        lcdEscribir(1 + j, r);
    }

    if (lcdEvento[0]) lcdEscribir(5, lcdEvento);
    else              { strcpy_P(r, PSTR("Esperando eventos...")); lcdEscribir(5, r); }

    char lad[4];
    uint8_t id = (casillaLadron < NUM_CASILLAS) ? idWebDeCasilla(casillaLadron) : 0;
    if (id) snprintf_P(lad, sizeof(lad), PSTR("%u"), id);
    else    strcpy_P(lad, PSTR("-"));
    snprintf_P(r, sizeof(r), PSTR("Dados: %s   Ladron: %s"), lcdDados[0] ? lcdDados : "-", lad);
    lcdEscribir(6, r);

    lcdEscribir(7, lcdComentario);

    lcdMarcarParaReenviar(lcdRotativo);                   // por si el UNO se reinicio
    lcdRotativo = (lcdRotativo + 1) % RENGLONES_LCD;
    lcdEnviarPendientes();
    ultimoReenvioLcd = millis();
#endif
}

// "Replay" (true/false) opcional en Tablero y Parametros_Iniciales
static void leerReplay(JsonObjectConst msg) {
    JsonVariantConst v = CAMPO(msg, "Replay");
    if (v.is<bool>()) modoReplay = v.as<bool>();
}

// Mensaje {"Tipo":"Modo","Replay":true}: la pagina avisa si esta en modo Replay
static bool recibirModo(JsonObjectConst msg) {
    JsonVariantConst v = CAMPO(msg, "Replay");
    if (!v.is<bool>()) return error(F("Modo: falta Replay (true o false)"));
    modoReplay = v.as<bool>();
    return ok();
}

// Guarda lo que hay que mostrar de un evento del historial (se llama con el mensaje
// todavia vivo; los textos se copian porque el JsonDocument se borra al terminar).
static void registrarEventoLcd(int8_t codigo, JsonObjectConst msg) {
    const char *quien = CAMPO(msg, "Jugador").as<const char *>();
    int8_t j = buscarJugador(quien);
    lcdJugador = j;
    if (j >= 0) quien = nombres[j];
    if (!quien) quien = "?";

    JsonVariantConst t = CAMPO(msg, "Turno");
    if (t.is<int>()) lcdTurno = t.as<int>();

    const char *objetivo = CAMPO(msg, "Jugador_Objetivo").as<const char *>();
    if (!objetivo) objetivo = "otro jugador";

    char accion[32];
    accion[0] = '\0';
    switch (codigo) {
        case EV_ESTRUCTURA: {
            JsonVariantConst e = CAMPO(msg, "Estructura_Vertice");
            const char *es = e.as<const char *>();
            bool ciudad = (es && strcasecmp_P(es, PSTR("City")) == 0) || (e.is<int>() && e.as<int>() == 2);
            strcpy_P(accion, ciudad ? PSTR("construye ciudad") : PSTR("construye poblado"));
            break;
        }
        case EV_CARRETERA:          strcpy_P(accion, PSTR("construye camino")); break;
        case EV_DADOS: {
            int d1 = CAMPO(msg, "Dado1").is<int>() ? CAMPO(msg, "Dado1").as<int>() : 0;
            int d2 = CAMPO(msg, "Dado2").is<int>() ? CAMPO(msg, "Dado2").as<int>() : 0;
            int n  = CAMPO(msg, "Resultado_Dados").is<int>() ? CAMPO(msg, "Resultado_Dados").as<int>() : d1 + d2;
            if (d1 >= 1 && d1 <= 6 && d2 >= 1 && d2 <= 6)
                snprintf_P(lcdDados, sizeof(lcdDados), PSTR("%d+%d=%d"), d1, d2, d1 + d2);
            else if (n >= 2 && n <= 12)
                snprintf_P(lcdDados, sizeof(lcdDados), PSTR("%d"), n);
            snprintf_P(accion, sizeof(accion), PSTR("tira los dados: %d"), (d1 && d2) ? d1 + d2 : n);
            break;
        }
        case EV_PRODUCCION:         strcpy_P(accion, PSTR("recibe recursos")); break;
        case EV_FIN_TURNO:          strcpy_P(accion, PSTR("termina su turno")); break;
        case EV_COMERCIO_BANCA:     strcpy_P(accion, PSTR("comercia con la banca")); break;
        case EV_COMERCIO_JUGADORES: snprintf_P(accion, sizeof(accion), PSTR("comercia con %s"), objetivo); break;
        case EV_MOVER_LADRON:       strcpy_P(accion, PSTR("mueve el ladron")); break;
        case EV_ROBAR:              snprintf_P(accion, sizeof(accion), PSTR("le roba a %s"), objetivo); break;
        case EV_DESCARTE:           strcpy_P(accion, PSTR("descarta por el 7")); break;
        case EV_COMPRAR_CARTA:      strcpy_P(accion, PSTR("compra una carta")); break;
        case EV_JUGAR_CARTA: {
            const char *carta = CAMPO(msg, "Tipo_Carta_Desarrollo").as<const char *>();
            if (carta) snprintf_P(accion, sizeof(accion), PSTR("juega %s"), carta);
            else       strcpy_P(accion, PSTR("juega una carta"));
            break;
        }
        case EV_GRAN_RUTA:          strcpy_P(accion, PSTR("gran ruta comercial")); break;
        case EV_EJERCITO:           strcpy_P(accion, PSTR("ejercito mas grande")); break;
        case EV_VICTORIA:           strcpy_P(accion, PSTR("GANA LA PARTIDA!")); break;
        default: break;
    }
    snprintf_P(lcdEvento, sizeof(lcdEvento), PSTR("%s: %s"), quien, accion);

    // Comentario: en ASCII; si no entra en el renglon, se corta con "..."
    char largo[LARGO_RENGLON + 8];
    lcdAscii(largo, CAMPO(msg, "Comentario").as<const char *>(), LARGO_RENGLON + 4);
    if (strlen(largo) > LARGO_RENGLON) strcpy_P(largo + LARGO_RENGLON - 3, PSTR("..."));
    strcpy(lcdComentario, largo);
}

static void apagarCaminos() {
    for (uint8_t e = 0; e < NUM_ARISTAS; e++) { aristas[e].ocupada = false; aristas[e].jugador = -1; }
}

// Muestra el numero de la casilla del ladron fijo (se llama al moverlo, para que no quede apagado)
static void reiniciarParpadeo() {
    numeroLadronVisible = true;
    ultimoParpadeo = millis();
    if (casillaLadron < NUM_CASILLAS) mostrarNumeroCasilla(casillaLadron);
}

// Animacion de cuando se genera un tablero (ver ANIMAR_GENERACION en receptor.h).
// Bloquea unos 8 s: solo se llama mientras la pagina espera la respuesta (o en el arranque,
// antes de mandar LISTO), asi no se pierden datos del USB.
#if ANIMAR_GENERACION
// Un cuadro: las casillas 0..hasta con un color y un numero al azar, el resto apagado
static void cuadroAlAzar(uint8_t hasta) {
    apagarCasillas();
    for (uint8_t c = 0; c <= hasta && c < NUM_CASILLAS; c++) {
        pintarCasillaColor(c, colorAlAzar());
        escribirNumeroCasilla(c, (uint8_t)random(2, 13));
    }
    mostrarCasillas();
}

// Cuadros al azar hasta que llegue 'hastaMs'
static void animarHasta(uint8_t hasta, unsigned long hastaMs) {
    while ((long)(hastaMs - millis()) > 0) {
        unsigned long t = millis();
        cuadroAlAzar(hasta);
        long faltaCuadro = (long)ANIM_CUADRO_MS - (long)(millis() - t);
        long faltaPaso   = (long)(hastaMs - millis());
        long espera = faltaCuadro < faltaPaso ? faltaCuadro : faltaPaso;
        if (espera > 0) delay((unsigned long)espera);
    }
}

static void animarGeneracion() {
    for (uint8_t p = 0; p < PASOS_RECONFIGURAR; p++) reconfigurarPantallas(p);
    apagarPantallas();
    apagarCasillas();
    mostrarCasillas();

    // Espiral: casilla 0 (arriba a la izquierda) ... casilla 18 (el centro)
    unsigned long t = millis();
    for (uint8_t c = 0; c < NUM_CASILLAS; c++) {
        t += ANIM_PASO_MS;
        animarHasta(c, t);
    }
    animarHasta(NUM_CASILLAS - 1, t + ANIM_ESPERA_MS);

    // Titila el tablero generado
    for (uint8_t i = 0; i < ANIM_TITILEOS; i++) {
        apagarCasillas();
        mostrarCasillas();
        apagarPantallas();
        delay(ANIM_TITILEO_MS);
        mostrarTablero();
        mostrarNumeros();
        delay(ANIM_TITILEO_MS);
    }
}
#else
static void animarGeneracion() { }
#endif

static void redibujarTodo() {
    mostrarTablero();
    // Antes de escribir los numeros se reconfiguran los MAX7219 (por si se reiniciaron por
    // un bajon de tension al prender los LEDs). Son 5 registros: unos pocos milisegundos.
    for (uint8_t p = 0; p < PASOS_RECONFIGURAR; p++) reconfigurarPantallas(p);
    apagarVentanasSinUso();
    mostrarNumeros();
    mostrarPuentes();
    reiniciarParpadeo();
}

// ---------------------------------------------------------------------------
// MENSAJES
// ---------------------------------------------------------------------------
static bool recibirTablero(JsonObjectConst msg) {
    lcdBorrarEstado();
    dadosTitilando = 0;
    leerReplay(msg);
    JsonArrayConst tipos = CAMPO(msg, "Casillas");
    JsonArrayConst numeros = CAMPO(msg, "Numeros");
    if (tipos.size() != NUM_CASILLAS || numeros.size() != NUM_CASILLAS)
        return error(F("Casillas y Numeros tienen que tener 19 elementos"));

    // Nombres (opcional: si no vienen se quedan los anteriores)
    JsonArrayConst jug = CAMPO(msg, "Jugadores");
    if (!jug.isNull()) {
        for (uint8_t j = 0; j < MAX_JUGADORES; j++) {
            const char *s = (j < jug.size()) ? jug[j].as<const char *>() : nullptr;
            strncpy(nombres[j], s ? s : "", LARGO_NOMBRE);
            nombres[j][LARGO_NOMBRE] = '\0';
        }
    }

    // Colores "#RRGGBB" (opcional)
    JsonArrayConst colores = CAMPO(msg, "Colores");
    for (uint8_t j = 0; j < MAX_JUGADORES && j < colores.size(); j++) {
        const char *s = colores[j].as<const char *>();
        if (!s || s[0] != '#' || strlen(s) != 7) continue;
        uint32_t rgb = strtoul(s + 1, nullptr, 16);
        setColorJugador(j, (rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF);
    }

    // Las listas vienen en el orden de los Id de la pagina (elemento i = celda Id i+1)
    uint8_t primerDesierto = 255;
    for (uint8_t i = 0; i < NUM_CASILLAS; i++) {
        uint8_t c = casillaDeIdWeb(i + 1);
        casillas[c].recurso = recursoDe(tipos[i]);
        int n = numeros[i].as<int>();                 // null (desierto) -> 0
        casillas[c].numero = (n >= 2 && n <= 12) ? (uint8_t)n : 0;
        if (casillas[c].recurso == DESIERTO && primerDesierto == 255) primerDesierto = c;
    }

    // Ladron: Id de la celda (1..19); 0 = sin ladron; si no viene, el desierto
    JsonVariantConst lad = CAMPO(msg, "Ladron");
    if (lad.is<int>()) ladronInicial = casillaDeIdWeb(lad.as<int>());   // 0 o invalido -> 255 (sin ladron)
    else               ladronInicial = primerDesierto;
    casillaLadron = ladronInicial;

    apagarCaminos();
    mostrarDado(0);
    if (CAMPO(msg, "Animar").as<bool>()) animarGeneracion();
    redibujarTodo();
    return ok();
}

// Tablero al azar (sin la pagina): recursos mezclados, fichas en espiral y ladron en el
// desierto. Los caminos quedan apagados. No contesta nada por el USB.
void generarTableroAlAzar() {
    lcdBorrarEstado();
    dadosTitilando = 0;
    apagarCaminos();
    generarTablero();                 // mapa.cpp: llena casillas[] y pone el ladron en el desierto
    ladronInicial = casillaLadron;
    mostrarDado(0);
    animarGeneracion();
    redibujarTodo();
}

static bool generar() {
    generarTableroAlAzar();
    return ok();
}

static bool reiniciar() {
    lcdBorrarEstado();
    dadosTitilando = 0;
    apagarCaminos();
    casillaLadron = ladronInicial;
    mostrarDado(0);
    redibujarTodo();
    return ok();
}

static bool ponerCamino(JsonObjectConst msg) {
    int e = idDePieza(msg);
    if (e < 0 || e >= NUM_ARISTAS) return error(F("Id de camino fuera de rango (0..71)"));
    int8_t j = buscarJugador(CAMPO(msg, "Jugador").as<const char *>());
    if (j < 0) return error(F("Jugador desconocido"));
    aristas[e].ocupada = true;
    aristas[e].jugador = j;
    mostrarPuente((uint8_t)e);
    return ok();
}

static bool moverLadronA(JsonObjectConst msg) {
    uint8_t c = casillaDeIdWeb(idDePieza(msg));
    if (c == 255) return error(F("Id de casilla fuera de rango (1..19)"));
    uint8_t anterior = casillaLadron;
    casillaLadron = c;
    if (anterior < NUM_CASILLAS) mostrarNumeroCasilla(anterior);   // que no quede apagado
    mostrarTablero();
    reiniciarParpadeo();
    return ok();
}

static bool mostrarTirada(JsonObjectConst msg) {
    JsonVariantConst v = CAMPO(msg, "Resultado_Dados");
    int n = v.is<int>() ? v.as<int>() : 0;
    if (n < 2 || n > 12) return error(F("Resultado_Dados tiene que ser 2..12"));
    mostrarDado((uint8_t)n);
    if (n == 7) {
        pararTitileo();                         // con 7 no produce nadie
    } else {
        dadosTitilando = (uint8_t)n;            // empiezan apagadas (se nota enseguida)
        dadosApagadas = true;
        mostrarTableroSin(dadosTitilando);
        ultimoCambioDados = millis();
    }
    return ok();
}

static bool festejar(JsonObjectConst msg) {
    int8_t j = buscarJugador(CAMPO(msg, "Jugador").as<const char *>());
    if (j < 0) return error(F("Jugador desconocido"));
    festejarGanador(j);
    return ok();
}

// Parametros_Iniciales del Lobby: los 4 nombres (vacio = ese jugador no juega) y, desde
// el commit del 11/12, las 19 Celdas del tablero que armo la pagina:
//   "Celdas":[{"Id":1,"Recurso":"Wood","Numero":5}, ...]   (el desierto viene sin Numero)
static bool recibirParametros(JsonObjectConst msg, JsonArrayConst nom) {
    leerReplay(msg);
    pararTitileo();
    JsonArrayConst celdas = CAMPO(msg, "Celdas");

    // Primero se revisan las celdas, para no dejar el tablero a medias si vienen mal
    EstadoCasilla nuevas[NUM_CASILLAS];
    bool hayCeldas = celdas.size() > 0;
    if (hayCeldas) {
        if (celdas.size() != NUM_CASILLAS) return error(F("Celdas tiene que tener 19 elementos"));
        uint32_t vistas = 0;                                     // 1 bit por casilla ya cargada
        for (JsonObjectConst cel : celdas) {
            uint8_t c = casillaDeIdWeb(CAMPO(cel, "Id").is<int>() ? CAMPO(cel, "Id").as<int>() : 0);
            if (c == 255) return error(F("Celdas: Id fuera de rango (1..19)"));
            if (vistas & (1UL << c)) return error(F("Celdas: Id repetido"));
            vistas |= (1UL << c);
            nuevas[c].recurso = recursoDe(CAMPO(cel, "Recurso"));
            int n = CAMPO(cel, "Numero").is<int>() ? CAMPO(cel, "Numero").as<int>() : 0;   // falta o null -> 0
            nuevas[c].numero = (nuevas[c].recurso != DESIERTO && n >= 2 && n <= 12) ? (uint8_t)n : 0;
        }
    }

    for (uint8_t j = 0; j < MAX_JUGADORES; j++) {
        const char *s = (j < nom.size()) ? nom[j].as<const char *>() : nullptr;
        strncpy(nombres[j], s ? s : "", LARGO_NOMBRE);
        nombres[j][LARGO_NOMBRE] = '\0';
    }

    if (hayCeldas) {
        uint8_t primerDesierto = 255;
        for (uint8_t c = 0; c < NUM_CASILLAS; c++) {
            casillas[c] = nuevas[c];
            if (casillas[c].recurso == DESIERTO && primerDesierto == 255) primerDesierto = c;
        }
        ladronInicial = primerDesierto;
        casillaLadron = ladronInicial;
        apagarCaminos();
        mostrarDado(0);
        animarGeneracion();
        redibujarTodo();
    }
    lcdBorrarEstado();
    return ok();
}

bool procesarLinea(char *texto) {
    while (*texto == ' ' || *texto == '\t') texto++;
    if (!*texto) return true;                       // linea vacia: no se contesta

    // Si quedo basura pegada adelante del JSON (por ejemplo, del reinicio al conectar),
    // se arranca desde la primera llave.
    // (Solo si la llave esta entre los primeros 4 caracteres: si se perdio el principio de un
    // mensaje, NO se busca una llave del medio, asi contesta "JSON invalido" y la pagina lo reenvia.)
    if (*texto != '{') {
        char *llave = strchr(texto, '{');
        if (llave && llave - texto <= 4) texto = llave;
    }

    // Atajo para el monitor serie: escribir "generar" (o "g") arma otro tablero al azar
    if (strcasecmp_P(texto, PSTR("generar")) == 0 || strcasecmp_P(texto, PSTR("g")) == 0)
        return generar();
    // "r": prende/apaga el modo Replay (para probar el cartel sin la pagina)
    if (strcasecmp_P(texto, PSTR("r")) == 0) {
        modoReplay = !modoReplay;
        return ok();
    }

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, texto);
    if (err) return error(F("JSON invalido"));
    if (!doc.is<JsonObject>()) return error(F("JSON invalido (se esperaba un objeto {...})"));
    JsonObjectConst msg = doc.as<JsonObjectConst>();

    // Parametros_Iniciales que manda el Lobby (no tiene Tipo): nombres y, si vienen, las Celdas
    JsonArrayConst nom = CAMPO(msg, "Nombre_Jugadores");
    if (CAMPO(msg, "Tipo").isNull() && !nom.isNull())
        return recibirParametros(msg, nom);

    if (CAMPO(msg, "Tipo").isNull()) return error(F("falta Tipo"));

    int8_t codigo = codigoDeTipo(CAMPO(msg, "Tipo"));
    if (codigo >= 0 && codigo < NUM_EVENTOS) {
        registrarEventoLcd(codigo, msg);
        // Cualquier evento que no sea la tirada o el reparto de recursos corta el titileo
        if (codigo != EV_DADOS && codigo != EV_PRODUCCION) pararTitileo();
    }

    switch (codigo) {
        case MSG_TABLERO:     return recibirTablero(msg);
        case MSG_MODO:        return recibirModo(msg);
        case MSG_FIN_PRODUCCION: pararTitileo(); return ok();
        case MSG_REINICIAR:   return reiniciar();
        case MSG_GENERAR:     return generar();
        case EV_CARRETERA:    return ponerCamino(msg);
        case EV_MOVER_LADRON: return moverLadronA(msg);
        case EV_DADOS:        return mostrarTirada(msg);
        case EV_VICTORIA:     return festejar(msg);
        case MSG_DESCONOCIDO: return error(F("Tipo desconocido"));
        default:              return ok();          // evento valido que no se ve en el tablero
    }
}

// ---------------------------------------------------------------------------
// SETUP Y LOOP
// ---------------------------------------------------------------------------
void inicializarReceptor() {
    for (uint8_t j = 0; j < MAX_JUGADORES; j++) strcpy_P(nombres[j], NOMBRES_POR_DEFECTO[j]);
    largo = 0;
    desbordada = false;
    pasoRefresco = REFRESCO_INACTIVO;
    ultimoRefresco = millis() - (REFRESCO_PANTALLAS_MS - PRIMER_REFRESCO_MS);  // primero a los 2 s
    actualizarLcd();            // primera pantalla (si el UNO todavia no arranco, se reintenta sola)
    Serial.println();           // por si al reiniciar salio basura: asi LISTO queda en su propia linea
    Serial.println(F("LISTO"));
}

void actualizarReceptor() {
    while (Serial.available() > 0) {
        char c = (char)Serial.read();
        ultimoByte = millis();
        if (c == '\r') continue;
        // La pagina manda solo ASCII (las tildes van como \u00f3): cualquier otro byte es basura
        if (c != '\n' && ((uint8_t)c < 0x20 || (uint8_t)c >= 0x7F)) continue;
        if (c == '\n') {
            if (desbordada) {
                error(F("linea demasiado larga"));
            } else {
                linea[largo] = '\0';
                procesarLinea(linea);
            }
            largo = 0;
            desbordada = false;
            continue;
        }
        if (largo < LARGO_MAX_LINEA) linea[largo++] = c;
        else desbordada = true;
    }

    // Cartel de la pantalla: el renglon 0 se reenvia cada 1 s (si el UNO se reinicio, vuelve).
    // Es un mensaje corto (~2 ms) y solo cuando no esta llegando nada por el USB y el UNO
    // venia contestando (si no contesta, se reintenta con el siguiente mensaje de la pagina).
    if (largo == 0 && Serial.available() == 0 && lcdResponde() &&
        millis() - ultimoReenvioLcd >= LCD_REENVIO_MS) {
        ultimoReenvioLcd = millis();
        lcdMarcarParaReenviar(0);
        lcdEnviarPendientes();
    }

    // Casillas de los dados titilando. Cada cambio repinta la tira de casillas (~6 ms sin
    // interrupciones), asi que solo se hace si no esta llegando nada por el USB desde hace
    // SILENCIO_USB_MS (si un mensaje empieza justo durante el repintado, la pagina lo reenvia).
    if (dadosTitilando && largo == 0 && Serial.available() == 0 &&
        millis() - ultimoByte >= SILENCIO_USB_MS &&
        millis() - ultimoCambioDados >= PARPADEO_DADOS_MS) {
        dadosApagadas = !dadosApagadas;
        mostrarTableroSin(dadosApagadas ? dadosTitilando : 0);
        ultimoCambioDados = millis();
    }

    // Linea a medias abandonada: se descarta
    if (largo > 0 && millis() - ultimoByte >= LINEA_ABANDONADA_MS) {
        largo = 0;
        desbordada = false;
    }

    // Reconfiguracion de los MAX7219: un paso por cada vuelta del loop, y solo cuando no
    // esta llegando un mensaje (para no perder datos del USB).
    if (pasoRefresco == REFRESCO_INACTIVO) {
        if (millis() - ultimoRefresco >= REFRESCO_PANTALLAS_MS) pasoRefresco = 0;
    } else if (largo == 0 && Serial.available() == 0) {
        if (pasoRefresco < PASOS_RECONFIGURAR) {
            reconfigurarPantallas(pasoRefresco);                 // registros de control
        } else if (pasoRefresco < PASOS_RECONFIGURAR + NUM_CASILLAS) {
            uint8_t c = pasoRefresco - PASOS_RECONFIGURAR;        // reescribe el numero de cada casilla
            if (c == casillaLadron && !numeroLadronVisible) ocultarNumeroCasilla(c);
            else                                              mostrarNumeroCasilla(c);
        } else {
            apagarVentanasSinUso();                               // ultimo paso
        }
        pasoRefresco++;
        if (pasoRefresco > PASOS_RECONFIGURAR + NUM_CASILLAS) {
            pasoRefresco = REFRESCO_INACTIVO;
            ultimoRefresco = millis();
        }
    }

    // El numero de la casilla del ladron titila
    if (casillaLadron < NUM_CASILLAS && millis() - ultimoParpadeo >= PARPADEO_LADRON_MS) {
        ultimoParpadeo = millis();
        numeroLadronVisible = !numeroLadronVisible;
        if (numeroLadronVisible) mostrarNumeroCasilla(casillaLadron);
        else                     ocultarNumeroCasilla(casillaLadron);
    }
}
