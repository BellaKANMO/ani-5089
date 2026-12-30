#include <iostream>
#include <string>

int main() {
    int n = 0, fautes = 0, correctes = 0;
    std::cin >> n;
    std::string donnee, canal;
    for (int i = 0; i < n && std::cin >> donnee >> canal; i++) {
        bool etat = donnee == "POSE_TETE" || donnee == "POSE_MAINS";
        bool evenement = donnee == "OBJET_PRIS" || donnee == "MUR_POSE" || donnee == "ARRIVEE";
        std::string nature = "INCONNUE", verdict = "INCONNU";
        if (etat || evenement) {
            nature = etat ? "ETAT" : "EVENEMENT";
            if (etat && canal == "FIABLE") {
                verdict = "TROP CHER";
                fautes++;
            } else if (evenement && canal == "NON_FIABLE") {
                verdict = "PERDU UN JOUR";
                fautes++;
            } else {
                verdict = "OK";
                correctes++;
            }
        }
        std::cout << donnee << ' ' << nature << ' ' << verdict << '\n';
    }
    std::cout << "FAUTES " << fautes << '\n' << "CORRECTES " << correctes << '\n';
}
