#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

struct V3 {
    float x, y, z;
};

static V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
static float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static float Len(V3 a) { return std::sqrt(Dot(a, a)); }

static float yaw = 0.f, pitch = 0.f, roll = 0.f;
static V3 teteSuivie = {0.f, 1.6f, 0.f};
static V3 worldOffset = {0.f, 0.f, 0.f};
static bool naturel = true, mainsDecalees = true, ecritureDansPose = false;
static float vitesseMesuree = 0.f;
static V3 camPos, bf, br, bu;
static int largeur = 1, hauteurFenetre = 1;

static void PoserBase() {
    float cy = std::cos(yaw), sy = std::sin(yaw), cp = std::cos(pitch), sp = std::sin(pitch);
    float cr = std::cos(roll), sr = std::sin(roll);
    bf = {sy * cp, sp, cy * cp};
    V3 r0 = {cy, 0.f, -sy};
    V3 u0 = {-sy * sp, cp, -cy * sp};
    br = r0 * cr + u0 * sr;
    bu = u0 * cr - r0 * sr;
    camPos = teteSuivie + worldOffset;
}

static void Ligne(HDC dc, V3 a, V3 b) {
    V3 da = a - camPos, db = b - camPos;
    float x1 = Dot(da, br), y1 = Dot(da, bu), z1 = Dot(da, bf);
    float x2 = Dot(db, br), y2 = Dot(db, bu), z2 = Dot(db, bf);
    const float proche = 0.1f;
    if (z1 < proche && z2 < proche) {
        return;
    }
    if (z1 < proche) {
        float t = (proche - z1) / (z2 - z1);
        x1 += (x2 - x1) * t;
        y1 += (y2 - y1) * t;
        z1 = proche;
    }
    if (z2 < proche) {
        float t = (proche - z2) / (z1 - z2);
        x2 += (x1 - x2) * t;
        y2 += (y1 - y2) * t;
        z2 = proche;
    }
    float f = largeur * 0.5f;
    MoveToEx(dc, int(largeur / 2 + x1 / z1 * f), int(hauteurFenetre / 2 - y1 / z1 * f), nullptr);
    LineTo(dc, int(largeur / 2 + x2 / z2 * f), int(hauteurFenetre / 2 - y2 / z2 * f));
}

static void Boite(HDC dc, V3 c, float t, float h) {
    V3 bas[4] = {{c.x, c.y, c.z}, {c.x + t, c.y, c.z}, {c.x + t, c.y, c.z + t}, {c.x, c.y, c.z + t}};
    for (int i = 0; i < 4; ++i) {
        V3 a = bas[i], b = bas[(i + 1) % 4];
        V3 ah = {a.x, a.y + h, a.z}, bh = {b.x, b.y + h, b.z};
        Ligne(dc, a, b);
        Ligne(dc, ah, bh);
        Ligne(dc, a, ah);
    }
}

static void Dessiner(HWND fenetre) {
    RECT rc;
    GetClientRect(fenetre, &rc);
    largeur = rc.right > 1 ? rc.right : 1;
    hauteurFenetre = rc.bottom > 1 ? rc.bottom : 1;
    HDC ecran = GetDC(fenetre);
    HDC dc = CreateCompatibleDC(ecran);
    HBITMAP image = CreateCompatibleBitmap(ecran, largeur, hauteurFenetre);
    HGDIOBJ ancien = SelectObject(dc, image);
    FillRect(dc, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));
    PoserBase();
    SelectObject(dc, GetStockObject(DC_PEN));
    SetDCPenColor(dc, RGB(90, 90, 90));
    for (int i = -20; i <= 20; ++i) {
        Ligne(dc, {float(i), 0.f, -20.f}, {float(i), 0.f, 20.f});
        Ligne(dc, {-20.f, 0.f, float(i)}, {20.f, 0.f, float(i)});
    }
    const COLORREF couleurs[5] = {RGB(255, 60, 60), RGB(255, 170, 0), RGB(80, 255, 80), RGB(0, 220, 255), RGB(200, 90, 255)};
    for (int x = -16; x <= 16; x += 8) {
        for (int z = -16; z <= 16; z += 8) {
            SetDCPenColor(dc, couleurs[(z + 16) / 8]);
            Boite(dc, {float(x), 0.f, float(z + 4)}, 1.f, 2.f + (x + 16) / 8 * 1.5f);
        }
    }
    V3 yawAvant = {std::sin(yaw), 0.f, std::cos(yaw)};
    V3 yawDroite = {std::cos(yaw), 0.f, -std::sin(yaw)};
    SetDCPenColor(dc, RGB(255, 255, 255));
    for (int cote = -1; cote <= 1; cote += 2) {
        V3 mainSuivie = teteSuivie + yawDroite * (0.3f * cote) + yawAvant * 0.45f + V3{0.f, -0.5f, 0.f};
        V3 mainMonde = mainsDecalees ? mainSuivie + worldOffset : mainSuivie;
        Boite(dc, mainMonde - V3{0.05f, 0.05f, 0.05f}, 0.1f, 0.1f);
    }
    char texte[160];
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));
    const char* lignes[6];
    char l0[96], l1[96], l2[96], l3[96], l4[96];
    std::snprintf(l0, sizeof(l0), "regard : %s", naturel ? "NATUREL (fautif)" : "CORRIGE (aplati)");
    std::snprintf(l1, sizeof(l1), "ecriture dans la pose : %s   mains decalees : %s", ecritureDansPose ? "OUI" : "NON", mainsDecalees ? "OUI" : "NON");
    std::snprintf(l2, sizeof(l2), "hauteur de la tete : %.2f m%s", camPos.y, camPos.y < 0.f ? "   SOUS LE SOL" : "");
    std::snprintf(l3, sizeof(l3), "vitesse mesuree de la tete : %.2f m/s", vitesseMesuree);
    std::snprintf(l4, sizeof(l4), "decalage du monde : x %.2f  y %.2f  z %.2f", worldOffset.x, worldOffset.y, worldOffset.z);
    lignes[0] = l0; lignes[1] = l1; lignes[2] = l2; lignes[3] = l3; lignes[4] = l4;
    lignes[5] = "ZQSD : pousser le manche. Fleches : regard. A E : incliner. B : regarder les pieds. N : regard. H : mains. P : pose. R : remise a zero. Echap";
    for (int i = 0; i < 6; ++i) {
        std::snprintf(texte, sizeof(texte), "%s", lignes[i]);
        TextOutA(dc, 10, 10 + 18 * i, texte, int(std::strlen(texte)));
    }
    BitBlt(ecran, 0, 0, largeur, hauteurFenetre, dc, 0, 0, SRCCOPY);
    SelectObject(dc, ancien);
    DeleteObject(image);
    DeleteDC(dc);
    ReleaseDC(fenetre, ecran);
}

static bool Touche(int code) {
    return (GetAsyncKeyState(code) & 0x8000) != 0;
}

static bool Front(int code, bool& enfonce) {
    bool actuel = Touche(code);
    bool appui = actuel && !enfonce;
    enfonce = actuel;
    return appui;
}

static void Remettre() {
    yaw = pitch = roll = 0.f;
    teteSuivie = {0.f, 1.6f, 0.f};
    worldOffset = {0.f, 0.f, 0.f};
}

int main() {
    std::printf("ZQSD : pousser le manche\nFleches : tourner la tete\nA E : incliner la tete\nB : regarder les pieds\nN : regard naturel ou corrige\nH : mains decalees ou non\nP : ecrire dans la pose ou non\nR : remise a zero\nEchap : arreter\nEntree pour commencer.\n");
    std::getchar();
    HWND fenetre = CreateWindowA("STATIC", "Locomotion - Echap pour arreter", WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_MAXIMIZE,
                                 0, 0, 1280, 720, nullptr, nullptr, GetModuleHandleA(nullptr), nullptr);
    SetForegroundWindow(fenetre);
    LARGE_INTEGER frequence, avant;
    QueryPerformanceFrequency(&frequence);
    QueryPerformanceCounter(&avant);
    bool etat[5] = {false, false, false, false, false};
    while (IsWindow(fenetre) && !Touche(VK_ESCAPE)) {
        MSG message;
        while (PeekMessageA(&message, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
        LARGE_INTEGER maintenant;
        QueryPerformanceCounter(&maintenant);
        float dt = float(maintenant.QuadPart - avant.QuadPart) / float(frequence.QuadPart);
        avant = maintenant;
        if (Front('N', etat[0])) {
            naturel = !naturel;
        }
        if (Front('H', etat[1])) {
            mainsDecalees = !mainsDecalees;
        }
        if (Front('P', etat[2])) {
            ecritureDansPose = !ecritureDansPose;
        }
        if (Front('B', etat[3])) {
            pitch = -1.3f;
        }
        if (Front('R', etat[4])) {
            Remettre();
        }
        yaw += (float(Touche(VK_RIGHT)) - float(Touche(VK_LEFT))) * 1.2f * dt;
        pitch += (float(Touche(VK_UP)) - float(Touche(VK_DOWN))) * 1.0f * dt;
        pitch = std::max(-1.5707f, std::min(1.5707f, pitch));
        roll += (float(Touche('E')) - float(Touche('A'))) * 0.8f * dt;
        roll = std::max(-0.8f, std::min(0.8f, roll));
        PoserBase();
        float sx = float(Touche('D')) - float(Touche('Q'));
        float sz = float(Touche('Z')) - float(Touche('S'));
        float norme = std::sqrt(sx * sx + sz * sz);
        if (norme > 1.f) {
            sx /= norme;
            sz /= norme;
        }
        const float locoDt = std::min(dt, 0.05f);
        V3 delta = {0.f, 0.f, 0.f};
        if (naturel) {
            delta = (bf * sz + br * sx) * (2.5f * locoDt);
        } else {
            V3 flatForward = bf;
            flatForward.y = 0.f;
            const float forwardLen = Len(flatForward);
            if (forwardLen > 1e-4f) {
                flatForward = flatForward * (1.f / forwardLen);
                const V3 flatRight = {flatForward.z, 0.f, -flatForward.x};
                delta = (flatForward * sz + flatRight * sx) * (2.5f * locoDt);
            }
        }
        const V3 teteAvant = teteSuivie;
        if (ecritureDansPose) {
            teteSuivie = teteSuivie + delta;
        } else {
            worldOffset = worldOffset + delta;
        }
        vitesseMesuree = dt > 1e-5f ? Len(teteSuivie - teteAvant) / dt : 0.f;
        Dessiner(fenetre);
        Sleep(8);
    }
    if (IsWindow(fenetre)) {
        DestroyWindow(fenetre);
    }
    return 0;
}
