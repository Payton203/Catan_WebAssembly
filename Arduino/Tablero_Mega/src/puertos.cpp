#include "puertos.h"

static uint8_t tipos[NUM_PUERTOS];

void inicializarPuertos() {
    for (uint8_t p = 0; p < NUM_PUERTOS; p++) tipos[p] = pgm_read_byte(&PUERTO_TIPO_FIJO[p]);

#if PUERTOS_AL_AZAR
    for (uint8_t i = NUM_PUERTOS - 1; i > 0; i--) {       // Fisher-Yates
        uint8_t j = random(i + 1);
        uint8_t t = tipos[i]; tipos[i] = tipos[j]; tipos[j] = t;
    }
#endif
    imprimirPuertos();
}

uint8_t tipoPuerto(uint8_t puerto) {
    return (puerto < NUM_PUERTOS) ? tipos[puerto] : PUERTO_3A1;
}

// El jugador tiene una aldea o ciudad en alguno de los 2 vertices del puerto?
static bool usaPuerto(int8_t jugador, uint8_t puerto) {
    uint8_t e = pgm_read_byte(&PUERTO_ARISTA[puerto]);
    for (uint8_t lado = 0; lado < 2; lado++) {
        uint8_t v = extremoArista(e, lado);
        if (vertices[v].tipo != NINGUNO && vertices[v].jugador == jugador) return true;
    }
    return false;
}

uint8_t tasaComercio(int8_t jugador, uint8_t recurso) {
    uint8_t tasa = TASA_SIN_PUERTO;
    for (uint8_t p = 0; p < NUM_PUERTOS; p++) {
        if (!usaPuerto(jugador, p)) continue;
        if (tipos[p] == recurso)                          return TASA_ESPECIAL;   // 2:1 de ese recurso
        if (tipos[p] == PUERTO_3A1 && tasa > TASA_GENERICO) tasa = TASA_GENERICO;
    }
    return tasa;
}

void imprimirPuertos() {
    static const char *const NOMBRES[NUM_TIPOS_RECURSO] = {"3:1", "2:1 madera", "2:1 ladrillo",
                                                           "2:1 trigo", "2:1 oveja", "2:1 mineral"};
    Serial.println("Puertos:");
    for (uint8_t p = 0; p < NUM_PUERTOS; p++) {
        uint8_t e = pgm_read_byte(&PUERTO_ARISTA[p]);
        Serial.print("  puerto ");
        Serial.print(p);
        Serial.print(" (");
        Serial.print(tipos[p] < NUM_TIPOS_RECURSO ? NOMBRES[tipos[p]] : "?");
        Serial.print("): vertices ");
        Serial.print(extremoArista(e, 0));
        Serial.print(" y ");
        Serial.println(extremoArista(e, 1));
    }
}
