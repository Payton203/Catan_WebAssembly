#ifndef JUGADOR_H
#define JUGADOR_H

// ============================================================================
// JUGADOR - archivo base. NO incluye ningun otro archivo del proyecto, asi que
// cualquiera (mapa, juego, entrada, main) puede incluirlo sin referencias
// circulares.
// ============================================================================
#include <stdint.h>

#define MAX_JUGADORES 4

// Los recursos se indexan con el enum TipoRecurso de mapa.h:
//   0 = DESIERTO (no se usa), 1 = MADERA, 2 = LADRILLO, 3 = TRIGO, 4 = OVEJA, 5 = MINERAL
#define NUM_TIPOS_RECURSO 6

// Limites de estructuras que cada jugador puede tener A LA VEZ en el tablero.
// Cuando una aldea se mejora a ciudad, la aldea libera su lugar.
#define MAX_ALDEAS   5
#define MAX_CIUDADES 4    // valor del Catan estandar, cambialo si queres
#define MAX_PUENTES  15   // valor del Catan estandar, cambialo si queres

// Cartas de desarrollo (mazo estandar de 25: 14 + 5 + 2 + 2 + 2)
enum TipoCarta : uint8_t {
    CARTA_CABALLERO,        // 14: mueve el ladron y suma al ejercito
    CARTA_PUNTO_VICTORIA,   //  5: 1 punto, queda oculta (no se "juega")
    CARTA_CARRETERAS,       //  2: dos puentes gratis
    CARTA_ABUNDANCIA,       //  2: 2 recursos a eleccion del banco
    CARTA_MONOPOLIO         //  2: todas las cartas de un recurso de los demas
};
#define NUM_TIPOS_CARTA 5

// Costos (mismo orden que recursos[]: desierto, madera, ladrillo, trigo, oveja, mineral)
const uint8_t COSTO_PUENTE[NUM_TIPOS_RECURSO]     = {0, 1, 1, 0, 0, 0};   // madera + ladrillo
const uint8_t COSTO_ALDEA[NUM_TIPOS_RECURSO]      = {0, 1, 1, 1, 1, 0};   // madera + ladrillo + trigo + oveja
const uint8_t COSTO_CIUDAD[NUM_TIPOS_RECURSO]     = {0, 0, 0, 2, 0, 3};   // 2 trigo + 3 mineral
const uint8_t COSTO_DESARROLLO[NUM_TIPOS_RECURSO] = {0, 0, 0, 1, 1, 1};   // trigo + oveja + mineral

// Cartas que tiene que descartar con un 7 quien tenga MAS de esta cantidad (descarta la mitad)
#define LIMITE_MANO_SIETE 7

// Reglas de puntos
#define PUNTOS_PARA_GANAR        10
#define CABALLEROS_PARA_EJERCITO 3   // minimo de caballeros jugados para el "Ejercito mas grande"
#define RUTA_MINIMA              5   // minimo de puentes seguidos para la "Ruta mas larga"

// De que esta compuesto un jugador:
struct Jugador {
    uint8_t recursos[NUM_TIPOS_RECURSO];  // cartas en mano, por tipo (sin limite de cartas)
    uint8_t aldeas;                       // aldeas que tiene ahora en el tablero
    uint8_t ciudades;                     // ciudades que tiene ahora en el tablero
    uint8_t puentes;                      // puentes que tiene ahora en el tablero
    uint8_t cartas[NUM_TIPOS_CARTA];      // cartas de desarrollo que YA puede usar (incluye las de punto de victoria)
    uint8_t cartasNuevas[NUM_TIPOS_CARTA];// compradas este turno: se pasan a 'cartas' al terminar el turno
    uint8_t caballerosJugados;            // caballeros que ya uso (para el Ejercito mas grande)
};

// Los jugadores se identifican por su indice: 0 .. MAX_JUGADORES-1.
// En vertices[v].jugador, aristas[e].jugador y en el turno se usa ese mismo indice.
extern Jugador jugadores[MAX_JUGADORES];

// Quien tiene hoy los premios de 2 puntos (-1 = nadie) y con cuanto.
extern int8_t  duenoEjercito;        // Ejercito mas grande
extern int8_t  duenoRuta;            // Ruta mas larga
extern uint8_t longitudRuta;         // longitud de la ruta del dueno actual

void     inicializarJugadores();                 // deja todo en cero (jugadores y premios)
uint16_t totalRecursos(int8_t jugador);          // cantidad de cartas de recurso en mano
uint16_t totalCartasDesarrollo(int8_t jugador);  // cartas de desarrollo (usables + nuevas)

bool     tieneRecursos(int8_t jugador, const uint8_t costo[NUM_TIPOS_RECURSO]);  // le alcanza?
void     pagarRecursos(int8_t jugador, const uint8_t costo[NUM_TIPOS_RECURSO]);  // descuenta (revisar antes)

// Puntos de victoria: aldeas x1 + ciudades x2 + cartas de punto de victoria
// + 2 por Ejercito mas grande + 2 por Ruta mas larga.
uint8_t  puntosVictoria(int8_t jugador);
bool     haGanado(int8_t jugador);               // true con PUNTOS_PARA_GANAR o mas

// Para el Ejercito mas grande: llamar despues de sumar un caballero jugado.
void     actualizarEjercito(int8_t jugador);
// Ruta mas larga: recibe la ruta de cada jugador (la calcula rutaMasLarga() de mapa.h)
// y decide quien tiene el premio. No llamarla a mano: lo hace actualizarRutaMasLarga()
// de juego.h cada vez que se construye un puente o una aldea.
//  - El dueno la conserva mientras tenga RUTA_MINIMA o mas y nadie lo supere.
//  - Si alguien lo supera, se la lleva. Si el dueno pierde la ruta (se la corta una aldea
//    rival) y hay empate entre los demas, no la tiene nadie hasta que alguien desempate.
void     asignarRutaMasLarga(const uint8_t longitudes[MAX_JUGADORES]);

#endif
