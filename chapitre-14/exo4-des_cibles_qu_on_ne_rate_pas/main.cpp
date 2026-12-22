#include <iostream>
#include <string>

int main() {
    long long facteur, reference;
    int n;
    std::cin >> facteur >> reference >> n;
    long long angleMinimal = facteur * reference;
    int petites = 0;
    for (int i = 0; i < n; i++) {
        std::string nom;
        long long largeur, distance;
        std::cin >> nom >> largeur >> distance;
        long long angle = distance == 0 ? 0 : largeur * 5700 / distance;
        long long minimale = angleMinimal * distance / 5700;
        bool assez = angle >= angleMinimal;
        if (!assez) {
            petites++;
        }
        std::cout << nom << " " << angle << " " << minimale << " ";
        std::cout << (assez ? "ASSEZ GRANDE" : "TROP PETITE") << "\n";
    }
    std::cout << "TROP PETITES " << petites << "\n";
    std::cout << "MINIMUM ANGLE " << angleMinimal << "\n";
    return 0;
}
