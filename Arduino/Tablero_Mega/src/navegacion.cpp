#include "navegacion.h"
#include <math.h>

bool puentePermitido(uint8_t arista, int8_t jugador, uint8_t verticeObligado) {
    if (!puedeColocarPuente(arista, jugador)) return false;
    if (verticeObligado == 255) return true;
    return extremoArista(arista, 0) == verticeObligado || extremoArista(arista, 1) == verticeObligado;
}

uint8_t contarPuentesPermitidos(int8_t jugador, uint8_t verticeObligado) {
    uint8_t n = 0;
    for (uint8_t e = 0; e < NUM_ARISTAS; e++)
        if (puentePermitido(e, jugador, verticeObligado)) n++;
    return n;
}

static int8_t centroX(uint8_t e) { return (int8_t)pgm_read_byte(&ARISTA_CENTRO[e][0]); }
static int8_t centroY(uint8_t e) { return (int8_t)pgm_read_byte(&ARISTA_CENTRO[e][1]); }

// Diferencia entre dos angulos (0..180)
static float diferenciaAngulo(float a, float b) {
    float d = fabs(a - b);
    while (d > 360) d -= 360;
    return (d > 180) ? 360 - d : d;
}

// Puente al que salta el cursor desde 'actual' al inclinar hacia 'angulo'. Se buscan
// candidatos en un cono de +-60 grados alrededor de la direccion; gana el mas cercano,
// penalizando a los que estan mas torcidos. Si no hay nadie en el cono se prueba con
// +-90. Si tampoco, se queda donde esta.
static uint8_t siguientePuente(uint8_t actual, int16_t angulo, int8_t jugador, uint8_t verticeObligado) {
    for (uint8_t intento = 0; intento < 2; intento++) {
        float cono = (intento == 0) ? 60 : 90;
        uint8_t mejor = 255;
        float mejorPuntaje = 1e9;

        for (uint8_t e = 0; e < NUM_ARISTAS; e++) {
            if (e == actual) continue;
            if (NAVEGAR_SOLO_VALIDOS && !puentePermitido(e, jugador, verticeObligado)) continue;

            float dx = centroX(e) - centroX(actual);
            float dy = centroY(e) - centroY(actual);
            float dif = diferenciaAngulo(atan2(dy, dx) * 180.0 / PI, angulo);
            if (dif > cono) continue;

            float puntaje = sqrt(dx * dx + dy * dy) * (1 + dif / 30.0);
            if (puntaje < mejorPuntaje) { mejorPuntaje = puntaje; mejor = e; }
        }
        if (mejor != 255) return mejor;
    }
    return actual;
}

// Pinta las opciones (modo 1) y el cursor encendido o apagado
static void dibujar(uint8_t cursor, bool encendido, int8_t jugador, uint8_t verticeObligado) {
    for (uint8_t e = 0; e < NUM_ARISTAS; e++) {
        if (NAVEGAR_SOLO_VALIDOS && puentePermitido(e, jugador, verticeObligado)) pintarPuenteRGB(e, COLOR_OPCION);
        else restaurarPuente(e);
    }
    if (encendido) {
        if (puentePermitido(cursor, jugador, verticeObligado)) pintarPuenteRGB(cursor, COLOR_CURSOR_OK);
        else                                                   pintarPuenteRGB(cursor, COLOR_CURSOR_NO);
    }
    refrescarPuentes();
}

static void restaurarTodo() {
    for (uint8_t e = 0; e < NUM_ARISTAS; e++) restaurarPuente(e);
    refrescarPuentes();
}

int16_t elegirPuente(int8_t jugador, uint8_t verticeObligado) {
    // Arranca en el primer lugar valido (en el modo libre tambien, para empezar cerca)
    uint8_t cursor = 255;
    for (uint8_t e = 0; e < NUM_ARISTAS && cursor == 255; e++)
        if (puentePermitido(e, jugador, verticeObligado)) cursor = e;
    if (cursor == 255) return -2;                       // no hay donde poner un puente

    bool encendido = true;
    unsigned long ultimoParpadeo = millis();
    dibujar(cursor, encendido, jugador, verticeObligado);

    while (true) {
        int16_t angulo;
        if (joystickInclinado(jugador, angulo)) {
            cursor = siguientePuente(cursor, angulo, jugador, verticeObligado);
            encendido = true;                           // al moverse se ve enseguida
            ultimoParpadeo = millis();
            dibujar(cursor, encendido, jugador, verticeObligado);
        }

        if (millis() - ultimoParpadeo >= PARPADEO_MS) {
            encendido = !encendido;
            ultimoParpadeo = millis();
            dibujar(cursor, encendido, jugador, verticeObligado);
        }

        if (botonConfirmarPresionado(jugador)) {
            if (puentePermitido(cursor, jugador, verticeObligado)) {
                restaurarTodo();
                return cursor;
            }
            indicarError();                             // solo pasa en el modo libre
        }

        if (botonCancelarPresionado(jugador)) {
            restaurarTodo();
            return -1;
        }
        delay(5);
    }
}
