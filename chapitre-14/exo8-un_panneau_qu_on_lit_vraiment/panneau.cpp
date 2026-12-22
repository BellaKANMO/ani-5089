#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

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


struct Glyphe {
    char c;
    uint8_t r[7];
};

const Glyphe POLICE[] = {
    {' ', {0, 0, 0, 0, 0, 0, 0}},
    {'.', {0, 0, 0, 0, 0, 0x0C, 0x0C}},
    {':', {0, 0x0C, 0x0C, 0, 0x0C, 0x0C, 0}},
    {'-', {0, 0, 0, 0x1F, 0, 0, 0}},
    {'!', {0x04, 0x04, 0x04, 0x04, 0x04, 0, 0x04}},
    {'0', {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}},
    {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}},
    {'3', {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E}},
    {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}},
    {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
    {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}},
    {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
    {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}},
    {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}},
    {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'B', {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}},
    {'C', {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}},
    {'D', {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E}},
    {'E', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}},
    {'F', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}},
    {'G', {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}},
    {'H', {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'I', {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'J', {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C}},
    {'K', {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}},
    {'L', {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}},
    {'M', {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}},
    {'N', {0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11}},
    {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
    {'Q', {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}},
    {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}},
    {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}},
    {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
    {'U', {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'V', {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}},
    {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A}},
    {'X', {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}},
    {'Y', {0x11, 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04}},
    {'Z', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}},
};

const uint8_t* glyphe(char c) {
    for (const Glyphe& g : POLICE)
        if (g.c == c) return g.r;
    return POLICE[0].r;
}

const char* LIGNES[4] = {
    "SALLE DE SPORT",
    "OUVERTE DE 8H A 20H",
    "PRENEZ UNE SERVIETTE",
    "ET REPOSEZ LES POIDS",
};
const int NB_LIGNES = 4;
const int LARGEUR_MAX = 20;

const float REGLE = 57.0f;
const float ECART_YEUX = 0.064f;

float hauteurLettre(float distance) {
    return distance / REGLE;
}

struct Panneau {
    float rangee;
    float largeur;
    float hauteur;
};

Panneau creerPanneau(float hauteurLettreM) {
    Panneau p;
    p.rangee = hauteurLettreM / 7.0f;
    p.largeur = (LARGEUR_MAX * 6 + 4) * p.rangee;
    p.hauteur = (NB_LIGNES * 9 + 2) * p.rangee;
    return p;
}

bool encre(const Panneau& p, float u, float v) {
    float cx = (u + p.largeur * 0.5f) / p.rangee - 2.0f;
    float cy = (p.hauteur * 0.5f - v) / p.rangee - 1.0f;
    if (cx < 0.0f || cy < 0.0f) return false;
    int ligne = (int)(cy / 9.0f);
    int rangeeGlyphe = (int)cy - ligne * 9;
    int colonne = (int)(cx / 6.0f);
    int point = (int)cx - colonne * 6;
    if (ligne >= NB_LIGNES || rangeeGlyphe >= 7 || point >= 5) return false;
    if (colonne >= (int)std::strlen(LIGNES[ligne])) return false;
    return (glyphe(LIGNES[ligne][colonne])[rangeeGlyphe] >> (4 - point)) & 1;
}

int nombreCaracteres() {
    int n = 0;
    for (int i = 0; i < NB_LIGNES; i++) n += (int)std::strlen(LIGNES[i]);
    return n;
}

void capturerOeilGauche(const char* nom, const Panneau& p, float distance, int taille, float champDeg) {
    Image im(taille, taille);
    float f = (taille * 0.5f) / std::tan(champDeg * 0.5f * 3.14159265f / 180.0f);
    const int SS = 3;
    for (int j = 0; j < taille; j++)
        for (int i = 0; i < taille; i++) {
            int somme = 0;
            for (int sy = 0; sy < SS; sy++)
                for (int sx = 0; sx < SS; sx++) {
                    float dx = (i + (sx + 0.5f) / SS - taille * 0.5f) / f;
                    float dy = -(j + (sy + 0.5f) / SS - taille * 0.5f) / f;
                    float u = -ECART_YEUX * 0.5f + dx * distance;
                    float v = dy * distance;
                    bool dansPanneau = std::fabs(u) <= p.largeur * 0.5f && std::fabs(v) <= p.hauteur * 0.5f;
                    if (dansPanneau && encre(p, u, v)) somme += 2;
                    else if (dansPanneau) somme += 1;
                }
            int k = (j * taille + i) * 3;
            float n = (float)somme / (SS * SS * 2);
            if (somme == 0) {
                im.px[k] = 40;
                im.px[k + 1] = 40;
                im.px[k + 2] = 40;
            } else {
                float t = n * 2.0f;
                float fond = std::fmin(t, 1.0f);
                float lettre = std::fmax(t - 1.0f, 0.0f);
                im.px[k] = (uint8_t)(20 + 235 * lettre);
                im.px[k + 1] = (uint8_t)(30 + 225 * lettre);
                im.px[k + 2] = (uint8_t)(110 + 145 * lettre);
                if (fond < 1.0f) {
                    im.px[k] = (uint8_t)(40 + (im.px[k] - 40) * fond);
                    im.px[k + 1] = (uint8_t)(40 + (im.px[k + 1] - 40) * fond);
                    im.px[k + 2] = (uint8_t)(40 + (im.px[k + 2] - 40) * fond);
                }
            }
        }
    ecrirePng(im, nom);
}

int main() {
    const int TAILLE = 1200;
    const float CHAMP = 80.0f;
    float f = (TAILLE * 0.5f) / std::tan(CHAMP * 0.5f * 3.14159265f / 180.0f);
    float h = hauteurLettre(0.75f);
    Panneau p = creerPanneau(h);
    int echecs = 0;

    std::printf("caracteres : %d\n", nombreCaracteres());
    if (nombreCaracteres() > 100) echecs++;
    std::printf("hauteur de lettre retenue : %.2f mm\n", h * 1000.0f);

    const float distances[3] = {0.75f, 1.5f, 3.0f};
    const char* noms[3] = {"a-75cm.png", "a-150cm.png", "a-300cm.png"};
    for (int i = 0; i < 3; i++) {
        float angle = std::atan(h / distances[i]) * 180.0f / 3.14159265f;
        std::printf("distance : %.0f cm, hauteur exigee par la regle : %.2f mm, hauteur posee : %.2f mm, angle : %.2f deg, hauteur a l'ecran : %.1f px\n",
                    distances[i] * 100.0f, hauteurLettre(distances[i]) * 1000.0f, h * 1000.0f, angle,
                    h / distances[i] * f);
        capturerOeilGauche(noms[i], p, distances[i], TAILLE, CHAMP);
    }
    std::printf("largeur du panneau : %.0f mm, hauteur : %.0f mm\n", p.largeur * 1000.0f, p.hauteur * 1000.0f);
    std::printf("echecs : %d\n", echecs);
    return echecs;
}
