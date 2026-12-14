#ifndef ACCIONES_H
#define ACCIONES_H

// ============================================================================
// ACCIONES - lo que llama el MENU. Cada opcion del menu es UNA funcion de aca.
// Todas trabajan sobre el jugador del turno, revisan las reglas del turno
// (por ejemplo: no se construye antes de tirar los dados) y devuelven un
// ResultadoAccion. textoResultado() da un mensaje corto para mostrar.
//
// Las que dicen "bloqueante" esperan al jugador (joystick, boton o sensores);
// las demas vuelven enseguida.
// Depende de: juego.h (y por medio de el, todo lo demas).
// ============================================================================
#include <Arduino.h>
#include "juego.h"
#include "puertos.h"


enum ResultadoAccion : uint8_t {
    ACCION_OK,
    ACCION_CANCELADA,       // el jugador apreto cancelar (o el otro rechazo el intercambio)
    ACCION_SIN_RECURSOS,    // no le alcanzan las cartas
    ACCION_SIN_PIEZAS,      // ya uso todas sus aldeas / ciudades / puentes
    ACCION_SIN_LUGAR,       // no hay ningun lugar valido en el tablero
    ACCION_PRIMERO_DADOS,   // eso se hace despues de tirar los dados
    ACCION_YA_TIRO,         // los dados ya se tiraron este turno
    ACCION_SIN_CARTA,       // no tiene esa carta (o la compro este turno)
    ACCION_YA_JUGO_CARTA,   // ya uso una carta de desarrollo este turno
    ACCION_MAZO_VACIO,      // no quedan cartas de desarrollo
    ACCION_PARAMETRO,       // recurso o jugador invalido
    ACCION_TIEMPO_AGOTADO,  // paso el timeout esperando una pieza
    ACCION_PARTIDA_TERMINADA
};

// Mensaje corto para el menu (por ejemplo "No te alcanzan las cartas")
const char *textoResultado(ResultadoAccion r);

// ---------------------------------------------------------------------------
// PARTIDA Y TURNO
// ---------------------------------------------------------------------------
// Arranca el control de turnos (2..4 jugadores, empieza el jugador 0). No toca el
// tablero ni los jugadores: eso se hace antes con inicializarMapa(), generarTablero(),
// inicializarJugadores(), inicializarDesarrollo() y la fase inicial.
void    iniciarPartida(uint8_t cantidadJugadores);

int8_t  jugadorDelTurno();
uint8_t cantidadDeJugadores();
bool    dadosTirados();          // ya tiro los dados en este turno?
uint8_t ultimaTirada();          // 0 si todavia no tiro
int8_t  ganador();               // -1 mientras nadie gano

// Termina el turno (hay que haber tirado los dados): las cartas compradas pasan a ser
// usables y el turno pasa al siguiente jugador. Si el que termina llego a 10 puntos,
// la partida termina (ganador() lo dice).
ResultadoAccion accionTerminarTurno();

// ---------------------------------------------------------------------------
// DADOS
// ---------------------------------------------------------------------------
// Tira los dados (una vez por turno), los muestra en el display y resuelve: reparte
// recursos, o con 7 hace el descarte y el jugador mueve el ladron (eso es bloqueante).
ResultadoAccion accionTirarDados(uint8_t &resultado);

// ---------------------------------------------------------------------------
// CONSTRUIR Y MEJORAR (despues de los dados)
// ---------------------------------------------------------------------------
ResultadoAccion accionConstruirPuente();                                // bloqueante: joystick
ResultadoAccion accionConstruirAldea(unsigned long timeoutMs = 0);      // bloqueante: pone la pieza
ResultadoAccion accionMejorarCiudad(unsigned long timeoutMs = 0);       // bloqueante: levanta la aldea y pone la ciudad
ResultadoAccion accionComprarCarta(uint8_t &cartaObtenida);             // TipoCarta que le toco

// ---------------------------------------------------------------------------
// CARTAS DE DESARROLLO (se pueden usar antes o despues de los dados; 1 por turno)
// ---------------------------------------------------------------------------
ResultadoAccion accionJugarCaballero();                                 // bloqueante: mueve el ladron
ResultadoAccion accionJugarCarreteras();                                // bloqueante: 2 puentes con joystick
ResultadoAccion accionJugarMonopolio(uint8_t recurso, uint8_t &recibidas);
ResultadoAccion accionJugarAbundancia(uint8_t recurso1, uint8_t recurso2);

// ---------------------------------------------------------------------------
// COMERCIO (despues de los dados)
// ---------------------------------------------------------------------------
// Banco / puerto: entrega 'tasa' cartas de 'doy' y recibe 1 de 'recibo' (recursos 1..5).
// La tasa sale sola segun sus puertos: 4:1 sin puerto, 3:1 con un puerto generico,
// 2:1 con el puerto de ese recurso (ver puertos.h).
ResultadoAccion accionComerciarBanco(uint8_t doy, uint8_t recibo);

// Cuantas cartas de 'recurso' le pide el banco al jugador del turno (4, 3 o 2).
// Para que el menu muestre "Madera 2:1", etc.
uint8_t tasaDelTurno(uint8_t recurso);

// Intercambio con otro jugador. ofrezco[r] / pido[r] = cuantas cartas de cada recurso
// (indice 1..5 como en recursos[]; el 0 se ignora). Si esperarRespuesta es true, el
// otro jugador acepta con SU boton de confirmar o rechaza con el de cancelar (bloqueante);
// si es false, el menu ya pregunto y se hace directo.
ResultadoAccion accionIntercambiar(int8_t otroJugador,
                                   const uint8_t ofrezco[NUM_TIPOS_RECURSO],
                                   const uint8_t pido[NUM_TIPOS_RECURSO],
                                   bool esperarRespuesta = true);

#endif
