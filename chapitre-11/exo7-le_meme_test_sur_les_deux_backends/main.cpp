#include <cstdlib>
#include <iostream>
#include <string>

int main() {
    long long tolerance = 0;
    long long n = 0;
    if (!(std::cin >> tolerance >> n)) {
        std::cout << "DIVERGENTS 0\n";
        std::cout << "PROUVE 0\n";
        return 0;
    }

    long long divergents = 0;
    long long mesures = 0;

    for (long long i = 0; i < n; ++i) {
        std::string nom;
        long long sim = 0;
        long long casque = 0;
        if (!(std::cin >> nom >> sim >> casque)) {
            break;
        }
        ++mesures;

        const long long ecart = std::llabs(sim - casque);

        std::string verdict = "DIVERGE";
        if (ecart == 0) {
            verdict = "IDENTIQUE";
        } else if (ecart <= tolerance) {
            verdict = "TOLERE";
        } else {
            ++divergents;
        }

        std::cout << nom << " " << ecart << " " << verdict << "\n";
    }

    const int prouve = (mesures > 0 && divergents == 0) ? 1 : 0;
    std::cout << "DIVERGENTS " << divergents << "\n";
    std::cout << "PROUVE " << prouve << "\n";
    return 0;
}
