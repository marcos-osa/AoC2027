#include <cstdlib>
#include <fstream>
#include <iostream>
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

template <typename T, typename Cmp>
void merge(std::vector<T>& A, int l, int m, int r, Cmp menor) {
    std::vector<T> O;
    O.reserve(r - l + 1);
    int i = l, j = m + 1;
    while (i <= m && j <= r) {
        if (!menor(A[j], A[i])) O.push_back(A[i++]);
        else                    O.push_back(A[j++]);
    }
    while (i <= m) O.push_back(A[i++]);
    while (j <= r) O.push_back(A[j++]);
    for (int k = 0; k < (int)O.size(); k++)
        A[l + k] = O[k];
}

template <typename T, typename Cmp>
void mergeSort(std::vector<T>& A, int l, int r, Cmp menor) {
    if (l < r) {
        int m = l + (r - l) / 2;
        mergeSort(A, l, m, menor);
        mergeSort(A, m + 1, r, menor);
        merge(A, l, m, r, menor);
    }
}

template <typename T, typename Cmp>
void mergeSort(std::vector<T>& A, Cmp menor) {
    if (!A.empty()) mergeSort(A, 0, (int)A.size() - 1, menor);
}

using Par = std::pair<std::string, int>;

std::vector<Par> contarFrecuencias(const std::vector<std::string>& ids) {
    HashTable<int> frecuencia;
    for (const std::string& id : ids) {
        if (frecuencia.contains(id))
            frecuencia.put(id, frecuencia.search(id) + 1);
        else
            frecuencia.insert(id, 1);
    }
    return frecuencia.items();
}

long long parte1(const std::vector<std::string>& ids) {
    std::vector<Par> pares = contarFrecuencias(ids);

    mergeSort(pares, [](const Par& a, const Par& b) {
        if (a.second != b.second) return a.second > b.second;
        return std::stoll(a.first) < std::stoll(b.first);
    });

    if (pares.size() < 3) {
        std::cerr << "Hay menos de 3 IDs distintos" << std::endl;
        return 0;
    }

    long long producto = 1;
    for (int i = 0; i < 3; i++) {
        std::cout << "  Top " << i + 1 << ": ID " << pares[i].first
                  << " (" << pares[i].second << " veces)" << std::endl;
        producto *= std::stoll(pares[i].first);
    }
    return producto;
}

int main(int argc, char* argv[]) {
    std::vector<std::string> ids = leerLineas(ficheroEntrada(argc, argv, "input.txt"));
    std::cout << "Día 1 - Parte 1: " << std::endl;
    long long r = parte1(ids);
    std::cout << "  Resultado: " << r << std::endl;
    return 0;
}
