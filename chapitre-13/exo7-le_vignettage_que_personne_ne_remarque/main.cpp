#include <algorithm>
#include <cstdio>

int main() {
    long long maxi = 0, duree = 0, pas = 0;
    int n = 0;
    if (std::scanf("%lld %lld %lld", &maxi, &duree, &pas) != 3) {
        return 0;
    }
    if (std::scanf("%d", &n) != 1) {
        n = 0;
    }
    long long increment = duree > 0 ? maxi * pas / duree : maxi;
    if (maxi != 0 && increment < 1) {
        increment = 1;
    }
    long long intensite = 0;
    int plein = 0;
    int pleines = 0;
    for (int image = 1; image <= n; ++image) {
        int bouge = 0;
        if (std::scanf("%d", &bouge) != 1) {
            bouge = 0;
        }
        if (bouge != 0) {
            intensite = std::min(maxi, intensite + increment);
        } else {
            intensite = std::max(0LL, intensite - increment);
        }
        std::printf("%d %lld\n", image, intensite);
        if (intensite == maxi) {
            ++pleines;
            if (plein == 0) {
                plein = image;
            }
        }
    }
    std::printf("PLEIN %d\n", plein);
    std::printf("PLEINES %d\n", pleines);
    return 0;
}
