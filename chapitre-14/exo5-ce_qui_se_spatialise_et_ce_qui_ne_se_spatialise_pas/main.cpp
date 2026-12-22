#include <iostream>
#include <string>

int main() {
    long long salle;
    int n;
    std::cin >> salle >> n;
    int fautes = 0;
    int correctes = 0;
    for (int i = 0; i < n; i++) {
        std::string son;
        int spatialise;
        long long portee;
        std::cin >> son >> spatialise >> portee;
        bool vivant = son == "PORTE_QUI_GRINCE" || son == "PAS_DANS_LE_COULOIR" || son == "PLUIE";
        bool interne = son == "MUSIQUE_AMBIANCE" || son == "CLIC_INTERFACE";
        interne = interne || son == "VOIX_NARRATION";
        std::string verdict;
        if (!vivant && !interne) {
            verdict = "INCONNU";
        } else if (vivant && spatialise == 0) {
            verdict = "A SPATIALISER";
        } else if (interne && spatialise == 1) {
            verdict = "SPATIALISE A TORT";
        } else if (vivant && portee > 5 * salle) {
            verdict = "PORTEE TROP GRANDE";
        } else {
            verdict = "OK";
        }
        if (verdict == "OK") {
            correctes++;
        } else if (verdict != "INCONNU") {
            fautes++;
        }
        std::cout << son << " " << verdict << "\n";
    }
    std::cout << "FAUTES " << fautes << "\n";
    std::cout << "CORRECTES " << correctes << "\n";
    return 0;
}
