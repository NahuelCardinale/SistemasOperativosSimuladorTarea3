#include <algorithm>
#include <chrono>
#include <csignal>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using namespace std;

const long long PTR = 4;

struct Archivo {
    int id;
    long long bytes;
    vector<int> datos;
    vector<int> indices;
    long long porIndice;
};

int metodo;
long long B, minKB, maxKB;
int N, libres;
vector<int> dueno, sig;
vector<char> tipo;
vector<Archivo> archivos;
int proximoId = 1, creados = 0, eliminados = 0;
long long totalAccesos = 0, nAccesos = 0;
double sumaFrag = 0, maxFrag = 0;
int muestras = 0;
string motivo = "Interrumpido con Ctrl+C";
mt19937 rng(random_device{}());
volatile sig_atomic_t detener = 0;

long long leerEntero(string msg, long long mn, long long mx) {
    while (true) {
        cout << msg;
        string linea;
        if (!getline(cin, linea)) exit(1);
        stringstream ss(linea);
        long long v;
        string resto;
        if (ss >> v && !(ss >> resto) && v >= mn && v <= mx) return v;
        cout << "  Valor invalido, debe ser un entero entre " << mn << " y " << mx << "\n";
    }
}

long long techo(long long a, long long b) { return (a + b - 1) / b; }

void ocupar(int b, int id, char t) { dueno[b] = id; tipo[b] = t; sig[b] = -1; libres--; }
void liberar(int b) { dueno[b] = -1; tipo[b] = '.'; sig[b] = -1; libres++; }

int mayorHueco() {
    int mayor = 0, actual = 0;
    for (int b = 0; b < N; b++) {
        actual = (dueno[b] == -1) ? actual + 1 : 0;
        mayor = max(mayor, actual);
    }
    return mayor;
}

double fragExterna() {
    if (libres == 0) return 0;
    return 100.0 * (1.0 - (double)mayorHueco() / libres);
}

void mapa() {
    if (N > 512) return;
    string letras = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    for (int b = 0; b < N; b++) {
        if (b % 64 == 0) cout << "  ";
        if (dueno[b] == -1) cout << '.';
        else if (tipo[b] == 'I') cout << '#';
        else cout << letras[(dueno[b] - 1) % 52];
        if (b % 64 == 63 || b == N - 1) cout << "\n";
    }
}

bool asignar(Archivo& a, string& error) {
    if (metodo == 1) {
        long long n = techo(a.bytes, B);
        if (n > libres) { error = "espacio insuficiente"; return false; }
        int racha = 0;
        for (int b = 0; b < N; b++) {
            racha = (dueno[b] == -1) ? racha + 1 : 0;
            if (racha == n) {
                for (int i = b - n + 1; i <= b; i++) { ocupar(i, a.id, 'D'); a.datos.push_back(i); }
                return true;
            }
        }
        error = "fragmentacion externa (hay " + to_string(libres) + " bloques libres, mayor hueco " +
                to_string(mayorHueco()) + ", se necesitan " + to_string(n) + ")";
        return false;
    }
    long long nDatos, nIndices = 0;
    if (metodo == 2) {
        nDatos = techo(a.bytes, B - PTR);
    } else {
        nDatos = techo(a.bytes, B);
        long long p = B / PTR;
        a.porIndice = (nDatos <= p) ? p : p - 1;
        nIndices = techo(nDatos, a.porIndice);
    }
    if (nDatos + nIndices > libres) { error = "espacio insuficiente"; return false; }
    for (int b = 0; b < N && (long long)(a.datos.size() + a.indices.size()) < nDatos + nIndices; b++) {
        if (dueno[b] != -1) continue;
        if ((long long)a.indices.size() < nIndices) {
            ocupar(b, a.id, 'I');
            if (!a.indices.empty()) sig[a.indices.back()] = b;
            a.indices.push_back(b);
        } else {
            ocupar(b, a.id, 'D');
            if (!a.datos.empty()) sig[a.datos.back()] = b;
            a.datos.push_back(b);
        }
    }
    return true;
}

bool crear(int t) {
    uniform_int_distribution<long long> d(minKB * 1024, maxKB * 1024);
    Archivo a{proximoId, d(rng), {}, {}, 0};
    string error;
    cout << "[t=" << t << "s] CREAR archivo_" << a.id << " (" << a.bytes << " B) -> ";
    if (!asignar(a, error)) {
        cout << "NO SE PUDO: " << error << "\n";
        motivo = "No se pudo crear archivo_" + to_string(a.id) + ": " + error;
        return false;
    }
    proximoId++;
    creados++;
    cout << a.datos.size() << " bloques de datos (desde el " << a.datos.front() << ")";
    if (metodo == 3) cout << " + " << a.indices.size() << " bloque(s) indice (en el " << a.indices.front() << ")";
    cout << " | libres " << libres << "/" << N << "\n";
    archivos.push_back(a);
    return true;
}

void eliminar(int t) {
    if (archivos.empty()) return;
    uniform_int_distribution<size_t> d(0, archivos.size() - 1);
    size_t i = d(rng);
    for (int b : archivos[i].datos) liberar(b);
    for (int b : archivos[i].indices) liberar(b);
    cout << "[t=" << t << "s] ELIMINAR archivo_" << archivos[i].id << " | libres " << libres << "/" << N
         << " | frag. externa " << fragExterna() << "%\n";
    archivos.erase(archivos.begin() + i);
    eliminados++;
}

void acceder(int t) {
    if (archivos.empty()) return;
    uniform_int_distribution<size_t> d(0, archivos.size() - 1);
    Archivo& a = archivos[d(rng)];
    uniform_int_distribution<long long> dp(0, a.bytes - 1);
    long long pos = dp(rng);
    long long logico = pos / (metodo == 2 ? B - PTR : B);
    int fisico;
    long long accesos;
    if (metodo == 1) {
        fisico = a.datos.front() + logico;
        accesos = 1;
    } else if (metodo == 2) {
        fisico = a.datos.front();
        accesos = 1;
        for (long long i = 0; i < logico; i++) { fisico = sig[fisico]; accesos++; }
    } else {
        int indice = a.indices.front();
        accesos = 1;
        for (long long i = 0; i < logico / a.porIndice; i++) { indice = sig[indice]; accesos++; }
        fisico = a.datos[logico];
        accesos++;
    }
    totalAccesos += accesos;
    nAccesos++;
    cout << "[t=" << t << "s] ACCESO archivo_" << a.id << " posicion " << pos << " -> bloque logico "
         << logico << " -> bloque fisico " << fisico << " | accesos: " << accesos << "\n";
}

void estadisticas(int t) {
    long long indices = 0, punteros = 0;
    for (Archivo& a : archivos) {
        indices += a.indices.size();
        if (metodo == 2) punteros += a.datos.size() * PTR;
    }
    int usados = N - libres;
    cout << "\n========== ESTADISTICAS ==========\n"
         << "Motivo de termino     : " << motivo << "\n"
         << "Tiempo simulado       : " << t << " s\n"
         << "Bloques usados        : " << usados << "/" << N << " (" << 100.0 * usados / N << "%)\n"
         << "Bloques indice        : " << indices << "\n"
         << "Bytes en punteros     : " << punteros << "\n"
         << "Archivos creados      : " << creados << "\n"
         << "Archivos eliminados   : " << eliminados << "\n"
         << "Archivos en disco     : " << archivos.size() << "\n"
         << "Frag. externa actual  : " << fragExterna() << "%\n"
         << "Frag. externa promedio: " << (muestras ? sumaFrag / muestras : 0) << "%\n"
         << "Frag. externa maxima  : " << maxFrag << "%\n"
         << "Promedio de accesos   : " << (nAccesos ? (double)totalAccesos / nAccesos : 0) << "\n"
         << "==================================\n";
    mapa();
}

int main() {
    signal(SIGINT, [](int) { detener = 1; });
    long long discoMB, bloqueKB;
    while (true) {
        discoMB = leerEntero("Tamano del disco (MB): ", 1, 65536);
        bloqueKB = leerEntero("Tamano de bloque (KB): ", 1, discoMB * 1024);
        long long n = discoMB * 1024 / bloqueKB;
        if ((discoMB * 1024) % bloqueKB == 0 && n >= 2 && n <= 4000000) break;
        cout << "  El bloque debe dividir al disco y dar entre 2 y 4000000 bloques\n";
    }
    metodo = leerEntero("Mecanismo (1=contigua, 2=enlazada, 3=indexada): ", 1, 3);
    minKB = leerEntero("Tamano minimo de archivo (KB): ", 1, discoMB * 1024);
    maxKB = leerEntero("Tamano maximo de archivo (KB): ", minKB, discoMB * 1024);

    B = bloqueKB * 1024;
    N = discoMB * 1024 / bloqueKB;
    libres = N;
    dueno.assign(N, -1);
    sig.assign(N, -1);
    tipo.assign(N, '.');
    string nombres[] = {"", "contigua", "enlazada", "indexada"};
    cout << "\nDisco de " << N << " bloques de " << B << " bytes, asignacion " << nombres[metodo] << "\n\n";

    auto inicio = chrono::steady_clock::now();
    int t = 0;
    while (!detener) {
        this_thread::sleep_until(inicio + chrono::seconds(t + 1));
        if (detener) break;
        t++;
        if (t % 2 == 0 && !crear(t)) break;
        if (t >= 30 && t % 5 == 0) {
            eliminar(t);
            acceder(t);
        }
        double f = fragExterna();
        sumaFrag += f;
        muestras++;
        maxFrag = max(maxFrag, f);
        if (t % 10 == 0) mapa();
    }
    estadisticas(t);
    return 0;
}
