#include <iostream>
#include <string>

int main() {
    long long refLargeur = 0;
    long long refHauteur = 0;
    long long refYeux = 0;
    long long refHertz = 0;
    long long n = 0;
    if (!(std::cin >> refLargeur >> refHauteur >> refYeux >> refHertz)) {
        refLargeur = 0;
        refHauteur = 0;
        refYeux = 0;
        refHertz = 0;
    } else if (!(std::cin >> n)) {
        n = 0;
    }
    long long reference = refLargeur * refHauteur * refYeux * refHertz;
    long long lourds = 0;
    for (long long i = 0; i < n; ++i) {
        std::string nom;
        long long largeur = 0;
        long long hauteur = 0;
        long long yeux = 0;
        long long hertz = 0;
        if (!(std::cin >> nom >> largeur >> hauteur >> yeux >> hertz)) {
            break;
        }
        long long debit = largeur * hauteur * yeux * hertz;
        long long rapport = reference == 0 ? 0 : debit * 100 / reference;
        if (rapport >= 200) {
            ++lourds;
        }
        std::cout << nom << " " << debit << " " << rapport << "\n";
    }
    std::cout << "REFERENCE " << reference << "\n";
    std::cout << "PLUS LOURDS " << lourds << "\n";
    return 0;
}
