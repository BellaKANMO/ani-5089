#include <iostream>
#include <set>
#include <string>

int main() {
    std::string moi, expediteur;
    int n = 0;
    std::cin >> moi >> n;
    std::set<std::string> participants;
    int miens = 0;
    for (int i = 0; i < n && std::cin >> expediteur; i++) {
        std::string verdict;
        if (expediteur == moi) {
            verdict = "MOI";
            miens++;
        } else {
            verdict = participants.insert(expediteur).second ? "DESSINE" : "DEJA VU";
        }
        std::cout << expediteur << ' ' << verdict << '\n';
    }
    std::cout << "PARTICIPANTS " << participants.size() << '\n'
              << "CUBES " << participants.size() * 3 << '\n'
              << "MES PAQUETS " << miens << '\n';
}
