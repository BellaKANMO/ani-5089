#include <iostream>
#include <string>

int main() {
    int n;
    std::cin >> n;
    int partiels = 0;
    int sauts = 0;
    for (int i = 0; i < n; i++) {
        std::string nom;
        int centre, haut, cote;
        long long volume;
        std::cin >> nom >> centre >> haut >> cote >> volume;
        int bloques = centre + haut + cote;
        long long occlusion = bloques * 1000 / 3;
        long long resultat = volume * (1000 - occlusion) / 1000;
        long long un = centre == 1 ? 1000 : 0;
        const char* verdict = bloques == 0 ? "LIBRE" : (bloques == 3 ? "OCCLUS" : "PARTIEL");
        if (bloques != 0 && bloques != 3) {
            partiels++;
        }
        long long ecart = un > occlusion ? un - occlusion : occlusion - un;
        if (ecart > 333) {
            sauts++;
        }
        std::cout << nom << " " << occlusion << " " << resultat << " " << un << " ";
        std::cout << verdict << "\n";
    }
    std::cout << "PARTIELS " << partiels << "\n";
    std::cout << "SAUTS " << sauts << "\n";
    return 0;
}
