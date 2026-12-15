#include <cstdlib>
#include <fstream>
#include <iostream>
#include <queue>
#include <stdexcept>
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

template <typename V>
class HashTable {
    private:
        struct Nodo {
            std::string key;
            V value;
            Nodo* next;
            Nodo(const std::string& k, const V& v, Nodo* n) : key(k), value(v), next(n) {}
        };

        Nodo** tabla;
        int m;
        int n;

        static bool esPrimo(int x) {
            if (x < 2) return false;
            for (int d = 2; (long long)d * d <= x; d++)
                if (x % d == 0) return false;
            return true;
        }

        static int siguientePrimo(int x) {
            while (!esPrimo(x)) x++;
            return x;
        }

        int h(const std::string& key) const {
            const unsigned long long X = 31;
            unsigned long long hash = 0;
            for (char c : key)
                hash = (hash * X + (unsigned char)c) % m;
            return (int)hash;
        }

        Nodo* buscarNodo(const std::string& key) const {
            for (Nodo* p = tabla[h(key)]; p != nullptr; p = p->next)
                if (p->key == key) return p;
            return nullptr;
        }

        void rehash() {
            int viejoM = m;
            Nodo** vieja = tabla;
            m = siguientePrimo(2 * viejoM + 1);
            tabla = new Nodo*[m]();
            for (int i = 0; i < viejoM; i++) {
                Nodo* p = vieja[i];
                while (p != nullptr) {
                    Nodo* sig = p->next;
                    int b = h(p->key);
                    p->next = tabla[b];
                    tabla[b] = p;
                    p = sig;
                }
            }
            delete[] vieja;
        }

    public:
        HashTable(int size = 101) : m(siguientePrimo(size)), n(0) {
            tabla = new Nodo*[m]();
        }

        ~HashTable() {
            for (int i = 0; i < m; i++) {
                Nodo* p = tabla[i];
                while (p != nullptr) {
                    Nodo* sig = p->next;
                    delete p;
                    p = sig;
                }
            }
            delete[] tabla;
        }

        HashTable(const HashTable&) = delete;
        HashTable& operator=(const HashTable&) = delete;

        void insert(const std::string& key, const V& value) {
            if (buscarNodo(key) != nullptr)
                throw std::runtime_error("La clave '" + key + "' ya existe");
            int b = h(key);
            tabla[b] = new Nodo(key, value, tabla[b]);
            n++;
            if (n > 0.75 * m) rehash();
        }

        V search(const std::string& key) const {
            Nodo* p = buscarNodo(key);
            if (p == nullptr)
                throw std::runtime_error("La clave '" + key + "' no existe");
            return p->value;
        }

        bool contains(const std::string& key) const {
            return buscarNodo(key) != nullptr;
        }

        void put(const std::string& key, const V& value) {
            Nodo* p = buscarNodo(key);
            if (p != nullptr) p->value = value;
            else insert(key, value);
        }

        V remove(const std::string& key) {
            int b = h(key);
            Nodo* ant = nullptr;
            for (Nodo* p = tabla[b]; p != nullptr; ant = p, p = p->next) {
                if (p->key == key) {
                    if (ant == nullptr) tabla[b] = p->next;
                    else ant->next = p->next;
                    V v = p->value;
                    delete p;
                    n--;
                    return v;
                }
            }
            throw std::runtime_error("La clave '" + key + "' no existe");
        }

        int entries() const { return n; }
        int capacity() const { return m; }

        std::vector<std::pair<std::string, V>> items() const {
            std::vector<std::pair<std::string, V>> res;
            for (int i = 0; i < m; i++)
                for (Nodo* p = tabla[i]; p != nullptr; p = p->next)
                    res.push_back({p->key, p->value});
            return res;
        }
};

std::string normalizar(const std::string& s) {
    size_t i = 0;
    while (i + 1 < s.size() && s[i] == '0') i++;
    return s.empty() ? "0" : s.substr(i);
}

std::string sumar(const std::string& a, const std::string& b) {
    std::string r;
    int i = (int)a.size() - 1, j = (int)b.size() - 1, acarreo = 0;
    while (i >= 0 || j >= 0 || acarreo) {
        int s = acarreo;
        if (i >= 0) s += a[i--] - '0';
        if (j >= 0) s += b[j--] - '0';
        r.push_back(char('0' + s % 10));
        acarreo = s / 10;
    }
    return normalizar(std::string(r.rbegin(), r.rend()));
}

std::string multiplicar(const std::string& a, const std::string& b) {
    std::vector<int> res(a.size() + b.size(), 0);
    for (int i = (int)a.size() - 1; i >= 0; i--)
        for (int j = (int)b.size() - 1; j >= 0; j--) {
            int k = i + j + 1;
            res[k] += (a[i] - '0') * (b[j] - '0');
            res[k - 1] += res[k] / 10;
            res[k] %= 10;
        }
    std::string r;
    for (int d : res) r.push_back(char('0' + d));
    return normalizar(r);
}

std::string dividir(const std::string& a, unsigned long long d, unsigned long long& resto) {
    std::string q;
    unsigned __int128 r = 0;
    for (char c : a) {
        r = r * 10 + (c - '0');
        q.push_back(char('0' + (int)(r / d)));
        r %= d;
    }
    resto = (unsigned long long)r;
    return normalizar(q);
}

std::string aOctal(std::string a) {
    if (a == "0") return "0";
    std::string r;
    unsigned long long resto;
    while (a != "0") {
        a = dividir(a, 8, resto);
        r.push_back(char('0' + resto));
    }
    return std::string(r.rbegin(), r.rend());
}

std::string reemplazar(const std::string& s, const std::string& de, const std::string& a) {
    std::string r;
    size_t i = 0;
    while (i < s.size()) {
        if (s.compare(i, de.size(), de) == 0) { r += a; i += de.size(); }
        else r.push_back(s[i++]);
    }
    return normalizar(r);
}

enum Tipo { AGREGAR, MULT, DIV, REEMPLAZAR, OCT, BKSP };

struct Boton {
    Tipo tipo;
    std::string a, b;
    unsigned long long div;

    std::string pulsar(const std::string& x) const {
        unsigned long long resto;
        switch (tipo) {
            case AGREGAR:    return x == "0" ? normalizar(a) : x + a;
            case MULT:       return multiplicar(x, a);
            case DIV:        return dividir(x, div, resto);
            case REEMPLAZAR: return reemplazar(x, a, b);
            case OCT:        return aOctal(x);
            case BKSP:       return x.size() <= 1 ? "0" : x.substr(0, x.size() - 1);
        }
        return x;
    }
};

std::vector<Boton> leerBotones(const std::vector<std::string>& lineas) {
    std::vector<Boton> botones;
    for (const std::string& l : lineas) {
        size_t i = 0;
        while ((i = l.find('[', i)) != std::string::npos) {
            size_t f = l.find(']', i);
            std::string t = l.substr(i + 1, f - i - 1);
            i = f + 1;
            Boton b{AGREGAR, "", "", 0};
            size_t flecha = t.find("->");
            if (t == "oct")                    b.tipo = OCT;
            else if (t == "bksp")              b.tipo = BKSP;
            else if (t[0] == '*')              { b.tipo = MULT; b.a = t.substr(1); }
            else if (t[0] == '/')              { b.tipo = DIV; b.div = std::stoull(t.substr(1)); }
            else if (flecha != std::string::npos) {
                b.tipo = REEMPLAZAR; b.a = t.substr(0, flecha); b.b = t.substr(flecha + 2);
            }
            else                               { b.tipo = AGREGAR; b.a = t; }
            botones.push_back(b);
        }
    }
    return botones;
}

std::string sumaAlcanzables(const std::vector<Boton>& botones, int maxPulsaciones) {
    HashTable<int> visitados;
    std::queue<std::string> cola;
    visitados.insert("0", 0);
    cola.push("0");
    std::string suma = "0";

    while (!cola.empty()) {
        std::string x = cola.front(); cola.pop();
        suma = sumar(suma, x);
        int d = visitados.search(x);
        if (d == maxPulsaciones) continue;
        for (const Boton& b : botones) {
            std::string y = b.pulsar(x);
            if (!visitados.contains(y)) {
                visitados.insert(y, d + 1);
                cola.push(y);
            }
        }
    }
    std::cout << "  Números distintos alcanzables: " << visitados.entries() << std::endl;
    return suma;
}

int main(int argc, char* argv[]) {
    std::vector<Boton> botones = leerBotones(leerLineas(ficheroEntrada(argc, argv, "input.txt")));
    std::cout << "Día 5 - Parte 1:" << std::endl;
    std::string r = sumaAlcanzables(botones, 3);
    std::cout << "  Resultado: " << r << std::endl;
    return 0;
}
