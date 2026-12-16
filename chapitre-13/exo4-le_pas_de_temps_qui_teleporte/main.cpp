#include <cstdio>

int main() {
    long long vitesse = 0, defaut = 0;
    int n = 0;
    if (std::scanf("%lld %lld", &vitesse, &defaut) != 2) {
        return 0;
    }
    if (std::scanf("%d", &n) != 1) {
        n = 0;
    }
    const long long borne = 250000;
    int bornes = 0;
    long long total = 0;
    for (int i = 0; i < n; ++i) {
        long long pas = 0;
        if (std::scanf("%lld", &pas) != 1) {
            pas = 0;
        }
        const bool refuse = pas < 0 || pas > borne;
        const long long retenu = refuse ? defaut : pas;
        const long long distance = vitesse * retenu / 1000000;
        if (refuse) {
            ++bornes;
        }
        total += distance;
        std::printf("%lld %lld %s\n", retenu, distance, refuse ? "BORNE" : "OK");
    }
    std::printf("BORNES %d\n", bornes);
    std::printf("TOTAL %lld\n", total);
    return 0;
}
