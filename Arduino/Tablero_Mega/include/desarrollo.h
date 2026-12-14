#ifndef DESARROLLO_H
#define DESARROLLO_H

// ============================================================================
// DESARROLLO - mazo de cartas de desarrollo: barajar, comprar y usar.
// Los datos de cada jugador (cartas, caballeros, puntos) viven en jugador.h.
// Depende de: jugador.h y mapa.h (solo para los tipos de recurso).
// El efecto del caballero (mover el ladron) esta en juego.h: jugarCaballero().
// ============================================================================
#include <Arduino.h>
#include "jugador.h"
#include "mapa.h"

#define NUM_CARTAS_MAZO 25    // 14 caballeros + 5 puntos + 2 carreteras + 2 abundancia + 2 monopolio

// Costo de comprar una carta: 1 oveja + 1 trigo + 1 mineral

enum ResultadoCarta : uint8_t {
    CARTA_OK,
    CARTA_ERROR_RECURSOS,    // no le alcanzan las cartas de recurso para comprar
    CARTA_ERROR_MAZO_VACIO,  // ya se repartieron las 25
    CARTA_ERROR_NO_TIENE,    // no tiene esa carta (o la compro este turno)
    CARTA_ERROR_YA_JUGO,     // ya uso una carta de desarrollo en este turno
    CARTA_ERROR_NO_JUGABLE,  // los puntos de victoria no se juegan
    CARTA_ERROR_PARAMETRO    // recurso invalido
};

// Arma y baraja el mazo, y deja todo listo para empezar. Llamar una vez en setup()
// (con randomSeed() ya hecho), junto con inicializarJugadores().
void inicializarDesarrollo();

// Cartas que quedan en el mazo.
uint8_t cartasRestantesMazo();

// Cobra 1 oveja + 1 trigo + 1 mineral y le da la proxima carta del mazo.
// 'obtenida' recibe el TipoCarta (solo si devuelve CARTA_OK). Las cartas de punto de
// victoria quedan listas al instante; las demas se pueden usar desde el turno siguiente.
ResultadoCarta comprarCartaDesarrollo(int8_t jugador, uint8_t &obtenida);

// Gasta una carta ya utilizable. Solo se puede una por turno. Con CARTA_CABALLERO suma
// un caballero jugado y revisa el Ejercito mas grande. No aplica el efecto sobre el tablero:
// para el caballero usa jugarCaballero() (juego.h); para carreteras, el que coloca los puentes.
ResultadoCarta usarCarta(int8_t jugador, uint8_t tipo);

// Monopolio: usa la carta y se lleva todas las cartas de ese recurso de los demas.
// 'recibidas' recibe cuantas consiguio.
ResultadoCarta jugarMonopolio(int8_t jugador, uint8_t recurso, uint8_t &recibidas);

// Abundancia: usa la carta y recibe 2 recursos a eleccion (pueden ser iguales).
ResultadoCarta jugarAbundancia(int8_t jugador, uint8_t recurso1, uint8_t recurso2);

// Al terminar el turno de 'jugador': sus cartas nuevas pasan a ser utilizables y se
// habilita de nuevo el uso de una carta por turno.
void finalizarTurnoCartas(int8_t jugador);

#endif
