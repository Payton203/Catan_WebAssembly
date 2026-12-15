#ifndef RECEPTOR_H
#define RECEPTOR_H

// ============================================================================
// RECEPTOR - "modo pantalla": la pagina web maneja la partida y el tablero solo
// muestra lo que le mandan por USB. Cada mensaje es UNA linea de JSON.
//
// Al arrancar, el Arduino manda la linea "LISTO". Despues de cada mensaje contesta
// UNA linea: "OK" o "ERROR <motivo>". La pagina tiene que esperar esa respuesta
// antes de mandar el siguiente mensaje (mientras actualiza los LEDs, el Mega no
// escucha el USB y podria perder datos).
//
// MENSAJES QUE ENTIENDE
//
// 1) Tablero (al empezar la partida, o al cargar una):
//    {"Tipo":"Tablero",
//     "Jugadores":["Affre","Gimenez","Monteagudo","Macheta"],      (opcional)
//     "Colores":["#00FF00","#FFA500","#FF0000","#FF00FF"],        (opcional)
//     "Casillas":["Wood","Desert","Sheep", ... 19, en el orden de los Id de la pagina (1..19)],
//     "Numeros":[8,0,5, ... 19, el desierto con 0 o null],
//     "Ladron":2}            (opcional: Id de la celda 1..19; 0 = sin ladron; si falta, el desierto)
//    Recursos: Wood, Brick, Sheep, Wheat, Rock, Desert (o el numero del enum ResourceType).
//    Apaga todos los caminos.
//
// 2) Reiniciar (antes de volver a mandar el historial, por ejemplo al ir para atras):
//    {"Tipo":"Reiniciar"}
//    Apaga los caminos, devuelve el ladron a su casilla inicial y apaga el dado.
//    El tablero (recursos, numeros, nombres) queda igual.
//
// 2a) Modo (la pagina avisa si esta en modo Replay; con la pantalla del paso 6 se muestra
//     el cartel "REPLAY"):   {"Tipo":"Modo","Replay":true}   -> OK
//     "Tablero" y Parametros_Iniciales tambien pueden traer "Replay":true/false.
//     Desde el monitor serie, escribir solo  r  lo prende/apaga.
//
// 2d) "Tablero" con "Animar":true hace la animacion de generacion antes de mostrarlo
//     (ver ANIMAR_GENERACION). Tambien la hacen "Generar" y Parametros_Iniciales con Celdas.
//
// 2c) Fin_Produccion:   {"Tipo":"Fin_Produccion"}   -> OK
//     Con "Tirada_Dados" empiezan a titilar las casillas del numero que salio (menos la del
//     ladron). Siguen titilando con los "Produccion_Recursos" y paran con este mensaje (la
//     pagina lo manda despues de la ultima produccion) o con cualquier otro evento o tablero.
//
// 2b) Generar (tablero al azar armado por el Arduino, sin la pagina):
//    {"Tipo":"Generar"}     o, desde el monitor serie, escribir solo:  generar   (o  g)
//    Mezcla los recursos, pone las fichas en espiral y el ladron en el desierto.
//    Apaga los caminos. Si despues llega un "Tablero" de la pagina, manda ese.
//
// 3) Los eventos del historial (HistorialEvento), tal cual los arma la pagina:
//    Construccion_Carretera : prende el camino Id_Posicion_pieza (0..71) con el color del Jugador
//    Mover_Ladron           : el ladron pasa a la celda Id_Posicion_pieza (Id de la pagina, 1..19)
//    Tirada_Dados           : hoy no se ve (sin display del dado, ver USAR_DISPLAY_DADO en pantallas.h)
//    Victoria               : las casillas titilan con el color del Jugador
//    Los demas eventos se aceptan (contesta OK) pero no cambian nada en el tablero.
//    "Jugador" es el NOMBRE (como en la pagina); tambien acepta el numero "0".."3".
//    Hasta que llega un "Tablero" se usan los nombres de NOMBRES_POR_DEFECTO (receptor.cpp).
//    "Tipo" puede venir como texto ("Construccion_Carretera") o como numero del enum
//    (asi lo manda JsonSerializer.Serialize sin opciones).
//    Los campos pueden venir con la primera letra en mayuscula o en minuscula (camelCase).
//
// 4) Parametros_Iniciales (lo manda el Lobby al iniciar la partida, sin "Tipo"):
//    {"Asignacion_Numeros":"Modo_Clasico","Seed":543456789,"Nombre_Jugadores":["Affre",...],
//     "Celdas":[{"Id":1,"Recurso":"Wood","Numero":5}, ... 19 celdas; el desierto sin "Numero"]}
//    Se usan los nombres (los vacios = jugador que no juega) y, si vienen las 19 Celdas,
//    se arma ese tablero (ladron en el desierto, caminos apagados). Contesta OK.
//
// PANTALLA LCD (pantalla_lcd.h): despues de cada mensaje, y ANTES de contestar OK,
// se actualizan los renglones que cambiaron: titulo y turno, los 4 jugadores (">" el del
// ultimo evento), el ultimo evento, dados y ladron, y el comentario del evento.
//
// NUMERACION
//    Casillas: la pagina usa Id 1..19 fila por fila; el tablero fisico esta cableado en
//      espiral (0 = primera de la fila de arriba, sentido horario, 18 = centro). La traduccion
//      esta en ESPIRAL_DE_ID_WEB (receptor.cpp). La casilla k de la espiral usa el grupo k
//      de LEDs de la tira y la ventana k de los displays.
//    Caminos: el Id de la pagina; LED_DE_ARISTA (leds.h) dice que LED tiene cada uno.
//
// Requiere la libreria ArduinoJson 7 (platformio.ini: bblanchon/ArduinoJson@^7.2.0).
// ============================================================================
#include <Arduino.h>
#include "mapa.h"
#include "jugador.h"
#include "leds.h"
#include "pantallas.h"
#include "pantalla_lcd.h"

#define LARGO_MAX_LINEA      1024    // bytes de la linea mas larga (Parametros_Iniciales con las 19 Celdas ~850)
#define PARPADEO_LADRON_MS   500     // el numero de la casilla del ladron titila con este periodo
#define REFRESCO_PANTALLAS_MS 5000   // cada cuanto se reconfiguran los MAX7219 y se reescriben los numeros
#define PRIMER_REFRESCO_MS    2000   // el primero, a los 2 s de arrancar
#define LINEA_ABANDONADA_MS   500    // linea sin terminar y sin bytes nuevos: se descarta
#define PARPADEO_DADOS_MS     400    // las casillas del numero de los dados titilan con este periodo
#define SILENCIO_USB_MS       100    // sin titilar hasta 100 ms despues del ultimo byte del USB

// Animacion cuando se genera un tablero (al arrancar, "Generar", Parametros_Iniciales con Celdas
// y "Tablero" con "Animar":true). Las casillas se van prendiendo en espiral, desde la 0 (arriba a
// la izquierda) hasta la 18 (el centro), con colores y numeros al azar que cambian; despues de
// ANIM_ESPERA_MS el tablero titila ANIM_TITILEOS veces y queda el tablero generado.
// Dura unos 8 s: la pagina espera el OK de esos mensajes hasta 15 s.
#define ANIMAR_GENERACION     1      // 0 = sin animacion
#define ANIM_PASO_MS          300    // cada cuanto se prende la casilla siguiente
#define ANIM_CUADRO_MS        100    // cada cuanto cambian los colores y numeros al azar
#define ANIM_ESPERA_MS        1000   // al llegar al centro, antes de titilar
#define ANIM_TITILEOS         3
#define ANIM_TITILEO_MS       250    // apagado y prendido de cada titileo

void inicializarReceptor();   // en setup(), despues de inicializar LEDs y pantallas
void actualizarReceptor();    // en loop(): lee el USB y hace titilar el ladron

// Procesa una linea completa (sin el '\n') y devuelve si salio bien.
// La usa actualizarReceptor(); es publica para poder probarla.
bool procesarLinea(char *linea);

// Arma y muestra un tablero al azar (lo usa main.cpp al arrancar, ver GENERAR_AL_ARRANCAR).
// Necesita randomSeed() hecho antes.
void generarTableroAlAzar();

#endif
