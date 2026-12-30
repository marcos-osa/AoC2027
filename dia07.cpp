// Advent of Code 2026 - Día 7: Lava Flows
// Técnicas PRA: Grafo dirigido de dependencias + orden topológico (Kahn) + Hashing
// Estructuras propias: HashTable<V> genérica con encadenamiento y rehash dinámico, y Cola FIFO.
//
// Cada nombre se traduce una única vez a un entero con la tabla hash; a partir de ahí
// el grafo se recorre sobre vectores, sin volver a calcular ningún hash.
//
// Complejidad (L = reglas del fichero, Vr = nodos alcanzables desde el objetivo, Er = aristas):
//   - Carga e indexado:        O(L) en tiempo medio
//   - Resolución:              O(L) para inicializar + O(Vr + Er), también si hay ciclos
//   - Espacio:                 O(L)
//
// Uso de IA: declarado en ../declaracion_uso_IA.txt (partes, prompts y verificación).
//
// Compilación: g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic dia07.cpp -o dia07
// Ejecución:   ./dia07 [ruta_input.txt] [objetivo]  (por defecto: input.txt SHOVEL)

#include <cstddef>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// Tabla hash propia con encadenamiento separado y redimensionamiento a siguiente primo.
// Ofrece acceso en una sola consulta mediante buscar() y obtenerOInsertar().
template <typename V>
class HashTable {
    private:
        struct Nodo {
            std::string key;
            V value;
            Nodo* next;
            Nodo(const std::string& k, const V& v, Nodo* n)
                : key(k), value(v), next(n) {}
        };

        Nodo** tabla;
        size_t m;
        size_t n;

        static bool esPrimo(size_t x) {
            if (x < 2) return false;
            for (size_t d = 2; d <= x / d; d++) {
                if (x % d == 0) return false;
            }
            return true;
        }

        static size_t siguientePrimo(size_t x) {
            while (!esPrimo(x)) x++;
            return x;
        }

        size_t h(const std::string& key) const {
            const unsigned long long base = 131ULL;
            unsigned long long hash = 0ULL;
            const unsigned long long mod = static_cast<unsigned long long>(m);
            for (char c : key) {
                hash = (hash * base + static_cast<unsigned char>(c)) % mod;
            }
            return static_cast<size_t>(hash);
        }

        Nodo* buscarNodo(const std::string& key) const {
            for (Nodo* p = tabla[h(key)]; p != nullptr; p = p->next) {
                if (p->key == key) return p;
            }
            return nullptr;
        }

        void rehash() {
            size_t viejoM = m;
            Nodo** vieja = tabla;
            m = siguientePrimo(2 * viejoM + 1);
            tabla = new Nodo*[m]();
            for (size_t i = 0; i < viejoM; i++) {
                Nodo* p = vieja[i];
                while (p != nullptr) {
                    Nodo* sig = p->next;
                    size_t b = h(p->key);
                    p->next = tabla[b];
                    tabla[b] = p;
                    p = sig;
                }
            }
            delete[] vieja;
        }

    public:
        explicit HashTable(size_t capacidadInicial = 101)
            : m(siguientePrimo(capacidadInicial)), n(0) {
            tabla = new Nodo*[m]();
        }

        ~HashTable() {
            limpiar();
            delete[] tabla;
        }

        HashTable(const HashTable&) = delete;
        HashTable& operator=(const HashTable&) = delete;

        void limpiar() {
            for (size_t i = 0; i < m; i++) {
                Nodo* p = tabla[i];
                while (p != nullptr) {
                    Nodo* sig = p->next;
                    delete p;
                    p = sig;
                }
                tabla[i] = nullptr;
            }
            n = 0;
        }

        const V* buscar(const std::string& key) const {
            Nodo* p = buscarNodo(key);
            return p != nullptr ? &p->value : nullptr;
        }

        // Busca la clave; si no existe, la inserta con valorInicial.
        // La referencia devuelta sigue siendo válida aunque ocurra un rehash()
        // porque los nodos se enlazan sin reubicarse en memoria.
        V& obtenerOInsertar(const std::string& key, const V& valorInicial = V{}) {
            size_t b = h(key);
            for (Nodo* p = tabla[b]; p != nullptr; p = p->next) {
                if (p->key == key) return p->value;
            }
            Nodo* nuevo = new Nodo(key, valorInicial, tabla[b]);
            tabla[b] = nuevo;
            n++;
            if (n * 4 > m * 3) rehash();
            return nuevo->value;
        }

        size_t entries() const { return n; }
        size_t capacity() const { return m; }
};

// Cola FIFO propia para el recorrido y el orden topológico (O(1) amortizado).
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

struct Coord {
    long long x = 0;
    long long y = 0;

    bool operator==(const Coord& o) const { return x == o.x && y == o.y; }
};

enum class TipoRegla { AT, FROM, BETWEEN };

// Define la posición de 'destino' en función de 0 (AT), 1 (FROM) o 2 (BETWEEN) padres.
struct Regla {
    TipoRegla tipo = TipoRegla::AT;
    size_t destino = 0;
    Coord valor{};
    std::vector<size_t> padres;
};

struct Estadisticas {
    size_t alcanzables = 0;
    size_t resueltos = 0;
    size_t alternativasCoincidentes = 0;
    size_t alternativasConflictivas = 0;
};

// Modela las instrucciones como un grafo dirigido: una regla necesita TODOS sus padres
// (AND) y a un nombre le basta con UNA de sus reglas (OR).
class LocalizadorSolver {
    private:
        HashTable<size_t> idPorNombre;
        std::vector<Regla> reglas;
        std::vector<std::vector<size_t>> reglasDeNodo;  // nodo -> índices de sus reglas
        Estadisticas stats{};

        static std::string recortar(std::string s) {
            size_t ini = 0;
            while (ini < s.size() && (s[ini] == ' ' || s[ini] == '\t' || s[ini] == '\r'))
                ini++;
            size_t fin = s.size();
            while (fin > ini && (s[fin - 1] == ' ' || s[fin - 1] == '\t' || s[fin - 1] == '\r'))
                fin--;
            return s.substr(ini, fin - ini);
        }

        static void parsearPar(const std::string& s, long long& x, long long& y) {
            size_t coma = s.find(',');
            if (coma == std::string::npos || s.find(',', coma + 1) != std::string::npos) {
                throw std::runtime_error("Coordenadas inválidas: '" + s + "'");
            }
            auto aEntero = [&](const std::string& parte) -> long long {
                if (parte.empty()) throw std::runtime_error("Componente vacía en '" + s + "'");
                size_t pos = 0;
                long long val = std::stoll(parte, &pos);
                if (pos != parte.size()) {
                    throw std::runtime_error("Entero inválido '" + parte + "' en '" + s + "'");
                }
                return val;
            };
            x = aEntero(s.substr(0, coma));
            y = aEntero(s.substr(coma + 1));
        }

        size_t idDe(const std::string& nombre) {
            size_t id = idPorNombre.obtenerOInsertar(nombre, reglasDeNodo.size());
            if (id == reglasDeNodo.size()) reglasDeNodo.emplace_back();
            return id;
        }

        // Formatos: "X is at x,y" | "X is dx,dy from Y" | "X is between Y and Z".
        Regla parsearLinea(const std::string& linea) {
            std::vector<std::string> palabras;
            std::istringstream iss(linea);
            for (std::string p; iss >> p;) palabras.push_back(p);

            const size_t n = palabras.size();
            if (n < 4 || palabras[1] != "is") {
                throw std::runtime_error("Formato inválido: '" + linea + "'");
            }

            Regla regla;
            regla.destino = idDe(palabras[0]);
            if (n == 4 && palabras[2] == "at") {
                regla.tipo = TipoRegla::AT;
                parsearPar(palabras[3], regla.valor.x, regla.valor.y);
            } else if (n == 5 && palabras[3] == "from") {
                regla.tipo = TipoRegla::FROM;
                parsearPar(palabras[2], regla.valor.x, regla.valor.y);
                regla.padres = {idDe(palabras[4])};
            } else if (n == 6 && palabras[2] == "between" && palabras[4] == "and") {
                regla.tipo = TipoRegla::BETWEEN;
                regla.padres = {idDe(palabras[3]), idDe(palabras[5])};
            } else {
                throw std::runtime_error("Instrucción inválida: '" + linea + "'");
            }
            return regla;
        }

        // Media exacta sin desbordar long long. Devuelve false si no es entera.
        static bool mediaEntera(long long u, long long v, long long& media) {
            long long resto = (u % 2) + (v % 2);
            if (resto % 2 != 0) return false;
            media = (u / 2) + (v / 2) + (resto / 2);
            return true;
        }

        // Aplica una regla cuyos padres ya tienen coordenadas. Devuelve false si no es
        // aplicable (punto medio no entero), para que se pueda usar otra alternativa.
        static bool evaluarRegla(const Regla& r, const std::vector<Coord>& coords, Coord& res) {
            switch (r.tipo) {
                case TipoRegla::AT:
                    res = r.valor;
                    return true;
                case TipoRegla::FROM:
                    res = {coords[r.padres[0]].x + r.valor.x, coords[r.padres[0]].y + r.valor.y};
                    return true;
                case TipoRegla::BETWEEN: {
                    const Coord& a = coords[r.padres[0]];
                    const Coord& b = coords[r.padres[1]];
                    return mediaEntera(a.x, b.x, res.x) && mediaEntera(a.y, b.y, res.y);
                }
            }
            return false;
        }

        // Nodos de los que depende el objetivo (BFS): descarta las instrucciones irrelevantes.
        std::vector<size_t> buscarAlcanzables(size_t objetivo) const {
            std::vector<char> visitado(reglasDeNodo.size(), 0);
            std::vector<size_t> alcanzables;
            Cola<size_t> cola;
            visitado[objetivo] = 1;
            cola.push(objetivo);
            while (!cola.empty()) {
                size_t nodo = cola.pop();
                alcanzables.push_back(nodo);
                for (size_t r : reglasDeNodo[nodo]) {
                    for (size_t padre : reglas[r].padres) {
                        if (visitado[padre]) continue;
                        visitado[padre] = 1;
                        cola.push(padre);
                    }
                }
            }
            return alcanzables;
        }

        // Orden topológico (Kahn): una regla queda lista cuando no le faltan padres. Los nodos
        // atrapados en un ciclo nunca quedan listos, así que no necesitan un caso especial.
        bool propagar(size_t objetivo, const std::vector<size_t>& alcanzables, Coord& resultado) {
            std::vector<size_t> pendientes(reglas.size(), 0);
            std::vector<std::vector<size_t>> dependientes(reglasDeNodo.size());
            Cola<size_t> listas;
            for (size_t nodo : alcanzables) {
                for (size_t r : reglasDeNodo[nodo]) {
                    pendientes[r] = reglas[r].padres.size();
                    for (size_t padre : reglas[r].padres) dependientes[padre].push_back(r);
                    if (pendientes[r] == 0) listas.push(r);
                }
            }

            std::vector<Coord> coords(reglasDeNodo.size());
            std::vector<char> resuelto(reglasDeNodo.size(), 0);
            while (!listas.empty()) {
                const Regla& regla = reglas[listas.pop()];
                Coord c{};
                if (!evaluarRegla(regla, coords, c)) continue;
                if (resuelto[regla.destino]) {
                    // Regla alternativa de un nodo ya resuelto: solo se contrasta.
                    if (c == coords[regla.destino]) stats.alternativasCoincidentes++;
                    else stats.alternativasConflictivas++;
                    continue;
                }
                coords[regla.destino] = c;
                resuelto[regla.destino] = 1;
                stats.resueltos++;
                for (size_t r : dependientes[regla.destino]) {
                    if (--pendientes[r] == 0) listas.push(r);
                }
            }
            resultado = coords[objetivo];
            return resuelto[objetivo] != 0;
        }

    public:
        void cargar(const std::string& ruta) {
            std::ifstream f(ruta);
            if (!f) throw std::runtime_error("No se puede abrir '" + ruta + "'.");

            idPorNombre.limpiar();
            reglas.clear();
            reglasDeNodo.clear();

            std::string linea;
            while (std::getline(f, linea)) {
                linea = recortar(std::move(linea));
                if (linea.empty()) continue;
                Regla regla = parsearLinea(linea);
                reglasDeNodo[regla.destino].push_back(reglas.size());
                reglas.push_back(std::move(regla));
            }
        }

        bool resolverObjetivo(const std::string& objetivo, Coord& resultado) {
            stats = Estadisticas{};
            const size_t* id = idPorNombre.buscar(objetivo);
            if (id == nullptr) return false;
            std::vector<size_t> alcanzables = buscarAlcanzables(*id);
            stats.alcanzables = alcanzables.size();
            return propagar(*id, alcanzables, resultado);
        }

        void imprimirEstadisticas() const {
            size_t conAlternativas = 0;
            for (const auto& lista : reglasDeNodo) {
                if (lista.size() > 1) conAlternativas++;
            }
            std::cout << "  Reglas cargadas: " << reglas.size()
                      << " | Nombres distintos: " << idPorNombre.entries()
                      << " (capacidad hash: " << idPorNombre.capacity() << ")"
                      << " | Con varias reglas: " << conAlternativas << "\n"
                      << "  Alcanzables: " << stats.alcanzables
                      << " | Resueltos: " << stats.resueltos
                      << " | Alternativas coincidentes: " << stats.alternativasCoincidentes
                      << ", conflictivas: " << stats.alternativasConflictivas << "\n";
        }
};

int main(int argc, char* argv[]) {
    try {
        std::string ruta = (argc > 1) ? std::string(argv[1]) : "input.txt";
        std::string objetivo = (argc > 2) ? std::string(argv[2]) : "SHOVEL";

        LocalizadorSolver solver;
        solver.cargar(ruta);

        Coord coord{};
        std::cout << "Día 7 - Objetivo: " << objetivo << "\n";
        if (!solver.resolverObjetivo(objetivo, coord)) {
            solver.imprimirEstadisticas();
            std::cerr << "Error: no se pudieron determinar las coordenadas de '"
                      << objetivo << "'.\n";
            return 1;
        }

        std::cout << "  Coordenadas: " << coord.x << "," << coord.y << "\n";
        solver.imprimirEstadisticas();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
