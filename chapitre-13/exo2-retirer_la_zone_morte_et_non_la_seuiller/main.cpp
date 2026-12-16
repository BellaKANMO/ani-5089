#include <cstdio>
#include <cstdlib>

int main() {
    long long zone = 0, maximum = 0;
    int n = 0;
    if (std::scanf("%lld %lld", &zone, &maximum) != 2) {
        return 0;
    }
    if (std::scanf("%d", &n) != 1) {
        n = 0;
    }
    int morts = 0;
    long long ecart = 0;
    for (int i = 0; i < n; ++i) {
        long long manche = 0;
        if (std::scanf("%lld", &manche) != 1) {
            manche = 0;
        }
        const long long absolue = std::llabs(manche);
        long long seuillee = 0;
        long long retiree = 0;
        if (absolue < zone) {
            ++morts;
        } else {
            seuillee = maximum * absolue / 1000;
            if (zone >= 1000) {
                retiree = maximum;
            } else {
                retiree = maximum * (absolue - zone) / (1000 - zone);
            }
            if (manche < 0) {
                seuillee = -seuillee;
                retiree = -retiree;
            }
        }
        ecart += std::llabs(seuillee - retiree);
        std::printf("%lld %lld\n", seuillee, retiree);
    }
    std::printf("MORTS %d\n", morts);
    std::printf("ECART %lld\n", ecart);
    return 0;
}
