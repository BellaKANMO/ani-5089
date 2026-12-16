#include <cstdio>

#include "manche.h"

int main() {
    const double zoneMorte = 0.15;
    const double vitesseMax = 2.5;
    const double valeurs[6] = {0.0, 0.08, 0.15, 0.30, 0.60, 1.00};
    for (double manche : valeurs) {
        std::printf("%.2f %.3f %.3f\n", manche,
                    VitesseSeuillee(manche, zoneMorte, vitesseMax),
                    VitesseRetiree(manche, zoneMorte, vitesseMax));
    }
    return 0;
}
