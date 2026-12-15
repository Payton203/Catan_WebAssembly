#include "pantallas.h"
#include <LedControl.h>

// Se crea en inicializarPantallas() (no como global) para que el constructor corra
// despues de que el Arduino termine de arrancar.
static LedControl *max7219 = nullptr;
static uint8_t brilloActual = BRILLO_PANTALLAS;

// Registros de control del MAX7219
#define REG_DECODE       0x09
#define REG_INTENSIDAD   0x0A
#define REG_SCAN_LIMIT   0x0B
#define REG_SHUTDOWN     0x0C
#define REG_DISPLAY_TEST 0x0F

// Escribe el mismo registro en los 5 chips de una sola vez (como lo hace LedControl,
// pero sin tocar su copia de los digitos).
static void registroATodos(uint8_t registro, uint8_t valor) {
    digitalWrite(PIN_MAX_CS, LOW);
    for (uint8_t i = 0; i < NUM_MAX7219; i++) {
        shiftOut(PIN_MAX_DIN, PIN_MAX_CLK, MSBFIRST, registro);
        shiftOut(PIN_MAX_DIN, PIN_MAX_CLK, MSBFIRST, valor);
    }
    digitalWrite(PIN_MAX_CS, HIGH);
}

static void ponerDigito(uint8_t g, int8_t valor) {      // valor -1 = apagado
    uint8_t chip = g / 8;
    uint8_t dig  = g % 8;
    if (valor < 0) max7219->setRow(chip, dig, 0);       // todos los segmentos apagados
    else           max7219->setDigit(chip, dig, valor, false);
}

// Escribe un numero de 0..99 en una ventana. 0 y mayores de 99 se muestran apagados;
// con un solo digito la decena queda apagada (no "05").
static void escribirVentana(uint8_t ventana, uint8_t numero) {
    uint8_t decenas   = pgm_read_byte(&DIGITOS_VENTANA[ventana][0]);
    uint8_t unidades  = pgm_read_byte(&DIGITOS_VENTANA[ventana][1]);

    if (numero == 0 || numero > 99) {
        ponerDigito(decenas, -1);
        ponerDigito(unidades, -1);
        return;
    }
    ponerDigito(decenas, (numero >= 10) ? numero / 10 : -1);
    ponerDigito(unidades, numero % 10);
}

void inicializarPantallas() {
    if (!max7219) max7219 = new LedControl(PIN_MAX_DIN, PIN_MAX_CLK, PIN_MAX_CS, NUM_MAX7219);

    for (uint8_t i = 0; i < NUM_MAX7219; i++) {
        max7219->shutdown(i, false);                    // salir del modo ahorro
        max7219->setScanLimit(i, 7);                    // los 8 digitos
        max7219->setIntensity(i, BRILLO_PANTALLAS);
        max7219->clearDisplay(i);
    }
}

void setBrilloPantallas(uint8_t brillo) {
    if (brillo > 15) brillo = 15;
    brilloActual = brillo;
    for (uint8_t i = 0; i < NUM_MAX7219; i++) max7219->setIntensity(i, brillo);
}

void mostrarNumeroCasilla(uint8_t casilla) {
    if (casilla >= NUM_CASILLAS) return;
    uint8_t numero = (casillas[casilla].recurso == DESIERTO) ? 0 : casillas[casilla].numero;
    escribirVentana(pgm_read_byte(&VENTANA_DE_CASILLA[casilla]), numero);
}

void escribirNumeroCasilla(uint8_t casilla, uint8_t numero) {
    if (casilla < NUM_CASILLAS) escribirVentana(pgm_read_byte(&VENTANA_DE_CASILLA[casilla]), numero);
}

void ocultarNumeroCasilla(uint8_t casilla) {
    if (casilla < NUM_CASILLAS) escribirVentana(pgm_read_byte(&VENTANA_DE_CASILLA[casilla]), 0);
}

void mostrarNumeros() {
    for (uint8_t c = 0; c < NUM_CASILLAS; c++) mostrarNumeroCasilla(c);
}

void mostrarDado(uint8_t tirada) {
#if USAR_DISPLAY_DADO
    escribirVentana(VENTANA_DADO, tirada);
#else
    (void)tirada;                       // sin display del dado
#endif
}

void apagarPantallas() {
    for (uint8_t i = 0; i < NUM_MAX7219; i++) max7219->clearDisplay(i);
}

void reconfigurarPantallas(uint8_t paso) {
    if (!max7219) return;
    switch (paso) {
        case 0: registroATodos(REG_DISPLAY_TEST, 0);           break;   // modo prueba apagado
        case 1: registroATodos(REG_DECODE, 0);                 break;   // sin decodificar (segmentos a mano)
        case 2: registroATodos(REG_SCAN_LIMIT, 7);             break;   // los 8 digitos
        case 3: registroATodos(REG_INTENSIDAD, brilloActual);  break;
        case 4: registroATodos(REG_SHUTDOWN, 1);               break;   // funcionando (no en ahorro)
        default: break;
    }
}

void apagarVentanasSinUso() {
    if (!max7219) return;
#if USAR_DISPLAY_DADO
    // la ventana del dado la maneja mostrarDado()
#else
    escribirVentana(VENTANA_DADO, 0);
#endif
}
