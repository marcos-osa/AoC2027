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

const std::string COLORES = "roygbv";
const int NC = 6;

int indiceColor(char c) {
    int i = (int)COLORES.find(c);
    if (i < 0) throw std::runtime_error(std::string("Color desconocido: ") + c);
    return i;
}

void calcularDistancias(int dist[NC][NC]) {
    for (int a = 0; a < NC; a++) {
        int actual = a;
        for (int pasos = 1; pasos <= NC; pasos++) {
            actual = (actual + 1) % NC;
            dist[a][actual] = pasos;
        }
    }
}

long long distanciaPrograma(const std::string& programa, int dist[NC][NC]) {
    long long total = 0;
    int actual = indiceColor('r');
    for (char c : programa) {
        int destino = indiceColor(c);
        total += dist[actual][destino];
        actual = destino;
    }
    return total;
}

int main(int argc, char* argv[]) {
    std::vector<std::string> lineas = leerLineas(ficheroEntrada(argc, argv, "input.txt"));

    int dist[NC][NC];
    calcularDistancias(dist);

    std::string programa;
    for (const std::string& l : lineas) programa += l;

    std::cout << "Día 2 - Parte 1: " << distanciaPrograma(programa, dist) << std::endl;
    return 0;
}
