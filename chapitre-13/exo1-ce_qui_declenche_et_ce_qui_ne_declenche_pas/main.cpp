#include <cstdio>
#include <iostream>
#include <string>

int main() {
    int n = 0;
    if (!(std::cin >> n)) {
        std::printf("TOTAL 0\nTRES FORTS 0\n");
        return 0;
    }
    long long total = 0;
    int tresForts = 0;
    for (int i = 0; i < n; ++i) {
        std::string mouvement;
        long long secondes = 0;
        if (!(std::cin >> mouvement >> secondes)) {
            break;
        }
        std::string niveau = "INCONNU";
        long long poids = 0;
        if (mouvement == "TOURNER_LA_TETE" || mouvement == "MARCHER") {
            niveau = "NUL";
        } else if (mouvement == "VITESSE_CONSTANTE") {
            niveau = "FAIBLE";
            poids = 1;
        } else if (mouvement == "ACCELERER" || mouvement == "MONTER_DESCENDRE") {
            niveau = "FORT";
            poids = 3;
        } else if (mouvement == "TOURNER_A_LA_MANETTE" || mouvement == "DEPLACE_SANS_LE_VOULOIR") {
            niveau = "TRES_FORT";
            poids = 8;
            ++tresForts;
        }
        const long long score = secondes * poids;
        total += score;
        std::printf("%s %s %lld\n", mouvement.c_str(), niveau.c_str(), score);
    }
    std::printf("TOTAL %lld\n", total);
    std::printf("TRES FORTS %d\n", tresForts);
    return 0;
}
