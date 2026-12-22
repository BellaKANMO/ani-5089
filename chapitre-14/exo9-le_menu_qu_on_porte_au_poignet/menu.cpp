#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cstdint>
#include <vector>

struct Vec3 {
    float x, y, z;
};

Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3 operator*(Vec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
float produit(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 normaliser(Vec3 v) {
    float n = std::sqrt(produit(v, v));
    return {v.x / n, v.y / n, v.z / n};
}

struct Pose {
    Vec3 position;
    Vec3 droite;
    Vec3 haut;
    Vec3 avant;
};

Vec3 tourner(const Pose& p, Vec3 v) {
    return p.droite * v.x + p.haut * v.y + p.avant * v.z;
}

Pose composer(const Pose& parent, const Pose& local) {
    Pose r;
    r.position = parent.position + tourner(parent, local.position);
    r.droite = tourner(parent, local.droite);
    r.haut = tourner(parent, local.haut);
    r.avant = tourner(parent, local.avant);
    return r;
}

struct Bouton {
    float cx, cy, demiLargeur, demiHauteur;
};

const Bouton BOUTONS[3] = {
    {-0.06f, 0.0f, 0.025f, 0.02f},
    {0.0f, 0.0f, 0.025f, 0.02f},
    {0.06f, 0.0f, 0.025f, 0.02f},
};

const float MARGE = 0.01f;
const float DECALAGE_MENU = 0.08f;

Pose paumeGauche(float inclinaison) {
    float c = std::cos(inclinaison);
    float s = std::sin(inclinaison);
    Pose p;
    p.position = {-0.2f, -0.3f, 0.4f};
    p.droite = {1.0f, 0.0f, 0.0f};
    p.haut = {0.0f, s, -c};
    p.avant = {0.0f, c, s};
    return p;
}

Pose poseMenu(const Pose& paume) {
    Pose local = {{0.0f, DECALAGE_MENU, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
    return composer(paume, local);
}

float alignement(const Pose& paume, Vec3 regard) {
    return produit(paume.haut, regard * -1.0f);
}

bool menuVisible(const Pose& paume, Vec3 regard, float seuil) {
    return alignement(paume, regard) > seuil;
}

struct Menu {
    bool visible;
    int survol;
};

int viser(const Pose& menu, Pose visee, float marge, Vec3& impact) {
    float d = produit(visee.avant, menu.haut);
    if (std::fabs(d) < 0.0001f) return -1;
    float t = produit(menu.position - visee.position, menu.haut) / d;
    if (t < 0.0f) return -1;
    impact = visee.position + visee.avant * t;
    Vec3 rel = impact - menu.position;
    float x = produit(rel, menu.droite);
    float y = produit(rel, menu.avant);
    for (int i = 0; i < 3; i++) {
        const Bouton& b = BOUTONS[i];
        if (std::fabs(x - b.cx) <= b.demiLargeur + marge && std::fabs(y - b.cy) <= b.demiHauteur + marge) return i;
    }
    return -1;
}

void mettreAJour(Menu& m, const Pose& paume, Pose visee, Vec3 regard, float seuil, float marge) {
    m.visible = menuVisible(paume, regard, seuil);
    if (!m.visible) return;
    Vec3 impact;
    m.survol = viser(poseMenu(paume), visee, marge, impact);
}

Pose viseeVers(Vec3 origine, Vec3 cible) {
    Pose p;
    p.position = origine;
    p.avant = normaliser(cible - origine);
    p.droite = {1.0f, 0.0f, 0.0f};
    p.haut = {0.0f, 1.0f, 0.0f};
    return p;
}


struct Image {
    int l, h;
    std::vector<uint8_t> px;
    Image(int largeur, int hauteur) : l(largeur), h(hauteur), px(largeur * hauteur * 3, 255) {}
    void point(int x, int y, uint8_t r, uint8_t g, uint8_t b) {
        if (x < 0 || y < 0 || x >= l || y >= h) return;
        int i = (y * l + x) * 3;
        px[i] = r;
        px[i + 1] = g;
        px[i + 2] = b;
    }
    void rect(int x0, int y0, int x1, int y1, uint8_t r, uint8_t g, uint8_t b) {
        for (int y = y0; y <= y1; y++)
            for (int x = x0; x <= x1; x++) point(x, y, r, g, b);
    }
    void disque(int cx, int cy, int rayon, uint8_t r, uint8_t g, uint8_t b, bool plein) {
        for (int y = -rayon; y <= rayon; y++)
            for (int x = -rayon; x <= rayon; x++) {
                int d = x * x + y * y;
                bool dedans = plein ? d <= rayon * rayon : (d <= rayon * rayon && d >= (rayon - 3) * (rayon - 3));
                if (dedans) point(cx + x, cy + y, r, g, b);
            }
    }
    void ligne(int x0, int y0, int x1, int y1, uint8_t r, uint8_t g, uint8_t b) {
        int n = std::max(std::abs(x1 - x0), std::abs(y1 - y0));
        for (int i = 0; i <= n; i++) {
            int x = n == 0 ? x0 : x0 + (x1 - x0) * i / n;
            int y = n == 0 ? y0 : y0 + (y1 - y0) * i / n;
            rect(x - 1, y - 1, x + 1, y + 1, r, g, b);
        }
    }
};

uint32_t crc32(const uint8_t* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    for (size_t i = 0; i < n; i++) {
        crc ^= d[i];
        for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return crc;
}

void ecrire32(std::vector<uint8_t>& v, uint32_t x) {
    v.push_back(x >> 24);
    v.push_back(x >> 16);
    v.push_back(x >> 8);
    v.push_back(x);
}

void bloc(FILE* f, const char* type, const std::vector<uint8_t>& data) {
    std::vector<uint8_t> tete;
    ecrire32(tete, (uint32_t)data.size());
    std::fwrite(tete.data(), 1, 4, f);
    std::vector<uint8_t> corps(type, type + 4);
    corps.insert(corps.end(), data.begin(), data.end());
    std::fwrite(corps.data(), 1, corps.size(), f);
    std::vector<uint8_t> fin;
    ecrire32(fin, ~crc32(corps.data(), corps.size()));
    std::fwrite(fin.data(), 1, 4, f);
}

void ecrirePng(const Image& im, const char* nom) {
    std::vector<uint8_t> brut;
    for (int y = 0; y < im.h; y++) {
        brut.push_back(0);
        brut.insert(brut.end(), im.px.begin() + y * im.l * 3, im.px.begin() + (y + 1) * im.l * 3);
    }
    std::vector<uint8_t> z = {0x78, 0x01};
    size_t pos = 0;
    while (pos < brut.size()) {
        size_t n = std::min<size_t>(65535, brut.size() - pos);
        z.push_back(pos + n == brut.size() ? 1 : 0);
        z.push_back(n & 255);
        z.push_back(n >> 8);
        z.push_back(~n & 255);
        z.push_back((~n >> 8) & 255);
        z.insert(z.end(), brut.begin() + pos, brut.begin() + pos + n);
        pos += n;
    }
    uint32_t a = 1, b = 0;
    for (uint8_t c : brut) {
        a = (a + c) % 65521;
        b = (b + a) % 65521;
    }
    ecrire32(z, (b << 16) | a);
    std::vector<uint8_t> ihdr;
    ecrire32(ihdr, im.l);
    ecrire32(ihdr, im.h);
    ihdr.insert(ihdr.end(), {8, 2, 0, 0, 0});
    FILE* f = std::fopen(nom, "wb");
    const uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    std::fwrite(sig, 1, 8, f);
    bloc(f, "IHDR", ihdr);
    bloc(f, "IDAT", z);
    bloc(f, "IEND", {});
    std::fclose(f);
}

void fleche(Image& im, int x0, int y0, int x1, int y1, uint8_t r, uint8_t g, uint8_t b) {
    im.ligne(x0, y0, x1, y1, r, g, b);
    float a = std::atan2((float)(y1 - y0), (float)(x1 - x0));
    for (float s = -0.5f; s <= 0.5f; s += 1.0f)
        im.ligne(x1, y1, x1 - (int)(16 * std::cos(a + s)), y1 - (int)(16 * std::sin(a + s)), r, g, b);
}

void dessiner(const char* nom, const Pose& paume, Pose visee, Vec3 regard, float seuil) {
    Image im(900, 700);
    const int OX = 450, OY = 80;
    const float S = 900.0f;
    auto X = [&](float x) { return OX + (int)(x * S); };
    auto Z = [&](float z) { return OY + (int)(z * S); };
    im.disque(X(0), Z(0), 22, 0, 0, 0, false);
    fleche(im, X(0), Z(0), X(0), Z(0.25f), 60, 60, 200);
    im.rect(X(paume.position.x) - 30, Z(paume.position.z) - 12, X(paume.position.x) + 30, Z(paume.position.z) + 12, 230, 180, 140);
    fleche(im, X(paume.position.x), Z(paume.position.z), X(paume.position.x), Z(paume.position.z) + (int)(paume.haut.z * 90), 0, 140, 0);
    im.rect(X(visee.position.x) - 18, Z(visee.position.z) - 18, X(visee.position.x) + 18, Z(visee.position.z) + 18, 230, 180, 140);
    float p = alignement(paume, regard);
    bool visible = p > seuil;
    if (visible) {
        Pose menu = poseMenu(paume);
        Vec3 impact;
        int touche = viser(menu, visee, MARGE, impact);
        for (int i = 0; i < 3; i++) {
            const Bouton& b = BOUTONS[i];
            int x0 = X(menu.position.x + b.cx - b.demiLargeur), x1 = X(menu.position.x + b.cx + b.demiLargeur);
            if (i == touche) im.rect(x0, Z(menu.position.z) - 9, x1, Z(menu.position.z) + 9, 255, 140, 0);
            else im.rect(x0, Z(menu.position.z) - 9, x1, Z(menu.position.z) + 9, 120, 120, 120);
        }
        im.ligne(X(visee.position.x), Z(visee.position.z), X(impact.x), Z(impact.z), 255, 0, 0);
        im.disque(X(impact.x), Z(impact.z), 6, 255, 0, 0, true);
    }
    im.rect(250, 630, 650, 650, 220, 220, 220);
    int plein = (int)(std::fmax(p, 0.0f) * 400.0f);
    if (visible) im.rect(250, 630, 250 + plein, 650, 0, 170, 0);
    else im.rect(250, 630, 250 + plein, 650, 200, 0, 0);
    im.rect(250 + (int)(seuil * 400.0f) - 2, 620, 250 + (int)(seuil * 400.0f) + 2, 660, 0, 0, 0);
    ecrirePng(im, nom);
}

int main() {
    const float PI = 3.14159265f;
    Vec3 regard = {0.0f, 0.0f, 1.0f};
    Vec3 origine = {0.2f, -0.2f, 0.2f};
    int echecs = 0;

    for (int deg = 0; deg <= 90; deg += 15) {
        Pose paume = paumeGauche(deg * PI / 180.0f);
        std::printf("inclinaison : %d, produit : %.3f, seuil 0.700 : %s, seuil 0.100 : %s\n", deg,
                    alignement(paume, regard),
                    menuVisible(paume, regard, 0.7f) ? "visible" : "range",
                    menuVisible(paume, regard, 0.1f) ? "visible" : "range");
    }

    Pose paumeOuverte = paumeGauche(0.0f);
    Pose menuOuvert = poseMenu(paumeOuverte);
    Vec3 cible = menuOuvert.position + menuOuvert.droite * 0.03f;
    Pose visee = viseeVers(origine, cible);
    Vec3 impact;

    int sansMarge = viser(menuOuvert, visee, 0.0f, impact);
    int avecMarge = viser(menuOuvert, visee, MARGE, impact);
    std::printf("rayon : origine (%.2f, %.2f, %.2f), impact (%.3f, %.3f, %.3f)\n", origine.x, origine.y, origine.z,
                impact.x, impact.y, impact.z);
    std::printf("bouton touche sans marge : %d, avec marge : %d\n", sansMarge, avecMarge);

    Menu m = {false, -1};
    mettreAJour(m, paumeOuverte, visee, regard, 0.7f, MARGE);
    std::printf("poignet tourne : visible %d, survol %d\n", m.visible, m.survol);
    if (!m.visible || m.survol != 1) echecs++;
    if (sansMarge != -1 || avecMarge != 1) echecs++;

    Pose paumeBaissee = paumeGauche(90.0f * PI / 180.0f);
    m = {false, -1};
    mettreAJour(m, paumeBaissee, visee, regard, 0.7f, MARGE);
    std::printf("poignet baisse : visible %d, survol %d\n", m.visible, m.survol);
    if (m.visible || m.survol != -1) echecs++;

    Menu avant = m;
    mettreAJour(m, paumeBaissee, viseeVers(origine, poseMenu(paumeBaissee).position), regard, 0.7f, MARGE);
    std::printf("tir sur menu range : survol %d, etat inchange %d\n", m.survol,
                (m.visible == avant.visible && m.survol == avant.survol));
    if (m.visible != avant.visible || m.survol != avant.survol) echecs++;

    Pose paumeMoyenne = paumeGauche(80.0f * PI / 180.0f);
    m = {false, -1};
    mettreAJour(m, paumeMoyenne, visee, regard, 0.1f, MARGE);
    std::printf("seuil trop bas, poignet a 80 degres : visible %d\n", m.visible);

    dessiner("ouvert.png", paumeOuverte, visee, regard, 0.7f);
    dessiner("range.png", paumeBaissee, visee, regard, 0.7f);

    std::printf("echecs : %d\n", echecs);
    return echecs;
}
