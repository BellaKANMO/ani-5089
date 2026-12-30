#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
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

struct Vec3 {
    float x, y, z;
};

Vec3 operator+(Vec3 a, Vec3 b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}
Vec3 operator-(Vec3 a, Vec3 b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
Vec3 operator*(Vec3 a, float s) {
    return {a.x * s, a.y * s, a.z * s};
}
Vec3 croix(Vec3 a, Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

Vec3 tourner(const Pose &p, Vec3 v) {
    Vec3 q = {p.qx, p.qy, p.qz};
    Vec3 t = croix(q, v) * 2.0f;
    return v + t * p.qw + croix(q, t);
}

Pose inverse(Pose p) {
    p.qx = -p.qx;
    p.qy = -p.qy;
    p.qz = -p.qz;
    return p;
}

Pose poser(float x, float y, float z, float lacet, float tangage) {
    float cl = std::cos(lacet / 2), sl = std::sin(lacet / 2);
    float ct = std::cos(tangage / 2), st = std::sin(tangage / 2);
    return {x, y, z, cl * st, sl * ct, -sl * st, cl * ct};
}

struct Couleur {
    uint8_t r, g, b;
};

Couleur couleurDe(int identifiant) {
    const Couleur palette[4] = {{220, 60, 50}, {40, 110, 220}, {40, 160, 80}, {170, 70, 190}};
    return palette[(identifiant - 1) % 4];
}

struct Cube {
    Pose pose;
    Vec3 demi;
    Couleur couleur;
};

struct Participant {
    int identifiant;
    Paquet moi;
    std::map<int, Paquet> distants;
    SOCKET prise;
    sockaddr_in adresse;

    bool ouvrir() {
        prise = socket(AF_INET, SOCK_DGRAM, 0);
        std::memset(&adresse, 0, sizeof(adresse));
        adresse.sin_family = AF_INET;
        adresse.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        if (bind(prise, (sockaddr *)&adresse, sizeof(adresse)) != 0) {
            return false;
        }
        Longueur n = sizeof(adresse);
        return getsockname(prise, (sockaddr *)&adresse, &n) == 0;
    }

    bool envoyer(const Participant &vers) const {
        return sendto(prise, (const char *)&moi, sizeof(moi), 0, (const sockaddr *)&vers.adresse,
                      sizeof(vers.adresse)) == (int)sizeof(moi);
    }

    bool appliquer(const Paquet &p, bool filtre) {
        if (p.type != 1) {
            return false;
        }
        if (filtre && p.personne == identifiant) {
            return false;
        }
        distants[p.personne] = p;
        return true;
    }
};

std::vector<Cube> cubesDe(const Paquet &p) {
    Couleur c = couleurDe(p.personne);
    Vec3 main = {0.045f, 0.03f, 0.11f};
    std::vector<Cube> cubes = {
        {p.tete, {0.14f, 0.09f, 0.12f}, c}, {p.gauche, main, c}, {p.droite, main, c}};
    Pose visiere = p.tete, nez = p.tete;
    Vec3 v = Vec3{p.tete.x, p.tete.y, p.tete.z} + tourner(p.tete, {0.0f, 0.025f, 0.125f});
    Vec3 n = Vec3{p.tete.x, p.tete.y, p.tete.z} + tourner(p.tete, {0.0f, -0.03f, 0.15f});
    visiere.x = v.x, visiere.y = v.y, visiere.z = v.z;
    nez.x = n.x, nez.y = n.y, nez.z = n.z;
    cubes.push_back({visiere, {0.11f, 0.025f, 0.008f}, {20, 20, 20}});
    cubes.push_back({nez, {0.022f, 0.022f, 0.04f}, {250, 200, 30}});
    return cubes;
}

bool toucher(const Cube &c, Vec3 origine, Vec3 rayon, float &distance, float &lumiere) {
    Pose inv = inverse(c.pose);
    Vec3 o = tourner(inv, origine - Vec3{c.pose.x, c.pose.y, c.pose.z});
    Vec3 d = tourner(inv, rayon);
    const float os[3] = {o.x, o.y, o.z}, ds[3] = {d.x, d.y, d.z},
                demis[3] = {c.demi.x, c.demi.y, c.demi.z};
    const float teintes[3] = {0.75f, 1.0f, 0.88f};
    float entree = -FLT_MAX, sortie = FLT_MAX;
    int face = 0;
    for (int i = 0; i < 3; i++) {
        float inverseD = 1.0f / (std::fabs(ds[i]) < 1e-6f ? 1e-6f : ds[i]);
        float a = (-demis[i] - os[i]) * inverseD, b = (demis[i] - os[i]) * inverseD;
        if (a > b) {
            std::swap(a, b);
        }
        if (a > entree) {
            entree = a, face = i;
        }
        sortie = std::min(sortie, b);
    }
    if (entree > sortie || sortie < 0.01f) {
        return false;
    }
    distance = entree > 0.01f ? entree : sortie;
    lumiere = entree > 0.01f ? teintes[face] : 1.0f;
    return true;
}

struct Image {
    int l, h;
    std::vector<uint8_t> px;
    Image(int largeur, int hauteur) : l(largeur), h(hauteur), px(largeur * hauteur * 3, 255) {
    }

    void point(int x, int y, Couleur c) {
        int i = (y * l + x) * 3;
        px[i] = c.r;
        px[i + 1] = c.g;
        px[i + 2] = c.b;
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

void ecrireNombre(Image &im, int nombre) {
    const int chiffres[10] = {075557, 026227, 071747, 071717, 055711,
                              074717, 074757, 071111, 075757, 075717};
    std::string texte = std::to_string(nombre);
    for (size_t k = 0; k < texte.size(); k++) {
        for (int y = 0; y < 30; y++) {
            for (int x = 0; x < 18; x++) {
                if (chiffres[texte[k] - '0'] >> (14 - (y / 6 * 3 + x / 6)) & 1) {
                    im.point(12 + (int)k * 24 + x, 12 + y, {0, 0, 0});
                }
            }
        }
    }
}

Image dessiner(const Participant &p) {
    Image im(800, 600);
    std::vector<Cube> cubes;
    for (const auto &d : p.distants) {
        for (const Cube &c : cubesDe(d.second)) {
            cubes.push_back(c);
        }
    }
    Vec3 oeil = {p.moi.tete.x, p.moi.tete.y, p.moi.tete.z};
    for (int y = 0; y < im.h; y++) {
        for (int x = 0; x < im.l; x++) {
            Vec3 rayon =
                tourner(p.moi.tete, {-(x + 0.5f - 400) / 400, -(y + 0.5f - 300) / 400, 1.0f});
            Couleur couleur = {205, 225, 240};
            float proche = FLT_MAX;
            if (rayon.y < 0) {
                proche = -oeil.y / rayon.y;
                Vec3 sol = oeil + rayon * proche;
                bool pair = ((int)std::floor(sol.x * 2) + (int)std::floor(sol.z * 2)) % 2 == 0;
                couleur = pair ? Couleur{170, 170, 165} : Couleur{145, 145, 140};
            }
            for (const Cube &c : cubes) {
                float distance, lumiere;
                if (toucher(c, oeil, rayon, distance, lumiere) && distance < proche) {
                    proche = distance;
                    couleur = {(uint8_t)(c.couleur.r * lumiere), (uint8_t)(c.couleur.g * lumiere),
                               (uint8_t)(c.couleur.b * lumiere)};
                }
            }
            im.point(x, y, couleur);
        }
    }
    return im;
}

int pixelsDeCouleur(const Image &im, Couleur c) {
    int n = 0;
    for (size_t i = 0; i < im.px.size(); i += 3) {
        if (im.px[i] == c.r && im.px[i + 1] == c.g && im.px[i + 2] == c.b) {
            n++;
        }
    }
    return n;
}

int main() {
#ifdef _WIN32
    WSADATA donnees;
    if (WSAStartup(MAKEWORD(2, 2), &donnees) != 0) {
        return 1;
    }
#endif
    const float pi = 3.14159265f;
    const int instant = 1000;
    Participant machines[2] = {};
    for (int i = 0; i < 2; i++) {
        machines[i].identifiant = i + 1;
        if (!machines[i].ouvrir()) {
            return 1;
        }
        Paquet &p = machines[i].moi;
        p.type = 1;
        p.personne = (uint8_t)(i + 1);
        p.instant = instant;
    }
    machines[0].moi.tete = poser(0.0f, 1.6f, 0.0f, -0.12f, 0.12f);
    machines[0].moi.gauche = poser(0.3f, 1.25f, 0.4f, 0.2f, -0.9f);
    machines[0].moi.droite = poser(-0.3f, 1.15f, 0.45f, -0.5f, 0.2f);
    machines[1].moi.tete = poser(0.0f, 1.6f, 1.4f, pi + 0.25f, 0.15f);
    machines[1].moi.gauche = poser(-0.35f, 1.4f, 1.05f, pi - 0.3f, -1.1f);
    machines[1].moi.droite = poser(0.32f, 1.15f, 0.95f, pi + 0.5f, 0.0f);

    for (const Participant &source : machines) {
        for (const Participant &cible : machines) {
            if (!source.envoyer(cible)) {
                return 1;
            }
        }
    }

    std::vector<Paquet> recus[2];
    for (int i = 0; i < 2; i++) {
        for (int k = 0; k < 2; k++) {
            Paquet p;
            if (recv(machines[i].prise, (char *)&p, sizeof(p), 0) != (int)sizeof(p)) {
                return 1;
            }
            recus[i].push_back(p);
            machines[i].appliquer(p, true);
        }
    }

    const char *noms[2] = {"vue-a.png", "vue-b.png"};
    bool ok = true;
    for (int i = 0; i < 2; i++) {
        Participant &m = machines[i];
        Image vue = dessiner(m);
        ecrireNombre(vue, instant);
        if (!ecrirePng(noms[i], vue)) {
            return 1;
        }
        bool seulement = m.distants.size() == 1 && m.distants.count(m.identifiant) == 0;
        printf("machine %d, un seul participant distant : %s\n", m.identifiant,
               seulement ? "ok" : "ECHEC");
        ok &= seulement;

        Participant sansFiltre = m;
        for (const Paquet &p : recus[i]) {
            sansFiltre.appliquer(p, false);
        }
        Image bogue = dessiner(sansFiltre);
        printf("machine %d, sans filtre : %d pixels sur %d a sa propre couleur\n", m.identifiant,
               pixelsDeCouleur(bogue, couleurDe(m.identifiant)), bogue.l * bogue.h);
    }

    for (Participant &m : machines) {
        closesocket(m.prise);
    }
#ifdef _WIN32
    WSACleanup();
#endif
    return ok ? 0 : 1;
}
