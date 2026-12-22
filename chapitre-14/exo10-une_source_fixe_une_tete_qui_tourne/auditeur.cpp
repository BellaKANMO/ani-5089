#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

struct Vec3 {
    float x, y, z;
};

Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
float produit(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 normaliser(Vec3 v) {
    float n = std::sqrt(produit(v, v));
    return {v.x / n, v.y / n, v.z / n};
}

struct Auditeur {
    Vec3 position;
    Vec3 avant;
    Vec3 haut;
    Vec3 decalageMonde;

    void poser(Vec3 p, float lacet, Vec3 decalage) {
        decalageMonde = decalage;
        position = p + decalageMonde;
        avant = {std::sin(lacet), 0.0f, std::cos(lacet)};
        haut = {0.0f, 1.0f, 0.0f};
    }

    Vec3 droite() const {
        return {haut.y * avant.z - haut.z * avant.y,
                haut.z * avant.x - haut.x * avant.z,
                haut.x * avant.y - haut.y * avant.x};
    }
};

int milliemes(float v) { return (int)(v * 1000.0f + 0.5f); }

void gains(const Auditeur& a, Vec3 source, int& gauche, int& droite) {
    Vec3 dir = normaliser(source - a.position);
    float pan = produit(dir, normaliser(a.droite()));
    float angle = (pan + 1.0f) * 0.78539816f;
    gauche = milliemes(std::cos(angle));
    droite = milliemes(std::sin(angle));
}

bool coupe(int zRayonMm, int centreMm, int demiLargeurMm) {
    return zRayonMm >= centreMm - demiLargeurMm && zRayonMm <= centreMm + demiLargeurMm;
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


void capturerScene(const char* nom, Vec3 source, const int* rayons, int centreMur, int demiLargeur) {
    Image im(800, 700);
    const int OX = 150, OY = 350;
    const float S = 300.0f;
    auto X = [&](float x) { return OX + (int)(x * S); };
    auto Z = [&](float z) { return OY + (int)(z * S); };
    float xMur = source.x * 0.5f;
    for (int r = 0; r < 3; r++) {
        float z = rayons[r] / 1000.0f;
        bool bloque = coupe(rayons[r], centreMur, demiLargeur);
        float xFin = bloque ? xMur : source.x;
        if (bloque) im.ligne(X(0), Z(z), X(xFin), Z(z), 220, 0, 0);
        else im.ligne(X(0), Z(z), X(xFin), Z(z), 0, 170, 0);
    }
    float zHaut = (centreMur - demiLargeur) / 1000.0f;
    float zBas = (centreMur + demiLargeur) / 1000.0f;
    im.rect(X(xMur) - 6, Z(zHaut), X(xMur) + 6, Z(zBas), 60, 60, 60);
    im.disque(X(source.x), Z(source.z), 16, 255, 190, 0, true);
    im.disque(X(0), Z(0), 22, 0, 0, 0, false);
    fleche(im, X(0), Z(0), X(0), Z(0.3f), 60, 60, 200);
    ecrirePng(im, nom);
}

int main() {
    const float PI = 3.14159265f;
    Vec3 source = {1.5f, 0.0f, 0.0f};
    Vec3 decalage = {0.0f, 0.0f, 0.0f};
    Auditeur a;

    FILE* f = std::fopen("panoramique.txt", "w");
    for (int lacet = 0; lacet < 360; lacet += 45) {
        a.poser({0.0f, 0.0f, 0.0f}, lacet * PI / 180.0f, decalage);
        int g, d;
        gains(a, source, g, d);
        std::fprintf(f, "lacet : %d, gauche : %d, droite : %d\n", lacet, g, d);
    }
    std::fclose(f);

    int rayons[3] = {-250, 0, 250};
    int centres[7] = {-800, -500, -200, 0, 200, 500, 800};
    f = std::fopen("occlusion.txt", "w");
    for (int i = 0; i < 7; i++) {
        int bloques = 0;
        for (int r = 0; r < 3; r++) {
            if (coupe(rayons[r], centres[i], 400)) bloques++;
        }
        int occlusion = bloques * 1000 / 3;
        std::fprintf(f, "position : %d, bloques : %d, occlusion : %d, volume : %d\n",
                     i + 1, bloques, occlusion, 1000 - occlusion);
    }
    std::fclose(f);

    capturerScene("avant.png", source, rayons, centres[2], 400);
    return 0;
}
