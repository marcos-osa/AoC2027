// Advent of Code 2026 - Día 1: Dusty Shed
// Técnica PRA: Divide y vencerás (QuickSort adaptado: partición en tres bloques + descarte)
//
// La partición deja juntas todas las copias del pivote, así que su frecuencia es el tamaño
// del bloque central. Los otros dos bloques son subproblemas independientes, y solo se
// resuelven si son lo bastante grandes para contener un ID que entre en el Top-K.
//
// Complejidad (n = total de IDs, d = IDs distintos, K = 3):
//   - Tiempo:   O(n log d) esperado (pivote aleatorio); O(n^2) en el peor caso
//   - Espacio:  O(n) para los IDs; la búsqueda es in-place, con pila O(log n) esperada
//
// Uso de IA: declarado en ../declaracion_uso_IA.txt (partes, prompts y verificación).
//
// Compilación: g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic dia01.cpp -o dia01
// Ejecución:   ./dia01 [ruta_input.txt]  (por defecto: input.txt)

#include <cstddef>
#include <fstream>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

struct Entrada {
    long long id = 0;
    size_t frecuencia = 0;
};

struct Estadisticas {
    size_t particiones = 0;
    size_t descartados = 0;  // IDs en bloques que no hizo falta seguir dividiendo
};

// Encuentra los K IDs más frecuentes mediante divide y vencerás.
class BuscadorFrecuentes {
    private:
        std::vector<long long> ids;
        std::vector<Entrada> top;  // Mejores IDs vistos, de mejor a peor
        size_t k;
        std::mt19937 generador{2026};  // Semilla fija: ejecuciones reproducibles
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

        static long long parsearId(const std::string& texto) {
            size_t pos = 0;
            long long val = std::stoll(texto, &pos);
            if (pos != texto.size()) {
                throw std::runtime_error("ID numérico inválido: '" + texto + "'");
            }
            return val;
        }

        // Multiplicación con signo verificando desbordamiento en ISO C++17.
        static bool multiplicarSeguro(long long a, long long b, long long& res) {
            const long long maxLL = std::numeric_limits<long long>::max();
            const long long minLL = std::numeric_limits<long long>::min();
            if (a == 0 || b == 0) {
                res = 0;
                return true;
            }
            if (a > 0) {
                if (b > 0 && a > maxLL / b) return false;
                if (b < 0 && b < minLL / a) return false;
            } else {
                if (b > 0 && a < minLL / b) return false;
                if (b < 0 && a < maxLL / b) return false;
            }
            res = a * b;
            return true;
        }

        // Mayor frecuencia primero; en empate, menor ID.
        static bool esMejor(const Entrada& a, const Entrada& b) {
            if (a.frecuencia != b.frecuencia) return a.frecuencia > b.frecuencia;
            return a.id < b.id;
        }

        // Inserta el candidato en su posición si está entre los k mejores vistos hasta ahora.
        void actualizarTop(const Entrada& candidato) {
            if (top.size() < k) {
                top.push_back(candidato);
            } else if (esMejor(candidato, top.back())) {
                top.back() = candidato;
            } else {
                return;
            }
            for (size_t i = top.size() - 1; i > 0 && esMejor(top[i], top[i - 1]); i--) {
                std::swap(top[i], top[i - 1]);
            }
        }

        // Un bloque de t elementos contiene, como mucho, un ID repetido t veces.
        bool puedeMejorar(size_t tamBloque) const {
            return top.size() < k || tamBloque >= top.back().frecuencia;
        }

        // Reordena ids[ini, fin) en tres bloques (< pivote | = pivote | > pivote) en una sola
        // pasada y devuelve los límites [izq, der) del bloque central.
        std::pair<size_t, size_t> particionar(size_t ini, size_t fin) {
            std::uniform_int_distribution<size_t> azar(ini, fin - 1);
            const long long pivote = ids[azar(generador)];
            size_t izq = ini;
            size_t der = fin;
            size_t i = ini;
            while (i < der) {
                if (ids[i] < pivote) std::swap(ids[i++], ids[izq++]);
                else if (ids[i] > pivote) std::swap(ids[i], ids[--der]);
                else i++;
            }
            stats.particiones++;
            return {izq, der};
        }

        void resolverBloque(size_t ini, size_t fin) {
            if (ini == fin) return;
            if (!puedeMejorar(fin - ini)) {
                stats.descartados += fin - ini;
                return;
            }

            // Dividir: el bloque central ya está resuelto (es la frecuencia del pivote).
            auto [izq, der] = particionar(ini, fin);
            actualizarTop({ids[izq], der - izq});

            // Vencer: primero el bloque mayor, que tiende a subir antes el listón del Top-K
            // y permite descartar más elementos del otro.
            if (izq - ini >= fin - der) {
                resolverBloque(ini, izq);
                resolverBloque(der, fin);
            } else {
                resolverBloque(der, fin);
                resolverBloque(ini, izq);
            }
        }

    public:
        explicit BuscadorFrecuentes(size_t cuantos) : k(cuantos) {
            if (k == 0) throw std::runtime_error("K debe ser mayor que 0.");
        }

        void cargar(const std::string& ruta) {
            std::ifstream f(ruta);
            if (!f) throw std::runtime_error("No se puede abrir '" + ruta + "'.");
            ids.clear();
            std::string linea;
            while (std::getline(f, linea)) {
                linea = recortar(std::move(linea));
                if (!linea.empty()) ids.push_back(parsearId(linea));
            }
        }

        const std::vector<Entrada>& resolver() {
            top.clear();
            stats = Estadisticas{};
            resolverBloque(0, ids.size());
            if (top.size() < k) {
                throw std::runtime_error("Hay menos de " + std::to_string(k) + " IDs distintos.");
            }
            return top;
        }

        long long producto() const {
            long long res = 1;
            for (const Entrada& e : top) {
                if (!multiplicarSeguro(res, e.id, res)) {
                    throw std::runtime_error("El producto de los IDs desborda long long.");
                }
            }
            return res;
        }

        size_t totalLeidos() const { return ids.size(); }
        const Estadisticas& estadisticas() const { return stats; }
};

int main(int argc, char* argv[]) {
    try {
        constexpr size_t K = 3;
        std::string ruta = (argc > 1) ? std::string(argv[1]) : "input.txt";

        BuscadorFrecuentes buscador(K);
        buscador.cargar(ruta);
        const std::vector<Entrada>& top = buscador.resolver();

        std::cout << "Día 1 - Parte 1:\n"
                  << "  IDs leídos: " << buscador.totalLeidos()
                  << " | Particiones: " << buscador.estadisticas().particiones
                  << " | IDs descartados: " << buscador.estadisticas().descartados << "\n";
        for (size_t i = 0; i < top.size(); i++) {
            std::cout << "  Top " << (i + 1) << ": ID " << top[i].id
                      << " (" << top[i].frecuencia << " veces)\n";
        }
        std::cout << "  Resultado: " << buscador.producto() << "\n";
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
