#include <cstdio>
#include <cstdlib>

int main() {
    long long cran = 0, seuil = 0;
    int n = 0;
    if (std::scanf("%lld %lld", &cran, &seuil) != 2) {
        return 0;
    }
    if (std::scanf("%d", &n) != 1) {
        n = 0;
    }
    bool arme = true;
    long long cumul = 0;
    int crans = 0;
    int sansArmement = 0;
    for (int image = 1; image <= n; ++image) {
        long long axe = 0;
        if (std::scanf("%lld", &axe) != 1) {
            axe = 0;
        }
        long long pivot = 0;
        if (std::llabs(axe) < seuil) {
            arme = true;
        } else {
            ++sansArmement;
            if (arme) {
                pivot = axe < 0 ? -cran : cran;
                arme = false;
            }
        }
        cumul += pivot;
        if (pivot != 0) {
            ++crans;
        }
        std::printf("%d %lld %lld %lld\n", image, axe, pivot, cumul);
    }
    std::printf("CRANS %d\n", crans);
    std::printf("SANS ARMEMENT %d\n", sansArmement);
    return 0;
}
