#include <iostream>
#include <string>

int main() {
    const char* chemins[] = {"ENV", "LOADER", "DIRECT", "SIM"};
    int n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }
    int casques = 0;
    int replis = 0;
    int refus = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        int etat[4];
        if (!(std::cin >> nom >> etat[0] >> etat[1] >> etat[2] >> etat[3])) {
            break;
        }
        int retenu = -1;
        for (int j = 0; j < 4 && retenu < 0; ++j) {
            if (etat[j] != 0) {
                retenu = j;
            }
        }
        if (retenu < 0) {
            std::cout << nom << " AUCUN\n";
            ++refus;
        } else {
            std::cout << nom << " " << chemins[retenu] << "\n";
            if (retenu == 3) {
                ++replis;
            } else {
                ++casques;
            }
        }
    }
    std::cout << "CASQUES " << casques << "\n";
    std::cout << "REPLIS " << replis << "\n";
    std::cout << "REFUS " << refus << "\n";
    return 0;
}
