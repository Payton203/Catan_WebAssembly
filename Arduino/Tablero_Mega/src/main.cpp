#include <Arduino.h>

// ============================================================================
// MODO_PANTALLA
//   1 = la pagina web maneja la partida; el tablero solo muestra lo que recibe
//       por USB (receptor.h). Es el modo que usamos ahora.
//   0 = el juego completo corre en el Arduino (reglas, sensores, joysticks),
//       como lo teniamos antes. Queda guardado aca abajo para volver a usarlo.
// ============================================================================
#define MODO_PANTALLA 1

// GENERAR_AL_ARRANCAR (solo en MODO_PANTALLA 1):
//   1 = al prender, el Arduino arma un tablero al azar y lo muestra (LEDs y numeros).
//       Si despues la pagina manda su "Tablero", se reemplaza por el de la pagina.
//       Desde el monitor serie, escribiendo "generar" (o "g") arma otro.
//   0 = arranca apagado y espera el "Tablero" de la pagina.
#define GENERAR_AL_ARRANCAR 1

#if MODO_PANTALLA
// ---------------------------------------------------------------------------
// MODO PANTALLA
// ---------------------------------------------------------------------------
#include "receptor.h"

void setup() {
    Serial.begin(115200);       // misma velocidad que la pagina
    inicializarLeds();          // tiras de casillas y de caminos, apagadas
    inicializarPantallas();     // los 5 MAX7219, apagados
    inicializarLcd();           // I2C con el UNO de la pantalla 240x128 (pines 20 y 21)
    inicializarMapa();          // tablero vacio hasta que llegue el mensaje "Tablero"

#if GENERAR_AL_ARRANCAR
    randomSeed(analogRead(A15));    // pin analogico sin conectar: un tablero distinto cada vez
    generarTableroAlAzar();         // antes del LISTO: mientras pinta los LEDs no escucha el USB
#endif

    inicializarReceptor();      // manda "LISTO" a la pagina (recien ahi puede mandar mensajes)
}

void loop() {
    actualizarReceptor();       // lee los mensajes y hace titilar el ladron
}

#else
// ---------------------------------------------------------------------------
// JUEGO COMPLETO EN EL ARDUINO (el de antes)
// ---------------------------------------------------------------------------
#include "acciones.h"     // con este include entra todo lo demas (juego, mapa, leds, sensores...)

#define CANTIDAD_JUGADORES  4     // 2 a 4 (despues lo puede elegir el menu)

// ---------------------------------------------------------------------------
// FASE INICIAL: cada jugador pone 2 aldeas y 2 puentes, gratis.
// Orden "ida y vuelta": 0,1,2,3 y despues 3,2,1,0. En la vuelta (segunda aldea)
// el jugador cobra 1 carta de cada casilla que toca esa aldea.
// ---------------------------------------------------------------------------
static void colocarInicial(int8_t jugador, bool segundaVuelta) {
    int16_t v;
    do {
        Serial.print("Jugador ");
        Serial.print(jugador);
        Serial.println(": pone una aldea");
        v = esperarAldeaInicial(jugador);       // -3 = cancelo: se vuelve a pedir
    } while (v < 0);

    ResultadoConstruccion r;
    do {
        Serial.print("Jugador ");
        Serial.print(jugador);
        Serial.println(": elegi el puente con el joystick");
        r = construirPuenteConJoystick(jugador, true, (uint8_t)v);   // pegado a esa aldea
    } while (r != CONSTRUCCION_OK);

    if (segundaVuelta) darRecursosIniciales((uint8_t)v, jugador);
}

static void faseInicial(uint8_t cantidad) {
    for (int8_t j = 0; j < cantidad; j++)       colocarInicial(j, false);
    for (int8_t j = cantidad - 1; j >= 0; j--)  colocarInicial(j, true);
}

void setup() {
    // 1. Monitor serie (los mensajes de todos los modulos salen por aca)
    Serial.begin(115200);

    // 2. Azar: un pin analogico SIN conectar da ruido distinto en cada arranque.
    //    No usar A0..A7 (son los joysticks).
    randomSeed(analogRead(A15));

    // 3. Hardware (el orden entre estos no importa)
    inicializarEntrada();                       // botones de los 4 jugadores
    inicializarLeds();                          // tiras de casillas y de puentes, apagadas
    inicializarPantallas();                     // los 5 MAX7219, apagados
    if (!inicializarSensores()) {               // matriz Hall; false = cableado.h mal armado
        Serial.println("Revisar cableado.h (sensor repetido)");
    }

    // 4. Tablero nuevo (despues de randomSeed)
    inicializarMapa();                          // limpia aldeas, puentes y casillas
    generarTablero();                           // recursos al azar + numeros + ladron en el desierto

    // 5. Jugadores y mazo
    inicializarJugadores();                     // cartas, piezas y premios en cero
    inicializarDesarrollo();                    // baraja las 25 cartas de desarrollo
    inicializarPuertos();                       // tipos de los 9 puertos (fijos o al azar)

    // 6. Mostrar el tablero
    mostrarTablero();                           // color de cada casilla
    mostrarNumeros();                           // numero de cada casilla (desierto apagado)
    mostrarPuentes();                           // todos apagados al empezar
    mostrarDado(0);                             // display del dado apagado

    // 7. Control de turnos y fase inicial
    iniciarPartida(CANTIDAD_JUGADORES);
    faseInicial(CANTIDAD_JUGADORES);

    Serial.println("Arranca la partida: turno del jugador 0");
}

void loop() {
    // Aca va el menu de tu companero: segun la opcion elegida llama a
    // accionTirarDados(), accionConstruirPuente(), accionTerminarTurno(), etc. (acciones.h)
    // y muestra textoResultado() de lo que devuelvan.
    if (ganador() != -1) {
        // partida terminada
    }
}

#endif   // MODO_PANTALLA
