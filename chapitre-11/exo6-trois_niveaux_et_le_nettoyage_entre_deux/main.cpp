#include <iostream>
#include <string>

int main() {
    const std::string niveaux[3] = { "CASQUE", "CARTE", "LOGICIEL" };

    int n = 0;
    if (!(std::cin >> n)) {
        std::cout << "CASQUES 0\n";
        std::cout << "HYBRIDES 0\n";
        return 0;
    }

    int casques = 0;
    int hybrides = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        int aboutit[3] = { 0, 0, 0 };
        int nettoie = 0;
        if (!(std::cin >> nom >> aboutit[0] >> aboutit[1] >> aboutit[2] >> nettoie)) {
            break;
        }

        int descentes = 3;
        for (int k = 0; k < 3; ++k) {
            if (aboutit[k] != 0) {
                descentes = k;
                break;
            }
        }

        const std::string retenu = descentes < 3 ? niveaux[descentes] : "AUCUN";
        const bool hybride = descentes >= 1 && nettoie == 0;

        if (descentes == 0) {
            ++casques;
        }
        if (hybride) {
            ++hybrides;
        }

        std::cout << nom << " " << retenu << " " << descentes << " "
                  << (hybride ? "HYBRIDE" : "PROPRE") << "\n";
    }

    std::cout << "CASQUES " << casques << "\n";
    std::cout << "HYBRIDES " << hybrides << "\n";
    return 0;
}
