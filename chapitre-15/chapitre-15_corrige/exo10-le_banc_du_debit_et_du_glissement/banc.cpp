#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef int Longueur;
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int SOCKET;
typedef socklen_t Longueur;
#define closesocket close
#endif

struct Pose {
    float x, y, z, qx, qy, qz, qw;
};

struct Paquet {
    uint8_t type;
    uint8_t personne;
    uint16_t sequence;
    uint32_t instant;
    Pose tete, gauche, droite;
};

static_assert(sizeof(Paquet) == 92, "taille du paquet");

struct Lien {
    SOCKET envoi, reception;
    sockaddr_in adresse;

    bool ouvrir() {
        reception = socket(AF_INET, SOCK_DGRAM, 0);
        envoi = socket(AF_INET, SOCK_DGRAM, 0);
        std::memset(&adresse, 0, sizeof(adresse));
        adresse.sin_family = AF_INET;
        adresse.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        if (bind(reception, (sockaddr *)&adresse, sizeof(adresse)) != 0) {
            return false;
        }
        Longueur n = sizeof(adresse);
        return getsockname(reception, (sockaddr *)&adresse, &n) == 0;
    }

    int transmettre(const Paquet &p, Paquet &recu) {
        int n = (int)sendto(envoi, (const char *)&p, sizeof(p), 0, (sockaddr *)&adresse,
                            sizeof(adresse));
        if (n != (int)sizeof(p)) {
            return -1;
        }
        int m = (int)recv(reception, (char *)&recu, sizeof(recu), 0);
        return m == n ? m : -1;
    }

    void fermer() {
        closesocket(envoi);
        closesocket(reception);
    }
};

Paquet fabriquer(int personne, int sequence, int instant, float x) {
    Paquet p = {};
    p.type = 1;
    p.personne = (uint8_t)personne;
    p.sequence = (uint16_t)sequence;
    p.instant = (uint32_t)instant;
    p.tete = {x, 1.7f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
    p.gauche = {x - 0.3f, 1.1f, 0.3f, 0.0f, 0.0f, 0.0f, 1.0f};
    p.droite = {x, 1.1f, 0.3f, 0.0f, 0.0f, 0.0f, 1.0f};
    return p;
}

struct Distant {
    std::vector<Paquet> recus;

    bool recevoir(const Paquet &p, int octets) {
        if (octets != (int)sizeof(Paquet) || p.type != 1) {
            return false;
        }
        if (!recus.empty() && p.instant <= recus.back().instant) {
            return false;
        }
        recus.push_back(p);
        return true;
    }

    float sansInterpolation(double t) const {
        float x = recus.front().droite.x;
        for (const Paquet &p : recus) {
            if (p.instant <= t) {
                x = p.droite.x;
            }
        }
        return x;
    }

    float position(double t, double borne) const {
        for (size_t i = 1; i < recus.size(); i++) {
            const Paquet &a = recus[i - 1];
            const Paquet &b = recus[i];
            if (t >= a.instant && t <= b.instant) {
                double f = (t - a.instant) / (b.instant - a.instant);
                return (float)(a.droite.x + f * (b.droite.x - a.droite.x));
            }
        }
        if (recus.size() < 2 || t < recus.front().instant) {
            return recus.front().droite.x;
        }
        const Paquet &a = recus[recus.size() - 2];
        const Paquet &b = recus.back();
        double depasse = std::min(t - b.instant, borne);
        double vitesse = (b.droite.x - a.droite.x) / (double)(b.instant - a.instant);
        return (float)(b.droite.x + vitesse * depasse);
    }
};

int milli(double v) {
    return (int)std::lround(v * 1000.0);
}

struct Image {
    int l, h;
    std::vector<uint8_t> px;
    Image(int largeur, int hauteur) : l(largeur), h(hauteur), px(largeur * hauteur * 3, 255) {
    }

    void rect(int x0, int y0, int x1, int y1, uint8_t r, uint8_t g, uint8_t b) {
        for (int y = std::max(y0, 0); y <= std::min(y1, h - 1); y++) {
            for (int x = std::max(x0, 0); x <= std::min(x1, l - 1); x++) {
                int i = (y * l + x) * 3;
                px[i] = r;
                px[i + 1] = g;
                px[i + 2] = b;
            }
        }
    }

    void main_(int x, int y) {
        rect(x - 14, y - 10, x + 14, y + 18, 220, 90, 40);
        for (int d = 0; d < 4; d++) {
            rect(x - 14 + d * 8, y - 28, x - 9 + d * 8, y - 10, 220, 90, 40);
        }
        rect(x + 15, y - 2, x + 24, y + 6, 220, 90, 40);
    }
};

uint32_t crc32(const uint8_t *d, size_t n) {
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++) {
        c ^= d[i];
        for (int k = 0; k < 8; k++) {
            c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
        }
    }
    return c ^ 0xFFFFFFFFu;
}

void grosBoutiste(std::vector<uint8_t> &v, uint32_t x) {
    for (int s = 24; s >= 0; s -= 8) {
        v.push_back((uint8_t)(x >> s));
    }
}

void bloc(FILE *f, const char *nom, const std::vector<uint8_t> &donnees) {
    std::vector<uint8_t> t, c(nom, nom + 4);
    grosBoutiste(t, (uint32_t)donnees.size());
    c.insert(c.end(), donnees.begin(), donnees.end());
    grosBoutiste(c, crc32(c.data(), c.size()));
    fwrite(t.data(), 1, t.size(), f);
    fwrite(c.data(), 1, c.size(), f);
}

bool ecrirePng(const char *chemin, const Image &im) {
    std::vector<uint8_t> brut;
    for (int y = 0; y < im.h; y++) {
        brut.push_back(0);
        brut.insert(brut.end(), im.px.begin() + y * im.l * 3, im.px.begin() + (y + 1) * im.l * 3);
    }
    std::vector<uint8_t> z = {0x78, 0x01};
    for (size_t i = 0; i < brut.size(); i += 65535) {
        size_t n = std::min<size_t>(65535, brut.size() - i);
        z.push_back(i + n == brut.size() ? 1 : 0);
        z.push_back((uint8_t)n);
        z.push_back((uint8_t)(n >> 8));
        z.push_back((uint8_t)~n);
        z.push_back((uint8_t)(~n >> 8));
        z.insert(z.end(), brut.begin() + i, brut.begin() + i + n);
    }
    uint32_t a = 1, b = 0;
    for (uint8_t o : brut) {
        a = (a + o) % 65521;
        b = (b + a) % 65521;
    }
    grosBoutiste(z, (b << 16) | a);
    std::vector<uint8_t> entete;
    grosBoutiste(entete, im.l);
    grosBoutiste(entete, im.h);
    entete.insert(entete.end(), {8, 2, 0, 0, 0});
    FILE *f = fopen(chemin, "wb");
    if (!f) {
        return false;
    }
    const uint8_t signature[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    fwrite(signature, 1, 8, f);
    bloc(f, "IHDR", entete);
    bloc(f, "IDAT", z);
    bloc(f, "IEND", {});
    fclose(f);
    return true;
}

bool verifier(const char *nom, bool ok) {
    printf("%s : %s\n", nom, ok ? "ok" : "ECHEC");
    return ok;
}

int main() {
#ifdef _WIN32
    WSADATA donnees;
    if (WSAStartup(MAKEWORD(2, 2), &donnees) != 0) {
        return 1;
    }
#endif
    Lien lien;
    if (!lien.ouvrir()) {
        return 1;
    }

    const int configurations[6][2] = {{2, 20}, {8, 20}, {16, 20}, {2, 72}, {8, 72}, {16, 72}};
    FILE *f = fopen("debit.txt", "w");
    if (!f) {
        return 1;
    }
    for (const auto &c : configurations) {
        long total = 0;
        int taille = 0;
        for (int s = 0; s < c[1]; s++) {
            for (int p = 0; p < c[0]; p++) {
                Paquet recu;
                taille = lien.transmettre(fabriquer(p, s, s * 1000 / c[1], 0.0f), recu);
                if (taille < 0) {
                    return 1;
                }
                total += taille;
            }
        }
        fprintf(f, "personnes : %d, cadence : %d, octets : %d, debit : %ld\n", c[0], c[1], taille,
                total);
    }
    fclose(f);

    Distant distant;
    for (int s = 0; s <= 6; s++) {
        Paquet recu;
        int n = lien.transmettre(fabriquer(1, s, s * 50, (float)s), recu);
        if (!distant.recevoir(recu, n)) {
            return 1;
        }
    }

    f = fopen("interpolation.txt", "w");
    if (!f) {
        return 1;
    }
    for (int i = 1; i <= 14; i++) {
        double t = i * 1000.0 / 72.0;
        double fraction = std::fmod(t, 50.0) / 50.0;
        fprintf(f, "image : %d, fraction : %d, position : %d\n", i, milli(fraction),
                milli(distant.position(t, 100.0)));
    }
    fclose(f);

    Image im(900, 640);
    for (int m = 0; m <= 4; m++) {
        im.rect(100 + m * 180 - 1, 0, 100 + m * 180 + 1, im.h - 1, 190, 190, 190);
    }
    for (int i = 0; i < 10; i++) {
        int y = 40 + i * 62;
        for (int k = 0; k <= i; k++) {
            im.rect(8 + k * 6, y - 8, 10 + k * 6, y + 8, 40, 40, 40);
        }
        im.rect(100, y + 30, 820, y + 30, 220, 220, 220);
        float x = distant.sansInterpolation(i * 1000.0 / 72.0);
        im.main_(100 + (int)std::lround(x * 180.0f), y + 6);
    }
    if (!ecrirePng("saccade.png", im)) {
        return 1;
    }

    bool ok = true;
    double dernier = distant.recus.back().instant;
    float aLaBorne = distant.position(dernier + 100.0, 100.0);
    ok &= verifier("avant la borne la main avance",
                   distant.position(dernier + 50.0, 100.0) < aLaBorne);
    ok &= verifier("fige a 500 ms", distant.position(dernier + 500.0, 100.0) == aLaBorne);
    ok &= verifier("fige a 10 s", distant.position(dernier + 10000.0, 100.0) == aLaBorne);
    printf("dernier paquet %d mm, borne %d mm, sans borne apres 10 s %d mm\n",
           milli(distant.recus.back().droite.x), milli(aLaBorne),
           milli(distant.position(dernier + 10000.0, 1e12)));

    size_t nombre = distant.recus.size();
    Paquet court = fabriquer(1, 7, 350, 50.0f);
    ok &= verifier("paquet tronque refuse", !distant.recevoir(court, 40));
    ok &= verifier("paquet ancien refuse",
                   !distant.recevoir(fabriquer(1, 2, 100, 50.0f), sizeof(Paquet)));
    ok &= verifier("etat inchange apres refus",
                   distant.recus.size() == nombre &&
                       distant.position(dernier + 500.0, 100.0) == aLaBorne);

    lien.fermer();
#ifdef _WIN32
    WSACleanup();
#endif
    return ok ? 0 : 1;
}
