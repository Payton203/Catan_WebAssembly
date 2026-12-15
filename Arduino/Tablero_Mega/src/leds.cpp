#include "leds.h"

static Adafruit_NeoPixel pixels(NUM_LEDS, PIN_LEDS, ORDEN_CASILLAS + NEO_KHZ800);

#if CAMINOS_DOS_TIRAS
static Adafruit_NeoPixel tiraPuentes(LEDS_TIRA_1, PIN_LEDS_PUENTES, ORDEN_PUENTES + VELOCIDAD_PUENTES);
static Adafruit_NeoPixel tiraPuentes2(NUM_LEDS_PUENTES - LEDS_TIRA_1, PIN_LEDS_PUENTES_2, ORDEN_PUENTES_2 + VELOCIDAD_PUENTES);

// Los caminos estan repartidos en dos tiras: el LED i del recorrido va a la tira 1 o a la 2
static void ledCamino(uint16_t i, uint32_t color) {
    if (i < LEDS_TIRA_1) tiraPuentes.setPixelColor(i, color);
    else                 tiraPuentes2.setPixelColor(i - LEDS_TIRA_1, color);
}
static void iniciarCaminos() { tiraPuentes.begin(); tiraPuentes2.begin(); }
static void limpiarCaminos() { tiraPuentes.clear(); tiraPuentes2.clear(); }
static void mostrarCaminos() { tiraPuentes.show();  tiraPuentes2.show(); }
#else
static Adafruit_NeoPixel tiraPuentes(NUM_LEDS_PUENTES, PIN_LEDS_PUENTES, ORDEN_PUENTES + VELOCIDAD_PUENTES);

static void ledCamino(uint16_t i, uint32_t color) { tiraPuentes.setPixelColor(i, color); }
static void iniciarCaminos() { tiraPuentes.begin(); }
static void limpiarCaminos() { tiraPuentes.clear(); }
static void mostrarCaminos() { tiraPuentes.show(); }
#endif

// Primer LED de cada grupo de la tira de casillas (se calcula una vez con LEDS_DEL_GRUPO)
static uint8_t inicioGrupo[NUM_CASILLAS];

static void calcularGrupos() {
    uint16_t pos = 0;
    for (uint8_t g = 0; g < NUM_CASILLAS; g++) {
        inicioGrupo[g] = (uint8_t)pos;
        pos += pgm_read_byte(&LEDS_DEL_GRUPO[g]);
    }
    if (pos != NUM_LEDS) {      // aviso si la tabla y NUM_LEDS no coinciden
        Serial.print(F("AVISO leds.h: LEDS_DEL_GRUPO suma "));
        Serial.print(pos);
        Serial.print(F(" y NUM_LEDS es "));
        Serial.println(NUM_LEDS);
    }
}

static uint32_t colorDeRecurso(uint8_t recurso) {
    switch (recurso) {
        case MADERA:   return pixels.Color(COLOR_BOSQUE);
        case LADRILLO: return pixels.Color(COLOR_LADRILLO);
        case OVEJA:    return pixels.Color(COLOR_OVEJA);
        case TRIGO:    return pixels.Color(COLOR_TRIGO);
        case MINERAL:  return pixels.Color(COLOR_ROCA);
        default:       return pixels.Color(COLOR_DESIERTO);
    }
}

// Colores de los jugadores en RAM (arrancan con COLOR_JUGADOR, la pagina los puede cambiar)
static uint8_t colorJugador[MAX_JUGADORES][3];
static bool coloresCargados = false;

static void cargarColores() {
    for (uint8_t j = 0; j < MAX_JUGADORES; j++)
        for (uint8_t k = 0; k < 3; k++) colorJugador[j][k] = pgm_read_byte(&COLOR_JUGADOR[j][k]);
    coloresCargados = true;
}

void setColorJugador(int8_t jugador, uint8_t r, uint8_t g, uint8_t b) {
    if (jugador < 0 || jugador >= MAX_JUGADORES) return;
    if (!coloresCargados) cargarColores();
    colorJugador[jugador][0] = r;
    colorJugador[jugador][1] = g;
    colorJugador[jugador][2] = b;
}

static uint32_t colorDeJugador(int8_t jugador) {
    if (jugador < 0 || jugador >= MAX_JUGADORES) return 0;     // apagado
    if (!coloresCargados) cargarColores();
    return tiraPuentes.Color(colorJugador[jugador][0], colorJugador[jugador][1], colorJugador[jugador][2]);
}

// Color atenuado para la casilla del ladron
static uint32_t atenuar(uint32_t color) {
    uint8_t r = (color >> 16) & 0xFF, g = (color >> 8) & 0xFF, b = color & 0xFF;
    return pixels.Color(r / DIVISOR_LADRON, g / DIVISOR_LADRON, b / DIVISOR_LADRON);
}

// Pinta el puente en el buffer, sin mandar a la tira (show() se hace aparte)
static void pintarPuente(uint8_t arista) {
    uint8_t pos = pgm_read_byte(&LED_DE_ARISTA[arista]);
    if (pos == 255) return;                                     // arista sin LED

    uint32_t color = aristas[arista].ocupada ? colorDeJugador(aristas[arista].jugador) : 0;
    for (uint8_t k = 0; k < LEDS_POR_PUENTE; k++) {
        ledCamino(pos * LEDS_POR_PUENTE + k, color);
    }
}

void inicializarLeds() {
    pixels.begin();
    pixels.clear();
    pixels.show();

    calcularGrupos();

    iniciarCaminos();
    limpiarCaminos();
    mostrarCaminos();
}

void mostrarTablero() { mostrarTableroSin(0); }

// --- Para la animacion de cuando se genera el tablero ---
void apagarCasillas() { pixels.clear(); }

void pintarCasillaColor(uint8_t c, uint32_t color) {
    if (c >= NUM_CASILLAS) return;
    uint8_t grupo = pgm_read_byte(&GRUPO_DE_CASILLA[c]);
    pixels.fill(color, inicioGrupo[grupo], pgm_read_byte(&LEDS_DEL_GRUPO[grupo]));
}

void mostrarCasillas() { pixels.show(); }

uint32_t colorAlAzar() {
    return Adafruit_NeoPixel::gamma32(Adafruit_NeoPixel::ColorHSV((uint16_t)random(65536L), 255, 255));
}

void mostrarTableroSin(uint8_t numero) {
    pixels.clear();
    for (uint8_t c = 0; c < NUM_CASILLAS; c++) {
        uint32_t color = colorDeRecurso(casillas[c].recurso);
        if (c == casillaLadron) color = atenuar(color);
        else if (numero != 0 && casillas[c].numero == numero) color = 0;   // apagada (titila)
        uint8_t grupo = pgm_read_byte(&GRUPO_DE_CASILLA[c]);              // segun el cableado
        pixels.fill(color, inicioGrupo[grupo], pgm_read_byte(&LEDS_DEL_GRUPO[grupo]));
    }
    pixels.show();      // un solo show() al final, no uno por LED
}

void mostrarPuente(uint8_t arista) {
    if (arista >= NUM_ARISTAS) return;
    pintarPuente(arista);
    mostrarCaminos();
}

void mostrarPuentes() {
    limpiarCaminos();
    for (uint8_t e = 0; e < NUM_ARISTAS; e++) pintarPuente(e);
    mostrarCaminos();
}

void pintarPuenteRGB(uint8_t arista, uint8_t r, uint8_t g, uint8_t b) {
    if (arista >= NUM_ARISTAS) return;
    uint8_t pos = pgm_read_byte(&LED_DE_ARISTA[arista]);
    if (pos == 255) return;
    uint32_t color = tiraPuentes.Color(r, g, b);
    for (uint8_t k = 0; k < LEDS_POR_PUENTE; k++) ledCamino(pos * LEDS_POR_PUENTE + k, color);
}

void restaurarPuente(uint8_t arista) {
    if (arista < NUM_ARISTAS) pintarPuente(arista);
}

void refrescarPuentes() {
    mostrarCaminos();
}

void festejarGanador(int8_t jugador) {
    uint32_t color = colorDeJugador(jugador);
    for (uint8_t i = 0; i < 3; i++) {
        pixels.fill(color);
        pixels.show();
        delay(300);
        pixels.clear();
        pixels.show();
        delay(300);
    }
    mostrarTablero();
}
