# CATAN_WebAssembly

Página web (Blazor WebAssembly) del Catan electrónico, y en la carpeta `Arduino/` los programas del tablero físico (Arduino Mega y Arduino UNO de la pantalla). Ver `Arduino/README.md`.

## Rama desarrollo_claude: último cambio

**Commit afd475b (15/12/2026): intercambiar casillas antes del primer evento.**

Desde la página se pueden intercambiar dos casillas del tablero, y el cambio se ve también en el tablero físico.

- **Cómo se usa:** click en una casilla (queda resaltada) y después click en otra distinta: las dos se intercambian. Un segundo click en la misma casilla cancela.
- **Qué se intercambia:** el recurso, el número, el color de fondo y el ladrón (si estaba en el desierto, se va con el desierto). El `Id` de cada casilla no cambia: cada posición del tablero conserva su Id y solo cambia su contenido.
- **Cuándo se puede:** solo si no es la partida de ejemplo y todavía no hay ningún evento en el historial (`Historial` y `Historial_Mostrar` vacíos). Desde el primer evento, el click hace lo mismo que antes.
- **Tablero físico:** después de cada intercambio, si el Arduino está conectado, se le manda el tablero completo (mensaje `Tablero`).
- **Parámetros iniciales:** `Parametros_Iniciales.Celdas` se actualiza con el tablero nuevo.
- Mientras se puede intercambiar, el click ya no alterna el ladrón en la casilla (era una función de prueba); desde el primer evento vuelve a funcionar como antes.

Archivos que cambiaron:

| Archivo | Cambio |
| --- | --- |
| `CATAN_WebAssembly/Pages/Partida/Layout_Partida.razor` | `HandleCellClick` pasa a ser `async Task`; métodos nuevos `PuedeIntercambiarCasillas` y `ElegirParaIntercambiar`; `@ref="_hexGrid"` en el `HexGrid` |
| `CATAN_WebAssembly/Pages/Partida/Panel_Tablero/HexGrid.razor` | Método público `LimpiarSeleccion()` para sacar el resaltado después de intercambiar |

Los cambios anteriores de esta rama están en `Cambios anteriores de esta rama.txt`. Todos los cambios hechos sobre archivos que ya existían están marcados en el código con `// CAMBIO (tablero)`.
