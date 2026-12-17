// Renderer por software: todo es funcion pura del tiempo t (sin estado entre frames),
// asi se puede saltar a cualquier segundo y previsualizar en PC (tools/lyrics/preview.cpp).
#include "render.hpp"
// PROS compila todo con -Os; este archivo es el hot loop del frame
#pragma GCC optimize("O3", "fast-math")
#include <cmath>
#include <vector>
#include <cstring>

namespace lyrics {
namespace {

struct GlyphDef { uint16_t cp; int8_t ox, oy; uint8_t w, h, adv; uint32_t off; };
#include "font.inc"
constexpr int NG = sizeof(FONT_GLYPHS) / sizeof(GlyphDef);

constexpr float PI = 3.14159265f;

// ---------------------------------------------------------------- color / math
struct C { float r, g, b; };
constexpr C hex(uint32_t v) { return {float((v >> 16) & 255), float((v >> 8) & 255), float(v & 255)}; }
inline C mix(C a, C b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }
const C WHITE = hex(0xffffff), BLACK = hex(0x000000);

inline float clamp01(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
inline float smooth(float x) { x = clamp01(x); return x * x * (3 - 2 * x); }
inline float easeOut(float x) { x = clamp01(x); float i = 1 - x; return 1 - i * i * i; }
inline float easeBack(float x) { x = clamp01(x); const float c = 1.9f; float i = x - 1; return 1 + (c + 1) * i * i * i + c * i * i; }
inline float rnd(uint32_t n) {  // hash -> [0,1)
    n ^= n >> 16; n *= 0x7feb352dU; n ^= n >> 15; n *= 0x846ca68bU; n ^= n >> 16;
    return (n & 0xffffff) / 16777216.f;
}
inline float wrap(float v, float m) { v = std::fmod(v, m); return v < 0 ? v + m : v; }
inline float fastAtan2(float y, float x) {  // error ~0.005 rad, suficiente para efectos
    float ax = std::fabs(x), ay = std::fabs(y), mn = ax < ay ? ax : ay, mx = ax < ay ? ay : ax;
    float a = mn / (mx + 1e-9f), s = a * a;
    float r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;
    if (ay > ax) r = 1.57079637f - r;
    if (x < 0) r = PI - r;
    return y < 0 ? -r : r;
}
C hsv(float h, float s, float v) {
    h = wrap(h, 1) * 6; int i = int(h); float f = h - i, p = v * (1 - s), q = v * (1 - s * f), u = v * (1 - s * (1 - f));
    float r, g, b;
    switch (i) { case 0: r = v; g = u; b = p; break; case 1: r = q; g = v; b = p; break; case 2: r = p; g = v; b = u; break;
                 case 3: r = p; g = q; b = v; break; case 4: r = u; g = p; b = v; break; default: r = v; g = p; b = q; }
    return {r * 255, g * 255, b * 255};
}

// ---------------------------------------------------------------- pixeles
uint32_t* fb;

// Mezcla en punto fijo (alpha 0..256): el A9 del Brain agradece no convertir floats por canal
inline void blend(int x, int y, const C& c, float a) {
    if ((unsigned)x >= (unsigned)W || (unsigned)y >= (unsigned)H) return;
    int ia = int(a * 256);
    if (ia <= 0) return;
    if (ia > 256) ia = 256;
    uint32_t& d = fb[y * W + x];
    int r = (d >> 16) & 255, g = (d >> 8) & 255, b = d & 255;
    r += ((int(c.r) - r) * ia) >> 8; g += ((int(c.g) - g) * ia) >> 8; b += ((int(c.b) - b) * ia) >> 8;
    d = (uint32_t(r) << 16) | (uint32_t(g) << 8) | uint32_t(b);
}
inline void add(int x, int y, const C& c, float a) {
    if ((unsigned)x >= (unsigned)W || (unsigned)y >= (unsigned)H) return;
    int ia = int(a * 256);
    if (ia <= 0) return;
    uint32_t& d = fb[y * W + x];
    int r = ((d >> 16) & 255) + ((int(c.r) * ia) >> 8), g = ((d >> 8) & 255) + ((int(c.g) * ia) >> 8), b = (d & 255) + ((int(c.b) * ia) >> 8);
    d = (uint32_t(r > 255 ? 255 : r) << 16) | (uint32_t(g > 255 ? 255 : g) << 8) | uint32_t(b > 255 ? 255 : b);
}
inline void put(int x, int y, const C& c, float a, bool additive) { additive ? add(x, y, c, a) : blend(x, y, c, a); }

// Disco suave. ring>0 le da el borde brillante tipico del bokeh
void disc(float cx, float cy, float r, const C& c, float a, bool additive, float soft = 1.f, float ring = 0.f) {
    int x0 = int(cx - r - 1), x1 = int(cx + r + 2), y0 = int(cy - r - 1), y1 = int(cy + r + 2);
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > W) x1 = W; if (y1 > H) y1 = H;
    float r2 = r * r, ir2 = 1 / r2, isoft = 1 / (2 * r * soft);  // (r^2-d^2)/2r ~ r-d cerca del borde: sin sqrt
    for (int y = y0; y < y1; y++) {
        float dy = y + 0.5f - cy;
        for (int x = x0; x < x1; x++) {
            float dx = x + 0.5f - cx, d2 = dx * dx + dy * dy;
            if (d2 >= r2) continue;
            float cov = clamp01((r2 - d2) * isoft);
            put(x, y, c, a * cov * (1 - ring + ring * d2 * ir2), additive);
        }
    }
}
// Corazon implicito (u^2+v^2-1)^3 - u^2 v^3 <= 0, con 2x2 supersampling
void heart(float cx, float cy, float size, const C& c, float a, bool additive) {
    if (a <= 0.004f) return;
    int x0 = int(cx - size * 1.25f), x1 = int(cx + size * 1.25f) + 1, y0 = int(cy - size * 1.35f), y1 = int(cy + size * 1.2f) + 1;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > W) x1 = W;
    if (y1 > H) y1 = H;
    float inv = 1 / size;
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
        float cov = 0;
        for (int s = 0; s < 4; s++) {
            float u = (x + 0.25f + 0.5f * (s & 1) - cx) * inv, v = -(y + 0.25f + 0.5f * (s >> 1) - cy) * inv + 0.1f;
            float q = u * u + v * v - 1;
            if (q * q * q - u * u * v * v * v <= 0) cov += 0.25f;
        }
        if (cov > 0) put(x, y, c, a * cov, additive);
    }
}
// Contorno de corazon por la curva parametrica clasica (16 sin^3 t, 13cos t - 5cos 2t - ...)
void heartOutline(float cx, float cy, float size, const C& c, float a) {
    if (a <= 0.004f) return;
    float k = size / 16;
    int steps = int(size * 7);
    for (int i = 0; i < steps; i++) {
        float t = i * 6.2832f / steps, s = std::sin(t);
        float x = cx + 16 * s * s * s * k, y = cy - (13 * std::cos(t) - 5 * std::cos(2 * t) - 2 * std::cos(3 * t) - std::cos(4 * t)) * k;
        int ix = int(x), iy = int(y);
        add(ix, iy, c, a); add(ix + 1, iy, c, a * 0.35f); add(ix, iy + 1, c, a * 0.35f);
    }
}
// Elipse rotada (petalo)
void petal(float cx, float cy, float rx, float ry, float ang, const C& c, float a) {
    float R = rx > ry ? rx : ry, cs = std::cos(ang), sn = std::sin(ang);
    int x0 = int(cx - R - 1), x1 = int(cx + R + 2), y0 = int(cy - R - 1), y1 = int(cy + R + 2);
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
        float dx = x + 0.5f - cx, dy = y + 0.5f - cy, u = (dx * cs + dy * sn) / rx, v = (-dx * sn + dy * cs) / ry;
        float d = std::sqrt(u * u + v * v);
        if (d < 1) blend(x, y, c, a * clamp01((1 - d) * ry));
    }
}

// Mapa alpha escalado (glifo o su glow) centrado en cx,cy, muestreo bilineal (2x2 si se reduce mucho)
inline float sampleMap(const uint8_t* src, int w, int h, float u, float v) {
    int iu = int(std::floor(u)), iv = int(std::floor(v));
    float fu = u - iu, fv = v - iv;
    auto at = [&](int x, int y) -> float { return ((unsigned)x < (unsigned)w && (unsigned)y < (unsigned)h) ? src[y * w + x] : 0.f; };
    return ((at(iu, iv) * (1 - fu) + at(iu + 1, iv) * fu) * (1 - fv) + (at(iu, iv + 1) * (1 - fu) + at(iu + 1, iv + 1) * fu) * fv) * (1 / 255.f);
}
// Si shadow>0, cada pixel primero se oscurece (sombra) y luego se le suma c: halo+glow en una sola pasada
void drawMap(const uint8_t* src, int sw, int sh, float cx, float cy, float s, const C& c, float a, bool additive, float shadow = 0) {
    if ((a <= 0.004f && shadow <= 0.004f) || sw == 0) return;
    float hw = sw * s * 0.5f, hh = sh * s * 0.5f, inv = 1 / s, q = 0.25f * inv;
    int x0 = int(std::floor(cx - hw)), x1 = int(std::ceil(cx + hw)), y0 = int(std::floor(cy - hh)), y1 = int(std::ceil(cy + hh));
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > W) x1 = W; if (y1 > H) y1 = H;
    for (int y = y0; y < y1; y++) {
        float v = (y + 0.5f - (cy - hh)) * inv - 0.5f;
        for (int x = x0; x < x1; x++) {
            float u = (x + 0.5f - (cx - hw)) * inv - 0.5f;
            float val = s < 0.6f ? 0.25f * (sampleMap(src, sw, sh, u - q, v - q) + sampleMap(src, sw, sh, u + q, v - q) +
                                            sampleMap(src, sw, sh, u - q, v + q) + sampleMap(src, sw, sh, u + q, v + q))
                                 : sampleMap(src, sw, sh, u, v);
            if (val <= 0.004f) continue;
            if (shadow > 0) blend(x, y, BLACK, val * shadow);
            put(x, y, c, val * a, additive);
        }
    }
}

// ---------------------------------------------------------------- escenas (mood)
struct Mood {
    C top, bot, glow, accent, bokehC;
    float glowI, stars, sea, rainbow, petals, rain, hearts, bokeh, eclipse;
};
constexpr int MOOD_N = sizeof(Mood) / sizeof(float);
Mood mk(uint32_t top, uint32_t bot, uint32_t glow, float glowI, uint32_t accent, uint32_t bokehC, float bokeh,
        float stars, float sea, float rainbow, float petals, float rain, float hearts, float eclipse) {
    return {hex(top), hex(bot), hex(glow), hex(accent), hex(bokehC), glowI, stars, sea, rainbow, petals, rain, hearts, bokeh, eclipse};
}
struct Key { float t, dur; Mood m; };
//                     top       bot       glow      glowI accent    bokehC    bokeh stars sea  rainb petal rain heart eclip
const Key KEYS[] = {
    {0.0f, 1.0f,  mk(0x04050d, 0x111633, 0x2a3a7a, .50f, 0xffd9a0, 0x6a7cff, .25f, 1.0f, 0, 0, 0, 0, 0, 0)},        // intro: noche
    {17.0f, 1.2f, mk(0x05061a, 0x161c44, 0x3a4c9a, .60f, 0xffe6c0, 0x8a9cff, .30f, 1.0f, 0, 0, 0, 0, 0, 0)},        // infinito...
    {19.7f, 1.5f, mk(0x020208, 0x0a0c1c, 0x1a2244, .25f, 0xe0e6ff, 0x6a7cff, .10f, .04f, 0, 0, 0, 0, 0, 0)},        // ...sin estrellas
    {21.3f, 1.2f, mk(0x02101f, 0x0b3d5c, 0x1f7fa8, .60f, 0xaef0ff, 0x60c8ff, .20f, .04f, 1, 0, 0, 0, 0, 0)},        // el ancho mar
    {24.0f, 1.3f, mk(0x020c18, 0x082a40, 0x165a7a, .35f, 0xaef0ff, 0x60c8ff, .10f, .04f, .4f, 0, 0, 0, 0, 0)},      // pierde su inmensidad
    {25.4f, 1.2f, mk(0x000000, 0x0c0612, 0x2a1438, .30f, 0xe6d2ff, 0x9a6cff, .30f, 0, 0, 0, 0, 0, 0, 1)},           // el negro de tus ojos
    {29.5f, 1.2f, mk(0x2a0e05, 0x8a441c, 0xffa860, .55f, 0xffe0b8, 0xffb070, .90f, 0, 0, 0, 0, 0, 0, 0)},           // canela de tu piel
    {33.7f, 1.2f, mk(0x0e1a3a, 0x6a4a6a, 0xffd0b0, .35f, 0xfff4e8, 0xffffff, .15f, .3f, 0, 1, 0, 0, 0, 0)},           // arcoiris
    {36.5f, 1.2f, mk(0x1c1e24, 0x4a4648, 0x8a8a90, .20f, 0xe8e8e8, 0xd0d0d0, .10f, 0, 0, .15f, 0, 0, 0, 0)},        // ...pierde su belleza
    {37.8f, 1.2f, mk(0x2a0c26, 0xa85478, 0xffa0c8, .45f, 0xffd6e6, 0xff9ec4, .30f, 0, 0, 0, 1, 0, 0, 0)},           // las flores
    {40.3f, 1.2f, mk(0x251a24, 0x8a7280, 0xc0a0b0, .30f, 0xffe6ee, 0xd0b0c0, .15f, 0, 0, 0, .5f, 0, 0, 0)},         // ...su color
    {41.6f, 1.2f, mk(0x070b14, 0x23324a, 0x5a7aa8, .35f, 0xc8daf0, 0x7aa0d0, .15f, 0, 0, 0, 0, 1, 0, 0)},           // tristeza (lluvia)
    {45.9f, 1.5f, mk(0x040306, 0x2a0c18, 0xa02040, .35f, 0xffb0c0, 0xff5070, .20f, 0, 0, 0, 0, .25f, .2f, 0)},      // sin tu amor
    {49.2f, 0.9f, mk(0x1e020d, 0x7a1030, 0xff3c6e, .45f, 0xffd0dc, 0xff5a86, .80f, 0, 0, 0, 0, 0, 1, 0)},           // CORO 1
    {57.5f, 1.5f, mk(0x28031a, 0x921c40, 0xff4a7a, .50f, 0xffd8e2, 0xff6a92, .90f, 0, 0, 0, 0, 0, 1, 0)},
    {65.3f, 0.9f, mk(0x200604, 0x8e3418, 0xffa040, .45f, 0xfff0d0, 0xffc070, 1.0f, .7f, 0, .3f, .35f, 0, 1, 0)},    // CORO 2: todo regresa
    {73.6f, 1.5f, mk(0x2a0418, 0xa02048, 0xff6090, .50f, 0xffe0e8, 0xff7aa0, 1.0f, .7f, 0, 0, .5f, 0, 1, 0)},
    {82.8f, 2.5f, mk(0x05030a, 0x1c0a1a, 0x8a2a50, .50f, 0xffd9a0, 0xff7aa0, .30f, 1.0f, 0, 0, 0, 0, .25f, 0)},     // final
};
constexpr int NK = sizeof(KEYS) / sizeof(Key);

Mood moodAt(float t) {
    int k = 0;
    while (k + 1 < NK && KEYS[k + 1].t <= t) k++;
    if (k == 0) return KEYS[0].m;
    float f = smooth((t - KEYS[k].t) / KEYS[k].dur);
    Mood out;
    const float *a = (const float*)&KEYS[k - 1].m, *b = (const float*)&KEYS[k].m;
    float* o = (float*)&out;
    for (int i = 0; i < MOOD_N; i++) o[i] = a[i] + (b[i] - a[i]) * f;
    return out;
}

// ---------------------------------------------------------------- texto: layout
struct LineDef { float t0, t1; const char* s; int kind; };  // kind 0 verso, 1 coro, 2 titulo, 3 hint
const LineDef LINES[] = {
    {1.2f, 15.8f, "Me importas tú", 2},
    {17.29f, 21.62f, "Que se quede el infinito sin estrellas", 0},
    {21.62f, 25.64f, "O que pierda el ancho mar su inmensidad", 0},
    {25.64f, 29.78f, "Pero el negro de tus ojos que no muera", 0},
    {29.78f, 33.95f, "Y el canela de tu piel se quede igual", 0},
    {33.95f, 38.03f, "Si perdiera el arcoíris su belleza", 0},
    {38.03f, 41.83f, "Y las flores su perfume y su color", 0},
    {41.83f, 46.18f, "No sería tan inmensa mi tristeza", 0},
    {46.18f, 49.45f, "Como aquella de quedarme sin tu amor", 0},
    {49.45f, 53.65f, "Me importas tú, y tú, y tú", 1},
    {53.65f, 57.67f, "Y solamente tú, y tú, y tú", 1},
    {57.67f, 61.92f, "Me importas tú, y tú, y tú", 1},
    {61.92f, 65.51f, "Y nadie más que tú", 1},
    {65.51f, 70.01f, "Me importas tú, y tú, y tú", 1},
    {70.01f, 73.84f, "Y solamente tú, y tú, y tú", 1},
    {73.84f, 78.36f, "Me importas tú, y tú, y tú", 1},
    {78.36f, 82.6f, "Y nadie más que tú", 1},
    {83.4f, 90.2f, "Me importas tú", 2},
};
constexpr int NL = sizeof(LINES) / sizeof(LineDef);

struct GI { int g; float cx, cy, s; int word, idx, inWord; };  // glifo colocado (centro de su caja)
struct Word { float t; bool special; };
struct Layout { float t0, t1; int kind; float baseY; std::vector<GI> gl; std::vector<Word> words; };
struct Ev { float t, x, y; };  // cada "tu" del coro: onda + chispas + corazon

std::vector<Layout> layouts;
Layout hint;
std::vector<Ev> events;
std::vector<uint8_t> glowData;  // glifos difuminados (padding GP)
uint32_t glowOff[NG];
constexpr int GP = 7;
uint8_t glowTab[W * H], vigTab[W * H];

int findGlyph(uint32_t cp) {
    for (int i = 0; i < NG; i++) if (FONT_GLYPHS[i].cp == cp) return i;
    return -1;
}
uint32_t nextCp(const char*& p) {
    uint8_t c = *p++;
    if (c < 0x80) return c;
    if ((c & 0xE0) == 0xC0) return ((c & 0x1F) << 6) | (*p++ & 0x3F);
    if ((c & 0xF0) == 0xE0) { uint32_t v = (c & 0x0F) << 12; v |= (*p++ & 0x3F) << 6; return v | (*p++ & 0x3F); }
    return '?';
}

Layout buildLayout(const char* text, int kind, float t0, float t1, float centerY) {
    struct WT { std::vector<int> g; float s, w; bool special; int chars; };
    std::vector<WT> ws;
    float base = kind == 2 ? 0.95f : kind == 1 ? 0.74f : kind == 3 ? 0.3f : 0.6f;
    for (const char* p = text; *p;) {
        WT w{{}, base, 0, false, 0};
        std::vector<uint32_t> cps;
        while (*p && *p != ' ') cps.push_back(nextCp(p));
        while (*p == ' ') p++;
        size_t n = cps.size();
        while (n && (cps[n - 1] == ',' || cps[n - 1] == '.')) n--;
        w.special = kind != 0 && kind != 3 && n == 2 && cps[0] == 't' && cps[1] == 0xFA;  // "tú"
        if (w.special && kind == 1) w.s = base * 1.4f;
        for (uint32_t cp : cps) { int gi = findGlyph(cp); if (gi >= 0) w.g.push_back(gi); }
        w.chars = int(cps.size());
        ws.push_back(w);
    }
    const float space = FONT_GLYPHS[findGlyph(' ')].adv * base, maxW = 440;
    auto measure = [&]() { for (auto& w : ws) { w.w = 0; for (int g : w.g) w.w += FONT_GLYPHS[g].adv * w.s; } };
    auto rowW = [&](int a, int b) { float r = 0; for (int i = a; i < b; i++) r += ws[i].w + (i > a ? space : 0); return r; };
    measure();
    int n = int(ws.size()), split = n;  // split = primer palabra de la 2a fila
    if (rowW(0, n) > 400) {
        float best = 1e9f;
        for (int k = 1; k < n; k++) { float m = std::fmax(rowW(0, k), rowW(k, n)); if (m < best) { best = m; split = k; } }
    }
    float widest = std::fmax(rowW(0, split), split < n ? rowW(split, n) : 0);
    if (widest > maxW) { for (auto& w : ws) w.s *= maxW / widest; measure(); }

    Layout L{t0, t1, kind, 0, {}, {}};
    int rows[3] = {0, split, n}, nrows = split < n ? 2 : 1;
    float rs[2], total = 0;
    for (int r = 0; r < nrows; r++) {
        rs[r] = 0;
        for (int i = rows[r]; i < rows[r + 1]; i++) rs[r] = std::fmax(rs[r], ws[i].s);
        total += rs[r] * FONT_PX * 0.92f;
    }
    float top = centerY - total / 2;
    int idx = 0;
    for (int r = 0; r < nrows; r++) {
        float baseY = top + rs[r] * FONT_PX * 0.70f, x = 240 - rowW(rows[r], rows[r + 1]) / 2;
        L.baseY = baseY;
        for (int i = rows[r]; i < rows[r + 1]; i++) {
            int in = 0;
            for (int g : ws[i].g) {
                const GlyphDef& d = FONT_GLYPHS[g];
                float s = ws[i].s;
                if (d.w) L.gl.push_back({g, x + (d.ox + d.w * 0.5f) * s, baseY + (d.oy + d.h * 0.5f) * s, s, i, idx++, in++});
                x += d.adv * s;
            }
            x += space;
        }
        top += rs[r] * FONT_PX * 0.92f;
    }
    // tiempos de palabra: titulo escalonado fijo, letra proporcional a sus caracteres
    float sumW = 0, cum = 0;
    for (auto& w : ws) sumW += w.chars + 2;
    float win = (t1 - t0) * (kind == 1 ? 0.8f : 0.72f);
    for (auto& w : ws) {
        float t = kind == 2 ? t0 + L.words.size() * 0.55f : kind == 3 ? t0 : t0 - 0.12f + win * cum / sumW;
        cum += w.chars + 2;
        L.words.push_back({t, w.special});
    }
    if (kind == 1)
        for (size_t i = 0; i < ws.size(); i++) if (ws[i].special) {
            float sx = 0, sy = 0; int c = 0;
            for (auto& g : L.gl) if (g.word == int(i)) { sx += g.cx; sy += g.cy; c++; }
            if (c) events.push_back({L.words[i].t, sx / c, sy / c});
        }
    return L;
}

void buildGlow() {
    for (int i = 0; i < NG; i++) {
        const GlyphDef& d = FONT_GLYPHS[i];
        int w = d.w + 2 * GP, h = d.h + 2 * GP;
        glowOff[i] = uint32_t(glowData.size());
        if (!d.w) continue;
        std::vector<float> a(w * h, 0.f), b(w * h);
        for (int y = 0; y < d.h; y++) for (int x = 0; x < d.w; x++) a[(y + GP) * w + x + GP] = FONT_ATLAS[d.off + y * d.w + x];
        for (int pass = 0; pass < 3; pass++) {  // 3 box blurs ~ gaussiano
            const int R = 2;
            for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
                float s = 0; for (int k = -R; k <= R; k++) { int xx = x + k; if (xx >= 0 && xx < w) s += a[y * w + xx]; }
                b[y * w + x] = s / (2 * R + 1);
            }
            for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
                float s = 0; for (int k = -R; k <= R; k++) { int yy = y + k; if (yy >= 0 && yy < h) s += b[yy * w + x]; }
                a[y * w + x] = s / (2 * R + 1);
            }
        }
        for (float v : a) glowData.push_back(uint8_t(std::fmin(255.f, v * 1.8f)));
    }
}

// ---------------------------------------------------------------- capas de fondo
// Degradado + luz central + vineta horneada, todo en enteros (es la pasada que toca los 115k pixeles)
void background(const Mood& m, float pulse) {
    float gi = m.glowI + pulse;
    int gr = int(m.glow.r * gi), gg = int(m.glow.g * gi), gb = int(m.glow.b * gi);
    for (int y = 0; y < H; y++) {
        float f = float(y) / (H - 1);
        C row = mix(m.top, m.bot, f * f * (3 - 2 * f) * 0.7f + f * 0.3f);
        int rr = int(row.r), rg = int(row.g), rb = int(row.b);
        uint32_t* d = fb + y * W;
        const uint8_t *g = glowTab + y * W, *v = vigTab + y * W;
        for (int x = 0; x < W; x++) {
            int k = g[x], vi = v[x];
            int r = rr + ((gr * k) >> 8), gn = rg + ((gg * k) >> 8), b = rb + ((gb * k) >> 8);
            r = (r > 255 ? 255 : r) * vi >> 8; gn = (gn > 255 ? 255 : gn) * vi >> 8; b = (b > 255 ? 255 : b) * vi >> 8;
            d[x] = (uint32_t(r) << 16) | (uint32_t(gn) << 8) | uint32_t(b);
        }
    }
}

void stars(float t, float amt) {
    if (amt < 0.01f) return;
    for (int i = 0; i < 150; i++) {
        float x = rnd(i * 3 + 1) * W, y = rnd(i * 3 + 2) * H * 0.92f;
        float tw = 0.55f + 0.45f * std::sin(t * (0.8f + rnd(i + 999) * 2.5f) + rnd(i * 3 + 3) * 6.28f);
        float vis = clamp01((amt * 1.1f - rnd(i * 11 + 5)) * 8);  // se apagan una por una
        float b = tw * vis * (0.5f + 0.5f * rnd(i * 17));
        C c = mix(WHITE, hex(0xa8c0ff), rnd(i * 19));
        int ix = int(x), iy = int(y);
        add(ix, iy, c, b);
        add(ix + 1, iy, c, b * .3f); add(ix - 1, iy, c, b * .3f); add(ix, iy + 1, c, b * .3f); add(ix, iy - 1, c, b * .3f);
        if (rnd(i * 13) > 0.9f)  // estrellas grandes con destello en cruz
            for (int k = 2; k < 6; k++) {
                float a = b * 0.5f / k;
                add(ix + k, iy, c, a); add(ix - k, iy, c, a); add(ix, iy + k, c, a); add(ix, iy - k, c, a);
            }
    }
    // estrella fugaz cada 5.5 s
    int k = int(t / 5.5f);
    float lt = t - k * 5.5f;
    if (lt < 0.9f && amt > 0.5f) {
        float sx = 150 + rnd(k * 7 + 1) * 300, sy = 10 + rnd(k * 7 + 2) * 60, dx = -0.91f, dy = 0.41f;
        float px = sx + dx * lt * 380, py = sy + dy * lt * 380, a = amt * (1 - lt / 0.9f);
        for (int j = 0; j < 45; j++) add(int(px - dx * j * 1.5f), int(py - dy * j * 1.5f), WHITE, a * (1 - j / 45.f) * 0.9f);
        disc(px, py, 2.5f, WHITE, a, true);
    }
}

void rainbow(float t, float amt) {
    if (amt < 0.01f) return;
    float reveal = easeOut((t - (t >= 65.f ? 65.6f : 33.95f)) / 2.4f);  // se dibuja de izquierda a derecha
    const float cx = 240, cy = 330, rIn = 190, rOut = 262;
    static C lut[64];  // color por radio: rojo afuera -> violeta adentro
    if (lut[0].r == 0) for (int i = 0; i < 64; i++) lut[i] = hsv((1 - i / 63.f) * 0.78f, 0.75f, 1);
    for (int y = int(cy - rOut) < 0 ? 0 : int(cy - rOut); y < H; y++) {
        float dy = y + 0.5f - cy, o2 = rOut * rOut - dy * dy, i2 = rIn * rIn - dy * dy;
        if (o2 <= 0) continue;
        int xo = int(std::sqrt(o2)) + 1, xi = i2 > 0 ? int(std::sqrt(i2)) - 1 : 0;  // solo el anillo de esta fila
        for (int side = -1; side <= 1; side += 2)
            for (int k = (side > 0 && xi == 0) ? 1 : xi; k <= xo; k++) {
                int x = int(cx) + side * k;
                if ((unsigned)x >= (unsigned)W) continue;
                float dx = x + 0.5f - cx, d = std::sqrt(dx * dx + dy * dy);
                if (d < rIn || d > rOut) continue;
                float f = (d - rIn) / (rOut - rIn), edge = clamp01((fastAtan2(-dy, dx) - PI * (1 - reveal)) * 6);
                if (edge <= 0) continue;
                add(x, y, lut[int(f * 63)], amt * 0.3f * edge * smooth(f * 5) * smooth((1 - f) * 5));
            }
    }
}

void bokeh(float t, float amt, const C& c, float boost) {
    if (amt < 0.01f) return;
    for (int i = 0; i < 14; i++) {
        float ph = rnd(i * 5 + 3) * 6.28f;
        float x = rnd(i * 5 + 1) * W + std::sin(t * 0.13f * (1 + rnd(i)) + ph) * 40;
        float y = rnd(i * 5 + 2) * H + std::cos(t * 0.11f * (1 + rnd(i + 9)) + ph) * 25;
        float r = 14 + rnd(i * 5 + 4) * 30;
        float a = amt * boost * (0.05f + 0.07f * rnd(i * 7)) * (0.7f + 0.3f * std::sin(t * 0.9f + ph));
        disc(x, y, r, mix(c, WHITE, rnd(i * 23) * 0.3f), a, true, 2.5f, 0.5f);
    }
}

// "el negro de tus ojos": eclipse con corona que respira
// Distancia y angulo de cada pixel al centro del eclipse, precalculados: el frame solo hace lookups
constexpr int ECX = 240, ECY = 118, EXT = 136, EX0 = ECX - EXT, EW = 2 * EXT;
uint16_t eclD[EW * H];  // distancia * 8
uint8_t eclA[EW * H];   // angulo en 256 pasos
float expLut[512];      // exp(-x), x en [0,8)

void eclipse(float t, float amt, const C& acc) {
    if (amt < 0.01f) return;
    const float R = 64 + 2 * std::sin(t * 0.8f), ext = 70;
    C cor = mix(acc, WHITE, 0.4f), dark = hex(0x010003);
    float invFlame[256];  // la corona "respira" por angulo
    for (int i = 0; i < 256; i++) {
        float ang = i * 6.2832f / 256;
        invFlame[i] = 64 / (13 * (0.75f + 0.25f * std::sin(ang * 9 + t * 1.7f) * std::sin(ang * 5 - t * 1.1f)));
    }
    for (int y = 0; y < H; y++) {
        const uint16_t* dr = eclD + y * EW;
        const uint8_t* ar = eclA + y * EW;
        for (int i = 0; i < EW; i++) {
            float e = dr[i] * 0.125f - R;
            if (e > ext) continue;
            int x = EX0 + i;
            if (e < 1) blend(x, y, dark, amt * clamp01(0.5f - e));
            if (e > -2) {
                int k = int((e > 0 ? e : 0) * invFlame[ar[i]]);
                float g = (k < 512 ? expLut[k] : 0) * 0.55f + (e < 4 ? expLut[int(e * e / 3 * 64)] * 0.6f : 0);
                add(x, y, cor, amt * g);
            }
        }
    }
}

void sea(float t, float amt) {
    if (amt < 0.01f) return;
    const C deep = hex(0x021a2e), mid = hex(0x0b5a7a), light = hex(0x9fe8ff);
    float base = H - amt * 80;
    for (int k = 0; k < 3; k++) {
        C col = mix(mid, deep, k / 2.f);
        float a = (0.55f + 0.15f * k) * clamp01(amt * 2), sp = 0.9f + k * 0.5f, amp = 5.f - k;
        for (int x = 0; x < W; x++) {
            float yw = base + k * 14 + amp * std::sin(x * 0.018f + t * sp + k * 2) + 2.5f * std::sin(x * 0.047f - t * 1.7f * sp + k);
            int y0 = int(std::ceil(yw));
            blend(x, y0 - 1, col, a * (y0 - yw));
            for (int y = y0 < 0 ? 0 : y0; y < H; y++) blend(x, y, col, a);
            add(x, y0, light, 0.3f * amt);
            if (rnd(x * 31 + k * 7 + uint32_t(t * 6) * 977) > 0.985f) add(x, y0 + 4 + int(rnd(x + k) * 20), light, 0.7f * amt);
        }
    }
}

void rain(float t, float amt) {
    if (amt < 0.01f) return;
    const C c = hex(0xb8cce8);
    for (int i = 0; i < 110; i++) {
        float y = wrap(rnd(i * 3 + 1) * (H + 40) + t * (380 + rnd(i * 3 + 2) * 200), H + 40) - 20;
        float x = wrap(rnd(i * 3 + 3) * W + y * 0.18f, W), len = 10 + rnd(i) * 8;
        for (int j = 0; j < int(len); j++) add(int(x - j * 0.18f), int(y - j), c, 0.3f * amt * (1 - j / len));
    }
}

void petals(float t, float amt) {
    if (amt < 0.01f) return;
    for (int i = 0; i < 34; i++) {
        float y = wrap(rnd(i * 4 + 1) * (H + 40) + t * (25 + rnd(i * 4 + 2) * 35), H + 40) - 20;
        float x = wrap(rnd(i * 4 + 3) * (W + 40) + std::sin(t * 0.9f + i) * 30 - t * 12, W + 40) - 20;
        float rx = 6 * (0.7f + 0.6f * rnd(i * 4 + 4)), ry = rx * 0.45f * (0.4f + 0.6f * std::fabs(std::cos(t * 1.7f + i)));
        petal(x, y, rx, ry + 0.6f, t * (1 + rnd(i)) * 2 + i, mix(hex(0xffc0d8), hex(0xff6f9f), rnd(i * 9)), 0.85f * amt);
    }
}

void hearts(float t, float amt, const C& acc) {
    if (amt < 0.01f) return;
    C c = mix(acc, hex(0xff4d7a), 0.55f);
    for (int i = 0; i < 16; i++) {
        float y = H + 20 - wrap(rnd(i * 4 + 1) * (H + 60) + t * (18 + rnd(i * 4 + 2) * 24), H + 60);
        float x = rnd(i * 4 + 3) * W + std::sin(t * 0.8f + i * 1.3f) * 18, sz = 4 + rnd(i * 4 + 4) * 8;
        heart(x, y, sz, c, amt * (0.3f + 0.4f * rnd(i * 7)) * smooth(y / 70), false);
    }
}

// Cada "tu": onda expansiva, chispas, corazon que late. Devuelve el pulso global para flash/glow.
float chorusEvents(float t, const C& acc, bool draw) {
    float pulse = 0;
    C gold = mix(acc, hex(0xffd27a), 0.5f);
    for (size_t e = 0; e < events.size(); e++) {
        float p = t - events[e].t;
        if (p < 0 || p > 1.6f) continue;
        pulse += std::exp(-p * 4) * 0.35f;
        if (!draw) continue;
        float x = events[e].x, y = events[e].y;
        // corazon contorno que se expande
        heartOutline(x, y + 4, 20 + easeOut(p / 1.2f) * 34, gold, 0.8f * (1 - smooth(p / 1.2f)));
        // anillo
        float r = 8 + easeOut(p / 1.1f) * 130, ra = 0.7f * (1 - clamp01(p / 1.1f));
        if (ra > 0.01f) {
            int steps = int(r * 6.3f);
            for (int s = 0; s < steps; s++) {
                float a = s * 6.2832f / steps, cx = x + std::cos(a) * r, cy = y + std::sin(a) * r * 0.85f;
                add(int(cx), int(cy), gold, ra); add(int(cx) + 1, int(cy), gold, ra * 0.4f); add(int(cx), int(cy) + 1, gold, ra * 0.4f);
            }
        }
        // chispas con arrastre
        for (int i = 0; i < 28; i++) {
            uint32_t sd = uint32_t(e * 97 + i);
            float a = i * 6.2832f / 28 + rnd(sd) * 0.4f, sp = 60 + rnd(sd + 5) * 120, life = 0.8f + rnd(sd + 9) * 0.7f;
            if (p > life) continue;
            float dist = sp * (1 - std::exp(-3 * p)) / 3, fade = 1 - p / life;
            float px = x + std::cos(a) * dist, py = y + std::sin(a) * dist + 18 * p * p;
            add(int(px), int(py), WHITE, fade);
            disc(px, py, 2.2f, gold, fade * 0.6f, true, 1.5f);
        }
    }
    return pulse;
}

// ---------------------------------------------------------------- texto: dibujo
void drawLayout(const Layout& L, float t, const Mood& m, float alphaMul) {
    if (t < L.t0 - 0.6f || t > L.t1 + 0.3f) return;
    const bool title = L.kind == 2;
    float life = clamp01((t - L.t0) / (L.t1 - L.t0)), spread = 1 + 0.035f * life, bob = std::sin(t * 1.3f) * 1.2f;
    float exitStart = L.t1 - (title ? 1.2f : 0.55f);
    C txt = mix(WHITE, m.accent, 0.2f), hot = mix(m.accent, hex(0xffd88a), 0.35f);

    // titulo: linea que se dibuja desde el centro
    if (title) {
        float grow = easeOut((t - (L.t0 + 1.4f)) / 1.6f) * 120, fa = alphaMul * (1 - smooth((t - exitStart) / 1.0f));
        int y = int(L.baseY + 16);
        for (int x = int(240 - grow); x <= int(240 + grow); x++) {
            float f = std::pow(1 - std::fabs(x - 240.f) / (grow + 1), 0.7f) * fa;
            add(x, y, m.accent, f * 0.9f); add(x, y - 1, m.accent, f * 0.25f); add(x, y + 1, m.accent, f * 0.25f);
        }
        if (grow > 1) { disc(240 - grow, y + 0.5f, 3.5f, m.accent, 0.6f * fa, true, 3); disc(240 + grow, y + 0.5f, 3.5f, m.accent, 0.6f * fa, true, 3); }
    }

    for (const GI& g : L.gl) {
        const Word& w = L.words[g.word];
        float tw = w.t + g.inWord * (title ? 0.07f : 0.035f);
        float p = (t - tw) / (title ? 1.2f : w.special ? 0.7f : 0.55f);
        if (p <= 0) continue;
        float e = easeOut(p), a = smooth(p * 1.6f) * alphaMul;
        float dx = (g.cx - 240) * (spread - 1), dy = bob, m2 = 1;
        if (w.special && L.kind == 1) m2 = 1 + (1 - easeBack(p)) * 1.3f;  // golpe de escala
        else dy += (1 - e) * (title ? 22 : 14);
        // salida: las letras se elevan y se dispersan
        float pe = (t - (exitStart + g.idx * 0.018f)) / 0.55f;
        if (pe > 0) {
            float ee = smooth(pe);
            dy -= ee * 22; dx += (rnd(g.idx * 7 + uint32_t(L.t0 * 100)) - 0.5f) * ee * 30;
            a *= 1 - ee; m2 *= 1 + ee * 0.25f;
        }
        if (a <= 0.01f) continue;

        bool current = t >= w.t && (size_t(g.word) + 1 >= L.words.size() || t < L.words[g.word + 1].t);
        float flash = p < 1 ? std::sin(PI * clamp01(p)) : 0;
        float glowA = a * (0.3f + 0.8f * flash + (current ? 0.25f : 0) + (w.special ? 0.5f + 0.2f * std::sin(t * 6) : 0));
        const GlyphDef& d = FONT_GLYPHS[g.g];
        float s = g.s * m2, x = g.cx + dx, y = g.cy + dy;
        const uint8_t* gm = glowData.data() + glowOff[g.g];
        drawMap(gm, d.w + 2 * GP, d.h + 2 * GP, x, y, s, w.special ? hot : m.accent, glowA * 0.6f, true, a * 0.4f);  // sombra + glow
        drawMap(FONT_ATLAS + d.off, d.w, d.h, x, y, s, w.special ? mix(hot, WHITE, 0.45f) : txt, a, false);
    }
}

// Fundido a negro; solo corre en los primeros/ultimos segundos
void fadeOut(float fade) {
    if (fade >= 0.999f) return;
    int f = int(fade * 256);
    for (int i = 0; i < W * H; i++) {
        uint32_t d = fb[i];
        fb[i] = ((((d >> 16) & 255) * f >> 8) << 16) | ((((d >> 8) & 255) * f >> 8) << 8) | ((d & 255) * f >> 8);
    }
}

}  // namespace

void init() {
    if (!layouts.empty()) return;
    buildGlow();
    for (int i = 0; i < NL; i++) layouts.push_back(buildLayout(LINES[i].s, LINES[i].kind, LINES[i].t0, LINES[i].t1, LINES[i].kind == 2 ? 112 : 118));
    hint = buildLayout("toca la pantalla para empezar", 3, 0, 1e9f, 212);
    for (int i = 0; i < 512; i++) expLut[i] = std::exp(-i / 64.f);
    for (int y = 0; y < H; y++) for (int i = 0; i < EW; i++) {
        float dx = EX0 + i + 0.5f - ECX, dy = y + 0.5f - ECY, a = std::atan2(dy, dx);
        eclD[y * EW + i] = uint16_t(std::sqrt(dx * dx + dy * dy) * 8);
        eclA[y * EW + i] = uint8_t(int((a < 0 ? a + 6.2832f : a) * 256 / 6.2832f) & 255);
    }
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        float dx = (x - 240) / 170.f, dy = (y - 118) / 105.f, r2 = dx * dx + dy * dy;
        glowTab[y * W + x] = uint8_t(255 * std::exp(-r2 * 0.5f));
        float vx = (x - 240) / 240.f, vy = (y - 120) / 120.f;
        vigTab[y * W + x] = uint8_t(255 * (1 - 0.55f * smooth((vx * vx + vy * vy - 0.35f) / 1.3f)));
    }
}

void render(uint32_t* out, float t) {
    fb = out;
    Mood m = moodAt(t);
    float pulse = chorusEvents(t, m.accent, false);
    background(m, pulse * 0.6f);
    stars(t, m.stars);
    rainbow(t, m.rainbow);
    bokeh(t, m.bokeh, m.bokehC, 1 + pulse * 2);
    eclipse(t, m.eclipse, m.accent);
    sea(t, m.sea);
    rain(t, m.rain);
    petals(t, m.petals);
    hearts(t, m.hearts, m.accent);
    chorusEvents(t, m.accent, true);
    for (const Layout& L : layouts) drawLayout(L, t, m, 1);
    fadeOut(smooth(t / 1.5f) * (1 - smooth((t - 89.5f) / 2.5f)));
}

void renderIdle(uint32_t* out, float clock) {
    fb = out;
    const Mood& m = KEYS[0].m;
    background(m, 0.1f * std::sin(clock * 0.7f));
    stars(clock, 1);
    bokeh(clock, m.bokeh, m.bokehC, 1);
    drawLayout(layouts[0], 1.2f + (clock < 5 ? clock : 5), m, 1);
    drawLayout(hint, 1, m, smooth((clock - 2.5f) / 1.5f) * (0.5f + 0.35f * std::sin(clock * 2.5f)));
    fadeOut(smooth(clock / 1.2f));
}

}  // namespace lyrics
