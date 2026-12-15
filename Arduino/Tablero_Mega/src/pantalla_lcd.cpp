#include "pantalla_lcd.h"
#include <Wire.h>
#include <string.h>

static char          texto[RENGLONES_LCD][LARGO_RENGLON + 1];
static uint8_t       pendientes = 0;          // 1 bit por renglon: falta mandarlo
static bool          responde = true;

// Copia 'origen' en 'destino' (hasta 'largo' caracteres) pasando el UTF-8 a ASCII:
// a e i o u n con tilde -> sin tilde, signos de apertura afuera, lo demas -> '?'.
void lcdAscii(char *destino, const char *origen, uint8_t largo) {
    if (!origen) origen = "";
    uint8_t n = 0;
    const uint8_t *s = (const uint8_t *)origen;
    while (*s && n < largo) {
        uint8_t c = *s++;
        if (c < 0x80) {                                   // ASCII comun
            destino[n++] = (c < 0x20) ? ' ' : (char)c;
            continue;
        }
        char r = '?';
        if (c == 0xC3 && *s) {                            // letras latinas
            uint8_t d = *s++;
            switch (d) {
                case 0xA1: case 0xA0: case 0xA4: case 0xA2: r = 'a'; break;
                case 0xA9: case 0xA8: case 0xAB: case 0xAA: r = 'e'; break;
                case 0xAD: case 0xAC: case 0xAF: case 0xAE: r = 'i'; break;
                case 0xB3: case 0xB2: case 0xB6: case 0xB4: r = 'o'; break;
                case 0xBA: case 0xB9: case 0xBC: case 0xBB: r = 'u'; break;
                case 0xB1: r = 'n'; break;
                case 0x81: case 0x80: case 0x84: case 0x82: r = 'A'; break;
                case 0x89: case 0x88: case 0x8B: case 0x8A: r = 'E'; break;
                case 0x8D: case 0x8C: case 0x8F: case 0x8E: r = 'I'; break;
                case 0x93: case 0x92: case 0x96: case 0x94: r = 'O'; break;
                case 0x9A: case 0x99: case 0x9C: case 0x9B: r = 'U'; break;
                case 0x91: r = 'N'; break;
                default:   r = '?'; break;
            }
        } else if (c == 0xC2 && *s) {                     // signos: el de apertura se saca
            uint8_t d = *s++;
            if (d == 0xBF || d == 0xA1) continue;         // el de pregunta y el de exclamacion
            r = (d == 0xBA) ? 'o' : (d == 0xAA) ? 'a' : (d == 0xB0) ? 'o' : '?';
        } else {                                          // otro caracter de varios bytes
            while ((*s & 0xC0) == 0x80) s++;              // saltear sus bytes de continuacion
        }
        destino[n++] = r;
    }
    destino[n] = '\0';
}

static bool mandarRenglon(uint8_t r) {
    Wire.beginTransmission(DIRECCION_LCD);
    Wire.write(r);
    Wire.write((const uint8_t *)texto[r], strlen(texto[r]));
    return Wire.endTransmission() == 0;
}

void inicializarLcd() {
    Wire.begin();                          // sin direccion = MAESTRO
    Wire.setClock(LCD_I2C_HZ);
    Wire.setWireTimeout(LCD_TIMEOUT_US, true);
    for (uint8_t r = 0; r < RENGLONES_LCD; r++) texto[r][0] = '\0';
    pendientes = RENGLONES_EN_USO;         // la primera vez se mandan todos
    responde = true;
}

void lcdEscribir(uint8_t renglon, const char *nuevo) {
    if (renglon >= RENGLONES_LCD) return;
    char tmp[LARGO_RENGLON + 1];
    lcdAscii(tmp, nuevo, LARGO_RENGLON);
    if (strcmp(tmp, texto[renglon]) != 0) {
        strcpy(texto[renglon], tmp);
        pendientes |= (uint8_t)(1 << renglon) & RENGLONES_EN_USO;
    }
}

void lcdMarcarParaReenviar(uint8_t renglon) {
    if (renglon < RENGLONES_LCD) pendientes |= (uint8_t)(1 << renglon) & RENGLONES_EN_USO;
}

void lcdMarcarTodoParaReenviar() { pendientes = RENGLONES_EN_USO; }

bool lcdResponde() { return responde; }

// Manda el primer renglon pendiente. Si el UNO vuelve a contestar despues de no
// hacerlo, se reenvian todos (puede haberse reiniciado y borrado la pantalla).
static void mandarUno() {
    for (uint8_t r = 0; r < RENGLONES_LCD; r++) {
        if (!(pendientes & (1 << r))) continue;
        if (mandarRenglon(r)) {
            pendientes &= (uint8_t)~(1 << r);
            if (!responde) {
                responde = true;
                pendientes = RENGLONES_EN_USO;
            }
        } else {
            responde = false;
        }
        return;
    }
}

void lcdEnviarPendientes() {
    // Si el UNO no contestaba, se prueba con un solo renglon: si ahora contesta, mandarUno()
    // marca todos para reenviar y el while los manda; si no, se sigue sin pantalla.
    if (pendientes && !responde) mandarUno();
    while (pendientes && responde) mandarUno();
}
