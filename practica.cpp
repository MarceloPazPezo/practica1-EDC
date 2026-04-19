// g++ -std=c++11 -O3 -DNDEBUG -I sdsl-lite/include generar.cpp practica.cpp -o practica -lsdsl -ldivsufsort -ldivsufsort64

#include <sdsl/bit_vectors.hpp>

#include "generar.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <dirent.h>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;
using namespace sdsl;

static void mostrarUso(const char* prog) {
    cerr << "Uso:\n";
    cerr << "  " << prog << " generate <out_dir> [min_exp=6] [max_exp=10] [min_val=1] [max_val=100]\n";
    cerr << "  " << prog << " run <input_dir> [queries=10000] [--out archivo.csv]\n";
    cerr << "      (si no se usa --out, guarda en resultados.csv)\n";
    cerr << "  " << prog << " demo [queries=10000] [--i indice]\n";
    cerr << "      (usa un arreglo conocido de 4 elementos)\n";
}

static uint64_t parsearU64(const string& s, const string& campo) {
    char* end = NULL;
    unsigned long long v = strtoull(s.c_str(), &end, 10);
    if (*s.c_str() == '\0' || *end != '\0') {
        throw runtime_error("Valor invalido para " + campo + ": " + s);
    }
    return static_cast<uint64_t>(v);
}

static mt19937_64 crearRngAleatorio() {
    random_device rd;
    return mt19937_64((static_cast<uint64_t>(rd()) << 32) ^ rd());
}

static vector<uint64_t> leerSecuencia(const string& archivo) {
    ifstream in(archivo.c_str());
    if (!in) {
        throw runtime_error("No se pudo abrir archivo: " + archivo);
    }

    vector<uint64_t> seq;
    uint64_t x = 0;
    while (in >> x) {
        if (x == 0) {
            throw runtime_error("La secuencia contiene un 0. Solo se permiten enteros positivos.");
        }
        seq.push_back(x);
    }
    if (seq.empty()) {
        throw runtime_error("Archivo vacio o invalido: " + archivo);
    }
    return seq;
}

static vector<string> listarArchivosTxt(const string& dir) {
    DIR* carpeta = opendir(dir.c_str());
    if (!carpeta) {
        throw runtime_error("No se pudo abrir directorio: " + dir);
    }

    vector<string> archivos;
    dirent* ent = NULL;
    while ((ent = readdir(carpeta)) != NULL) {
        string nombre = ent->d_name;
        if (nombre == "." || nombre == "..") {
            continue;
        }
        if (nombre.size() >= 4 && nombre.substr(nombre.size() - 4) == ".txt") {
            archivos.push_back(dir + "/" + nombre);
        }
    }
    closedir(carpeta);
    sort(archivos.begin(), archivos.end(), [](const string& a, const string& b) {
        auto extraerNumeroFinal = [](const string& s) -> uint64_t {
            size_t fin = s.find_last_of('.');
            if (fin == string::npos) {
                fin = s.size();
            }
            size_t ini = fin;
            while (ini > 0 && isdigit(static_cast<unsigned char>(s[ini - 1]))) {
                --ini;
            }
            if (ini == fin) {
                return 0;
            }
            return static_cast<uint64_t>(strtoull(s.substr(ini, fin - ini).c_str(), NULL, 10));
        };

        uint64_t na = extraerNumeroFinal(a);
        uint64_t nb = extraerNumeroFinal(b);
        if (na != nb) {
            return na < nb;
        }
        return a < b;
    });
    return archivos;
}

static void escribirFilaCsv(ostream& out, const string& archivo, uint64_t n, const string& estructura, double tamMb,
                            double tiempoUs) {
    out << archivo << "," << n << "," << estructura << "," << fixed << setprecision(6) << tamMb << "," << tiempoUs
        << "\n";
}

static void escribirFilaTabla(ostream& out, const string& archivo, uint64_t n, const string& estructura, double tamMb,
                              double tiempoUs) {
    out << left << setw(26) << archivo << right << setw(6) << n << "  " << left << setw(54) << estructura << right
        << setw(12) << fixed << setprecision(6) << tamMb << setw(14) << tiempoUs << "\n";
}

static void escribirResultadosEstructuras(ostream& outCsv, const string& archivo, uint64_t nVals,
                                          const bit_vector& unarioBase, const vector<uint64_t>& sumasParciales,
                                          uint64_t consultas, ostream* outTabla = NULL) {
    uint64_t n = sumasParciales.size() - 1;

    {
        bit_vector b = unarioBase;
        rank_support_v<> rank1(&b);
        select_support_mcl<> select1(&b);
        for (uint64_t i = 1; i <= n; ++i) {
            if (select1(i) + 1 != sumasParciales[i] || rank1(select1(i) + 1) != i) {
                throw runtime_error("Fallo de correctitud en bit_vector");
            }
        }

        mt19937_64 rng = crearRngAleatorio();
        uniform_int_distribution<uint64_t> dist(1, n);
        volatile uint64_t acumulador = 0;
        auto t0 = chrono::high_resolution_clock::now();
        for (uint64_t q = 0; q < consultas; ++q) {
            acumulador += select1(dist(rng)) + 1;
        }
        auto t1 = chrono::high_resolution_clock::now();
        (void)acumulador;

        double tamMb = size_in_mega_bytes(b) + size_in_mega_bytes(rank1) + size_in_mega_bytes(select1);
        double tiempoUs =
            chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count() / static_cast<double>(consultas) / 1000.0;
        escribirFilaCsv(outCsv, archivo, nVals, "bit_vector + rank_support_v + select_support_mcl", tamMb, tiempoUs);
        if (outTabla) {
            escribirFilaTabla(*outTabla, archivo, nVals, "bit_vector + rank_support_v + select_support_mcl", tamMb,
                              tiempoUs);
        }
    }

    {
        rrr_vector<> b(unarioBase);
        rrr_vector<>::rank_1_type rank1(&b);
        rrr_vector<>::select_1_type select1(&b);
        for (uint64_t i = 1; i <= n; ++i) {
            if (select1(i) + 1 != sumasParciales[i] || rank1(select1(i) + 1) != i) {
                throw runtime_error("Fallo de correctitud en rrr_vector");
            }
        }

        mt19937_64 rng = crearRngAleatorio();
        uniform_int_distribution<uint64_t> dist(1, n);
        volatile uint64_t acumulador = 0;
        auto t0 = chrono::high_resolution_clock::now();
        for (uint64_t q = 0; q < consultas; ++q) {
            acumulador += select1(dist(rng)) + 1;
        }
        auto t1 = chrono::high_resolution_clock::now();
        (void)acumulador;

        double tamMb = size_in_mega_bytes(b) + size_in_mega_bytes(rank1) + size_in_mega_bytes(select1);
        double tiempoUs =
            chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count() / static_cast<double>(consultas) / 1000.0;
        escribirFilaCsv(outCsv, archivo, nVals, "rrr_vector + rank_support_rrr + select_support_rrr", tamMb, tiempoUs);
        if (outTabla) {
            escribirFilaTabla(*outTabla, archivo, nVals, "rrr_vector + rank_support_rrr + select_support_rrr", tamMb,
                              tiempoUs);
        }
    }

    {
        sd_vector<> b(unarioBase);
        sd_vector<>::rank_1_type rank1(&b);
        sd_vector<>::select_1_type select1(&b);
        for (uint64_t i = 1; i <= n; ++i) {
            if (select1(i) + 1 != sumasParciales[i] || rank1(select1(i) + 1) != i) {
                throw runtime_error("Fallo de correctitud en sd_vector");
            }
        }

        mt19937_64 rng = crearRngAleatorio();
        uniform_int_distribution<uint64_t> dist(1, n);
        volatile uint64_t acumulador = 0;
        auto t0 = chrono::high_resolution_clock::now();
        for (uint64_t q = 0; q < consultas; ++q) {
            acumulador += select1(dist(rng)) + 1;
        }
        auto t1 = chrono::high_resolution_clock::now();
        (void)acumulador;

        double tamMb = size_in_mega_bytes(b) + size_in_mega_bytes(rank1) + size_in_mega_bytes(select1);
        double tiempoUs =
            chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count() / static_cast<double>(consultas) / 1000.0;
        escribirFilaCsv(outCsv, archivo, nVals, "sd_vector + rank_support_sd + select_support_sd", tamMb, tiempoUs);
        if (outTabla) {
            escribirFilaTabla(*outTabla, archivo, nVals, "sd_vector + rank_support_sd + select_support_sd", tamMb,
                              tiempoUs);
        }
    }
}

static void imprimirBitVectorConIndices(const bit_vector& bv) {
    cout << "BitVector unario: ";
    for (size_t i = 0; i < bv.size(); ++i) {
        cout << static_cast<int>(bv[i]);
        if (i + 1 < bv.size()) {
            cout << " ";
        }
    }
    cout << "\n";

    cout << "Indices:          ";
    for (size_t i = 0; i < bv.size(); ++i) {
        cout << i;
        if (i + 1 < bv.size()) {
            cout << " ";
        }
    }
    cout << "\n";
}

template <class RankT, class SelectT>
static void validarYMostrarDemo(const string& nombre, const RankT& rank1, const SelectT& select1,
                                const vector<uint64_t>& sumasParciales, uint64_t i) {
    uint64_t n = sumasParciales.size() - 1;
    for (uint64_t j = 1; j <= n; ++j) {
        uint64_t selJ = select1(j);
        uint64_t sumJ = selJ + 1;
        uint64_t backJ = rank1(selJ + 1);
        if (sumJ != sumasParciales[j] || backJ != j) {
            throw runtime_error("Fallo de correctitud en demo para " + nombre);
        }
    }

    uint64_t sel = select1(i);
    uint64_t sumI = sel + 1;
    uint64_t esperado = sumasParciales[i];
    uint64_t back = rank1(sel + 1);
    cout << "\nEstructura: " << nombre << "\n";
    cout << "  Paso 1: select1(" << i << ") = " << sel << "\n";
    cout << "  Paso 2: sum(" << i << ") = select1(" << i << ") + 1 = " << sel << " + 1 = " << sumI << "\n";
    cout << "  Paso 3: suma esperada = " << esperado << "\n";
    cout << "  Paso 4: rank1(select1(" << i << ") + 1) = rank1(" << (sel + 1) << ") = " << back << "\n";
    cout << "  Resultado: OK\n";
}

int main(int argc, char** argv) {
    try {
        if (argc < 2) {
            mostrarUso(argv[0]);
            return 1;
        }

        string modo = argv[1];
        if (modo == "generate") {
            if (argc < 3) {
                mostrarUso(argv[0]);
                return 1;
            }
            string outDir = argv[2];
            uint64_t minExp = (argc >= 4) ? parsearU64(argv[3], "min_exp") : 6;
            uint64_t maxExp = (argc >= 5) ? parsearU64(argv[4], "max_exp") : 10;
            uint64_t minVal = (argc >= 6) ? parsearU64(argv[5], "min_val") : 1;
            uint64_t maxVal = (argc >= 7) ? parsearU64(argv[6], "max_val") : 100;
            return ejecutarGenerate(outDir, minExp, maxExp, minVal, maxVal);
        }

        if (modo == "run") {
            if (argc < 3) {
                mostrarUso(argv[0]);
                return 1;
            }
            string dir = argv[2];
            string outCsv = "resultados.csv";
            uint64_t consultas = 10000;
            int posArg = 3;

            if (argc >= 4) {
                string maybeQueries = argv[3];
                if (!maybeQueries.empty() && maybeQueries[0] != '-') {
                    consultas = parsearU64(maybeQueries, "queries");
                    posArg = 4;
                }
            }

            while (posArg < argc) {
                string opt = argv[posArg];
                if (opt == "--out") {
                    if (posArg + 1 >= argc) {
                        throw runtime_error("Falta ruta de salida luego de --out");
                    }
                    outCsv = argv[posArg + 1];
                    posArg += 2;
                    continue;
                }
                throw runtime_error("Parametro invalido para run: " + opt);
            }

            vector<string> archivos = listarArchivosTxt(dir);
            if (archivos.empty()) {
                throw runtime_error("No se encontraron .txt en: " + dir);
            }

            unique_ptr<ofstream> outFile;
            outFile.reset(new ofstream(outCsv.c_str()));
            if (!(*outFile)) {
                throw runtime_error("No se pudo crear archivo: " + outCsv);
            }

            (*outFile) << "CSV: file,n,structure,size_mb,avg_sum_us\n";
            cout << "Resultados run (tambien guardados en CSV):\n";
            cout << left << setw(26) << "Archivo" << right << setw(6) << "n" << "  " << left << setw(54)
                 << "Estructura" << right << setw(12) << "Size(MB)" << setw(14) << "AvgSum(us)" << "\n";
            cout << string(112, '-') << "\n";

            for (size_t k = 0; k < archivos.size(); ++k) {
                vector<uint64_t> seq = leerSecuencia(archivos[k]);

                vector<uint64_t> sumasParciales(seq.size() + 1, 0);
                for (size_t i = 0; i < seq.size(); ++i) {
                    sumasParciales[i + 1] = sumasParciales[i] + seq[i];
                }

                bit_vector unario(sumasParciales.back(), 0);
                uint64_t pos = 0;
                for (size_t i = 0; i < seq.size(); ++i) {
                    pos += seq[i];
                    unario[pos - 1] = 1;
                }

                escribirResultadosEstructuras(*outFile, archivos[k], seq.size(), unario, sumasParciales, consultas,
                                              &cout);
            }
            cout << "CSV guardado en: " << outCsv << "\n";
            return 0;
        }

        if (modo == "demo") {
            uint64_t consultas = 10000;
            uint64_t iDemo = 0;
            int posArg = 2;

            if (argc >= 3) {
                string maybeQueries = argv[2];
                if (!maybeQueries.empty() && maybeQueries[0] != '-') {
                    consultas = parsearU64(maybeQueries, "queries");
                    posArg = 3;
                }
            }

            while (posArg < argc) {
                string opt = argv[posArg];
                if (opt == "--i") {
                    if (posArg + 1 >= argc) {
                        throw runtime_error("Falta indice luego de --i");
                    }
                    iDemo = parsearU64(argv[posArg + 1], "i");
                    posArg += 2;
                    continue;
                }
                throw runtime_error("Parametro invalido para demo: " + opt);
            }

            vector<uint64_t> seq = {2, 4, 1, 1};

            vector<uint64_t> sumasParciales(seq.size() + 1, 0);
            for (size_t i = 0; i < seq.size(); ++i) {
                sumasParciales[i + 1] = sumasParciales[i] + seq[i];
            }

            bit_vector unario(sumasParciales.back(), 0);
            uint64_t pos = 0;
            for (size_t i = 0; i < seq.size(); ++i) {
                pos += seq[i];
                unario[pos - 1] = 1;
            }

            uint64_t nDemo = seq.size();
            if (iDemo == 0) {
                iDemo = 2;
            }
            if (iDemo > nDemo) {
                throw runtime_error("El indice de demo es mayor que n. Rango valido: 1.." + to_string(nDemo));
            }

            cout << "Entrada: [2,4,1,1]\n";
            imprimirBitVectorConIndices(unario);
            cout << "Indice seleccionado i: " << iDemo << "\n";
            cout << "Suma esperada (sumasParciales[" << iDemo << "]): " << sumasParciales[iDemo] << "\n";
            cout << "Chequeo por estructura:\n";

            {
                bit_vector b = unario;
                rank_support_v<> rank1(&b);
                select_support_mcl<> select1(&b);
                validarYMostrarDemo("bit_vector + rank_support_v + select_support_mcl", rank1, select1, sumasParciales,
                                    iDemo);
            }
            {
                rrr_vector<> b(unario);
                rrr_vector<>::rank_1_type rank1(&b);
                rrr_vector<>::select_1_type select1(&b);
                validarYMostrarDemo("rrr_vector + rank_support_rrr + select_support_rrr", rank1, select1, sumasParciales,
                                    iDemo);
            }
            {
                sd_vector<> b(unario);
                sd_vector<>::rank_1_type rank1(&b);
                sd_vector<>::select_1_type select1(&b);
                validarYMostrarDemo("sd_vector + rank_support_sd + select_support_sd", rank1, select1, sumasParciales,
                                    iDemo);
            }

            cout << "\nResultados demo:\n";
            cout << left << setw(26) << "Dataset" << right << setw(6) << "n" << "  " << left << setw(54)
                 << "Estructura" << right << setw(12) << "Size(MB)" << setw(14) << "AvgSum(us)" << "\n";
            cout << string(112, '-') << "\n";
            ostringstream csvDemo;
            escribirResultadosEstructuras(csvDemo, "demo_array", seq.size(), unario, sumasParciales, consultas, &cout);
            return 0;
        }

        mostrarUso(argv[0]);
        return 1;
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << "\n";
        return 2;
    }
}
