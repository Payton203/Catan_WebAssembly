using System.Text.Json;
using System.Text.Json.Serialization;
using CATAN_WebAssembly.Pages.Partida;   // CAMBIO (tablero): Jugador_Class

namespace CATAN_WebAssembly.Services
{
    public class ArduinoReceptor
    {
        private static readonly JsonSerializerOptions _opciones = new()
        {
            PropertyNameCaseInsensitive = true,
            Converters = { new JsonStringEnumConverter() }
        };

        public ArduinoReceptor(ArduinoSerialService serial, PartidaService partida, HistorialService historial,
                               CatanBoardState tablero, Jugador_Class jugadores)   // CAMBIO (tablero)
        {
            // CAMBIO (tablero): el ultimo evento mostrado es la ULTIMA produccion de recursos de una
            // tirada (el que sigue en el historial ya no es Produccion_Recursos, o no hay mas):
            // ahi el tablero deja de hacer titilar las casillas del numero que salio.
            bool TerminaProduccion(List<HistorialEvento> mostrados)
            {
                if (mostrados.Count == 0 || mostrados[^1].Tipo != TipoEvento.Produccion_Recursos) return false;
                int siguiente = mostrados.Count;
                return siguiente >= historial.Historial.Count
                       || historial.Historial[siguiente].Tipo != TipoEvento.Produccion_Recursos;
            }

            serial.OnMessageReceived += json =>
            {
                HistorialEvento? evento;
                try { evento = JsonSerializer.Deserialize<HistorialEvento>(json, _opciones); }
                catch (JsonException) { return; } // no es un evento (ej. la seed del lobby): se ignora

                if (evento is not null && partida.Aplicar(evento))
                    historial.AgregarEvento(evento);
            };
            historial.OnEventoMostrado += async e =>
            {
                if (!serial.IsConnected) return;
                // CAMBIO (tablero): al mostrar el primer evento del Replay (o si el Arduino
                // todavia no lo tiene), primero se le manda el tablero
                bool esPrimero = historial.Historial_Mostrar.Count == 1;
                bool finProduccion = TerminaProduccion(historial.Historial_Mostrar);
                try
                {
                    await serial.EnSecuenciaAsync(async () =>
                    {
                        if (!serial.TableroEnviado || esPrimero)
                            await serial.EnviarTableroAsync(tablero, jugadores);
                        await serial.SendJsonAsync(e);
                        if (finProduccion) await serial.EnviarFinProduccionAsync();
                    });
                }
                catch (Exception) { /* puerto caído: la pantalla sigue sin el Arduino */ }
            };
            // CAMBIO (tablero): al ir para atras o saltar a un evento, el tablero fisico tambien.
            // Se copian ahora los eventos que estan aplicados (la lista y 'aplicado' pueden
            // cambiar mientras se espera el turno para mandar).
            historial.OnHistorialReconstruido += async eventos =>
            {
                if (!serial.IsConnected) return;
                var aplicados = eventos.Where(ev => ev.aplicado).ToList();
                bool finProduccion = TerminaProduccion(eventos);
                int generacion = serial.NuevaReconstruccion();
                try
                {
                    await serial.EnSecuenciaAsync(async () =>
                    {
                        if (!serial.EsVigente(generacion)) return;   // ya se pidio otra mas nueva
                        if (!serial.TableroEnviado) await serial.EnviarTableroAsync(tablero, jugadores);
                        await serial.ReconstruirTableroAsync(aplicados, generacion);
                        if (finProduccion && serial.EsVigente(generacion)) await serial.EnviarFinProduccionAsync();
                    });
                }
                catch (Exception) { /* puerto caído */ }
            };
        }

    }
}
