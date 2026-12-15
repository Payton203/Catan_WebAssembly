# CATAN_WebAssembly

Página web (Blazor WebAssembly) del Catan electrónico, y en la carpeta `Arduino/` los programas del tablero físico (Arduino Mega y Arduino UNO de la pantalla). Ver `Arduino/README.md`.

## Rama desarrollo_claude: último cambio

**Commit 233d644 (15/12/2026): animación en espiral al generar el tablero.**

Cuando se genera un tablero, el tablero físico hace una animación antes de mostrarlo:

- **Espiral:** las casillas se van prendiendo una cada 300 ms, desde la casilla 0 del Mega (arriba a la izquierda) hasta la 18 (la del medio).
- **Colores y números al azar:** las casillas ya prendidas cambian cada 100 ms de color (LEDs) y de número (7 segmentos, del 2 al 12).
- **Final:** al llegar al centro sigue 1 s así, después el tablero titila 3 veces (250 ms apagado, 250 ms prendido) y queda el tablero generado.
- **Cuándo pasa:** al prender el Arduino, con `Generar` (o `g` desde el monitor serie), con `Parametros_Iniciales` que trae las 19 `Celdas` (al iniciar una partida) y con `Tablero` que trae `"Animar":true` (al iniciar la partida de ejemplo). Los intercambios de casillas y los tableros del Replay no se animan.
- **Tiempos:** dura unos 8 s. El Arduino contesta `OK` (o manda `LISTO`, al arrancar) cuando termina; la página espera esos mensajes hasta 15 s. Durante la animación no se usa el USB, así que no se pierde nada: la página espera la respuesta antes de mandar lo siguiente.
- **Página:** al iniciar la partida ya no se espera a que termine la animación para pasar a la pantalla de la partida; el mensaje va en la cola de envíos (`EnSecuenciaAsync`), así lo que se mande después llega en orden.
- Los tiempos se cambian en `Arduino/Tablero_Mega/include/receptor.h` (`ANIM_PASO_MS`, `ANIM_CUADRO_MS`, `ANIM_ESPERA_MS`, `ANIM_TITILEOS`, `ANIM_TITILEO_MS`) y con `ANIMAR_GENERACION 0` se saca la animación.

Archivos que cambiaron:

| Archivo | Cambio |
| --- | --- |
| `Arduino/Tablero_Mega/src/receptor.cpp` | `animarGeneracion()` (y `cuadroAlAzar`, `animarHasta`); se llama en `generarTableroAlAzar`, en `Parametros_Iniciales` con `Celdas` y en `Tablero` con `Animar` |
| `Arduino/Tablero_Mega/include/receptor.h` | Constantes `ANIMAR_GENERACION` y `ANIM_*`; campo `Animar` del mensaje `Tablero` |
| `Arduino/Tablero_Mega/src/leds.cpp`, `include/leds.h` | `apagarCasillas`, `pintarCasillaColor`, `mostrarCasillas`, `colorAlAzar` |
| `Arduino/Tablero_Mega/src/pantallas.cpp`, `include/pantallas.h` | `escribirNumeroCasilla` (cualquier número en el 7 segmentos de una casilla) |
| `Arduino/README.md` | Sección "Animación al generar un tablero" |
| `CATAN_WebAssembly/Services/ArduinoSerialService.cs` | `SendJsonAsync(mensaje, esperaMs)`; `EnviarTableroAsync(..., animar)`; `EsperaAnimacionMs = 15000`; espera de `LISTO` de 5 a 15 s |
| `CATAN_WebAssembly/Pages/Lobby.razor` | `IniciarPartida` manda `Parametros_Iniciales` (o el tablero del ejemplo, animado) y el `Modo` en la cola de envíos, esperando hasta 15 s |

Los cambios anteriores de esta rama están en `Cambios anteriores de esta rama.txt`. Todos los cambios hechos sobre archivos que ya existían están marcados en el código con `// CAMBIO (tablero)`.
