#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>

static long long RacineEntiere(long long valeur) {
    if (valeur <= 0) {
        return 0;
    }
    long long racine = static_cast<long long>(std::sqrt(static_cast<long double>(valeur)));
    while (racine * racine > valeur) {
        --racine;
    }
    while ((racine + 1) * (racine + 1) <= valeur) {
        ++racine;
    }
    return racine;
}

int main() {
    int n = 0;
    if (!(std::cin >> n)) {
        std::printf("VERTICAUX 0\nUTILISABLES 0\n");
        return 0;
    }
    int verticaux = 0;
    int utilisables = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long x = 0, y = 0, z = 0;
        if (!(std::cin >> nom >> x >> y >> z)) {
            break;
        }
        y = 0;
        const long long longueur = RacineEntiere(x * x + y * y + z * z);
        if (longueur <= 100) {
            ++verticaux;
            std::printf("%s REGARD VERTICAL\n", nom.c_str());
            continue;
        }
        ++utilisables;
        const long long ax = x * 1000 / longueur;
        const long long az = z * 1000 / longueur;
        const long long dx = -az;
        const long long dz = ax;
        std::printf("%s %lld %lld %lld %lld\n", nom.c_str(), ax, az, dx, dz);
    }
    std::printf("VERTICAUX %d\n", verticaux);
    std::printf("UTILISABLES %d\n", utilisables);
    return 0;
}
