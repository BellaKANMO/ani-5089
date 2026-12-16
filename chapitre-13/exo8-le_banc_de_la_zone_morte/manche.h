#pragma once

#include <cmath>

inline double VitesseSeuillee(double manche, double zoneMorte, double vitesseMax) {
    if (std::fabs(manche) < zoneMorte) {
        return 0.0;
    }
    return manche * vitesseMax;
}

inline double VitesseRetiree(double manche, double zoneMorte, double vitesseMax) {
    const double valeur = std::fabs(manche);
    if (valeur <= zoneMorte) {
        return 0.0;
    }
    const double mise = (valeur - zoneMorte) / (1.0 - zoneMorte);
    const double signe = manche < 0.0 ? -1.0 : 1.0;
    return signe * mise * vitesseMax;
}
