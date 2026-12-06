#include <iostream>
#include <string>

int main() {
    long long seuil = 0;
    long long cadenceMin = 0;
    long long n = 0;
    if (!(std::cin >> seuil >> cadenceMin)) {
        seuil = 0;
        cadenceMin = 0;
    } else if (!(std::cin >> n)) {
        n = 0;
    }
    long long attentes = 0;
    long long saines = 0;
    for (long long i = 0; i < n; ++i) {
        std::string nom;
        long long gpu = 0;
        long long cpu = 0;
        long long cadence = 0;
        if (!(std::cin >> nom >> gpu >> cpu >> cadence)) {
            break;
        }
        bool gpuGrand = gpu >= seuil;
        bool cpuGrand = cpu >= seuil;
        std::string verdict;
        if (gpuGrand && cpuGrand) {
            verdict = gpu >= cpu ? "LES DEUX GPU" : "LES DEUX CPU";
        } else if (gpuGrand) {
            verdict = "CARTE";
        } else if (cpuGrand) {
            verdict = "PROCESSEUR";
        } else if (cadence < cadenceMin) {
            verdict = "ATTENTE";
            ++attentes;
        } else {
            verdict = "RIEN A FAIRE";
            ++saines;
        }
        std::cout << nom << " " << verdict << "\n";
    }
    std::cout << "ATTENTES " << attentes << "\n";
    std::cout << "SAINES " << saines << "\n";
    return 0;
}
