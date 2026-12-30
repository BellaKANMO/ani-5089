#include <iostream>
#include <map>
#include <string>

int main() {
    int n = 0, appliques = 0, jetes = 0;
    std::cin >> n;
    std::map<std::string, long long> derniers;
    std::string expediteur;
    long long numero = 0;
    for (int i = 1; i <= n && std::cin >> expediteur >> numero; i++) {
        long long& dernier = derniers[expediteur];
        bool applique = numero > dernier;
        if (applique) {
            dernier = numero;
            appliques++;
        } else {
            jetes++;
        }
       std::cout << i << ' ' << expediteur << ' ' << numero << ' ';
       std::cout << (applique ? "APPLIQUE" : "JETE") << '\n';

    }
    std::cout << "APPLIQUES " << appliques << '\n' << "JETES " << jetes << '\n';
}
