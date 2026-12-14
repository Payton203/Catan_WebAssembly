#include "sensores.h"

static bool    lectura[NUM_SENSORES];          // lectura cruda del ultimo escaneo
static bool    confirmado[NUM_SENSORES];       // estado ya filtrado
static uint8_t estable[NUM_SENSORES];          // escaneos seguidos en que la lectura difiere de lo confirmado
static bool    cambio[NUM_SENSORES];           // cambio confirmado todavia sin informar
static uint8_t verticeDeSensor[NUM_SENSORES];  // 255 = posicion sin vertice

uint8_t sensorDeVertice(uint8_t vertice) {
    uint8_t s = pgm_read_byte(&SENSOR_DE_VERTICE[vertice]);
    return (s < NUM_SENSORES) ? s : 255;
}

// Escaneo crudo: enciende UNA fila, espera a que arranquen sus sensores, lee las
// columnas, la apaga y pasa a la siguiente. Una columna solo refleja a la fila encendida.
static void escanear() {
    for (uint8_t f = 0; f < NUM_FILAS; f++) {
        digitalWrite(PINES_FILAS[f], FILA_ACTIVA);
        delayMicroseconds(ARRANQUE_FILA_US);

        for (uint8_t c = 0; c < NUM_COLUMNAS; c++) {
            lectura[f * NUM_COLUMNAS + c] = (digitalRead(PINES_COLUMNAS[c]) == NIVEL_PIEZA);
        }

        digitalWrite(PINES_FILAS[f], FILA_INACTIVA);
    }
}

void sincronizarSensores() {
    for (uint8_t i = 0; i < CICLOS_DEBOUNCE + 2; i++) {
        escanear();
        delay(2);
    }
    for (uint8_t i = 0; i < NUM_SENSORES; i++) {
        confirmado[i] = lectura[i];
        estable[i] = 0;
        cambio[i] = false;
    }
}

bool inicializarSensores() {
    for (uint8_t f = 0; f < NUM_FILAS; f++) {
        pinMode(PINES_FILAS[f], OUTPUT);
        digitalWrite(PINES_FILAS[f], FILA_INACTIVA);
    }
    for (uint8_t c = 0; c < NUM_COLUMNAS; c++) {
        pinMode(PINES_COLUMNAS[c], INPUT_PULLUP);
    }

    for (uint8_t i = 0; i < NUM_SENSORES; i++) verticeDeSensor[i] = 255;

    bool cableadoOk = true;
    for (uint8_t v = 0; v < NUM_VERTICES; v++) {
        uint8_t s = sensorDeVertice(v);
        if (s == 255) continue;                       // este vertice no tiene sensor
        if (verticeDeSensor[s] != 255) {
            Serial.print("CABLEADO: el sensor ");
            Serial.print(s);
            Serial.print(" esta asignado a los vertices ");
            Serial.print(verticeDeSensor[s]);
            Serial.print(" y ");
            Serial.println(v);
            cableadoOk = false;
            continue;
        }
        verticeDeSensor[s] = v;
    }

    sincronizarSensores();
    return cableadoOk;
}

void actualizarSensores() {
    escanear();

    for (uint8_t i = 0; i < NUM_SENSORES; i++) {
        if (lectura[i] == confirmado[i]) {            // coincide con lo confirmado: no hay nada pendiente
            estable[i] = 0;
            continue;
        }
        if (++estable[i] >= CICLOS_DEBOUNCE) {        // la diferencia se sostuvo: es un cambio real
            confirmado[i] = lectura[i];
            cambio[i] = true;
            estable[i] = 0;
        }
    }
}

bool siguienteCambio(uint8_t &vertice, bool &presente) {
    for (uint8_t i = 0; i < NUM_SENSORES; i++) {
        if (!cambio[i]) continue;
        cambio[i] = false;
        if (verticeDeSensor[i] == 255) continue;      // posicion sin vertice: se descarta
        vertice = verticeDeSensor[i];
        presente = confirmado[i];
        return true;
    }
    return false;
}

bool piezaEn(uint8_t vertice) {
    uint8_t s = sensorDeVertice(vertice);
    return s != 255 && confirmado[s];
}

void imprimirMatrizSensores() {
    escanear();
    Serial.println("Lectura cruda (1 = iman detectado):");
    for (uint8_t f = 0; f < NUM_FILAS; f++) {
        Serial.print("Fila ");
        Serial.print(f);
        Serial.print(": ");
        for (uint8_t c = 0; c < NUM_COLUMNAS; c++) {
            Serial.print(lectura[f * NUM_COLUMNAS + c] ? "1 " : ". ");
        }
        Serial.println("");
    }
}
