#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <map>
#include <random>
#include <string>
#include <thread>
#include <utility>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef int Longueur;
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int SOCKET;
typedef socklen_t Longueur;
#define closesocket close
#endif

const uint16_t PORT_BALISE = 47777;
const uint16_t PORT_JEU = 7777;
const long long PERIODE = 1000;
const long long EXPIRATION = 3000;

struct Balise {
    char marque[4];
    uint32_t identifiant;
    uint16_t port;
    uint8_t demande;
    char nom[32];
};

struct Hote {
    std::string nom;
    long long vu;
};

typedef std::map<std::pair<std::string, uint16_t>, Hote> Liste;

long long maintenant() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

bool rendreNonBloquant(SOCKET s) {
#ifdef _WIN32
    u_long actif = 1;
    return ioctlsocket(s, FIONBIO, &actif) == 0;
#else
    return fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK) == 0;
#endif
}

SOCKET ouvrir(const std::string &locale) {
    SOCKET s = socket(AF_INET, SOCK_DGRAM, 0);
    int oui = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&oui, sizeof(oui));
    setsockopt(s, SOL_SOCKET, SO_BROADCAST, (const char *)&oui, sizeof(oui));
    sockaddr_in ici = {};
    ici.sin_family = AF_INET;
    ici.sin_port = htons(PORT_BALISE);
    ici.sin_addr.s_addr = htonl(INADDR_ANY);
    if ((!locale.empty() && inet_pton(AF_INET, locale.c_str(), &ici.sin_addr) != 1) ||
        bind(s, (sockaddr *)&ici, sizeof(ici)) != 0 || !rendreNonBloquant(s)) {
        printf("port de balise indisponible\n");
        std::exit(1);
    }
    return s;
}

bool envoyer(SOCKET s, const Balise &b, const std::string &ip) {
    sockaddr_in vers = {};
    vers.sin_family = AF_INET;
    vers.sin_port = htons(PORT_BALISE);
    if (inet_pton(AF_INET, ip.c_str(), &vers.sin_addr) != 1) {
        return false;
    }
    return sendto(s, (const char *)&b, sizeof(b), 0, (sockaddr *)&vers, sizeof(vers)) ==
           (int)sizeof(b);
}

void recevoir(SOCKET s, const Balise &moi, Liste &liste) {
    for (;;) {
        Balise b;
        sockaddr_in de = {};
        Longueur n = sizeof(de);
        int octets = (int)recvfrom(s, (char *)&b, sizeof(b), 0, (sockaddr *)&de, &n);
        if (octets < 0) {
            return;
        }
        if (octets != (int)sizeof(b) || std::memcmp(b.marque, "BAL1", 4) != 0) {
            continue;
        }
        if (b.identifiant == moi.identifiant) {
            continue;
        }
        b.nom[sizeof(b.nom) - 1] = '\0';
        char ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &de.sin_addr, ip, sizeof(ip));
        liste[{ip, ntohs(b.port)}] = {b.nom, maintenant()};
        if (b.demande) {
            Balise retour = moi;
            retour.demande = 0;
            envoyer(s, retour, ip);
        }
    }
}

void retirer(Liste &liste) {
    for (auto it = liste.begin(); it != liste.end();) {
        if (maintenant() - it->second.vu > EXPIRATION) {
            it = liste.erase(it);
        } else {
            ++it;
        }
    }
}

void ecrire(FILE *f, const Liste &liste) {
    for (const auto &h : liste) {
        fprintf(f, "hote : %s, port : %u, age : %lld\n", h.second.nom.c_str(),
                (unsigned)h.first.second, maintenant() - h.second.vu);
    }
}

int main(int argc, char **argv) {
    if (argc < 2) {
        printf(
            "usage : decouverte nom [port] [sans-diffusion] [sans-expiration] [local=adresse]\n");
        return 1;
    }
#ifdef _WIN32
    WSADATA donnees;
    if (WSAStartup(MAKEWORD(2, 2), &donnees) != 0) {
        return 1;
    }
#endif
    bool diffusion = true, expiration = true;
    uint16_t port = PORT_JEU;
    std::string locale;
    for (int i = 2; i < argc; i++) {
        std::string a = argv[i];
        if (a == "sans-diffusion") {
            diffusion = false;
        } else if (a == "sans-expiration") {
            expiration = false;
        } else if (a.rfind("local=", 0) == 0) {
            locale = a.substr(6);
        } else {
            port = (uint16_t)std::atoi(a.c_str());
        }
    }

    std::string manuelle;
    in_addr controle;
    for (;;) {
        printf("adresse manuelle (vide pour ignorer) : ");
        fflush(stdout);
        if (!std::getline(std::cin, manuelle) || manuelle.empty()) {
            break;
        }
        if (inet_pton(AF_INET, manuelle.c_str(), &controle) == 1) {
            break;
        }
        printf("adresse refusee : %s\n", manuelle.c_str());
        manuelle.clear();
    }

    SOCKET s = ouvrir(locale);
    Balise moi = {};
    std::memcpy(moi.marque, "BAL1", 4);
    moi.identifiant = std::random_device{}();
    moi.port = htons(port);
    std::strncpy(moi.nom, argv[1], sizeof(moi.nom) - 1);

    Liste liste;
    size_t record = 0;
    long long prochaine = maintenant();
    printf("balise : %u, jeu : %u\n", (unsigned)PORT_BALISE, (unsigned)port);
    for (;;) {
        recevoir(s, moi, liste);
        if (expiration) {
            retirer(liste);
        }
        if (maintenant() >= prochaine) {
            prochaine += PERIODE;
            if (diffusion && !envoyer(s, moi, "255.255.255.255")) {
                printf("diffusion impossible\n");
            }
            if (!manuelle.empty()) {
                Balise directe = moi;
                directe.demande = 1;
                if (!envoyer(s, directe, manuelle)) {
                    printf("envoi manuel impossible\n");
                }
            }
            printf("--- %zu hote(s)\n", liste.size());
            ecrire(stdout, liste);
            fflush(stdout);
            if (!liste.empty() && liste.size() >= record) {
                record = liste.size();
                FILE *f = fopen("liste.txt", "w");
                if (f) {
                    ecrire(f, liste);
                    fclose(f);
                }
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(11));
    }
}
