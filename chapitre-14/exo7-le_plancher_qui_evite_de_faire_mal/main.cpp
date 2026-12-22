#include <iostream>
#include <string>

int main() {
    long long minimale;
    int n;
    std::cin >> minimale >> n;
    int planchers = 0;
    int dangereux = 0;
    for (int i = 0; i < n; i++) {
        std::string nom;
        long long distance;
        std::cin >> nom >> distance;
        long long retenue = distance > minimale ? distance : minimale;
        long long avec = retenue == 0 ? 0 : minimale * 1000 / retenue;
        bool plafonnee = distance < minimale;
        std::cout << nom << " " << avec << " ";
        if (distance == 0) {
            std::cout << "INFINI";
            dangereux++;
        } else {
            long long sans = minimale * 1000 / distance;
            std::cout << sans;
            if (sans >= 10000) {
                dangereux++;
            }
        }
        std::cout << " " << (plafonnee ? "PLANCHER" : "OK") << "\n";
        if (plafonnee) {
            planchers++;
        }
    }
    std::cout << "PLANCHERS " << planchers << "\n";
    std::cout << "DANGEREUX " << dangereux << "\n";
    return 0;
}
