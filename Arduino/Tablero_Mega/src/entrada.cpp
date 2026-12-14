#include "entrada.h"
#include <math.h>

void inicializarEntrada() {
    for (uint8_t j = 0; j < MAX_JUGADORES; j++) {
        pinMode(PIN_BOTON_CONFIRMAR[j], INPUT);     // pull-down externo (se ponen en HIGH al apretar)
        pinMode(PIN_BOTON_CANCELAR[j], INPUT);
    }
}

bool joystickInclinado(int8_t jugador, int16_t &angulo) {
    static bool enReposo[MAX_JUGADORES] = {true, true, true, true};
    if (jugador < 0 || jugador >= MAX_JUGADORES) return false;

    int x = analogRead(PIN_JOY_X[jugador]) - JOY_CENTRO;
    int y = analogRead(PIN_JOY_Y[jugador]) - JOY_CENTRO;
    if (JOY_INVERTIR_Y) y = -y;

    float magnitud = sqrt((float)x * x + (float)y * y);

    if (magnitud < JOY_ZONA_MUERTA) {
        enReposo[jugador] = true;
        return false;
    }
    if (!enReposo[jugador]) return false;     // sigue inclinado: ya se genero el evento

    enReposo[jugador] = false;
    float a = atan2((float)y, (float)x) * 180.0 / PI + ROTACION_JOYSTICK[jugador];
    while (a < 0)    a += 360;
    while (a >= 360) a -= 360;
    angulo = (int16_t)a;
    return true;
}

// Deteccion de flanco con antirrebote, una memoria por boton (indice = jugador*2 + cual)
static bool flancoBoton(uint8_t pin, uint8_t indice) {
    static bool anterior[MAX_JUGADORES * 2] = {false};
    static unsigned long ultimo[MAX_JUGADORES * 2] = {0};

    bool ahora = (digitalRead(pin) == NIVEL_BOTON_APRETADO);
    if (!ahora) {
        anterior[indice] = false;
        return false;
    }
    if (!anterior[indice] && millis() - ultimo[indice] > 40) {
        anterior[indice] = true;
        ultimo[indice] = millis();
        return true;
    }
    return false;
}

bool botonConfirmarPresionado(int8_t jugador) {
    if (jugador < 0 || jugador >= MAX_JUGADORES) return false;
    return flancoBoton(PIN_BOTON_CONFIRMAR[jugador], jugador * 2);
}

bool botonCancelarPresionado(int8_t jugador) {
    if (jugador < 0 || jugador >= MAX_JUGADORES) return false;
    return flancoBoton(PIN_BOTON_CANCELAR[jugador], jugador * 2 + 1);
}

void resaltarCasilla(uint8_t casilla) {
    Serial.print("Cursor en casilla ");
    Serial.println(casilla);
}

void indicarError() {
    Serial.println("Jugada invalida");
}
