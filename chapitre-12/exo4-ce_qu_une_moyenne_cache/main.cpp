#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    long long budget = 0;
    long long n = 0;
    if (!(std::cin >> budget >> n)) {
        budget = 0;
        n = 0;
    }
    std::vector<long long> durees;
    for (long long i = 0; i < n; ++i) {
        long long d = 0;
        if (!(std::cin >> d)) {
            break;
        }
        durees.push_back(d);
    }
    long long moyenne = 0;
    long long mediane = 0;
    long long maximum = 0;
    long long depassements = 0;
    long long pire = 0;
    if (!durees.empty()) {
        long long somme = 0;
        long long suite = 0;
        for (long long d : durees) {
            somme += d;
            if (d > maximum) {
                maximum = d;
            }
            if (d > budget) {
                ++depassements;
                ++suite;
                if (suite > pire) {
                    pire = suite;
                }
            } else {
                suite = 0;
            }
        }
        long long taille = static_cast<long long>(durees.size());
        moyenne = somme / taille;
        std::vector<long long> triees = durees;
        std::sort(triees.begin(), triees.end());
        if (taille % 2 == 1) {
            mediane = triees[taille / 2];
        } else {
            mediane = (triees[taille / 2 - 1] + triees[taille / 2]) / 2;
        }
    }
    std::cout << "MOYENNE " << moyenne << "\n";
    std::cout << "MEDIANE " << mediane << "\n";
    std::cout << "MAXIMUM " << maximum << "\n";
    std::cout << "DEPASSEMENTS " << depassements << "\n";
    std::cout << "PIRE SUITE " << pire << "\n";
    return 0;
}
