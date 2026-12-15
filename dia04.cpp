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

bool periodoValido(const std::string& codigo, int p) {
    std::vector<char> visto(p, '?');
    for (int i = 0; i < (int)codigo.size(); i++) {
        char c = codigo[i];
        if (c == '?') continue;
        char& v = visto[i % p];
        if (v == '?') v = c;
        else if (v != c) return false;
    }
    return true;
}

int instruccionesMinimas(const std::string& codigo) {
    int L = (int)codigo.size();
    for (int p = 1; p <= L; p++)
        if (periodoValido(codigo, p)) return p;
    return L;
}

int main(int argc, char* argv[]) {
    std::vector<std::string> codigos = leerLineas(ficheroEntrada(argc, argv, "input.txt"));
    long long total = 0;
    for (const std::string& c : codigos)
        total += instruccionesMinimas(c);
    std::cout << "Día 4 - Parte 1: " << total << std::endl;
    return 0;
}
