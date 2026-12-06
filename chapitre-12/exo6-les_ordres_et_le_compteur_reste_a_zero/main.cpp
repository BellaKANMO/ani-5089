#include <iostream>
#include <string>

int main() {
    long long n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }
    long long economises = 0;
    long long suspectes = 0;
    for (long long i = 0; i < n; ++i) {
        std::string nom;
        long long objets = 0;
        long long groupes = 0;
        long long elimines = 0;
        if (!(std::cin >> nom >> objets >> groupes >> elimines)) {
            break;
        }
        long long restants = objets - elimines;
        if (restants < 0) {
            restants = 0;
        }
        long long sans = restants * 2;
        long long employes = groupes < restants ? groupes : restants;
        long long avec = employes * 2;
        bool absentes = elimines == 0;
        economises += sans - avec;
        if (absentes) {
            ++suspectes;
        }
        std::cout << nom << " " << restants << " " << sans << " " << avec;
        std::cout << " " << (absentes ? "AABB ABSENTES" : "OK") << "\n";
    }
    
    std::cout << "ECONOMISES " << economises << "\n";
    std::cout << "SUSPECTES " << suspectes << "\n";
    return 0;
}
