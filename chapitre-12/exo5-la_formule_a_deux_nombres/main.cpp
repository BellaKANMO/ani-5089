#include <iostream>
#include <string>

long long pixelsPour(long long largeur, long long hauteur, long long echelle) {
    long long l = largeur * echelle / 1000;
    long long h = hauteur * echelle / 1000;
    return l * h;
}

long long tempsPour(long long fixe, long long pente, long long pixels) {
    return fixe + pente * pixels / 1000000;
}

int main() {
    long long fixe = 0;
    long long pente = 0;
    long long budget = 0;
    long long n = 0;
    if (!(std::cin >> fixe >> pente >> budget)) {
        fixe = 0;
        pente = 0;
        budget = 0;
    } else if (!(std::cin >> n)) {
        n = 0;
    }
    long long tiennent = 0;
    for (long long i = 0; i < n; ++i) {
        std::string nom;
        long long largeur = 0;
        long long hauteur = 0;
        long long echelle = 0;
        if (!(std::cin >> nom >> largeur >> hauteur >> echelle)) {
            break;
        }
        long long pixels = pixelsPour(largeur, hauteur, echelle);
        long long temps = tempsPour(fixe, pente, pixels);
        bool tient = temps <= budget;
        if (tient) {
            ++tiennent;
        }
        std::string meilleure = "AUCUNE";
        for (long long e = 2000; e >= 200; e -= 5) {
            long long t = tempsPour(fixe, pente, pixelsPour(largeur, hauteur, e));
            if (t <= budget) {
                meilleure = std::to_string(e);
                break;
            }
        }
        std::cout << nom << " " << pixels << " " << temps;
        std::cout << " " << (tient ? "TIENT" : "DEPASSE") << " " << meilleure << "\n";
    }
    std::cout << "TIENNENT " << tiennent << "\n";
    return 0;
}
