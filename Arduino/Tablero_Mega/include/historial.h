#ifndef HISTORIAL_H
#define HISTORIAL_H

// ============================================================================
// *** HOY ESTA APAGADO ***: las llamadas en juego.cpp, desarrollo.cpp y acciones.cpp
// estan comentadas con "//JSON ". Para volver a usarlo: en VS Code, Ctrl+Shift+H,
// buscar "//JSON " (con el espacio) y reemplazar por nada en esos 3 archivos.
//
// HISTORIAL - manda cada evento de la partida por el USB (Serial) como UNA linea
// de JSON, con los mismos nombres que el record HistorialEvento de la pagina web.
//
// Ejemplo de lo que sale:
//   {"Tipo":"Tirada_Dados","Jugador":"0","Resultado_Dados":8,"Puntos_Victoria":2}
//   {"Tipo":"Produccion_Recursos","Jugador":"1","Resultado_Dados":8,"Recursos_Recibidos":{"Wood":1},"Puntos_Victoria":2}
//
// Reglas para la pagina:
//   * Cada evento es una linea que empieza con '{'. Las demas lineas son mensajes
//     de depuracion del juego: se ignoran.
//   * "Jugador" y "Jugador_Objetivo" son el NUMERO del jugador como texto ("0".."3");
//     la pagina lo cambia por Nombre_Jugadores[numero].
//   * Los enums van como texto ("Settlement", "Wood", "Caballero"...).
//   * "Momento" no se manda (el Arduino no tiene reloj): lo pone la pagina al recibir.
//   * Mover_Ladron usa Id_Posicion_construccion para la casilla (0..18).
//   * Descarte_Por_Siete manda lo descartado en Recursos_Ofrecidos.
//   * Comercio: Recursos_Ofrecidos = lo que entrega el jugador del turno,
//               Recursos_Recibidos = lo que recibe.
//   * Puntos_Victoria va en todos los eventos: los puntos del "Jugador" despues del evento.
//
// Depende de: jugador.h y mapa.h.
// ============================================================================
#include <Arduino.h>
#include "jugador.h"
#include "mapa.h"

// 0 = no manda nada (por ejemplo, para jugar sin la pagina)
#ifndef HISTORIAL_ACTIVO
#define HISTORIAL_ACTIVO 1
#endif

void histEstructura(int8_t jugador, uint8_t vertice, uint8_t tipoEdificio);   // ALDEA o CIUDAD
void histCarretera(int8_t jugador, uint8_t arista);
void histTiradaDados(int8_t jugador, uint8_t dado);
// dado = 0 para las cartas de la segunda aldea de la fase inicial
void histProduccion(int8_t jugador, const uint8_t recibidos[NUM_TIPOS_RECURSO], uint8_t dado);
void histFinTurno(int8_t jugador);
void histComercioBanca(int8_t jugador, uint8_t doy, uint8_t cantidad, uint8_t recibo);
void histComercioJugadores(int8_t jugador, int8_t otro,
                           const uint8_t entrega[NUM_TIPOS_RECURSO],
                           const uint8_t recibe[NUM_TIPOS_RECURSO]);
void histMoverLadron(int8_t jugador, uint8_t casilla);
void histRobo(int8_t jugador, int8_t victima, uint8_t recurso);
void histDescarte(int8_t jugador, const uint8_t descartados[NUM_TIPOS_RECURSO]);
void histCompraCarta(int8_t jugador, uint8_t tipoCarta);
// recibidos: lo que le dio la carta (monopolio, invento); nullptr si no da cartas
void histJugarCarta(int8_t jugador, uint8_t tipoCarta, const uint8_t recibidos[NUM_TIPOS_RECURSO] = nullptr);
void histGranRuta(int8_t jugador);
void histEjercito(int8_t jugador);
void histVictoria(int8_t jugador);

#endif
