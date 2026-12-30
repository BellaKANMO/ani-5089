#include <iostream>
#include <map>
#include <string>
#include <vector>

int main() {
    long long peremption = 0, instant = 0, maintenant = 0;
    int h = 0, b = 0;
    std::cin >> peremption >> h;
    std::vector<std::string> hotes;
    std::string nom;
    for (int i = 0; i < h && std::cin >> nom; i++) {
        hotes.push_back(nom);
    }
    std::cin >> b;
    std::map<std::string, long long> balises;
    for (int i = 0; i < b && std::cin >> instant >> nom; i++) {
        balises[nom] = instant;
    }
    std::cin >> maintenant;
    int visibles = 0, perdus = 0;
    for (const std::string &hote : hotes) {
        auto trouve = balises.find(hote);
        if (trouve == balises.end()) {
            std::cout << hote << " JAMAIS VU\n";
            continue;
        }
        long long age = maintenant - trouve->second;
        bool visible = age <= peremption;
        if (visible) {
            visibles++;
        } else {
            perdus++;
        }
        std::cout << hote << ' ' << trouve->second << ' ' << age << ' '
                  << (visible ? "VISIBLE" : "PERDU") << '\n';
    }
    std::cout << "VISIBLES " << visibles << '\n' << "PERDUS " << perdus << '\n';
}
