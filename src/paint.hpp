// A small software painter: shapes by distance, so every edge is smooth at any size. The same code draws in the game and in the previews.
#pragma once
#include "stb_truetype.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
namespace paint {
constexpr float kPi = 3.14159265f;
struct V { float x, y; };
struct Col { float r, g, b, a = 1; };
inline Col hex(uint32_t c, float a = 1) { return {float(c >> 16 & 255) / 255, float(c >> 8 & 255) / 255, float(c & 255) / 255, a}; }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline Col mix(Col a, Col b, float t) { return {mix(a.r, b.r, t), mix(a.g, b.g, t), mix(a.b, b.b, t), mix(a.a, b.a, t)}; }
inline Col fade(Col c, float a) { return c.a *= a, c; }
inline float sat(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
inline V at(V c, float deg, float r) { return {c.x + r * std::cos(deg * kPi / 180), c.y + r * std::sin(deg * kPi / 180)}; }  // 0: right, 90: down

struct Font {
    std::vector<uint8_t> data;
    stbtt_fontinfo info{};
    float heavier = 0;  // a hairline font is written twice, this far apart, so that it can be read
    bool load(std::vector<uint8_t> d) { return data = std::move(d), stbtt_InitFont(&info, data.data(), stbtt_GetFontOffsetForIndex(data.data(), 0)); }
};
enum Align { L, M, R };

struct Canvas {
    int w, h;
    float s;               // pixels for one unit of the design
    std::vector<float> px; // premultiplied
    std::vector<float> em; // what shines, for the glow
    float shine = 0;       // how much of what is drawn now shines
    float ox;              // room added at the left: the design still starts at 0
    Canvas(float dw, float dh, float scale, float extra = 0) : w(int((dw + extra) * scale + .5f)), h(int(dh * scale + .5f)), s(scale), px(size_t(w * h * 4)), em(size_t(w * h * 3)), ox(extra) {}
    void dot(int x, int y, Col c, float cover) {
        const float a = c.a * cover;
        if (a <= 0) return;
        float* p = &px[size_t(y * w + x) * 4];
        p[0] = c.r * a + p[0] * (1 - a), p[1] = c.g * a + p[1] * (1 - a), p[2] = c.b * a + p[2] * (1 - a), p[3] = a + p[3] * (1 - a);
        float* e = &em[size_t(y * w + x) * 3];
        e[0] = c.r * a * shine + e[0] * (1 - a), e[1] = c.g * a * shine + e[1] * (1 - a), e[2] = c.b * a * shine + e[2] * (1 - a);
    }
    // dist: units outside the shape (negative inside). tint: its colour there.
    template <class D, class T> void shape(float x0, float y0, float x1, float y1, float soft, D dist, T tint) {
        const int ax = std::max(0, int((x0 + ox - soft) * s) - 1), ay = std::max(0, int((y0 - soft) * s) - 1), bx = std::min(w, int((x1 + ox + soft) * s) + 2), by = std::min(h, int((y1 + soft) * s) + 2);
        const float edge = soft > 0 ? soft : 0;
        for (int y = ay; y < by; ++y)
            for (int x = ax; x < bx; ++x) {
                const V p{(float(x) + .5f) / s - ox, (float(y) + .5f) / s};
                const float d = dist(p);
                const float cover = edge > 0 ? (d >= edge ? 0 : d <= -edge ? 1 : [&] { const float t = .5f - d / edge / 2; return t * t * (3 - 2 * t); }()) : sat(.5f - d * s);
                if (cover > 0) dot(x, y, tint(p), cover);
            }
    }
    void disc(V c, float r, Col a, Col b, float soft = 0) {  // a in the middle, b at the rim
        shape(c.x - r, c.y - r, c.x + r, c.y + r, soft, [=](V p) { return std::hypot(p.x - c.x, p.y - c.y) - r; }, [=](V p) { const float t = std::hypot(p.x - c.x, p.y - c.y) / r; return mix(a, b, sat(t * t)); });
    }
    void disc(V c, float r, Col a) { disc(c, r, a, a); }
    // A ring lit from above, as chrome is.
    void ring(V c, float r, float width, Col top, Col bottom, float soft = 0) {
        shape(c.x - r - width, c.y - r - width, c.x + r + width, c.y + r + width, soft, [=](V p) { return std::fabs(std::hypot(p.x - c.x, p.y - c.y) - r) - width / 2; },
              [=](V p) { return mix(top, bottom, sat((p.y - c.y + r) / (2 * r))); });
    }
    // Part of a ring from a0 to a1 degrees, clockwise, with its colours along the way.
    void arc(V c, float r, float width, float a0, float a1, Col from, Col to, bool round = false, float soft = 0) {
        if (a1 <= a0) return;
        const float half = (a1 - a0) / 2, middle = a0 + half;
        const V e0 = at(c, a0, r), e1 = at(c, a1, r);
        shape(c.x - r - width, c.y - r - width, c.x + r + width, c.y + r + width, soft,
              [=](V p) {
                  const float q = std::hypot(p.x - c.x, p.y - c.y);
                  float off = std::atan2(p.y - c.y, p.x - c.x) * 180 / kPi - middle;
                  off -= 360 * std::round(off / 360);
                  const float band = std::fabs(q - r) - width / 2, past = (std::fabs(off) - half) * kPi / 180 * q;
                  if (past <= 0) return round ? band : std::max(band, past);
                  if (round) return std::min(std::hypot(p.x - e0.x, p.y - e0.y), std::hypot(p.x - e1.x, p.y - e1.y)) - width / 2;
                  return std::max(band, past);
              },
              [=](V p) {
                  float off = std::atan2(p.y - c.y, p.x - c.x) * 180 / kPi - middle;
                  off -= 360 * std::round(off / 360);
                  return mix(from, to, sat((off + half) / (2 * half)));
              });
    }
    void line(V a, V b, float width, Col c, float soft = 0, float width_b = -1) {  // width_b: another width at its end
        const float wb = width_b < 0 ? width : width_b, m = std::max(width, wb), dx = b.x - a.x, dy = b.y - a.y, l2 = std::max(1e-6f, dx * dx + dy * dy);
        shape(std::min(a.x, b.x) - m, std::min(a.y, b.y) - m, std::max(a.x, b.x) + m, std::max(a.y, b.y) + m, soft,
              [=](V p) { const float t = sat(((p.x - a.x) * dx + (p.y - a.y) * dy) / l2); return std::hypot(p.x - a.x - dx * t, p.y - a.y - dy * t) - mix(width, wb, t) / 2; }, [=](V) { return c; });
    }
    void box(float x, float y, float bw, float bh, float r, Col top, Col bottom, float soft = 0) {
        const float cx = x + bw / 2, cy = y + bh / 2;
        shape(x, y, x + bw, y + bh, soft,
              [=](V p) { const float qx = std::fabs(p.x - cx) - bw / 2 + r, qy = std::fabs(p.y - cy) - bh / 2 + r; return std::hypot(std::max(qx, 0.f), std::max(qy, 0.f)) + std::min(std::max(qx, qy), 0.f) - r; },
              [=](V p) { return mix(top, bottom, sat((p.y - y) / bh)); });
    }
    void box(float x, float y, float bw, float bh, float r, Col c) { box(x, y, bw, bh, r, c, c); }
    void frame(float x, float y, float bw, float bh, float r, float width, Col top, Col bottom) {
        const float cx = x + bw / 2, cy = y + bh / 2;
        shape(x - width, y - width, x + bw + width, y + bh + width, 0,
              [=](V p) { const float qx = std::fabs(p.x - cx) - bw / 2 + r, qy = std::fabs(p.y - cy) - bh / 2 + r; return std::fabs(std::hypot(std::max(qx, 0.f), std::max(qy, 0.f)) + std::min(std::max(qx, qy), 0.f) - r) - width / 2; },
              [=](V p) { return mix(top, bottom, sat((p.y - y) / bh)); });
    }
    void poly(const std::vector<V>& v, Col top, Col bottom, float soft = 0) {
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
        for (const V& p : v) x0 = std::min(x0, p.x), y0 = std::min(y0, p.y), x1 = std::max(x1, p.x), y1 = std::max(y1, p.y);
        shape(x0, y0, x1, y1, soft,
              [&](V p) {
                  float d = 1e9f; bool in = false;
                  for (size_t i = 0, j = v.size() - 1; i < v.size(); j = i++) {
                      const V a = v[i], b = v[j]; const float ex = b.x - a.x, ey = b.y - a.y, t = sat(((p.x - a.x) * ex + (p.y - a.y) * ey) / std::max(1e-6f, ex * ex + ey * ey));
                      d = std::min(d, std::hypot(p.x - a.x - ex * t, p.y - a.y - ey * t));
                      if ((a.y > p.y) != (b.y > p.y) && p.x < (b.x - a.x) * (p.y - a.y) / (b.y - a.y) + a.x) in = !in;
                  }
                  return in ? -d : d;
              },
              [=](V p) { return mix(top, bottom, sat((p.y - y0) / std::max(1e-3f, y1 - y0))); });
    }
    float wide(const Font& f, const std::string& t, float size, float gap = 0) const {
        const float k = stbtt_ScaleForMappingEmToPixels(&f.info, size);
        float x = 0;
        for (size_t i = 0; i < t.size(); ++i) { int adv, lsb; stbtt_GetCodepointHMetrics(&f.info, uint8_t(t[i]), &adv, &lsb); x += float(adv) * k + gap; if (i + 1 < t.size()) x += float(stbtt_GetCodepointKernAdvance(&f.info, uint8_t(t[i]), uint8_t(t[i + 1]))) * k; }
        return x - (t.empty() ? 0 : gap);
    }
    // y: the middle of the capitals and digits. slant leans it like an italic.
    void text(const Font& f, float x, float y, float size, const std::string& t, Col c, Align al = M, float gap = 0, float slant = 0, bool again = false) {
        if (f.heavier > 0 && !again) text(f, x + f.heavier, y, size, t, c, al, gap, slant, true);
        int cx0, cy0, cx1, cy1;
        stbtt_GetCodepointBox(&f.info, 'H', &cx0, &cy0, &cx1, &cy1);
        const float k = stbtt_ScaleForMappingEmToPixels(&f.info, size * s);
        const float full = wide(f, t, size, gap), base = (y + float(cy1) * k / s / 2) * s;
        float at_x = (x + ox - (al == M ? full / 2 : al == R ? full : 0)) * s;
        for (size_t i = 0; i < t.size(); ++i) {
            const int cp = uint8_t(t[i]);
            int adv, lsb, gw, gh, ox, oy;
            stbtt_GetCodepointHMetrics(&f.info, cp, &adv, &lsb);
            const float fx = at_x - std::floor(at_x), fy = base - std::floor(base);
            if (uint8_t* g = stbtt_GetCodepointBitmapSubpixel(&f.info, k, k, fx, fy, cp, &gw, &gh, &ox, &oy)) {
                for (int j = 0; j < gh; ++j) {
                    const float lean = -slant * float(oy + j);
                    const int li = int(std::floor(lean)); const float lf = lean - float(li);
                    const int py = int(std::floor(base)) + oy + j;
                    if (py < 0 || py >= h) continue;
                    for (int q = 0; q <= gw; ++q) {
                        const float cover = (q < gw ? float(g[j * gw + q]) * (1 - lf) : 0) + (q > 0 ? float(g[j * gw + q - 1]) * lf : 0);
                        const int pxx = int(std::floor(at_x)) + ox + q + li;
                        if (cover > 0 && pxx >= 0 && pxx < w) dot(pxx, py, c, cover / 255);
                    }
                }
                stbtt_FreeBitmap(g, nullptr);
            }
            at_x += float(adv) * k + gap * s;
            if (i + 1 < t.size()) at_x += float(stbtt_GetCodepointKernAdvance(&f.info, cp, uint8_t(t[i + 1]))) * k;
        }
    }
    // What shines lights up its surroundings; never outside the instrument. Blurred at a quarter of the size: it is soft anyway.
    void glow(float radius, float power) {
        if (power <= 0) return;
        const int q = 4, W = (w + q - 1) / q + 1, H = (h + q - 1) / q + 1;
        std::vector<float> a(size_t(W * H * 3)), b(a.size());
        bool any = false;
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { const float* e = &em[size_t(y * w + x) * 3]; if (e[0] + e[1] + e[2] > 0) { any = true; float* t = &a[size_t(y / q * W + x / q) * 3]; t[0] += e[0], t[1] += e[1], t[2] += e[2]; } }
        if (!any) return;
        for (float& v : a) v /= q * q;
        const int r = std::max(1, int(radius * s / 2 / q + .5f));
        const float k = 1 / float(2 * r + 1);
        for (int pass = 0; pass < 3; ++pass) {
            for (int y = 0; y < H; ++y) for (int c = 0; c < 3; ++c) { float sum = 0; for (int x = -r; x < W; ++x) { if (x + r < W) sum += a[size_t(y * W + x + r) * 3 + c]; if (x - r - 1 >= 0) sum -= a[size_t(y * W + x - r - 1) * 3 + c]; if (x >= 0) b[size_t(y * W + x) * 3 + c] = sum * k; } }
            for (int x = 0; x < W; ++x) for (int c = 0; c < 3; ++c) { float sum = 0; for (int y = -r; y < H; ++y) { if (y + r < H) sum += b[size_t((y + r) * W + x) * 3 + c]; if (y - r - 1 >= 0) sum -= b[size_t((y - r - 1) * W + x) * 3 + c]; if (y >= 0) a[size_t(y * W + x) * 3 + c] = sum * k; } }
        }
        for (int y = 0; y < h; ++y) {
            const float fy = std::max(0.f, (float(y) + .5f) / q - .5f); const int iy = std::min(int(fy), H - 2); const float ty = fy - float(iy);
            for (int x = 0; x < w; ++x) {
                float* p = &px[size_t(y * w + x) * 4];
                if (p[3] <= 0) continue;
                const float fx = std::max(0.f, (float(x) + .5f) / q - .5f); const int ix = std::min(int(fx), W - 2); const float tx = fx - float(ix);
                const float* t = &a[size_t(iy * W + ix) * 3]; const float* u = t + W * 3;
                for (int c = 0; c < 3; ++c) { const float g = std::min(1.f, (mix(mix(t[c], t[c + 3], tx), mix(u[c], u[c + 3], tx), ty)) * power) * p[3]; p[c] = p[c] + g - p[c] * g; }
            }
        }
    }
};
}  // namespace paint
