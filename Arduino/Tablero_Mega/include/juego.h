#ifndef JUEGO_H
#define JUEGO_H

// ============================================================================
// JUEGO - las acciones de la partida: construir (con costos y limites), repartir
// recursos, tirar los dados, y resolver el 7 (descarte, mover el ladron y robar).
// Depende de: mapa.h (tablero), jugador.h (jugadores), entrada.h (joystick/boton),
// sensores.h, desarrollo.h, leds.h y pantallas.h.
// ============================================================================
#include <Arduino.h>
#include "mapa.h"
#include "jugador.h"
#include "entrada.h"
#include "sensores.h"
#include "desarrollo.h"
#include "leds.h"
#include "pantallas.h"
#include "navegacion.h"

// Descarte con el 7: 0 = cada jugador elige con el joystick y el boton (por Serial).
//                    1 = la placa descarta al azar (sirve para probar rapido).
#ifndef DESCARTE_ALEATORIO
#define DESCARTE_ALEATORIO  0
#endif

enum ResultadoConstruccion : uint8_t {
    CONSTRUCCION_OK,
    ERROR_LIMITE,      // el jugador ya uso todas sus piezas de ese tipo
    ERROR_REGLA,       // el lugar no es valido segun las reglas del tablero
    ERROR_SIN_PUENTE,  // la aldea no toca ningun puente propio
    ERROR_RECURSOS,    // no le alcanzan las cartas
    CONSTRUCCION_CANCELADA  // el jugador apreto cancelar
};

// ---------------------------------------------------------------------------
// CONSTRUIR
// ---------------------------------------------------------------------------
// Construyen en el tablero, COBRAN el costo y actualizan los contadores del jugador.
// Costos (jugador.h): puente = madera + ladrillo; aldea = madera + ladrillo + trigo + oveja;
// ciudad = 2 trigo + 3 mineral. Si devuelven error no cambia nada (ni se cobra).
//
// faseInicial = true: para las 2 aldeas y 2 puentes del comienzo. Es gratis y la aldea
// no necesita estar pegada a un puente propio (en la partida normal si).
//
// construirPuente ademas enciende su LED con el color del jugador, y construirPuente /
// construirAldea recalculan la Ruta mas larga (una aldea puede cortar la ruta de un rival).
ResultadoConstruccion construirAldea(uint8_t vertice, int8_t jugador, bool faseInicial = false);
ResultadoConstruccion construirCiudad(uint8_t vertice, int8_t jugador);   // mejora una aldea propia
ResultadoConstruccion construirPuente(uint8_t arista, int8_t jugador, bool faseInicial = false);

// Puente elegido con el joystick del jugador (ver navegacion.h) y construido.
// Primero revisa limite y cartas (sin hacer esperar al jugador si no puede). Devuelve
// ERROR_REGLA si no hay ningun lugar valido, o CONSTRUCCION_CANCELADA si cancelo.
// Fase inicial: gratis y SOLO pegado a 'verticeInicial' (la aldea que acaba de poner).
ResultadoConstruccion construirPuenteConJoystick(int8_t jugador, bool faseInicial = false,
                                                 uint8_t verticeInicial = 255);

// Fase inicial: al colocar la SEGUNDA aldea, el jugador recibe 1 carta de cada casilla
// que la toca (menos el desierto). Devuelve cuantas cartas recibio.
uint8_t darRecursosIniciales(uint8_t vertice, int8_t jugador);

// Recalcula la ruta de cada jugador y reasigna el premio de la Ruta mas larga.
// Ya se llama sola al construir; esta publica por si cambias el tablero de otra forma.
void actualizarRutaMasLarga();

// Espera a que el jugador coloque una aldea en el tablero (sensores Hall) y la
// registra a su nombre, cobrandola. Solo cuentan las piezas puestas DESPUES de llamarla.
// Si la pieza no es valida avisa con indicarError() y sigue esperando.
// Devuelve el vertice construido, -1 si pasa timeoutMs (0 = sin limite), -2 sin
// esperar si el jugador no puede construir (sin cartas suficientes o sin aldeas libres),
// o -3 si el jugador aprieta SU boton de cancelar. Es bloqueante.
int16_t esperarAldea(int8_t jugador, unsigned long timeoutMs = 0);

// Igual, pero para la fase inicial: gratis y sin necesidad de puente propio.
int16_t esperarAldeaInicial(int8_t jugador, unsigned long timeoutMs = 0);

// Mejora una aldea a ciudad: el jugador LEVANTA una aldea suya y pone la ciudad en el
// mismo lugar (los sensores ven que se saco y se volvio a poner). Cobra 2 trigo + 3 mineral.
// Devuelve el vertice, -1 por timeout, -2 sin esperar si no puede (sin aldeas, sin
// ciudades libres o sin cartas), -3 si cancela. Es bloqueante.
int16_t esperarCiudad(int8_t jugador, unsigned long timeoutMs = 0);

// ---------------------------------------------------------------------------
// DADOS Y REPARTO
// ---------------------------------------------------------------------------
// Tira los dos dados (2..12), con una animacion corta en el display del dado,
// y deja el resultado a la vista.
uint8_t tirarDados();

// Turno de dados completo: espera que el jugador apriete el boton, tira, muestra el
// numero y lo resuelve con procesarTirada(). Devuelve lo que salio. Es bloqueante.
uint8_t turnoDeDados(int8_t jugadorActual);

// Reparte los recursos de una tirada (aldea x1, ciudad x2). No hace nada con un 7
// ni con la casilla donde esta el ladron. Devuelve cuantas cartas se repartieron.
uint8_t repartirRecursos(uint8_t numeroDado);

// Con 7: descarte + ladron. Con otro numero: reparte recursos.
void procesarTirada(uint8_t dado, int8_t jugadorActual);

// ---------------------------------------------------------------------------
// EL 7 Y EL LADRON
// ---------------------------------------------------------------------------
// Cada jugador con MAS de 7 cartas de recurso descarta la mitad (redondeando para abajo).
// Elige con el joystick y el boton, o al azar si DESCARTE_ALEATORIO es 1.
// Devuelve cuantas cartas se descartaron en total. Es bloqueante.
uint16_t descartarPorSiete();

// Roba una carta al azar de la mano de la victima y se la da al ladron.
// Devuelve el TipoRecurso robado, o 255 si la victima no tenia cartas.
uint8_t robarRecursoAleatorio(int8_t victima, int8_t ladron);

// Con joystick y boton: el jugador mueve el ladron a OTRA casilla y le roba una carta
// a un jugador con edificio ahi. NO hace el descarte (eso es solo del 7, no del caballero).
// Es bloqueante. Devuelve el recurso robado, o 255 si no robo nada.
uint8_t resolverSiete(int8_t jugadorActual);

// Carta de carreteras: la gasta y el jugador pone hasta 2 puentes gratis con el joystick
// (con cancelar, o si no hay lugar, deja de poner). Devuelve el resultado de usar la carta.
ResultadoCarta jugarCarreteras(int8_t jugador);

// Juega una carta de caballero: la gasta (suma al Ejercito mas grande) y despues mueve
// el ladron y roba, como con un 7 pero sin descarte. Es bloqueante.
// Devuelve el resultado de usar la carta; si no es CARTA_OK no pasa nada.
ResultadoCarta jugarCaballero(int8_t jugador);

#endif
