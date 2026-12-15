# Arduino del tablero

Dos programas de PlatformIO:

| Carpeta | Placa | Qué hace |
|---|---|---|
| `Tablero_Mega` | Arduino Mega 2560 | Recibe la partida de la página por USB (una línea de JSON por mensaje) y la muestra en las tiras de LEDs, los 19 números (MAX7219) y la pantalla 240x128. Es el **maestro** del I2C. |
| `Pantalla_UNO` | Arduino UNO | **Paso 6.** Maneja la pantalla 240x128 (T6963) y muestra el cartel `REPLAY` en letra grande. Es **esclavo** I2C en la dirección `0x08`: recibe `[renglón][texto]` y usa solo el renglón 0. |
| `Pantalla_UNO_renglones` | Arduino UNO | **Paso 5**, alternativa: muestra 8 renglones con los datos de la partida. Para usarla, en el Mega poné `PANTALLA_LCD_PASO 5` en `pantalla_lcd.h`. |

El cableado completo está en `mapa_conexiones.png`.

## Conexiones del Mega

| Pin | Conexión |
|---|---|
| 13 | DI de la tira de casillas (207 LEDs, GRB) |
| 12 | DI de la tira de caminos (72 LEDs, RGB) |
| 8 / 9 / 10 | DIN / CLK / CS de la cadena de 5 MAX7219 |
| 20 (SDA) / 21 (SCL) | A4 / A5 del UNO de la pantalla, más GND común |
| USB | La PC con la página (115200 baudios) |

Los MAX7219 estaban antes en los pines 20, 21 y 22. Se movieron a 8, 9 y 10 porque el 20 y el 21 son el I2C del Mega.

## Pantalla

Con el UNO del **paso 6** (el que viene por defecto, `PANTALLA_LCD_PASO 6`), la pantalla muestra `REPLAY` mientras la página está en modo Replay y queda en blanco si no. La página avisa el modo con `{"Tipo":"Modo","Replay":true}` al iniciar la partida (y en el mensaje `Tablero`), y lo apaga al desconectar. Desde el monitor serie, escribir `r` lo prende y lo apaga.

Con el UNO del **paso 5** (`PANTALLA_LCD_PASO 5`), se muestran 8 renglones:

0. `CATAN   Turno N`
1. a 4. Los jugadores, con `>` adelante del que hizo el último evento.
5. El último evento (por ejemplo `Affre: construye camino`).
6. `Dados: 3+5=8   Ladron: 12` (el ladrón con el Id de celda de la página).
7. El comentario del evento, sin tildes (la fuente del UNO es ASCII) y recortado a 31 letras.

El Mega actualiza la pantalla **antes** de contestar `OK`: así la página no manda el siguiente mensaje mientras se usa el I2C y no se pierden datos del USB. Además reenvía el renglón 0 cada 1 s, para que la pantalla se recupere sola si el UNO se reinicia. Si el UNO no contesta, se vuelve a probar con el siguiente mensaje de la página y, cuando contesta, se reenvían todos los renglones.

## Mensajes que entiende el Mega

Están detallados en `Tablero_Mega/include/receptor.h`. En resumen:

- `Parametros_Iniciales` del Lobby: los nombres y las 19 `Celdas` (`{"Id","Recurso","Numero"}`), con las que arma el tablero.
- `Tablero`, `Reiniciar`, `Generar`, `Modo` y `Fin_Produccion`.
- Los eventos del historial (`HistorialEvento`).

Con `Tirada_Dados` titilan los LEDs de las casillas del número que salió (menos la del ladrón, que no produce). Siguen titilando mientras llegan los `Produccion_Recursos` y paran con `Fin_Produccion`, que la página manda después de la última producción, o con cualquier otro evento.

A cada mensaje contesta `OK` o `ERROR <motivo>`. Mientras titilan las casillas, el Mega repinta la tira cada 0,4 s y en ese momento (unos 6 ms) no escucha el USB. Si un mensaje se pierde por eso, el Mega contesta `ERROR JSON invalido` o no contesta, y la página lo manda una vez más. Al arrancar arma un tablero al azar (con la animación de abajo) y manda `LISTO`.

## Animación al generar un tablero

Cuando se genera un tablero (al arrancar, con `Generar` o `g`, con `Parametros_Iniciales` que trae las 19 `Celdas` y con `Tablero` que trae `"Animar":true`), las casillas se van prendiendo en espiral, una cada 300 ms, desde la casilla 0 del Mega (arriba a la izquierda) hasta la 18 (la del medio). Las que ya están prendidas cambian de color y de número al azar cada 100 ms. Al llegar al centro siguen así 1 s, después el tablero titila 3 veces (250 ms apagado y 250 ms prendido) y queda el tablero generado. Dura unos 8 s y el `OK` (o el `LISTO`) sale al terminar; la página espera esos mensajes hasta 15 s. Los tiempos están en `include/receptor.h` (`ANIM_...`) y con `ANIMAR_GENERACION 0` se saca la animación. Los intercambios de casillas y los tableros del Replay no se animan.
