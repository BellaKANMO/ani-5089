#include <iostream>
#include <map>
#include <string>

int main() {
    std::string hote;
    int n = 0;
    std::cin >> hote >> n;
    std::map<std::string, std::string> proprietaires;
    int refus = 0;
    std::string acteur, action, objet;
    for (int i = 1; i <= n && std::cin >> acteur >> action >> objet; i++) {
        std::string &proprietaire = proprietaires.emplace(objet, hote).first->second;
        std::string verdict;
        if (action == "SAISIR") {
            if (proprietaire == acteur) {
                verdict = "DEJA A VOUS";
                refus++;
            } else if (proprietaire == hote) {
                proprietaire = acteur;
                verdict = "ACCORDE";
            } else {
                verdict = "TENU PAR " + proprietaire;
                refus++;
            }
        } else if (proprietaire == acteur) {
            proprietaire = hote;
            verdict = "RENDU";
        } else {
            verdict = "PAS A VOUS";
            refus++;
        }
        std::cout << i << ' ' << acteur << ' ' << action << ' ' << objet << ' ' << verdict << '\n';
    }
    int libres = 0;
    for (const auto &paire : proprietaires) {
        if (paire.second == hote) {
            libres++;
        }
    }
    std::cout << "REFUS " << refus << '\n' << "LIBRES " << libres << '\n';
}
