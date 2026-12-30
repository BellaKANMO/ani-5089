#include <algorithm>
#include <iostream>
#include <string>

int main() {
    long long taille = 0, poses = 0, entete = 0;
    int n = 0;
    std::cin >> taille >> poses >> entete >> n;
    const long long poids = taille * poses + entete;
    long long maximum = 0, minimum = 0;
    std::string nom;
    long long personnes = 0, cadence = 0;
    for (int i = 0; i < n && std::cin >> nom >> personnes >> cadence; i++) {
        long long debit = poids * personnes * cadence;
        std::cout << nom << ' ' << poids << ' ' << debit << ' ' << debit * 100 / 1024 << '\n';
        maximum = std::max(maximum, debit);
        minimum = i == 0 ? debit : std::min(minimum, debit);
    }
    long long rapport = minimum == 0 ? 0 : maximum * 100 / minimum;
    std::cout << "MAXIMUM " << maximum << '\n' << "RAPPORT " << rapport << '\n';
}
