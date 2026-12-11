// En Parametros_Iniciales.cs
using CATAN_WebAssembly.Pages.Partida.Panel_Tablero;
using System.Text.Json.Serialization;

namespace CATAN_WebAssembly.Pages.Partida
{
    public enum Asignacion_Numeros_Catan { Modo_Clasico, Modo_Random, Modo_Insano }

    public record CeldaSerial(
        int Id,
        [property: JsonConverter(typeof(JsonStringEnumConverter))] Resource_Cell Recurso,
        int? Numero
    );

    public class Parametros_Iniciales
    {
        public const int CantidadJugadores = 4;
        public Asignacion_Numeros_Catan Asignacion_Numeros { get; set; } = Asignacion_Numeros_Catan.Modo_Clasico;
        public int Seed { get; set; } = 543456789;

        private List<string> _nombreJugadores = Enumerable.Repeat("", CantidadJugadores).ToList();

        public List<string> Nombre_Jugadores
        {
            get => _nombreJugadores;
            set => _nombreJugadores = Enumerable.Range(0, CantidadJugadores)
                .Select(i => value is not null && i < value.Count ? (value[i] ?? "") : "")
                .ToList();
        }

        // Lista lista para serializar hacia el Arduino
        public List<CeldaSerial> Celdas { get; set; } = new();
    }
}