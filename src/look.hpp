// What an instrument is made of, and the parts they share. One unit is one pixel on a 1440p screen.
#pragma once
#include "paint.hpp"
#include <array>
namespace dials {
using namespace paint;

struct State {
    float kmh = 0, rpm = 0, redline = 0, fuel = -1, tank = 0;  // redline in rpm, 0: not known; fuel 0..1, below 0: none; tank in litres
    int gear = 0;                                              // -1 R, 0 N
    float nitro = -1, turbo = -1, temp = -1;                   // 0..1, below 0: not fitted; temp in degrees C
    bool blower = false;                                       // the pressure comes from a supercharger, not a turbo
    bool handbrake = false, engine = true, siren = false, alarm = false, electric = false, mph = false;
    int lights = 0;                                            // 0 off, 1 on, 2 full beam
    float alt = 0, heading = 0;                                // metres, degrees (0 north, clockwise)
    float limit = 0;                                           // km/h the game says it can do; a scale that is too short grows to it
    float pitch = 0, roll = 0;                                 // degrees: nose up, right wing down
    float night = 0;                                           // 0 day, 1 night
    float t = 0;                                               // seconds, for what blinks
};

enum Family : uint8_t { Twin, Solo, Triple, Arch, Brackets, Strip, Lcd, Screen, Classic, Truck, Moto, Cycle, Marine, Plane, Cart, kFamilies };
enum FontId : uint8_t { Barlow, BarlowBold, Cond, CondItalic, Michroma, Saira, Oxanium, Jost, Arimo, Limelight, Rajdhani, Orbitron, Righteous, Oswald, Poiret, kFonts };
enum Bezel : uint8_t { NoBezel, Thin, Chrome, Tube, Open, Brass, Accent, Knurled };
enum Face : uint8_t { Plain, TwoTone, Carbon, Brushed, Sunburst, Ringed };
enum Ticks : uint8_t { Lines, Dots, Wedges, Rail, Long, Blocks };
enum Needle : uint8_t { Taper, Slim, Sword, Tip, Float };
enum Panel : uint8_t { NoPanel, Black, Wood, Alu, Paint, Leather, Olive, Glass, White };

struct Look {
    uint64_t key;
    Family family;
    uint8_t variant;
    FontId font;
    Bezel bezel;
    Face face;
    Ticks ticks;
    Needle needle;
    Panel panel;
    uint32_t dial, dial_n, ink, ink_n, pin, accent, body;  // colours: the face by day and by night, what is written on it by day and by night, needle, accent, panel
    uint16_t vmax, rmax, red;                              // km/h, rpm at the end of the scale, redline when the game doesn't tell
    int16_t from, sweep;                                   // where the scales begin and how far they go, degrees
    const char *make, *tag;                                // small print: the game's make, and a word of its own
};

inline std::array<Font, kFonts> F;
constexpr Col kWhite{1, 1, 1}, kBlack{0, 0, 0};
inline std::string num(float v) { return std::to_string(int(v + (v < 0 ? -.5f : .5f))); }
constexpr int kSomeGear = 99;  // forward, but which one is not known
inline bool drive_only(const State& s) { return s.electric || s.gear >= kSomeGear; }
inline std::string gear_of(const State& s) { return s.gear < 0 ? "R" : s.gear == 0 ? "N" : drive_only(s) ? "D" : std::to_string(s.gear); }

// Everything a layout needs. It is called twice: once for the face, which is kept, and every frame for what moves on it.
struct Pen {
    Canvas& c;
    const Look& k;
    const State& s;
    bool face;  // false: what moves
    float n;
    Col dial, ink, pin, accent, red, body;
    const Font &f, &small;
    Pen(Canvas& canvas, const Look& look, const State& state, bool is_face)
        : c(canvas), k(look), s(state), face(is_face), n(state.night), dial(mix(hex(look.dial), hex(look.dial_n), n)), ink(mix(hex(look.ink), hex(look.ink_n), n)), pin([&] { const Col c = hex(look.pin); return c.r + c.g + c.b < 1 ? mix(c, mix(c, kWhite, .65f), state.night) : c; }()), accent(hex(look.accent)),
          red(hex(0xFF2E2A)), body(mix(hex(look.body), mix(hex(look.body), kBlack, .62f), n)), f(F[look.font]), small(F[look.font == Limelight || look.font == Michroma || look.font == Poiret || look.font == Righteous || look.font == Orbitron || look.font == Saira || look.font == Oxanium ? Barlow : look.font]) {}
    bool light() const { return dial.r + dial.g + dial.b > 1.5f; }
    Col soft(float a) const { return fade(ink, a); }
    float glow_of(float day, float night) const { return mix(day, night, n); }
};

// ---- the scales ------------------------------------------------------------------------------------
struct Scale { float top, step; int minor, every; };  // step: from one long line to the next; every: how many of them to a number
inline Scale speed_scale(const Pen& p) {
    const float kmh = std::max(float(p.k.vmax), std::min(p.s.limit, 600.f)), top = p.s.mph ? std::ceil(kmh * .6214f / 10) * 10 : kmh;
    if (top <= 60) return {top, 10, 5, 1};
    if (top <= 130) return {std::ceil(top / 20) * 20, 10, 2, 2};
    if (top <= 200) return {std::ceil(top / 20) * 20, 20, 4, 1};
    if (top <= 300) return {std::ceil(top / 20) * 20, 20, 4, 2};
    return {std::ceil(top / 50) * 50, 50, 5, 1};
}
inline float redline(const Pen& p) { return p.s.redline > 500 ? std::round(p.s.redline / 100) * 100 : p.k.red; }
inline float rev_top(const Pen& p) { return p.s.redline > 500 ? std::ceil(redline(p) * 1.1f / 1000) * 1000 : float(p.k.rmax); }
inline Scale rev_scale(const Pen& p) { const float t = rev_top(p); return {t, t <= 4000 ? 500.f : 1000.f, t <= 4000 ? 5 : t <= 8000 ? 5 : 4, t <= 4000 ? 2 : 1}; }
inline float shown_speed(const State& s) { return s.mph ? s.kmh * .6214f : s.kmh; }
inline const char* unit(const State& s) { return s.mph ? "mph" : "km/h"; }
inline float frac(float v, float top) { return sat(v / top); }

// ---- the small signs -------------------------------------------------------------------------------
enum Sign { Handbrake, Engine, Lights, Siren, Alarm };
inline bool blink(const State& s, float hz = 2) { return std::fmod(s.t * hz, 1.f) < .6f; }
inline void sign(Canvas& c, Sign k, V p, float r, bool lit, Col on, float dim, Col off) {
    const Col col = lit ? on : fade(off, dim);
    c.shine = lit ? .8f : 0.f;
    const float w = r * .17f;
    switch (k) {
    case Handbrake:
        c.arc(p, r * .62f, w, 0, 360, col, col);
        c.arc(p, r * .95f, w, 130, 230, col, col), c.arc(p, r * .95f, w, -50, 50, col, col);
        c.text(F[BarlowBold], p.x, p.y, r * 1.0f, "P", col);
        break;
    case Engine:
        c.poly({{p.x - r * .55f, p.y - r * .3f}, {p.x - r * .25f, p.y - r * .3f}, {p.x - r * .1f, p.y - r * .5f}, {p.x + r * .35f, p.y - r * .5f}, {p.x + r * .5f, p.y - r * .3f}, {p.x + r * .5f, p.y - r * .08f}, {p.x + r * .72f, p.y - r * .08f}, {p.x + r * .72f, p.y - r * .32f}, {p.x + r * .95f, p.y - r * .32f}, {p.x + r * .95f, p.y + r * .5f}, {p.x + r * .72f, p.y + r * .5f}, {p.x + r * .72f, p.y + r * .25f}, {p.x + r * .5f, p.y + r * .25f}, {p.x + r * .3f, p.y + r * .55f}, {p.x - r * .3f, p.y + r * .55f}, {p.x - r * .55f, p.y + r * .3f}}, col, col);
        c.line({p.x - r * .85f, p.y - r * .3f}, {p.x - r * .85f, p.y + r * .35f}, w, col), c.line({p.x - r * .85f, p.y}, {p.x - r * .5f, p.y}, w, col);
        c.line({p.x - r * .15f, p.y - r * .78f}, {p.x + r * .4f, p.y - r * .78f}, w, col), c.line({p.x + r * .12f, p.y - r * .78f}, {p.x + r * .12f, p.y - r * .5f}, w, col);
        break;
    case Lights:
        c.arc({p.x + r * .1f, p.y}, r * .62f, w, -90, 90, col, col), c.line({p.x + r * .1f, p.y - r * .62f}, {p.x + r * .1f, p.y + r * .62f}, w, col);
        for (int i = -1; i <= 1; ++i) c.line({p.x - r * .2f, p.y + float(i) * r * .45f}, {p.x - r * .95f, p.y + float(i) * r * .45f}, w, col);
        break;
    case Siren:
        c.arc({p.x, p.y + r * .3f}, r * .48f, w, 180, 360, col, col), c.line({p.x - r * .7f, p.y + r * .45f}, {p.x + r * .7f, p.y + r * .45f}, w * 1.3f, col);
        for (int i = -1; i <= 1; ++i) c.line(at({p.x, p.y + r * .3f}, -90 + float(i) * 48, r * .78f), at({p.x, p.y + r * .3f}, -90 + float(i) * 48, r * 1.18f), w, col);
        break;
    case Alarm:
        c.box(p.x - r * .6f, p.y - r * .1f, r * 1.2f, r * .8f, r * .15f, col), c.arc({p.x, p.y - r * .15f}, r * .38f, w, 180, 360, col, col);
        c.shine = 0, c.disc({p.x, p.y + r * .3f}, r * .14f, {0, 0, 0, .8f});
        break;
    }
    c.shine = 0;
}
constexpr uint32_t kGreen = 0x4BE08A, kBlue = 0x4AA3FF, kAmber = 0xFFB02E;
// One of them; on a light face the colours are darker.
inline void lamp(const Pen& p, Sign k, V at_, float r, bool on_light = false) {
    if (p.face) return;
    const State& s = p.s;
    const Col off = on_light ? hex(0x20242A) : hex(0xBFCCD9);
    const float dim = on_light ? .22f : .2f;
    const auto tone = [&](uint32_t c) { return on_light ? mix(hex(c), kBlack, .28f) : hex(c); };
    switch (k) {
    case Handbrake: return sign(p.c, k, at_, r, s.handbrake, tone(0xFF4338), dim, off);
    case Engine: return sign(p.c, k, at_, r, s.engine, tone(kGreen), dim, off);
    case Lights: return sign(p.c, k, at_, r, s.lights > 0, tone(s.lights > 1 ? kBlue : kGreen), dim, off);
    case Siren: return sign(p.c, k, at_, r, s.siren && blink(s, 3), tone(std::fmod(s.t * 3, 2.f) < 1 ? 0xFF4338 : 0x4A8CFF), dim, off);
    case Alarm: return sign(p.c, k, at_, r, s.alarm && blink(s), tone(kAmber), dim, off);
    }
}
inline void lamps(const Pen& p, V first, float dx, float dy, float r, bool on_light = false) {
    for (int i = 0; i < 5; ++i) lamp(p, Sign(i), {first.x + dx * float(i), first.y + dy * float(i)}, r, on_light);
}
// Modern panels let the road shine through; wood, metal and the housings of old electronics don't.
inline bool clear(const Pen& p) {
    if (p.k.panel == Glass || p.k.panel == NoPanel) return true;
    return p.k.panel == Black && (p.k.family == Twin || p.k.family == Solo || p.k.family == Triple || p.k.family == Brackets || p.k.family == Truck || p.k.family == Marine);
}
inline float solid(const Pen& p, float through = .5f) { return clear(p) ? through : 1; }
inline void lamp_strip(const Pen& p, V middle, float step, float r) {
    if (p.face) p.c.box(middle.x - step * 2.65f, middle.y - r * 1.6f, step * 5.3f, r * 3.2f, r * 1.6f, hex(0x141517, .55f), hex(0x070708, .55f)), p.c.frame(middle.x - step * 2.65f, middle.y - r * 1.6f, step * 5.3f, r * 3.2f, r * 1.6f, 1.2f, hex(0x6E7277, .7f), hex(0x2A2C2F, .7f));
    lamps(p, {middle.x - 2 * step, middle.y}, step, 0, r);
}

// ---- fuel, boost, nitro ----------------------------------------------------------------------------
inline void pump(const Pen& p, V o, float r, Col col) {
    Canvas& c = p.c;
    if (p.s.electric) return c.poly({{o.x + r * .15f, o.y - r}, {o.x - r * .6f, o.y + r * .15f}, {o.x - r * .05f, o.y + r * .15f}, {o.x - r * .2f, o.y + r}, {o.x + r * .6f, o.y - r * .2f}, {o.x + r * .05f, o.y - r * .2f}}, col, col);
    c.box(o.x - r * .6f, o.y - r * .8f, r * .85f, r * 1.6f, r * .12f, col);
    const float was = c.shine;
    c.shine = 0, c.box(o.x - r * .44f, o.y - r * .62f, r * .53f, r * .42f, 0, {0, 0, 0, .85f}), c.shine = was;
    c.line({o.x + r * .4f, o.y + r * .5f}, {o.x + r * .7f, o.y + r * .5f}, r * .15f, col), c.line({o.x + r * .7f, o.y + r * .5f}, {o.x + r * .7f, o.y - r * .4f}, r * .15f, col), c.line({o.x + r * .7f, o.y - r * .4f}, {o.x + r * .4f, o.y - r * .7f}, r * .15f, col);
}
inline bool low(const State& s) { return s.fuel >= 0 && s.fuel < .15f; }
inline float fuel(const State& s) { return sat(s.fuel); }
inline std::string litres(const State& s) {
    if (s.fuel < 0) return "--";
    if (s.electric || s.tank <= 0) return num(s.fuel * 100) + "%";
    return s.mph ? num(s.fuel * s.tank * .2642f) + " / " + num(s.tank * .2642f) + " gal" : num(s.fuel * s.tank) + " / " + num(s.tank) + " L";
}
struct Extra { const char* name; float v; const char* tiny; };
inline int extras(const State& s, Extra (&e)[2]) {
    int n = 0;
    if (s.nitro >= 0) e[n++] = {"NITRO", s.nitro, "NOS"};
    return n;
}
// Both in one line, where there is room for only one.
inline std::string extras_line(const Extra (&e)[2], int n) {
    return n == 2 ? std::string(e[0].tiny) + " " + num(e[0].v * 100) + "  " + e[1].tiny + " " + num(e[1].v * 100) : std::string(e[0].name) + " " + num(e[0].v * 100) + "%";
}
enum BarStyle : uint8_t { Smooth, Slanted, Cells, Fine };
// A bar that fills from the left (or from the right).
inline void bar(Canvas& c, float x, float y, float w, float h, float v, Col on, Col off, BarStyle style, bool right = false, float shine = .6f, int cells = 8) {
    v = sat(v);
    if (style == Smooth) { c.shine = 0, c.box(x, y, w, h, h * .25f, off); if (v > 0) c.shine = shine, c.box(right ? x + w * (1 - v) : x, y, w * v, h, h * .25f, on); c.shine = 0; return; }
    if (style == Fine) cells = std::max(8, int(w / 4));
    const float step = w / float(cells), cw = step * (style == Fine ? .55f : .74f);
    for (int i = 0; i < cells; ++i) {
        const bool lit = right ? float(cells - i) - .5f <= v * float(cells) : float(i) + .5f <= v * float(cells) || (i == 0 && v > .02f);
        const float cx = x + step * float(i), lean = style == Slanted ? h * .14f : 0;
        c.shine = lit ? shine : 0;
        if (style == Slanted) c.poly({{cx - lean, y + h}, {cx + cw - lean, y + h}, {cx + cw + lean, y}, {cx + lean, y}}, lit ? on : off, lit ? mix(on, kBlack, .2f) : off);
        else c.box(cx, y, cw, h, .8f, lit ? on : off);
    }
    c.shine = 0;
}
// Name, bar and percent of what is fitted, one under the other when it's both; nothing when it's neither.
inline void extra_bars(const Pen& p, float x, float y, float w, Col name, Col on, Col off, BarStyle style, bool right, float size = 13) {
    if (p.face) return;
    Extra e[2];
    const int n = extras(p.s, e);
    for (int i = 0; i < n; ++i) {
        const float yy = n == 2 ? y - size * 1.25f + float(i) * size * 2.35f : y, h = n == 2 ? size * .55f : size * .75f;
        p.c.shine = p.glow_of(0, .4f), p.c.text(p.small, right ? x + w : x, yy, size, e[i].name, name, right ? R : L);
        p.c.text(p.small, right ? x : x + w, yy, size, num(e[i].v * 100) + "%", name, right ? L : R), p.c.shine = 0;
        bar(p.c, x, yy + size * .72f, w, h, e[i].v, on, off, style, right, .7f);
    }
}

// ---- round dials -----------------------------------------------------------------------------------
inline void ground(const Pen& p, V o, float r, Bezel b, Face face) {  // a dial's rim and face, nothing written
    Canvas& c = p.c;
    const Col dark = mix(p.dial, kBlack, .35f), lit = mix(p.dial, kWhite, p.light() ? .3f : .07f);
    const float rim = b == Chrome ? 4.5f : b == Tube ? 11 : b == Brass ? 5 : b == Accent ? 4 : b == Knurled ? 8 : b == Thin ? 2 : 0;
    if (b != NoBezel && b != Open) c.disc({o.x, o.y + 2}, r + 6, {0, 0, 0, .6f}, {0, 0, 0, .15f}, 5);
    const float in = r - rim;
    if (face == TwoTone) c.disc(o, in, mix(p.dial, p.accent, .0f)), c.disc(o, in * .62f, dark), c.ring(o, in * .62f, 1.2f, fade(p.ink, .4f), fade(p.ink, .15f));
    else if (face == Sunburst || face == Brushed) {
        const float turns = face == Sunburst ? 2.f : 1.f;
        c.shape(o.x - in, o.y - in, o.x + in, o.y + in, 0, [=](V q) { return std::hypot(q.x - o.x, q.y - o.y) - in; }, [=](V q) {
            const float a = std::atan2(q.y - o.y, q.x - o.x), k = face == Sunburst ? std::pow(std::fabs(std::cos(a * turns * .5f + .5f)), 6.f) : .5f + .5f * std::sin(q.y * 2.1f + std::sin(q.x * .05f) * 1.5f) * std::sin(q.y * .73f);
            return mix(dark, mix(lit, kWhite, .1f), k * (face == Sunburst ? .75f : .5f) + .2f); });
    } else if (face == Carbon) c.shape(o.x - in, o.y - in, o.x + in, o.y + in, 0, [=](V q) { return std::hypot(q.x - o.x, q.y - o.y) - in; }, [=](V q) {
            const int u = int(std::floor(q.x / 3.2f)), v = int(std::floor(q.y / 3.2f)); const float w = ((u + v) & 3) < 2 ? 1.f : 0.f; return mix(mix(dark, lit, w * .8f), kBlack, .25f * std::hypot(q.x - o.x, q.y - o.y) / in); });
    else c.disc(o, in, lit, dark);
    if (face == Ringed) c.ring(o, in * .5f, 1, fade(p.ink, .35f), fade(p.ink, .2f)), c.ring(o, in * .97f, 1.2f, fade(p.accent, .9f), fade(p.accent, .6f));
    switch (b) {
    case NoBezel: break;
    case Thin: c.ring(o, r - 1, 2, hex(0xC9D0D8), hex(0x3B4047)); break;
    case Chrome: c.ring(o, r - 2.2f, 4.4f, hex(0xF4F6F8), hex(0x5A5E64)), c.ring(o, r - 5.2f, 1.2f, hex(0x34373B), hex(0xB4B8BD)); break;
    case Tube: c.ring(o, r - 4, 8, hex(0xFFFFFF), hex(0x55595E)), c.ring(o, r - 9.4f, 3.2f, hex(0x3A3E43), hex(0xD5D9DD)); break;
    case Open: c.arc(o, r - 1.6f, 3.2f, 130, 410, hex(0xE2E4E6), hex(0x6C7075)); break;
    case Brass: c.ring(o, r - 2.5f, 5, hex(0xF3DDA2), hex(0x7A5A1E)), c.ring(o, r - 5.6f, 1.2f, hex(0x5A4012), hex(0xE0C27C)); break;
    case Accent: c.ring(o, r - 1, 2, hex(0x9BA1A8), hex(0x2B2E33)), c.shine = p.glow_of(.1f, .7f), c.ring(o, r - 3.4f, 2.2f, p.accent, mix(p.accent, kBlack, .35f)), c.shine = 0; break;
    case Knurled: c.ring(o, r - 4, 8, hex(0x54585E), hex(0x1D1F22)); for (int i = 0; i < 72; ++i) c.line(at(o, float(i) * 5, r - 7), at(o, float(i) * 5, r - 1), 1.1f, {0, 0, 0, .45f}); c.ring(o, r - 8, 1, hex(0x17191B), hex(0x8D9298)); break;
    }
}
inline float inner(Bezel b, float r) { return r - (b == Chrome ? 7.5f : b == Tube ? 13 : b == Brass ? 8 : b == Accent ? 7 : b == Knurled ? 10.5f : b == Thin ? 4 : b == Open ? 6 : 3); }

struct Dial { V o; float r; float from, sweep; Scale sc; float hot; float unit; float size; };  // r: where the lines end; hot: from here in red (0: nowhere); unit: a number stands for this much; size of the numbers
inline float angle(const Dial& d, float v) { return d.from + d.sweep * std::clamp(v / d.sc.top, -.01f, 1.03f); }
inline void write_scale(const Pen& p, const Dial& d, bool numbers = true) {
    Canvas& c = p.c;
    const Ticks t = p.k.ticks;
    const float len = d.r * .13f + 1.5f, w = std::max(1.f, d.r * .028f);
    const int count = int(d.sc.top / d.sc.step + .5f);
    const float glow = p.glow_of(.05f, .8f);
    if (d.hot > 0 && d.hot < d.sc.top) c.shine = p.glow_of(.2f, .8f), c.arc(d.o, d.r - len * .28f, len * .56f, angle(d, d.hot), d.from + d.sweep, p.red, mix(p.red, kBlack, .25f)), c.shine = 0;
    if (t == Rail) c.shine = glow, c.arc(d.o, d.r, w * .5f, d.from, d.from + d.sweep, p.ink, p.ink), c.arc(d.o, d.r - len * .55f, w * .5f, d.from, d.from + d.sweep, p.ink, p.ink);
    if (t == Long) c.shine = glow, c.arc(d.o, d.r, w * .7f, d.from, d.from + d.sweep, p.ink, p.ink);
    for (int i = 0; i <= count * d.sc.minor; ++i) {
        const float v = d.sc.step * float(i) / float(d.sc.minor), a = angle(d, v);
        if (v > d.sc.top + .01f) break;
        const bool big = i % d.sc.minor == 0, hot = d.hot > 0 && v >= d.hot - .5f;
        const Col col = hot && !big ? kWhite : hot && p.light() ? mix(p.red, kBlack, .2f) : p.ink;
        c.shine = glow;
        switch (t) {
        case Dots: if (big) c.line(at(d.o, a, d.r - len), at(d.o, a, d.r), w * 1.2f, col); else c.disc(at(d.o, a, d.r - len * .3f), w * .62f, col); break;
        case Wedges: if (big) c.line(at(d.o, a, d.r), at(d.o, a, d.r - len * 1.15f), w * 2.1f, col, 0, w * .4f); else c.line(at(d.o, a, d.r), at(d.o, a, d.r - len * .4f), w * .5f, col); break;
        case Blocks: if (big) c.line(at(d.o, a, d.r - len), at(d.o, a, d.r + 1), w * .9f, col); else c.line(at(d.o, a, d.r - len * .75f), at(d.o, a, d.r - len * .1f), w * 1.5f, fade(col, .55f)); break;
        case Rail: c.line(at(d.o, a, d.r - (big ? len : len * .55f)), at(d.o, a, d.r), big ? w : w * .45f, col); break;
        case Long: c.line(at(d.o, a, d.r - (big ? len * 1.35f : len * .6f)), at(d.o, a, d.r), big ? w * .75f : w * .4f, col); break;
        default: c.line(at(d.o, a, d.r - (big ? len : len * .52f)), at(d.o, a, d.r), big ? w * 1.05f : w * .48f, col);
        }
        if (numbers && big && (d.sweep < 360 || i) && i / d.sc.minor % d.sc.every == 0) {
            const std::string s = num(v / d.unit);
            const float half = c.wide(p.f, s, d.size) / 2, ca = std::fabs(std::cos(a * kPi / 180)), sa = std::fabs(std::sin(a * kPi / 180));
            const V q = at(d.o, a, d.r - len * (t == Long ? 1.35f : t == Wedges ? 1.15f : 1.f) - d.size * .16f - 1.5f - (half * ca + d.size * .36f * sa));
            c.text(p.f, q.x, q.y, d.size, s, hot ? (p.light() ? mix(p.red, kBlack, .2f) : hex(0xFF5148)) : p.ink);
        }
    }
    c.shine = 0;
}
inline void hub(Canvas& c, V o, float r, Col top, Col bottom) { c.disc({o.x + 1, o.y + 2}, r + 1, {0, 0, 0, .5f}, {0, 0, 0, .3f}, 2), c.disc(o, r, bottom), c.ring(o, r - .6f, 1.2f, top, bottom); }
inline void needle(const Pen& p, V o, float deg, float from, float to, float w, float cap) {
    Canvas& c = p.c;
    c.shine = 0;
    const V a = at(o, deg, from), b = at(o, deg, to);
    c.line({a.x + 1.5f, a.y + 2.5f}, {b.x + 1.5f, b.y + 2.5f}, w * 1.3f, {0, 0, 0, .4f}, 2.5f);
    const float glow = p.glow_of(.35f, .9f);
    c.shine = glow;
    switch (p.k.needle) {
    case Slim: c.line(a, b, w * .55f, p.pin, 0, w * .4f); break;
    case Sword: c.line(at(o, deg, from - to * .02f), b, w * 1.15f, p.pin, 0, w * .12f), c.line(at(o, deg, from - to * .04f), at(o, deg, from * .5f), w * 1.8f, p.pin, 0, w * 1.2f); break;
    case Tip: c.shine = 0, c.line(a, b, w * .95f, p.light() ? hex(0x1A1C1F) : hex(0xD9DDE2), 0, w * .5f), c.shine = glow, c.line(at(o, deg, to * .62f), b, w * .75f, p.pin, 0, w * .4f); break;
    case Float: c.line(at(o, deg, to * .55f), b, w * 1.2f, p.pin, 0, w * .4f); break;
    default: c.line(a, b, w, p.pin, 0, w * .35f);
    }
    c.shine = 0;
    if (cap > 0 && p.k.needle != Float) p.k.bezel == Chrome || p.k.bezel == Tube ? hub(c, o, cap, hex(0xFFFFFF), hex(0x43474C)), c.disc(o, cap * .55f, hex(0x16181A)) : p.k.bezel == Brass ? hub(c, o, cap, hex(0xF3DDA2), hex(0x6A4C18)) : hub(c, o, cap, hex(0x9EA2A6), hex(0x141516));
}
inline bool wide_font(const Pen& p) { return p.k.font == Michroma || p.k.font == Orbitron || p.k.font == Poiret || p.k.font == Righteous || p.k.font == Limelight; }
inline Dial speed_dial(const Pen& p, V o, float r, float size) {
    Dial d{o, r, float(p.k.from), float(p.k.sweep), speed_scale(p), 0, 1, size};
    if (p.k.font == Michroma || p.k.font == Orbitron) d.size *= .8f;
    if (d.sc.top / d.sc.step / float(d.sc.every) > (wide_font(p) ? r < 100 ? 7.5f : 9.5f : 11.5f)) d.sc.every *= 2;
    return d;
}
inline Dial rev_dial(const Pen& p, V o, float r, float size) { return {o, r, float(p.k.from), float(p.k.sweep), rev_scale(p), redline(p), 1000, size}; }

// A small round gauge from one letter to another. v below 0: nothing to show.
inline void mini(const Pen& p, V o, float r, float v, const char* a, const char* b, const char* name, bool pump_sign, bool red_low, Bezel bezel) {
    Canvas& c = p.c;
    const float in = inner(bezel, r), a0 = 205, sw = 130;
    const V q{o.x, o.y + in * .22f};
    if (p.face) {
        ground(p, o, r, bezel, p.k.face == Carbon ? Carbon : Plain);
        for (int i = 0; i <= 4; ++i) { const bool hot = red_low ? i == 0 : i == 4; c.shine = p.glow_of(.05f, .7f), c.line(at(q, a0 + sw * float(i) / 4, in * (i % 2 ? .78f : .7f)), at(q, a0 + sw * float(i) / 4, in * .92f), i % 2 ? r * .035f : r * .065f, hot ? p.red : p.ink); }
        c.text(p.small, o.x - in * .56f, o.y + in * .24f, r * .34f, a, red_low ? p.red : p.ink), c.text(p.small, o.x + in * .56f, o.y + in * .24f, r * .34f, b, red_low ? p.ink : p.red);
        if (pump_sign) pump(p, {o.x, o.y + in * .62f}, r * .2f, p.ink); else c.text(p.small, o.x, o.y + in * .62f, r * .3f, name, p.ink);
        c.shine = 0;
    } else if (v >= 0) needle(p, q, a0 + sw * sat(v), 0, in * .84f, std::max(2.2f, r * .08f), r * .14f);
}

// ---- panels ----------------------------------------------------------------------------------------
inline Col panel_colour(const Pen& p, V q) {
    const auto wave = [&](float a, float b) { return std::sin(q.y * a + std::sin(q.x * .021f + q.y * .05f) * 3.2f) * .5f + std::sin(q.y * b + std::sin(q.x * .013f) * 5 + q.x * .01f) * .25f; };
    switch (p.k.panel) {
    case Wood: return mix(mix(p.body, kBlack, .42f), p.body, sat(.5f + wave(.55f, 1.9f) * .6f));
    case Alu: return mix(mix(p.body, kBlack, .12f), mix(p.body, kWhite, .15f), sat(.5f + .35f * std::sin(q.x * 3.1f + std::sin(q.y * .7f)) * std::sin(q.x * 1.13f)));
    case Leather: { const float g = std::sin(q.x * 1.7f + std::sin(q.y * 1.1f) * 1.4f) * std::sin(q.y * 1.9f + std::sin(q.x * .9f) * 1.2f); return mix(p.body, kBlack, .18f + .16f * g); }
    case Olive: { const float g = std::sin(q.x * 12.9f + q.y * 78.2f) * 43758.5f; return mix(p.body, kBlack, .1f * (g - std::floor(g))); }
    default: return p.body;
    }
}
inline void slab(const Pen& p, float x, float y, float w, float h, float r) {  // the panel behind the dials
    if (!p.face || p.k.panel == NoPanel) return;
    Canvas& c = p.c;
    const float cx = x + w / 2, cy = y + h / 2;
    const bool glass = p.k.panel == Glass || p.k.panel == Black;
    if (!clear(p)) c.box(x + 1, y + 3, w, h, r, {0, 0, 0, .5f}, {0, 0, 0, .5f}, 5);
    c.shape(x, y, x + w, y + h, 0, [=](V q) { const float qx = std::fabs(q.x - cx) - w / 2 + r, qy = std::fabs(q.y - cy) - h / 2 + r; return std::hypot(std::max(qx, 0.f), std::max(qy, 0.f)) + std::min(std::max(qx, qy), 0.f) - r; },
            [&](V q) { const float t = (q.y - y) / h; return glass ? fade(mix(mix(p.body, kWhite, .06f), mix(p.body, kBlack, .5f), t), solid(p)) : mix(panel_colour(p, q), kBlack, .22f * t); });
    const bool chrome = p.k.panel == Wood || p.k.panel == Alu || p.k.panel == Paint;
    c.frame(x, y, w, h, r, chrome ? 3.4f : 1.6f, chrome ? hex(0xEDEEF0) : hex(0x8C949E, .8f), chrome ? hex(0x6B6E73) : hex(0x2A2E34, .8f));
    if (p.k.panel == Olive) for (const V q : {V{x + 11, y + 11}, V{x + w - 11, y + 11}, V{x + 11, y + h - 11}, V{x + w - 11, y + h - 11}}) c.disc(q, 3.6f, hex(0x9A9C8C), hex(0x3A3C32)), c.line({q.x - 2.2f, q.y - 1}, {q.x + 2.2f, q.y + 1}, 1, {0, 0, 0, .7f});
}
inline void maker(const Pen& p, float x, float y, float size, Align al = M, Col* col = nullptr) {  // the game's make, in plain small capitals
    if (!p.face || !p.k.make[0]) return;
    p.c.shine = p.glow_of(0, .25f), p.c.text(p.k.font == Limelight || p.k.font == Righteous || p.k.font == Poiret ? p.f : F[BarlowBold], x, y, size, p.k.make, col ? *col : p.soft(.6f), al, size * .14f), p.c.shine = 0;
}
}  // namespace dials
