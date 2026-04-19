#include "generar.hpp"

#include <cerrno>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <sys/stat.h>
#include <sys/types.h>
#include <vector>

using namespace std;

static void crearDirectorioRecursivo(const string& ruta) {
    if (ruta.empty()) {
        throw runtime_error("La ruta de salida no puede ser vacia");
    }

    string actual;
    for (size_t i = 0; i < ruta.size(); ++i) {
        char c = ruta[i];
        actual.push_back(c);
        if (c != '/' && i + 1 != ruta.size()) {
            continue;
        }
        if (actual == "/") {
            continue;
        }
        if (mkdir(actual.c_str(), 0755) != 0 && errno != EEXIST) {
            throw runtime_error("No se pudo crear directorio: " + actual);
        }
    }

    if (mkdir(ruta.c_str(), 0755) != 0 && errno != EEXIST) {
        throw runtime_error("No se pudo crear directorio: " + ruta);
    }
}

int ejecutarGenerate(const string& outDir, uint64_t minExp, uint64_t maxExp, uint64_t minVal, uint64_t maxVal) {
    if (minExp > maxExp) {
        throw runtime_error("min_exp no puede ser mayor que max_exp");
    }
    if (minVal == 0 || minVal > maxVal) {
        throw runtime_error("Rango invalido: debe cumplirse 1 <= min_val <= max_val");
    }

    random_device rd;
    mt19937_64 rng((static_cast<uint64_t>(rd()) << 32) ^ rd());
    uniform_int_distribution<uint64_t> dist(minVal, maxVal);

    crearDirectorioRecursivo(outDir);

    cout << "Generando en: " << outDir << "\n";
    for (uint64_t e = minExp; e <= maxExp; ++e) {
        uint64_t n = uint64_t(1) << e;
        vector<uint64_t> seq(n, 0);
        for (uint64_t i = 0; i < n; ++i) {
            seq[i] = dist(rng);
        }

        string archivo = outDir + "/data_2pow" + to_string(e) + ".txt";
        ofstream out(archivo.c_str());
        if (!out) {
            throw runtime_error("No se pudo crear archivo: " + archivo);
        }

        for (size_t i = 0; i < seq.size(); ++i) {
            if (i > 0) {
                out << ' ';
            }
            out << seq[i];
        }
        out << '\n';
        cout << "  creado: " << archivo << " (" << n << " valores)\n";
    }
    return 0;
}
