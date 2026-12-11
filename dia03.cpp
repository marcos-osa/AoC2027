#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

inline std::string ficheroEntrada(int argc, char* argv[], const std::string& porDefecto) {
    return argc > 1 ? std::string(argv[1]) : porDefecto;
}

inline std::vector<std::string> leerLineas(const std::string& ruta) {
    std::ifstream f(ruta);
    if (!f) {
        std::cerr << "No se puede abrir '" << ruta << "'." << std::endl
                  << "Descarga tu entrada de adventofcode.com y guárdala ahí, "
                  << "o pasa la ruta como argumento." << std::endl;
        std::exit(1);
    }
    std::vector<std::string> lineas;
    std::string s;
    while (std::getline(f, s)) {
        if (!s.empty() && s.back() == '\r') s.pop_back();
        if (!s.empty()) lineas.push_back(s);
    }
    return lineas;
}

class Bosque {
    private:
        std::vector<std::string> mapa;
        int filas, cols;

    public:
        Bosque(const std::vector<std::string>& m) : mapa(m) {
            filas = (int)mapa.size();
            cols = filas > 0 ? (int)mapa[0].size() : 0;
        }

        bool arbol(int i, int j) const {
            return i >= 0 && i < filas && j >= 0 && j < (int)mapa[i].size() && mapa[i][j] == '#';
        }

        long long contarCuadrados() const {
            long long total = 0;
            for (int i = 0; i < filas; i++) {
                for (int j = 0; j < cols; j++) {
                    if (!arbol(i, j)) continue;
                    int kMax = std::min(filas - 1 - i, cols - 1 - j);
                    for (int k = 1; k <= kMax; k++) {
                        if (arbol(i, j + k) && arbol(i + k, j) && arbol(i + k, j + k))
                            total++;
                    }
                }
            }
            return total;
        }
};

int main(int argc, char* argv[]) {
    Bosque bosque(leerLineas(ficheroEntrada(argc, argv, "input.txt")));
    std::cout << "Día 3 - Parte 1: " << bosque.contarCuadrados() << std::endl;
    return 0;
}
