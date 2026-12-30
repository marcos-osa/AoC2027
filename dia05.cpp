// Advent of Code 2026 - Día 5: Rhythmic Factory
// Técnica PRA: Hashing (conjunto hash propio que conserva el orden de inserción)
// + exploración por niveles + aritmética de precisión arbitraria en cadenas (BigInt).
// Estructura propia: HashSet, que detecta los números repetidos y a la vez hace de lista
// de pendientes, de modo que cada número se guarda una sola vez.
//
// Complejidad (V = estados distintos alcanzables, B = número de botones, D = dígitos máx.):
//   - Exploración:         O(V * B) transiciones; cada transición usa aritmética BigInt
//                          y consulta HashSet en O(1) medio (ponderado por longitud de cadena)
//   - Espacio:             O(V * D)
//
// Uso de IA: declarado en ../declaracion_uso_IA.txt (partes, prompts y verificación).
//
// Compilación: g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic dia05.cpp -o dia05
// Ejecución:   ./dia05 [ruta_input.txt] [max_pulsaciones]  (por defecto: input.txt 3)

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// Conjunto hash de cadenas con encadenamiento separado y rehash al siguiente primo.
// Amplía la tabla básica en dos aspectos:
//   - cada nodo guarda su hash completo: el rehash no vuelve a recorrer las cadenas y casi
//     todas las comparaciones entre claves distintas se resuelven comparando dos enteros;
//   - los nodos se enlazan además por orden de inserción, lo que permite recorrerlos por
//     niveles sin una cola aparte.
class HashSet {
    public:
        struct Nodo {
            std::string key;
            uint64_t hash;
            Nodo* next;                          // Siguiente en el mismo cubo
            Nodo* siguienteInsertado = nullptr;  // Siguiente en orden de inserción
            Nodo(const std::string& k, uint64_t h, Nodo* n) : key(k), hash(h), next(n) {}
        };

    private:
        Nodo** tabla;
        size_t m;
        size_t n = 0;
        Nodo* cabeza = nullptr;
        Nodo* cola = nullptr;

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

        // Hash polinómico (Horner, base 131) módulo 2^64; el cubo es hash % m.
        static uint64_t calcularHash(const std::string& key) {
            uint64_t hash = 0;
            for (char c : key) hash = hash * 131ULL + static_cast<unsigned char>(c);
            return hash;
        }

        size_t cubo(uint64_t hash) const { return static_cast<size_t>(hash % m); }

        void rehash() {
            delete[] tabla;
            m = siguientePrimo(2 * m + 1);
            tabla = new Nodo*[m]();
            for (Nodo* p = cabeza; p != nullptr; p = p->siguienteInsertado) {
                size_t b = cubo(p->hash);
                p->next = tabla[b];
                tabla[b] = p;
            }
        }

    public:
        explicit HashSet(size_t capacidadInicial = 101) : m(siguientePrimo(capacidadInicial)) {
            tabla = new Nodo*[m]();
        }

        ~HashSet() {
            while (cabeza != nullptr) {
                Nodo* sig = cabeza->siguienteInsertado;
                delete cabeza;
                cabeza = sig;
            }
            delete[] tabla;
        }

        HashSet(const HashSet&) = delete;
        HashSet& operator=(const HashSet&) = delete;

        // Inserta calculando el hash una sola vez. Devuelve true si la clave era nueva.
        bool insertar(const std::string& key) {
            const uint64_t hash = calcularHash(key);
            size_t b = cubo(hash);
            for (const Nodo* p = tabla[b]; p != nullptr; p = p->next) {
                if (p->hash == hash && p->key == key) return false;
            }
            Nodo* nuevo = new Nodo(key, hash, tabla[b]);
            tabla[b] = nuevo;
            if (cola == nullptr) cabeza = nuevo;
            else cola->siguienteInsertado = nuevo;
            cola = nuevo;
            n++;
            if (n * 4 > m * 3) rehash();
            return true;
        }

        // Los nodos no se mueven de memoria aunque haya un rehash.
        const Nodo* primero() const { return cabeza; }
        const Nodo* ultimo() const { return cola; }
        size_t entries() const { return n; }
        size_t capacity() const { return m; }
};

// Aritmética decimal no negativa de precisión arbitraria (100% ISO C++17).
class BigInt {
    private:
        // Calcula (r * 10 + digit) / d y su resto sin usar __int128 ni desbordar uint64_t.
        static void pasoDivision(uint64_t r, uint64_t digit, uint64_t d,
                                 uint64_t& cocienteDig, uint64_t& nuevoR) {
            if (d <= (std::numeric_limits<uint64_t>::max() - 9ULL) / 10ULL) {
                uint64_t val = r * 10ULL + digit;
                cocienteDig = val / d;
                nuevoR = val % d;
                return;
            }
            // Rama segura para divisores muy grandes (d > ~1.84e18 > digit).
            uint64_t acc = 0;
            uint64_t qd = 0;
            for (int t = 0; t < 10; t++) {
                if (acc >= d - r) {
                    acc -= (d - r);
                    qd++;
                } else {
                    acc += r;
                }
            }
            if (acc >= d - digit) {
                acc -= (d - digit);
                qd++;
            } else {
                acc += digit;
            }
            cocienteDig = qd;
            nuevoR = acc;
        }

    public:
        static std::string normalizar(const std::string& s) {
            size_t i = 0;
            while (i + 1 < s.size() && s[i] == '0') i++;
            return s.empty() ? "0" : s.substr(i);
        }

        static std::string sumar(const std::string& a, const std::string& b) {
            if (a == "0") return normalizar(b);
            if (b == "0") return normalizar(a);

            std::string r;
            r.reserve(std::max(a.size(), b.size()) + 1);
            int i = static_cast<int>(a.size()) - 1;
            int j = static_cast<int>(b.size()) - 1;
            int acarreo = 0;

            while (i >= 0 || j >= 0 || acarreo > 0) {
                int s = acarreo;
                if (i >= 0) s += a[static_cast<size_t>(i--)] - '0';
                if (j >= 0) s += b[static_cast<size_t>(j--)] - '0';
                r.push_back(static_cast<char>('0' + (s % 10)));
                acarreo = s / 10;
            }
            std::reverse(r.begin(), r.end());
            return normalizar(r);
        }

        static std::string multiplicar(const std::string& a, const std::string& b) {
            if (a.empty() || b.empty() || a == "0" || b == "0") return "0";
            if (a == "1") return normalizar(b);
            if (b == "1") return normalizar(a);

            std::vector<int> res(a.size() + b.size(), 0);
            for (size_t i = a.size(); i-- > 0;) {
                int da = a[i] - '0';
                for (size_t j = b.size(); j-- > 0;) {
                    size_t k = i + j + 1;
                    res[k] += da * (b[j] - '0');
                    res[k - 1] += res[k] / 10;
                    res[k] %= 10;
                }
            }

            size_t inicio = 0;
            while (inicio + 1 < res.size() && res[inicio] == 0) inicio++;
            std::string r;
            r.reserve(res.size() - inicio);
            for (size_t k = inicio; k < res.size(); k++) {
                r.push_back(static_cast<char>('0' + res[k]));
            }
            return r;
        }

        static std::string dividir(const std::string& a, uint64_t d, uint64_t& resto) {
            if (d == 0) throw std::runtime_error("División por cero en botón '/'.");
            std::string q;
            q.reserve(a.size());
            uint64_t r = 0;
            for (char c : a) {
                uint64_t qDig = 0;
                uint64_t nuevoR = 0;
                pasoDivision(r, static_cast<uint64_t>(c - '0'), d, qDig, nuevoR);
                q.push_back(static_cast<char>('0' + qDig));
                r = nuevoR;
            }
            resto = r;
            return normalizar(q);
        }

        static std::string aOctal(std::string a) {
            a = normalizar(a);
            if (a == "0") return "0";
            std::string r;
            uint64_t resto = 0;
            while (a != "0") {
                a = dividir(a, 8ULL, resto);
                r.push_back(static_cast<char>('0' + resto));
            }
            std::reverse(r.begin(), r.end());
            return r;
        }

        static std::string reemplazar(const std::string& s, const std::string& de,
                                      const std::string& a) {
            if (de.empty()) throw std::runtime_error("Patrón de reemplazo vacío.");
            std::string r;
            r.reserve(s.size());
            size_t i = 0;
            while (i < s.size()) {
                if (s.compare(i, de.size(), de) == 0) {
                    r += a;
                    i += de.size();
                } else {
                    r.push_back(s[i++]);
                }
            }
            return normalizar(r);
        }
};

enum class TipoBoton { AGREGAR, MULT, DIV, REEMPLAZAR, OCT, BKSP };

struct Boton {
    TipoBoton tipo = TipoBoton::AGREGAR;
    std::string a;
    std::string b;
    uint64_t divisor = 0;

    std::string pulsar(const std::string& x) const {
        uint64_t resto = 0;
        switch (tipo) {
            case TipoBoton::AGREGAR:    return (x == "0") ? BigInt::normalizar(a) : x + a;
            case TipoBoton::MULT:       return BigInt::multiplicar(x, a);
            case TipoBoton::DIV:        return BigInt::dividir(x, divisor, resto);
            case TipoBoton::REEMPLAZAR: return BigInt::reemplazar(x, a, b);
            case TipoBoton::OCT:        return BigInt::aOctal(x);
            case TipoBoton::BKSP:       return (x.size() <= 1) ? "0" : x.substr(0, x.size() - 1);
        }
        return x;
    }
};

struct ResultadoExploracion {
    std::string suma = "0";
    size_t estadosAlcanzables = 0;
    size_t capacidadHash = 0;
};

// Genera los números alcanzables desde "0" nivel a nivel (un nivel por pulsación) y suma
// los distintos. Sin el conjunto hash habría que probar las B^P secuencias de botones.
class ExploradorMicroondas {
    private:
        std::vector<Boton> botones;

        static bool soloDigitos(const std::string& s) {
            if (s.empty()) return false;
            for (char c : s) {
                if (c < '0' || c > '9') return false;
            }
            return true;
        }

        static uint64_t parsearUInt64(const std::string& s, const std::string& contexto) {
            if (!soloDigitos(s)) {
                throw std::runtime_error("Operando numérico inválido en '" + contexto + "'.");
            }
            size_t pos = 0;
            uint64_t val = std::stoull(s, &pos);
            if (pos != s.size()) {
                throw std::runtime_error("Operando numérico inválido en '" + contexto + "'.");
            }
            return val;
        }

        static Boton parsearBoton(const std::string& token) {
            if (token.empty()) {
                throw std::runtime_error("Botón vacío '[]'.");
            }
            Boton b;
            if (token == "oct") {
                b.tipo = TipoBoton::OCT;
                return b;
            }
            if (token == "bksp") {
                b.tipo = TipoBoton::BKSP;
                return b;
            }
            if (token[0] == '*') {
                std::string factor = token.substr(1);
                if (!soloDigitos(factor)) {
                    throw std::runtime_error("Factor inválido en botón '[" + token + "]'.");
                }
                b.tipo = TipoBoton::MULT;
                b.a = BigInt::normalizar(factor);
                return b;
            }
            if (token[0] == '/') {
                uint64_t d = parsearUInt64(token.substr(1), token);
                if (d == 0) {
                    throw std::runtime_error("División por cero en botón '[" + token + "]'.");
                }
                b.tipo = TipoBoton::DIV;
                b.divisor = d;
                return b;
            }
            size_t flecha = token.find("->");
            if (flecha != std::string::npos) {
                if (token.find("->", flecha + 2) != std::string::npos) {
                    throw std::runtime_error("Formato de reemplazo ambiguo: '[" + token + "]'.");
                }
                std::string de = token.substr(0, flecha);
                std::string a = token.substr(flecha + 2);
                if (!soloDigitos(de) || (!a.empty() && !soloDigitos(a))) {
                    throw std::runtime_error("Reemplazo inválido en botón '[" + token + "]'.");
                }
                b.tipo = TipoBoton::REEMPLAZAR;
                b.a = std::move(de);
                b.b = std::move(a);
                return b;
            }
            if (!soloDigitos(token)) {
                throw std::runtime_error("Botón desconocido: '[" + token + "]'.");
            }
            b.tipo = TipoBoton::AGREGAR;
            b.a = token;
            return b;
        }

    public:
        void cargarBotones(const std::string& ruta) {
            std::ifstream f(ruta);
            if (!f) throw std::runtime_error("No se puede abrir '" + ruta + "'.");

            botones.clear();
            std::string linea;
            while (std::getline(f, linea)) {
                if (!linea.empty() && linea.back() == '\r') linea.pop_back();
                size_t i = 0;
                while ((i = linea.find('[', i)) != std::string::npos) {
                    size_t fin = linea.find(']', i + 1);
                    if (fin == std::string::npos) {
                        throw std::runtime_error("Botón sin cerrar ']' en línea: '" + linea + "'");
                    }
                    std::string token = linea.substr(i + 1, fin - i - 1);
                    if (token.find('[') != std::string::npos) {
                        throw std::runtime_error("Corchete anidado inválido en: '" + linea + "'");
                    }
                    botones.push_back(parsearBoton(token));
                    i = fin + 1;
                }
            }
            if (botones.empty()) throw std::runtime_error("La entrada no contiene botones.");
        }

        ResultadoExploracion explorar(int maxPulsaciones) const {
            if (maxPulsaciones < 0) {
                throw std::runtime_error("El número de pulsaciones no puede ser negativo.");
            }

            HashSet vistos;
            vistos.insertar("0");
            std::string suma = "0";

            const HashSet::Nodo* inicio = vistos.primero();
            for (int nivel = 1; nivel <= maxPulsaciones && inicio != nullptr; nivel++) {
                // El nivel anterior va de 'inicio' a 'fin'; los números nuevos se añaden detrás.
                const HashSet::Nodo* fin = vistos.ultimo();
                for (const HashSet::Nodo* p = inicio; p != nullptr;
                     p = (p == fin) ? nullptr : p->siguienteInsertado) {
                    for (const Boton& b : botones) {
                        std::string siguiente = b.pulsar(p->key);
                        if (vistos.insertar(siguiente)) suma = BigInt::sumar(suma, siguiente);
                    }
                }
                inicio = fin->siguienteInsertado;  // nullptr si no apareció ningún número nuevo
            }

            return {std::move(suma), vistos.entries(), vistos.capacity()};
        }

        size_t numBotones() const { return botones.size(); }
};

int main(int argc, char* argv[]) {
    try {
        std::string ruta = (argc > 1) ? std::string(argv[1]) : "input.txt";
        int maxPulsaciones = 3;
        if (argc > 2) {
            std::string arg = argv[2];
            size_t pos = 0;
            maxPulsaciones = std::stoi(arg, &pos);
            if (pos != arg.size() || maxPulsaciones < 0) {
                throw std::runtime_error("Número de pulsaciones inválido: '" + arg + "'");
            }
        }

        ExploradorMicroondas explorador;
        explorador.cargarBotones(ruta);
        ResultadoExploracion res = explorador.explorar(maxPulsaciones);

        std::cout << "Día 5 - Parte 1 (máx. " << maxPulsaciones << " pulsaciones):\n";
        std::cout << "  Botones cargados: " << explorador.numBotones() << "\n";
        std::cout << "  Números distintos alcanzables: " << res.estadosAlcanzables
                  << " (capacidad hash: " << res.capacidadHash << ")\n";
        std::cout << "  Resultado: " << res.suma << "\n";
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}