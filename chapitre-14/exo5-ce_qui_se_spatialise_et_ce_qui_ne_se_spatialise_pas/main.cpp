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
        bool connu = true;
        bool doitEtre = false;
        if (son == "PORTE_QUI_GRINCE" || son == "PAS_DANS_LE_COULOIR" || son == "PLUIE") doitEtre = true;
        else if (son == "MUSIQUE_AMBIANCE" || son == "CLIC_INTERFACE" || son == "VOIX_NARRATION") doitEtre = false;
        else connu = false;
        std::string verdict;
        if (!connu) verdict = "INCONNU";
        else if (doitEtre && spatialise == 0) verdict = "A SPATIALISER";
        else if (!doitEtre && spatialise == 1) verdict = "SPATIALISE A TORT";
        else if (doitEtre && portee > 5 * salle) verdict = "PORTEE TROP GRANDE";
        else verdict = "OK";
        if (verdict == "OK") correctes++;
        else if (verdict != "INCONNU") fautes++;
        std::cout << son << " " << verdict << "\n";
    }
    std::cout << "FAUTES " << fautes << "\n";
    std::cout << "CORRECTES " << correctes << "\n";
    return 0;
}
