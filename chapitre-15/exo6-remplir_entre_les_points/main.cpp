#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <vector>

int main() {
    long long images = 0;
    int n = 0;
    std::cin >> images >> n;
    std::vector<long long> positions;
    long long p = 0;
    for (int i = 0; i < n && std::cin >> p; i++) {
        positions.push_back(p);
    }
    long long numero = 0, saut = 0;
    for (size_t k = 1; k < positions.size(); k++) {
        long long depart = positions[k - 1], arrivee = positions[k];
        saut = std::max(saut, std::llabs(arrivee - depart));
        for (long long i = 0; i < images; i++) {
            std::cout << numero++ << ' ' << i * 1000 / images << ' '
                      << depart + (arrivee - depart) * i / images << '\n';
        }
    }
    if (!positions.empty()) {
        std::cout << numero++ << " 1000 " << positions.back() << '\n';
    }
    std::cout << "IMAGES " << numero << '\n' << "SAUT " << saut << '\n';
}
