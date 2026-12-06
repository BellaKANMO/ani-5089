#include <iostream>
#include <string>

int main() {
    long long n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }
    long long mono = 0;
    long long stereo = 0;
    for (long long i = 0; i < n; ++i) {
        std::string nom;
        long long cout_us = 0;
        int depend = 0;
        if (!(std::cin >> nom >> cout_us >> depend)) {
            break;
        }
        long long bien = depend == 1 ? 2 * cout_us : cout_us;
        mono += cout_us;
        stereo += bien;
        std::cout << nom << " " << bien << "\n";
    }
    long long fautif = 2 * mono;
    long long gaspille = fautif - stereo;
    std::cout << "MONO " << mono << "\n";
    std::cout << "STEREO " << stereo << "\n";
    std::cout << "FAUTIF " << fautif << "\n";
    std::cout << "GASPILLE " << gaspille << "\n";
    return 0;
}
