#include <windows.h>
#include <cmath>
#include <cstdio>
#include <cstring>

enum class Deplacement { Teleportation, Continu };
enum class Rotation { Crans, Continue };

struct Reglages {
    Deplacement deplacement = Deplacement::Teleportation;
    Rotation rotation = Rotation::Crans;
    int angleCrans = 30;
    bool vignettage = true;
};

static int Choisir(const char* question, const char* premier, const char* second) {
    char ligne[32];
    while (true) {
        std::printf("%s\n  1. %s (defaut)\n  2. %s\n> ", question, premier, second);
        std::fflush(stdout);
        if (!std::fgets(ligne, sizeof(ligne), stdin) || ligne[0] == '\n') {
            return 1;
        }
        if ((ligne[0] == '1' || ligne[0] == '2') && (ligne[1] == '\n' || ligne[1] == '\0')) {
            return ligne[0] - '0';
        }
    }
}

static float px = 0.f, pz = 0.f, yaw = 0.f, voile = 0.f, noirSaut = 0.f, sautX = 0.f, sautZ = 0.f;
static int phaseSaut = 0;

static void Ligne(HDC dc, int w, int h, float ax, float ay, float az, float bx, float by, float bz) {
    float fx = std::sin(yaw), fz = std::cos(yaw);
    float x1 = (ax - px) * fz - (az - pz) * fx, z1 = (ax - px) * fx + (az - pz) * fz, y1 = ay - 1.6f;
    float x2 = (bx - px) * fz - (bz - pz) * fx, z2 = (bx - px) * fx + (bz - pz) * fz, y2 = by - 1.6f;
    const float proche = 0.1f;
    if (z1 < proche && z2 < proche) {
        return;
    }
    if (z1 < proche) {
        float t = (proche - z1) / (z2 - z1);
        x1 += (x2 - x1) * t; y1 += (y2 - y1) * t; z1 = proche;
    }
    if (z2 < proche) {
        float t = (proche - z2) / (z1 - z2);
        x2 += (x1 - x2) * t; y2 += (y1 - y2) * t; z2 = proche;
    }
    float f = w * 0.5f;
    MoveToEx(dc, int(w / 2 + x1 / z1 * f), int(h / 2 - y1 / z1 * f), nullptr);
    LineTo(dc, int(w / 2 + x2 / z2 * f), int(h / 2 - y2 / z2 * f));
}

static void Dessiner(HWND fenetre, bool noir) {
    RECT rc;
    GetClientRect(fenetre, &rc);
    int w = rc.right, h = rc.bottom;
    HDC ecran = GetDC(fenetre);
    HDC dc = CreateCompatibleDC(ecran);
    HBITMAP image = CreateCompatibleBitmap(ecran, w, h);
    HGDIOBJ ancien = SelectObject(dc, image);
    HBRUSH fond = (HBRUSH)GetStockObject(BLACK_BRUSH);
    FillRect(dc, &rc, fond);
    if (!noir) {
        SelectObject(dc, GetStockObject(DC_PEN));
        SetDCPenColor(dc, RGB(90, 90, 90));
        for (int i = -20; i <= 20; ++i) {
            Ligne(dc, w, h, float(i), 0, -20, float(i), 0, 20);
            Ligne(dc, w, h, -20, 0, float(i), 20, 0, float(i));
        }
        const COLORREF couleurs[5] = {RGB(255, 60, 60), RGB(255, 170, 0), RGB(80, 255, 80), RGB(0, 220, 255), RGB(200, 90, 255)};
        for (int x = -16; x <= 16; x += 8) {
            for (int z = -16; z <= 16; z += 8) {
                SetDCPenColor(dc, couleurs[(z + 16) / 8]);
                float hauteur = 2.f + (x + 16) / 8 * 1.5f;
                for (int c = 0; c < 4; ++c) {
                    float ax = x + (c == 1 || c == 2 ? 1.f : 0.f), az = z + 4 + (c >= 2 ? 1.f : 0.f);
                    float bx = x + (c == 0 || c == 1 ? 1.f : 0.f), bz = z + 4 + (c == 1 || c == 2 ? 1.f : 0.f);
                    Ligne(dc, w, h, ax, 0, az, ax, hauteur, az);
                    Ligne(dc, w, h, ax, hauteur, az, bx, hauteur, bz);
                }
            }
        }
        if (voile > 0.f || noirSaut > 0.f) {
            float k = (1.f - 0.45f * voile) * (1.f - noirSaut);
            k = k < 0.001f ? 0.001f : k;
            int rx = int(w * 0.75f * k), ry = int(h * 0.75f * k);
            HRGN tout = CreateRectRgn(0, 0, w, h);
            HRGN trou = CreateEllipticRgn(w / 2 - rx, h / 2 - ry, w / 2 + rx, h / 2 + ry);
            CombineRgn(tout, tout, trou, RGN_DIFF);
            FillRgn(dc, tout, fond);
            DeleteObject(tout);
            DeleteObject(trou);
        }
    }
    char texte[96];
    std::snprintf(texte, sizeof(texte), "x %.1f  z %.1f  cap %.0f", px, pz, yaw * 57.2958f);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));
    TextOutA(dc, 10, 10, texte, int(std::strlen(texte)));
    BitBlt(ecran, 0, 0, w, h, dc, 0, 0, SRCCOPY);
    SelectObject(dc, ancien);
    DeleteObject(image);
    DeleteDC(dc);
    ReleaseDC(fenetre, ecran);
}

static bool Touche(int code) {
    return (GetAsyncKeyState(code) & 0x8000) != 0;
}

static void Essayer(const Reglages& r) {
    HWND fenetre = CreateWindowA("STATIC", "Essai - Echap pour arreter", WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_MAXIMIZE,
                                 0, 0, 1280, 720, nullptr, nullptr, GetModuleHandleA(nullptr), nullptr);
    SetForegroundWindow(fenetre);
    ULONGLONG debut = GetTickCount64(), avant = debut;
    bool armeRotation = true, armeSaut = true;
    while (IsWindow(fenetre) && !Touche(VK_ESCAPE)) {
        MSG message;
        while (PeekMessageA(&message, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
        ULONGLONG maintenant = GetTickCount64();
        float dt = (maintenant - avant) / 1000.f;
        avant = maintenant;
        if (dt > 0.05f) {
            dt = 0.05f;
        }
        float tourne = float(Touche('E')) - float(Touche('A'));
        if (r.rotation == Rotation::Continue) {
            yaw += tourne * 1.57f * dt;
        } else if (tourne != 0.f && armeRotation) {
            yaw += tourne * r.angleCrans * 3.14159265f / 180.f;
        }
        armeRotation = tourne == 0.f;
        float av = float(Touche(VK_UP) || Touche('Z')) - float(Touche(VK_DOWN) || Touche('S'));
        float dr = float(Touche(VK_RIGHT) || Touche('D')) - float(Touche(VK_LEFT) || Touche('Q'));
        float norme = std::sqrt(av * av + dr * dr);
        bool bouge = norme > 0.f;
        if (bouge) {
            av /= norme;
            dr /= norme;
        }
        float mx = std::sin(yaw) * av + std::cos(yaw) * dr;
        float mz = std::cos(yaw) * av - std::sin(yaw) * dr;
        if (r.deplacement == Deplacement::Continu) {
            px += mx * 2.5f * dt;
            pz += mz * 2.5f * dt;
        } else if (bouge && armeSaut && phaseSaut == 0) {
            sautX = mx;
            sautZ = mz;
            phaseSaut = 1;
            armeSaut = false;
        }
        if (phaseSaut == 1) {
            noirSaut += dt / 0.1f;
            if (noirSaut >= 1.f) {
                noirSaut = 1.f;
                px += sautX * 1.f;
                pz += sautZ * 1.f;
                phaseSaut = 2;
            }
        } else if (phaseSaut == 2) {
            noirSaut -= dt / 0.1f;
            if (noirSaut <= 0.f) {
                noirSaut = 0.f;
                phaseSaut = 0;
            }
        }
        if (!bouge) {
            armeSaut = true;
        }
        bool enMouvement = r.deplacement == Deplacement::Continu && bouge;
        voile += (enMouvement && r.vignettage ? dt : -dt) / 0.25f;
        voile = voile < 0.f ? 0.f : (voile > 1.f ? 1.f : voile);
        Dessiner(fenetre, false);
        Sleep(10);
    }
    if (IsWindow(fenetre)) {
        DestroyWindow(fenetre);
    }
    std::printf("Duree de l'essai : %llu secondes\n", (GetTickCount64() - debut) / 1000);
}

int main() {
    Reglages r;
    if (Choisir("Deplacement", "teleportation", "continu") == 2) {
        r.deplacement = Deplacement::Continu;
    }
    if (Choisir("Rotation", "par crans", "continue") == 2) {
        r.rotation = Rotation::Continue;
    }
    if (r.rotation == Rotation::Crans && Choisir("Angle des crans", "30 degres", "45 degres") == 2) {
        r.angleCrans = 45;
    }
    if (Choisir("Vignettage", "actif modere", "inactif") == 2) {
        r.vignettage = false;
    }

    std::printf("Reglages choisis : deplacement %s, rotation %s",
                r.deplacement == Deplacement::Teleportation ? "teleportation" : "continu",
                r.rotation == Rotation::Crans ? "par crans" : "continue");
    if (r.rotation == Rotation::Crans) {
        std::printf(", angle des crans %d degres", r.angleCrans);
    }
    std::printf(", vignettage %s\n", r.vignettage ? "actif" : "inactif");
    std::printf("Fleches : se deplacer. A et E : tourner. Echap : arreter.\nEntree pour commencer.\n");
    std::getchar();
    Essayer(r);
    std::getchar();
    return 0;
}
