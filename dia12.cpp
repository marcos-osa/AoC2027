// Advent of Code 2026 - Día 12: Unfathomable Workshop
// Técnicas PRA: Programación Dinámica bottom-up + Grafos ponderados (BFS y Dijkstra)
// Estructuras propias: Cola FIFO, MinHeap binario, GrafoPonderado (listas de adyacencia)
// y UInt128 portable para evitar desbordamientos en mapas de lado N^10.
//
// Complejidad (R = nº habitaciones, N = lado de cada habitación, K = expansiones + 1):
//   - Nivel base (BFS):       O(R * N^2)
//   - Cada nivel de PD (k):   O(R * V log V) con V = 4*N^2 y E = O(N^2) (3 Dijkstras/hab.)
//   - Comprobación del modelo: O(R * N^2) (un recorrido por habitación)
//   - Espacio:                O(R * N^2) para el esquema; la PD solo añade O(R) por nivel
//                             gracias al rolling array (prev / curr)
//
// Uso de IA: declarado en ../declaracion_uso_IA.txt (partes, prompts y verificación).
//
// Compilación: g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic dia12.cpp -o dia12
// Ejecución:   ./dia12 [ruta_input.txt] [num_expansiones]  (por defecto: input.txt 8)

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// Entero sin signo de 128 bits portable (ISO C++17, sin depender de __int128).
// Con N=19 y 8 expansiones, el nº total de celdas es 19^20 (~3.76e25) << 2^128 (~3.40e38).
struct UInt128 {
    uint64_t hi = 0;
    uint64_t lo = 0;

    static UInt128 infinito() { return {UINT64_MAX, UINT64_MAX}; }
    bool esInfinito() const { return hi == UINT64_MAX && lo == UINT64_MAX; }

    bool operator<(const UInt128& o) const {
        return hi != o.hi ? hi < o.hi : lo < o.lo;
    }
    bool operator>(const UInt128& o) const { return o < *this; }
    bool operator==(const UInt128& o) const { return hi == o.hi && lo == o.lo; }
    bool operator!=(const UInt128& o) const { return !(*this == o); }

    UInt128 operator+(const UInt128& o) const {
        uint64_t nuevaLo = lo + o.lo;
        uint64_t acarreo = (nuevaLo < lo) ? 1ULL : 0ULL;
        return {hi + o.hi + acarreo, nuevaLo};
    }

    // Conversión a base 10 mediante divisiones binarias sucesivas entre 10.
    std::string aString() const {
        if (hi == 0 && lo == 0) return "0";
        UInt128 tmp = *this;
        std::string res;
        while (tmp.hi != 0 || tmp.lo != 0) {
            uint64_t resto = 0;
            for (int bit = 127; bit >= 0; bit--) {
                resto <<= 1;
                uint64_t b = (bit >= 64) ? ((tmp.hi >> (bit - 64)) & 1ULL)
                                         : ((tmp.lo >> bit) & 1ULL);
                resto |= b;
                if (resto >= 10) {
                    resto -= 10;
                    if (bit >= 64) tmp.hi |= (1ULL << (bit - 64));
                    else           tmp.lo |= (1ULL << bit);
                } else {
                    if (bit >= 64) tmp.hi &= ~(1ULL << (bit - 64));
                    else           tmp.lo &= ~(1ULL << bit);
                }
            }
            res.push_back(static_cast<char>('0' + resto));
        }
        std::reverse(res.begin(), res.end());
        return res;
    }
};

// Cola FIFO propia para el BFS del nivel base (O(1) amortizado).
template <typename T>
class Cola {
    private:
        std::vector<T> datos;
        size_t frente = 0;

    public:
        bool empty() const { return frente >= datos.size(); }
        void push(const T& x) { datos.push_back(x); }
        T pop() { return datos[frente++]; }
};

// Montículo binario de mínimos propio para Dijkstra (O(log n) en push y pop).
template <typename T>
class MinHeap {
    private:
        std::vector<T> datos;

        void flotar(size_t i) {
            while (i > 0) {
                size_t padre = (i - 1) / 2;
                if (!(datos[i] < datos[padre])) break;
                std::swap(datos[i], datos[padre]);
                i = padre;
            }
        }

        void hundir(size_t i) {
            size_t n = datos.size();
            while (true) {
                size_t izq = 2 * i + 1;
                size_t der = 2 * i + 2;
                size_t menor = i;
                if (izq < n && datos[izq] < datos[menor]) menor = izq;
                if (der < n && datos[der] < datos[menor]) menor = der;
                if (menor == i) break;
                std::swap(datos[i], datos[menor]);
                i = menor;
            }
        }

    public:
        bool empty() const { return datos.empty(); }

        void push(const T& x) {
            datos.push_back(x);
            flotar(datos.size() - 1);
        }

        T pop() {
            T minimo = datos.front();
            datos.front() = datos.back();
            datos.pop_back();
            if (!datos.empty()) hundir(0);
            return minimo;
        }
};

// Grafo ponderado mediante listas de adyacencia y Dijkstra multi-origen.
class GrafoPonderado {
    private:
        struct Arista {
            int destino;
            UInt128 peso;
        };

        struct Estado {
            UInt128 dist;
            int nodo;
            bool operator<(const Estado& o) const {
                return dist != o.dist ? dist < o.dist : nodo < o.nodo;
            }
        };

        std::vector<std::vector<Arista>> adj;

    public:
        explicit GrafoPonderado(int numNodos) : adj(static_cast<size_t>(numNodos)) {}

        void agregarAristaNoDirigida(int u, int v, const UInt128& peso) {
            if (peso.esInfinito()) return;
            adj[static_cast<size_t>(u)].push_back({v, peso});
            adj[static_cast<size_t>(v)].push_back({u, peso});
        }

        // Etiqueta cada vértice con el número de su componente conexa (BFS, O(V + E)).
        std::vector<int> componentes() const {
            std::vector<int> comp(adj.size(), -1);
            int numComponentes = 0;
            for (size_t inicio = 0; inicio < adj.size(); inicio++) {
                if (comp[inicio] != -1) continue;
                Cola<int> cola;
                comp[inicio] = numComponentes;
                cola.push(static_cast<int>(inicio));
                while (!cola.empty()) {
                    int u = cola.pop();
                    for (const Arista& e : adj[static_cast<size_t>(u)]) {
                        int& c = comp[static_cast<size_t>(e.destino)];
                        if (c != -1) continue;
                        c = numComponentes;
                        cola.push(e.destino);
                    }
                }
                numComponentes++;
            }
            return comp;
        }

        // Ejecuta Dijkstra desde uno o varios nodos origen con peso inicial 0.
        std::vector<UInt128> dijkstra(const std::vector<int>& origenes) const {
            const int V = static_cast<int>(adj.size());
            std::vector<UInt128> dist(static_cast<size_t>(V), UInt128::infinito());
            MinHeap<Estado> pq;

            for (int s : origenes) {
                if (s >= 0 && s < V && dist[static_cast<size_t>(s)].esInfinito()) {
                    dist[static_cast<size_t>(s)] = {0, 0};
                    pq.push({{0, 0}, s});
                }
            }

            while (!pq.empty()) {
                Estado actual = pq.pop();
                if (actual.dist > dist[static_cast<size_t>(actual.nodo)]) continue;

                for (const Arista& e : adj[static_cast<size_t>(actual.nodo)]) {
                    UInt128 nueva = actual.dist + e.peso;
                    if (nueva < dist[static_cast<size_t>(e.destino)]) {
                        dist[static_cast<size_t>(e.destino)] = nueva;
                        pq.push({nueva, e.destino});
                    }
                }
            }
            return dist;
        }
};

enum Puerta { NORTE = 0, ESTE = 1, SUR = 2, OESTE = 3 };

struct Matriz4x4 {
    std::array<std::array<UInt128, 4>, 4> d{};

    Matriz4x4() {
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++)
                d[i][j] = (i == j) ? UInt128{0, 0} : UInt128::infinito();
    }
};

struct Habitacion {
    char nombre = '\0';
    std::vector<std::string> patronRecursivo;
    std::vector<std::string> mapaMundane;
};

struct ResultadoNivel {
    UInt128 centroACentro = UInt128::infinito();
    UInt128 bordes = UInt128::infinito();
};

class TallerSolver {
    private:
        std::vector<Habitacion> habitaciones;
        // Acceso directo O(1) por código ASCII (más eficiente que una tabla hash
        // dado que el dominio está acotado a un único carácter).
        std::array<int, 256> indicePorChar{};
        int dim = 0;
        int centro = 0;
        int idRaizT = -1;

        static std::string recortarDerecha(std::string s) {
            while (!s.empty() && (s.back() == '\r' || s.back() == ' ' || s.back() == '\t'))
                s.pop_back();
            return s;
        }

        static std::vector<std::string> leerLineasNoVacias(const std::string& ruta) {
            std::ifstream f(ruta);
            if (!f) throw std::runtime_error("No se puede abrir '" + ruta + "'.");
            std::vector<std::string> lineas;
            std::string s;
            while (std::getline(f, s)) {
                s = recortarDerecha(std::move(s));
                if (!s.empty()) lineas.push_back(std::move(s));
            }
            return lineas;
        }

        static char parsearCabecera(const std::string& linea) {
            const std::string prefijo = "Room \"";
            if (linea.rfind(prefijo, 0) != 0 || linea.size() < prefijo.size() + 3 ||
                linea[prefijo.size() + 1] != '"') {
                throw std::runtime_error("Cabecera de habitación inválida: '" + linea + "'");
            }
            return linea[prefijo.size()];
        }

        void validarEsquema() const {
            if (habitaciones.empty()) throw std::runtime_error("No se encontraron habitaciones.");
            if (idRaizT < 0) throw std::runtime_error("No se encontró la habitación raíz 'T'.");
            if (dim <= 0 || dim % 2 == 0)
                throw std::runtime_error("El lado de las habitaciones debe ser positivo e impar.");

            for (const Habitacion& h : habitaciones) {
                for (int r = 0; r < dim; r++) {
                    for (int c = 0; c < dim; c++) {
                        char ch = h.patronRecursivo[static_cast<size_t>(r)][static_cast<size_t>(c)];
                        if (indicePorChar[static_cast<unsigned char>(ch)] < 0) {
                            throw std::runtime_error(
                                std::string("Habitación no definida en patrón: '") + ch + "'");
                        }
                    }
                }
                // Verifica que las cuatro puertas estén centradas y sean únicas por borde.
                for (int i = 0; i < dim; i++) {
                    const char esp = (i == centro) ? '.' : '#';
                    if (h.mapaMundane[0][static_cast<size_t>(i)] != esp ||
                        h.mapaMundane[static_cast<size_t>(dim - 1)][static_cast<size_t>(i)] != esp ||
                        h.mapaMundane[static_cast<size_t>(i)][0] != esp ||
                        h.mapaMundane[static_cast<size_t>(i)][static_cast<size_t>(dim - 1)] != esp) {
                        throw std::runtime_error(
                            std::string("La habitación '") + h.nombre +
                            "' no cumple puerta única centrada en todos los bordes.");
                    }
                }
            }
        }

        static int idNodoGrid(int r, int c, int p, int lado) {
            return 4 * (r * lado + c) + p;
        }

        std::pair<int, int> coordPuertaBase(int p) const {
            switch (p) {
                case NORTE: return {0, centro};
                case ESTE:  return {centro, dim - 1};
                case SUR:   return {dim - 1, centro};
                case OESTE: return {centro, 0};
            }
            return {0, 0};
        }

        // Nivel base (k = 0): BFS sobre el laberinto mundane de cada habitación.
        std::vector<Matriz4x4> calcularNivelBase() const {
            std::vector<Matriz4x4> base(habitaciones.size());
            static constexpr int dr[4] = {-1, 0, 1, 0};
            static constexpr int dc[4] = {0, 1, 0, -1};

            for (size_t id = 0; id < habitaciones.size(); id++) {
                const auto& mapa = habitaciones[id].mapaMundane;
                // Solo hacen falta 3 BFS (NORTE, ESTE, SUR) por simetría del grafo no dirigido.
                for (int p = 0; p < 3; p++) {
                    auto [sr, sc] = coordPuertaBase(p);
                    std::vector<int> dist(static_cast<size_t>(dim * dim), -1);
                    Cola<int> q;
                    int origen = sr * dim + sc;
                    dist[static_cast<size_t>(origen)] = 0;
                    q.push(origen);

                    while (!q.empty()) {
                        int u = q.pop();
                        int r = u / dim;
                        int c = u % dim;
                        int du = dist[static_cast<size_t>(u)];
                        for (int k = 0; k < 4; k++) {
                            int nr = r + dr[k];
                            int nc = c + dc[k];
                            if (nr < 0 || nr >= dim || nc < 0 || nc >= dim) continue;
                            if (mapa[static_cast<size_t>(nr)][static_cast<size_t>(nc)] == '#') continue;
                            int v = nr * dim + nc;
                            if (dist[static_cast<size_t>(v)] == -1) {
                                dist[static_cast<size_t>(v)] = du + 1;
                                q.push(v);
                            }
                        }
                    }

                    for (int qP = p + 1; qP < 4; qP++) {
                        auto [tr, tc] = coordPuertaBase(qP);
                        int d = dist[static_cast<size_t>(tr * dim + tc)];
                        if (d >= 0) {
                            UInt128 val{0, static_cast<uint64_t>(d)};
                            base[id].d[p][qP] = val;
                            base[id].d[qP][p] = val;
                        }
                    }
                }
            }
            return base;
        }

        // Construye el grafo de nivel k a partir de los pesos precalculados en prev (nivel k-1).
        GrafoPonderado construirGrafoNivel(const Habitacion& h,
                                           const std::vector<Matriz4x4>& prev) const {
            GrafoPonderado g(4 * dim * dim);
            const UInt128 paso{0, 1};

            for (int r = 0; r < dim; r++) {
                for (int c = 0; c < dim; c++) {
                    char ch = h.patronRecursivo[static_cast<size_t>(r)][static_cast<size_t>(c)];
                    int sub = indicePorChar[static_cast<unsigned char>(ch)];
                    for (int p1 = 0; p1 < 3; p1++) {
                        for (int p2 = p1 + 1; p2 < 4; p2++) {
                            if (!prev[static_cast<size_t>(sub)].d[p1][p2].esInfinito()) {
                                g.agregarAristaNoDirigida(
                                    idNodoGrid(r, c, p1, dim),
                                    idNodoGrid(r, c, p2, dim),
                                    prev[static_cast<size_t>(sub)].d[p1][p2]);
                            }
                        }
                    }
                    if (c + 1 < dim) {
                        g.agregarAristaNoDirigida(
                            idNodoGrid(r, c, ESTE, dim),
                            idNodoGrid(r, c + 1, OESTE, dim), paso);
                    }
                    if (r + 1 < dim) {
                        g.agregarAristaNoDirigida(
                            idNodoGrid(r, c, SUR, dim),
                            idNodoGrid(r + 1, c, NORTE, dim), paso);
                    }
                }
            }
            return g;
        }

        int nodoExterior(int p) const {
            switch (p) {
                case NORTE: return idNodoGrid(0, centro, NORTE, dim);
                case ESTE:  return idNodoGrid(centro, dim - 1, ESTE, dim);
                case SUR:   return idNodoGrid(dim - 1, centro, SUR, dim);
                case OESTE: return idNodoGrid(centro, 0, OESTE, dim);
            }
            return 0;
        }

        const Habitacion& raiz() const { return habitaciones[static_cast<size_t>(idRaizT)]; }

        // Transición de la PD: matrices 4x4 del nivel k a partir de las del nivel k-1.
        std::vector<Matriz4x4> calcularNivelSiguiente(const std::vector<Matriz4x4>& prev) const {
            std::vector<Matriz4x4> curr(habitaciones.size());
            for (size_t id = 0; id < habitaciones.size(); id++) {
                GrafoPonderado g = construirGrafoNivel(habitaciones[id], prev);
                for (int p1 = 0; p1 < 3; p1++) {
                    std::vector<UInt128> dist = g.dijkstra({nodoExterior(p1)});
                    for (int p2 = p1 + 1; p2 < 4; p2++) {
                        const UInt128& d = dist[static_cast<size_t>(nodoExterior(p2))];
                        curr[id].d[p1][p2] = d;
                        curr[id].d[p2][p1] = d;
                    }
                }
            }
            return curr;
        }

        ResultadoNivel evaluarCruceRaiz(const GrafoPonderado& g) const {
            ResultadoNivel res;

            // Camino entre las puertas centrales OESTE y ESTE de T.
            auto distCentro = g.dijkstra({nodoExterior(OESTE)});
            res.centroACentro = distCentro[static_cast<size_t>(nodoExterior(ESTE))];

            // Camino mínimo entrando por cualquier puerta izquierda y saliendo por cualquiera derecha.
            std::vector<int> origenes;
            origenes.reserve(static_cast<size_t>(dim));
            for (int r = 0; r < dim; r++) origenes.push_back(idNodoGrid(r, 0, OESTE, dim));

            auto distBorde = g.dijkstra(origenes);
            for (int r = 0; r < dim; r++) {
                const UInt128& cand =
                    distBorde[static_cast<size_t>(idNodoGrid(r, dim - 1, ESTE, dim))];
                if (cand < res.bordes) res.bordes = cand;
            }
            return res;
        }

        // Las 4N puertas exteriores del nivel 1 (N por cada lado).
        std::vector<int> puertasExteriores() const {
            std::vector<int> puertas;
            puertas.reserve(static_cast<size_t>(4 * dim));
            for (int i = 0; i < dim; i++) {
                puertas.push_back(idNodoGrid(0, i, NORTE, dim));
                puertas.push_back(idNodoGrid(i, dim - 1, ESTE, dim));
                puertas.push_back(idNodoGrid(dim - 1, i, SUR, dim));
                puertas.push_back(idNodoGrid(i, 0, OESTE, dim));
            }
            return puertas;
        }

        bool puertasNoCentralesAisladas(const std::vector<int>& comp) const {
            const std::vector<int> puertas = puertasExteriores();
            std::vector<int> exterioresPorComp(comp.size(), 0);
            for (int v : puertas) exterioresPorComp[static_cast<size_t>(comp[static_cast<size_t>(v)])]++;

            for (int v : puertas) {
                bool esCentral = false;
                for (int p = 0; p < 4; p++) esCentral = esCentral || v == nodoExterior(p);
                int c = comp[static_cast<size_t>(v)];
                if (!esCentral && exterioresPorComp[static_cast<size_t>(c)] > 1) return false;
            }
            return true;
        }

        bool mismaConectividad(const std::vector<int>& comp, const Matriz4x4& base) const {
            for (int p1 = 0; p1 < 3; p1++) {
                for (int p2 = p1 + 1; p2 < 4; p2++) {
                    bool conectadas = comp[static_cast<size_t>(nodoExterior(p1))] ==
                                      comp[static_cast<size_t>(nodoExterior(p2))];
                    if (conectadas == base.d[p1][p2].esInfinito()) return false;
                }
            }
            return true;
        }

    public:
        TallerSolver() { indicePorChar.fill(-1); }

        void cargarEsquema(const std::string& ruta) {
            std::vector<std::string> lineas = leerLineasNoVacias(ruta);
            size_t i = 0;
            while (i < lineas.size()) {
                Habitacion h;
                h.nombre = parsearCabecera(lineas[i++]);
                if (i >= lineas.size())
                    throw std::runtime_error("Faltan diagramas tras cabecera de '" +
                                             std::string(1, h.nombre) + "'");

                int n = static_cast<int>(lineas[i].size());
                if (dim == 0) {
                    dim = n;
                    centro = dim / 2;
                } else if (n != dim) {
                    throw std::runtime_error("Todas las habitaciones deben tener el mismo tamaño.");
                }

                if (i + static_cast<size_t>(2 * dim) > lineas.size())
                    throw std::runtime_error("Diagramas incompletos en habitación '" +
                                             std::string(1, h.nombre) + "'");

                h.patronRecursivo.reserve(static_cast<size_t>(dim));
                for (int r = 0; r < dim; r++, i++) {
                    if (static_cast<int>(lineas[i].size()) != dim)
                        throw std::runtime_error("Fila con longitud incorrecta en patrón recursivo.");
                    h.patronRecursivo.push_back(std::move(lineas[i]));
                }

                h.mapaMundane.reserve(static_cast<size_t>(dim));
                for (int r = 0; r < dim; r++, i++) {
                    if (static_cast<int>(lineas[i].size()) != dim)
                        throw std::runtime_error("Fila con longitud incorrecta en mapa mundane.");
                    h.mapaMundane.push_back(std::move(lineas[i]));
                }

                int idx = static_cast<int>(habitaciones.size());
                if (indicePorChar[static_cast<unsigned char>(h.nombre)] >= 0)
                    throw std::runtime_error(std::string("Habitación duplicada: '") + h.nombre + "'");
                indicePorChar[static_cast<unsigned char>(h.nombre)] = idx;
                if (h.nombre == 'T') idRaizT = idx;
                habitaciones.push_back(std::move(h));
            }
            validarEsquema();
        }

        // Resuelve la PD nivel a nivel y devuelve el cruce de 'T' tras numExpansiones.
        ResultadoNivel resolver(int numExpansiones) const {
            std::vector<Matriz4x4> prev = calcularNivelBase();
            for (int k = 1; k <= numExpansiones; k++) prev = calcularNivelSiguiente(prev);
            // En el nivel final solo se necesita la habitación raíz 'T'.
            return evaluarCruceRaiz(construirGrafoNivel(raiz(), prev));
        }

        // Comprueba que las 4 puertas centrales bastan para representar una habitación
        // de CUALQUIER nivel, aunque dos bloques vecinos se toquen por muchas aberturas.
        // Se comprueban dos condiciones sobre el nivel 1 de cada habitación:
        //   (a) ninguna puerta exterior no central conecta con otra puerta exterior;
        //   (b) sus puertas centrales conectan entre sí igual que en el nivel 0.
        // Por inducción se cumplen en todos los niveles: quien entra en un bloque por una
        // puerta no central solo puede volver a salir por ella, luego nunca es un atajo.
        bool modeloEsExacto() const {
            const std::vector<Matriz4x4> base = calcularNivelBase();
            for (size_t id = 0; id < habitaciones.size(); id++) {
                std::vector<int> comp = construirGrafoNivel(habitaciones[id], base).componentes();
                if (!puertasNoCentralesAisladas(comp)) return false;
                if (!mismaConectividad(comp, base[id])) return false;
            }
            return true;
        }

        size_t numHabitaciones() const { return habitaciones.size(); }
        int lado() const { return dim; }
};

static int parsearExpansiones(const std::string& texto) {
    size_t pos = 0;
    int valor = std::stoi(texto, &pos);
    if (pos != texto.size() || valor < 0) {
        throw std::runtime_error("Número de expansiones inválido: '" + texto + "'");
    }
    return valor;
}

int main(int argc, char* argv[]) {
    try {
        std::string ruta = (argc > 1) ? std::string(argv[1]) : "input.txt";
        int expansiones = (argc > 2) ? parsearExpansiones(argv[2]) : 8;

        TallerSolver solver;
        solver.cargarEsquema(ruta);
        ResultadoNivel res = solver.resolver(expansiones);

        std::cout << "Día 12 - Parte 1 (" << expansiones << " expansiones):\n"
                  << "  Habitaciones cargadas: " << solver.numHabitaciones()
                  << " | Tamaño por habitación: " << solver.lado() << "x" << solver.lado() << "\n";
        if (solver.modeloEsExacto()) {
            std::cout << "  Modelo de 4 puertas: exacto en todos los niveles\n";
        } else {
            std::cout << "  [AVISO] No se puede garantizar el modelo de 4 puertas para esta entrada:\n"
                      << "          el resultado podría ser solo una cota superior.\n";
        }
        if (res.bordes.esInfinito()) {
            std::cerr << "Error: no existe camino de izquierda a derecha.\n";
            return 1;
        }
        std::cout << "  Centro (OESTE->ESTE): "
                  << (res.centroACentro.esInfinito() ? "sin camino" : res.centroACentro.aString()) << "\n"
                  << "  Resultado: " << res.bordes.aString() << "\n";
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
