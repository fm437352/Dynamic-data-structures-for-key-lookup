#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
using namespace std;
using uchar = unsigned char;

struct NodoArbolKario {
    int max_claves;
    vector<uchar*> claves;           // claves ordenadas lexicográficamente
    vector<NodoArbolKario*> hijos;   
    //constructorar
    explicit NodoArbolKario(int grado_max_claves): max_claves(grado_max_claves), hijos(grado_max_claves + 1, nullptr) {}
};

int comparar_cadenas(const uchar* a, const uchar* b) {
    return std::strcmp(reinterpret_cast<const char*>(a), reinterpret_cast<const char*>(b));
}

uchar* duplicar_clave(const string& texto) {
    uchar* copia = new uchar[texto.size() + 1];
    std::memcpy(copia, texto.c_str(), texto.size() + 1);
    return copia;
}

size_t calcular_bytes_nodo(const NodoArbolKario* nodo) {
    size_t total = sizeof(NodoArbolKario) + nodo->claves.capacity() * sizeof(uchar*) + nodo->hijos.capacity() * sizeof(NodoArbolKario*);
    for (const uchar* clave : nodo->claves) {
        total += std::strlen(reinterpret_cast<const char*>(clave)) + 1;
    }
    return total;
}

size_t calcular_memoria_arbol(const NodoArbolKario* nodo) {
    if (!nodo) return 0;
    size_t total = calcular_bytes_nodo(nodo);
    for (const NodoArbolKario* hijo : nodo->hijos) {
        total += calcular_memoria_arbol(hijo);
    }
    return total;
}

void liberar_arbol(NodoArbolKario* nodo) {
    if (!nodo) return;
    for (NodoArbolKario*& hijo : nodo->hijos) {
        liberar_arbol(hijo);
        hijo = nullptr;
    }
    for (uchar* clave : nodo->claves) {
        delete[] clave;
    }
    delete nodo;
}

// Inserción en árbol K-ario con división simple cuando un nodo supera max_claves.
// Retorna true si se insertó una clave nueva; false si ya existía.
bool insertar_en_subarbol(NodoArbolKario*& nodo, uchar* clave, int max_claves, NodoArbolKario*& subarbol_derecho_promovido, uchar*& clave_promovida) {
    subarbol_derecho_promovido = nullptr;
    clave_promovida = nullptr;

    if (!nodo) {
        nodo = new NodoArbolKario(max_claves);
        nodo->claves.push_back(clave);
        return true;
    }

    auto pos_clave = std::lower_bound(
        nodo->claves.begin(), nodo->claves.end(), clave,
        [](const uchar* a, const uchar* b) { return comparar_cadenas(a, b) < 0; });

    size_t indice = static_cast<size_t>(std::distance(nodo->claves.begin(), pos_clave));
    if (indice < nodo->claves.size() && comparar_cadenas(nodo->claves[indice], clave) == 0) {
        return false; // Clave duplicada
    }

    bool se_inserto = false;
    NodoArbolKario* hijo_dividido_der = nullptr;
    uchar* clave_dividida = nullptr;

    if (nodo->hijos[indice] != nullptr) {
        se_inserto = insertar_en_subarbol(
            nodo->hijos[indice], clave, max_claves, hijo_dividido_der, clave_dividida);
        if (!se_inserto) return false;
    } else {
        nodo->claves.insert(nodo->claves.begin() + indice, clave);
        se_inserto = true;
    }

    if (clave_dividida != nullptr) {
        auto pos_insercion = std::lower_bound(
            nodo->claves.begin(), nodo->claves.end(), clave_dividida,
            [](const uchar* a, const uchar* b) { return comparar_cadenas(a, b) < 0; });
        size_t idx_insercion = static_cast<size_t>(std::distance(nodo->claves.begin(), pos_insercion));
        nodo->claves.insert(pos_insercion, clave_dividida);
        nodo->hijos.insert(nodo->hijos.begin() + idx_insercion + 1, hijo_dividido_der);
    }

    // Si excede max_claves, mover la mediana y dividir el nodo
    if (static_cast<int>(nodo->claves.size()) > max_claves) {
        size_t indice_medio = nodo->claves.size() / 2;
        clave_promovida = nodo->claves[indice_medio];

        auto* nodo_derecho = new NodoArbolKario(max_claves);
        nodo_derecho->claves.assign(nodo->claves.begin() + indice_medio + 1, nodo->claves.end());
        nodo_derecho->hijos.assign(nodo->hijos.begin() + indice_medio + 1, nodo->hijos.end());
        if (static_cast<int>(nodo_derecho->hijos.size()) < max_claves + 1) {
            nodo_derecho->hijos.resize(max_claves + 1, nullptr);
        }

        nodo->claves.erase(nodo->claves.begin() + indice_medio, nodo->claves.end());
        nodo->hijos.erase(nodo->hijos.begin() + indice_medio + 1, nodo->hijos.end());
        if (static_cast<int>(nodo->hijos.size()) < max_claves + 1) {
            nodo->hijos.resize(max_claves + 1, nullptr);
        }

        subarbol_derecho_promovido = nodo_derecho;
    }

    return true;
}

bool insertar_clave(NodoArbolKario*& raiz, const string& palabra, int max_claves) {
    uchar* clave = duplicar_clave(palabra);
    NodoArbolKario* hijo_promovido = nullptr;
    uchar* clave_promovida = nullptr;

    bool insertada = insertar_en_subarbol(raiz, clave, max_claves, hijo_promovido, clave_promovida);
    if (!insertada) {
        delete[] clave;
        return false;
    }

    if (clave_promovida != nullptr) {
        auto* nueva_raiz = new NodoArbolKario(max_claves);
        nueva_raiz->claves.push_back(clave_promovida);
        nueva_raiz->hijos[0] = raiz;
        nueva_raiz->hijos[1] = hijo_promovido;
        raiz = nueva_raiz;
    }
    return true;
}

bool eliminar_clave(NodoArbolKario* nodo, const uchar* clave_objetivo, bool& fue_eliminada) {
    if (!nodo) return false;

    auto pos_clave = std::lower_bound(
        nodo->claves.begin(), nodo->claves.end(), clave_objetivo,
        [](const uchar* a, const uchar* b) { return comparar_cadenas(a, b) < 0; });
    size_t indice = static_cast<size_t>(std::distance(nodo->claves.begin(), pos_clave));

    if (indice < nodo->claves.size() && comparar_cadenas(nodo->claves[indice], clave_objetivo) == 0) {
        delete[] nodo->claves[indice];
        nodo->claves.erase(nodo->claves.begin() + indice);

        // Si tiene hijo derecho no nulo
        if (indice + 1 < nodo->hijos.size() && nodo->hijos[indice + 1] != nullptr && !nodo->hijos[indice + 1]->claves.empty()) {
            NodoArbolKario* hijo_derecho = nodo->hijos[indice + 1];
            uchar* clave_reemplazo = hijo_derecho->claves.front();
            hijo_derecho->claves.erase(hijo_derecho->claves.begin());
            nodo->claves.insert(nodo->claves.begin() + indice, clave_reemplazo);
        }
        fue_eliminada = true;
        return true;
    }

    if (indice < nodo->hijos.size() && nodo->hijos[indice] != nullptr) {
        return eliminar_clave(nodo->hijos[indice], clave_objetivo, fue_eliminada);
    }
    return false;
}

// direccion: 0 = descendente, 1 = prioriza izquierda en el primer paso, 2 = prioriza derecha.
bool search_dirigida(NodoArbolKario*& P, const uchar* x, int direccion) {
    // Si no hay nodo inicial o la clave es nula, no se puede buscar.
    if (P == nullptr || x == nullptr) {
        return false;
    }

    NodoArbolKario* actual = P;
    NodoArbolKario* ultimo_valido = P; 
    bool primer_paso = true;           

    while (actual != nullptr) {
        ultimo_valido = actual;

        auto pos_clave = std::lower_bound(
            actual->claves.begin(), actual->claves.end(), x,
            [](const uchar* a, const uchar* b) { return comparar_cadenas(a, b) < 0; });
        size_t indice = static_cast<size_t>(std::distance(actual->claves.begin(), pos_clave));

        if (indice < actual->claves.size() && comparar_cadenas(actual->claves[indice], x) == 0) {
            P = actual;
            return true;
        }

        // Elige el siguiente hijo según la dirección.
        NodoArbolKario* siguiente = nullptr;
        if (primer_paso && direccion == 1) {
            siguiente = (!actual->hijos.empty() && actual->hijos.front() != nullptr)
                            ? actual->hijos.front()
                            : (indice < actual->hijos.size() ? actual->hijos[indice] : nullptr);
            primer_paso = false;
        } else if (primer_paso && direccion == 2) {
            size_t idx_der = actual->claves.size();
            siguiente = (idx_der < actual->hijos.size() && actual->hijos[idx_der] != nullptr)
                            ? actual->hijos[idx_der]
                            : (indice < actual->hijos.size() ? actual->hijos[indice] : nullptr);
            primer_paso = false;
        } else {
            siguiente = (indice < actual->hijos.size()) ? actual->hijos[indice] : nullptr;
            primer_paso = false;
        }

        if (siguiente == nullptr) {
            break;
        }
        actual = siguiente;
    }

    // No se encontró x y deja P en el utimos nodo visitado.
    P = ultimo_valido;
    return false;
}

// Intenta primero desde P y si falla rescata desde raiz en modo descendente (0).
bool search(NodoArbolKario*& P, const uchar* x, int direccion, NodoArbolKario* raiz = nullptr) {
    if (search_dirigida(P, x, direccion)) {
        return true;
    }
    if (raiz != nullptr && P != raiz) {
        NodoArbolKario* desde_raiz = raiz;
        if (search_dirigida(desde_raiz, x, 0)) {
            P = desde_raiz;
            return true;
        }
    }
    return false;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        cerr << "Uso: " << argv[0] << " <K> <REP>" << endl;
        return 1;
    }

    int max_claves = std::stoi(argv[1]);
    int repeticiones = std::stoi(argv[2]);
    if (max_claves < 1) {
        cerr << "K debe ser >= 1" << endl;
        return 1;
    }

    // 1. D1.txt
    auto inicio_construccion = chrono::high_resolution_clock::now();
    NodoArbolKario* raiz = nullptr;

    ifstream archivoD1("Datos/D1.txt");
    if (!archivoD1) {
        cerr << "Error al abrir Datos/D1.txt" << endl;
        return 1;
    }

    string palabra;
    long long total_palabras = 0;
    size_t memoria_bytes = 0;

    while (archivoD1 >> palabra) {
        if (insertar_clave(raiz, palabra, max_claves)) {
            total_palabras++;
            size_t memoria_actual = calcular_memoria_arbol(raiz);
            if (memoria_actual > memoria_bytes) {
                memoria_bytes = memoria_actual;
            }
        }
    }
    archivoD1.close();

    auto fin_construccion = chrono::high_resolution_clock::now();
    double tiempo_construccion_seg = chrono::duration<double>(fin_construccion - inicio_construccion).count();
    size_t memoria_tras_construccion_bytes = calcular_memoria_arbol(raiz);

    // Búsqueda
    vector<string> muestra_d1;
    ifstream archivoD1_busqueda("Datos/D1.txt");
    string palabra_busqueda;
    while (archivoD1_busqueda >> palabra_busqueda) {
        muestra_d1.push_back(palabra_busqueda);
    }
    archivoD1_busqueda.close();

    long long busquedas_exitosas = 0;
    long long busquedas_fallidas = 0;
    double tiempo_busqueda_seg = 0.0;

    if (!muestra_d1.empty() && repeticiones > 0 && raiz != nullptr) {
        std::srand(42);

        vector<uchar*> consultas;
        consultas.reserve(static_cast<size_t>(repeticiones));
        for (int i = 0; i < repeticiones; ++i) {
            size_t idx = static_cast<size_t>(std::rand()) % muestra_d1.size();
            consultas.push_back(duplicar_clave(muestra_d1[idx]));
        }

        NodoArbolKario* P = raiz;
        auto inicio_busqueda = chrono::high_resolution_clock::now();
        for (int i = 0; i < repeticiones; ++i) {
            int dir = (i % 2 == 0) ? 1 : 2;
            if (search(P, consultas[i], dir, raiz)) {
                busquedas_exitosas++;
            } else {
                busquedas_fallidas++;
            }
            if (P == nullptr) { 
                P = raiz;
            }
        }
        auto fin_busqueda = chrono::high_resolution_clock::now();
        tiempo_busqueda_seg = chrono::duration<double>(fin_busqueda - inicio_busqueda).count();

        for (uchar* c : consultas) {
            delete[] c;
        }
    }

    // 2. Inserción y eliminación D2.txt
    auto inicio_d2 = chrono::high_resolution_clock::now();
    double tiempo_insercion_d2_seg = 0.0;
    double tiempo_eliminacion_d2_seg = 0.0;
    long long inserciones_exitosas = 0;
    long long eliminaciones_exitosas = 0;
    long long eliminaciones_fallidas = 0;
    int numero_operacion = 0;

    ifstream archivoD2("Datos/D2.txt");
    if (!archivoD2) {
        cerr << "Error al abrir Datos/D2.txt" << endl;
        liberar_arbol(raiz);
        return 1;
    }

    while (archivoD2 >> palabra) {
        if (numero_operacion % 2 == 0) {
            auto inicio_op = chrono::high_resolution_clock::now();
            bool insercion_ok = insertar_clave(raiz, palabra, max_claves);
            auto fin_op = chrono::high_resolution_clock::now();
            tiempo_insercion_d2_seg += chrono::duration<double>(fin_op - inicio_op).count();

            if (insercion_ok) {
                total_palabras++;
                inserciones_exitosas++;
                size_t memoria_actual = calcular_memoria_arbol(raiz);
                if (memoria_actual > memoria_bytes) {
                    memoria_bytes = memoria_actual;
                }
            }
        } else {
            uchar* clave_a_eliminar = duplicar_clave(palabra);
            bool eliminacion_ok = false;
            auto inicio_op = chrono::high_resolution_clock::now();
            eliminar_clave(raiz, clave_a_eliminar, eliminacion_ok);
            auto fin_op = chrono::high_resolution_clock::now();
            tiempo_eliminacion_d2_seg += chrono::duration<double>(fin_op - inicio_op).count();
            delete[] clave_a_eliminar;

            if (eliminacion_ok) {
                total_palabras--;
                eliminaciones_exitosas++;
            } else {
                eliminaciones_fallidas++;
            }
        }
        numero_operacion++;
    }
    archivoD2.close();

    auto fin_d2 = chrono::high_resolution_clock::now();
    double tiempo_total_d2_seg = chrono::duration<double>(fin_d2 - inicio_d2).count();
    size_t memoria_final_bytes = calcular_memoria_arbol(raiz);

    cout << "Tiempo de construccion: " << tiempo_construccion_seg << " s\n";
    cout << "Tiempo de busqueda: " << tiempo_busqueda_seg << " s (exitosas: " << busquedas_exitosas << ", fallidas: " << busquedas_fallidas << ")\n";
    cout << "Tiempo de insercion (D2): " << tiempo_insercion_d2_seg  << "  inserciones: " << inserciones_exitosas << ")\n";
    cout << "Tiempo de eliminacion (D2): " << tiempo_eliminacion_d2_seg<< "  eliminacion: " << eliminaciones_exitosas << ", Del fallo: " << eliminaciones_fallidas << ")\n";
    cout << "Tiempo total inserciones e eliminiacion (D2): " << tiempo_total_d2_seg << " s\n";
    cout << "Cantidad final de palabras: " << total_palabras << "\n";
    cout << "Memoria construccion: " << memoria_tras_construccion_bytes << " bytes\n";
    cout << "Memoria final : " << memoria_final_bytes << " bytes\n";
    cout << " memoria : " << memoria_bytes << " bytes\n";

    liberar_arbol(raiz);
    return 0;
}
