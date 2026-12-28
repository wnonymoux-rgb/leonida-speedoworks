// The layouts. Each draws its face once (p.face) and what moves on it every frame.
#pragma once
#include "look.hpp"
#include <cstdio>
namespace dials {
inline bool panel_light(const Pen& p) { return p.k.panel != NoPanel && p.body.r + p.body.g + p.body.b > 1.45f; }
inline Col panel_ink(const Pen& p) { return panel_light(p) ? hex(0x1B1D20) : p.light() ? mix(hex(0xF0EEE8), p.ink, p.n) : p.ink; }
inline Col off_cell(const Pen& p) { return panel_light(p) ? hex(0x000000, .22f) : mix(hex(0x33383E), hex(0x24282D), p.n); }
inline void say(const Pen& p, const Font& f, float x, float y, float size, const std::string& t, Col col, Align al = M, float gap = 0, float slant = 0) { p.c.shine = p.glow_of(.05f, .6f), p.c.text(f, x, y, size, t, col, al, gap, slant), p.c.shine = 0; }

// ---- Twin: two round dials, speed left and revs right. 0: a column between them; 1: a small fuel dial between them; 2: a screen between them;
//      3: close together in one cowl, with fuel and temperature arcs inside the dials.
inline void twin(const Pen& p) {
    Canvas& c = p.c; const State& s = p.s; const int v = p.k.variant; const Col ink = p.ink;
    const float R = v == 1 ? 104 : v == 2 ? 96 : 100, y = 128;
    const V o[2] = {{v == 1 ? 107.f : v == 2 ? 100.f : v == 3 ? 134.f : 112.f, y}, {v == 1 ? 373.f : v == 2 ? 380.f : v == 3 ? 346.f : 368.f, y}};
    const float in = inner(p.k.bezel, R), size[2] = {in * .19f, in * .25f};
    if (p.face) {
        if (p.k.panel == NoPanel) { if (v != 1) c.poly({{40, 36}, {440, 36}, {470, 116}, {452, 230}, {28, 230}, {10, 116}}, fade(mix(hex(0x1B1C1E), hex(0x0A0A0A), p.n), .5f), hex(0x050505, .5f), 6); else c.box(20, 92, 440, 114, 44, fade(mix(hex(0x2A2C2F), hex(0x111214), p.n), .5f), hex(0x08090A, .5f)); }
        else slab(p, 6, v == 1 ? 60 : 18, 468, v == 1 ? 156 : 216, v == 1 ? 40 : 26);
        ground(p, o[0], R, p.k.bezel, p.k.face), ground(p, o[1], R, p.k.bezel, p.k.face);
        write_scale(p, speed_dial(p, o[0], in, size[0])), write_scale(p, rev_dial(p, o[1], in, size[1]));
        say(p, p.small, o[0].x, y - in * .4f, 12, unit(s), p.soft(.85f)), say(p, p.small, o[1].x, y - in * .37f, 10, "x1000 rpm", p.soft(.8f));
        maker(p, o[1].x, y - in * .24f, 7.5f);
        if (p.k.tag[0]) say(p, p.small, o[0].x, y - in * .24f, 9, p.k.tag, p.accent);
    } else {
        const Dial a = speed_dial(p, o[0], in, 0), b = rev_dial(p, o[1], in, 0);
        say(p, F[BarlowBold], o[0].x, y + in * .52f, in * .34f, num(shown_speed(s)), ink);
        needle(p, a.o, angle(a, shown_speed(s)), -in * .15f, in * .94f, in * .058f, in * .15f), needle(p, b.o, angle(b, s.rpm), -in * .15f, in * .94f, in * .058f, in * .15f);
    }
    const Col pink = panel_ink(p);
    if (v == 1) {
        mini(p, {240, 142}, 38, fuel(s), "E", "F", "", true, true, p.k.bezel == Tube ? Chrome : p.k.bezel);
        if (!p.face) say(p, p.small, 240, 195, 13, litres(s), p.k.panel == NoPanel ? mix(hex(0xF4F6F8), ink, p.n) : pink), say(p, F[BarlowBold], o[1].x, y + in * .52f, in * .36f, gear_of(s), p.light() ? ink : p.pin), extra_bars(p, 206, 82, 68, p.k.panel == NoPanel ? hex(0xEEF1F4) : pink, p.accent, off_cell(p), Smooth, false, 11);
    } else {
        const bool screen = v == 2;
        if (p.face && screen) c.box(200, 62, 80, 134, 6, hex(0x05070A), hex(0x0B0D11)), c.frame(200, 62, 80, 134, 6, 1.2f, hex(0x5C6269), hex(0x1D2024));
        if (!p.face) {
            const Col on = screen ? mix(kWhite, p.ink, p.light() ? 0 : .5f) : pink;
            if (v != 3) say(p, F[BarlowBold], 240, screen ? 92 : 102, screen ? 40 : 36, gear_of(s), screen ? p.accent : on);
            else say(p, F[BarlowBold], 240, 58, 26, gear_of(s), on);
            Extra e[2]; const int m = extras(s, e);
            if (v == 3) { for (int i = 0; i < m; ++i) say(p, p.small, 240, 213.f - float(i) * 13, 10.5f, std::string(e[i].name) + " " + num(e[i].v * 100) + "%", on); }
            else if (m) for (int i = 0; i < m; ++i) {
                const float x = m == 2 ? 218 + 25 * float(i) : 229, top = 128;
                for (int j = 0; j < 6; ++j) { const bool lit = float(j) + .5f < e[i].v * 6; c.shine = lit ? .7f * p.n + .1f : 0, c.box(x, top + 38 - float(j) * 7.6f, 20, 5, 1.5f, lit ? (j > 4 ? p.red : screen ? p.accent : on) : hex(0x2B2E32)); }
                say(p, p.small, x + 10, top + 55, m == 2 ? 9 : 11, m == 2 ? e[i].tiny : e[i].name, on);
            }
            if (screen && m < 2) { const float yy = m ? 0.f : 132; if (yy > 0) say(p, p.small, 240, yy, 9.5f, s.temp >= 0 ? "ENGINE" : "RPM", fade(on, .65f)), say(p, F[BarlowBold], 240, yy + 18, 18, s.temp >= 0 ? num(s.temp) + " C" : num(s.rpm), on); }
            // fuel, in the foot of the rev counter
            c.shine = p.glow_of(0, .5f), pump(p, {o[1].x - in * .27f, y + in * .53f}, 7.5f, low(s) ? p.red : ink), c.shine = 0;
            bar(c, o[1].x - in * .13f, y + in * .49f, in * .43f, 7, fuel(s), low(s) ? p.red : ink, p.light() ? hex(0, .2f) : hex(0x34383D), Smooth, false, .5f * p.n);
            say(p, p.small, o[1].x, y + in * .72f, 12, litres(s), ink);
        }
    }
    lamp_strip(p, {240, 254}, 36, 9.8f);
}

// ---- Solo: one big dial with a screen on each side. 0: revs around the speed; 1: revs around the gear, on a coloured face; 2: speed on the dial, revs as an arc inside it.
inline void solo(const Pen& p) {
    Canvas& c = p.c; const State& s = p.s; const int v = p.k.variant; const V o{240, 140}; const float R = 129, in = inner(p.k.bezel, R);
    const Col side = mix(hex(0xE9EDF2), kWhite, p.n), dimc = hex(0x9AA3AE);
    Dial d = v == 2 ? speed_dial(p, o, in, in * .16f) : rev_dial(p, o, in, in * .235f); if (v == 2 && d.sc.top > 300) d.sc.every = 2;
    const float mid = v == 1 ? .54f : .46f;
    if (p.face) {
        if (v == 1) { c.poly({{30, 78}, {450, 78}, {470, 150}, {440, 216}, {40, 216}, {10, 150}}, fade(mix(hex(0x1C1D20), hex(0x0B0B0D), p.n), solid(p, .5f)), hex(0x050506, solid(p, .5f)), 5), c.poly({{30, 78}, {450, 78}, {454, 84}, {26, 84}}, p.accent, mix(p.accent, kBlack, .45f)); }
        else if (p.k.panel == NoPanel) c.box(12, 46, 456, 188, 30, fade(mix(hex(0x1D2026), hex(0x0B0D11), p.n), .5f), fade(mix(hex(0x0E1013), hex(0x040506), p.n), .5f)), c.frame(12, 46, 456, 188, 30, 1.6f, hex(0x8C949E, .8f), hex(0x2A2E34, .8f));
        else slab(p, 12, 46, 456, 188, 30);
        ground(p, o, R, p.k.bezel, p.k.face), write_scale(p, d);
        say(p, p.small, o.x, o.y + in * .68f, 10.5f, v == 2 ? unit(s) : "x1000 rpm", p.soft(.75f));
        maker(p, o.x, o.y + in * .81f, 7.5f);
    } else {
        const float top = v == 2 ? 0 : angle(d, s.rpm);
        const bool hot = s.rpm >= redline(p);
        if (v == 2) { const Scale r = rev_scale(p); const float a = d.from + d.sweep * frac(s.rpm, r.top); c.arc(o, in * .51f, 5, d.from, d.from + d.sweep, off_cell(p), off_cell(p)); c.arc(o, in * .51f, 5, d.from + d.sweep * redline(p) / r.top, d.from + d.sweep, fade(p.red, .5f), fade(p.red, .5f)); c.shine = .5f, c.arc(o, in * .51f, 5, d.from, a, fade(p.accent, .5f), hot ? p.red : p.accent), c.shine = 0; needle(p, o, angle(d, shown_speed(s)), in * .5f, in * .97f, 5, 0); }
        else { if (v == 0) c.shine = .5f, c.arc(o, in * .5f, 8.5f, d.from, top, fade(mix(p.accent, kBlack, .5f), .25f), hot ? p.red : p.accent), c.shine = 0; needle(p, o, top, in * (mid - .02f), in * .96f, 5.4f, 0); }
        c.disc(o, in * mid, hex(0x08090B), hex(0x14171B)), c.ring(o, in * mid, 1.6f, hex(0x9AA2AC), hex(0x2B2F35));
        if (v == 1) {
            c.shine = .55f, c.text(F[BarlowBold], o.x, o.y - 10, 68, gear_of(s), kWhite), c.shine = 0, say(p, F[BarlowBold], o.x, o.y + 35, 24, num(shown_speed(s)), p.accent.r + p.accent.g > 1.2f ? p.accent : mix(p.dial, kWhite, .15f)), say(p, F[Barlow], o.x, o.y + 51, 9.5f, unit(s), hex(0xB5B8BC));
            if (s.rpm > redline(p) * .8f) for (int i = 0; i < 7; ++i) { const bool on = s.rpm > redline(p) * (.8f + .03f * float(i)); c.shine = on ? 1.f : 0, c.disc({o.x - 48 + 16 * float(i), 6}, 4.6f, on ? (i > 4 ? hex(kBlue) : p.red) : hex(0x2A1012)); }
            c.shine = 0;
        } else say(p, F[BarlowBold], o.x, o.y - 4, 44, num(shown_speed(s)), kWhite), say(p, F[Barlow], o.x, o.y + 24, 11.5f, unit(s), hex(0xAEB6C0)), say(p, F[CondItalic], o.x, o.y - 34, 19, gear_of(s), p.accent);
        // the two sides: only the dial's left and right are free
        c.shine = p.glow_of(0, .5f), pump(p, {36, 98}, 9, low(s) ? p.red : side), c.shine = 0, say(p, p.small, 50, 98, 14, s.electric ? "BATTERY" : "FUEL", v == 1 ? side : dimc, L);
        bar(c, 28, 114, 74, 13, fuel(s), low(s) ? p.red : v == 1 ? p.accent : side, off_cell(p), v == 1 ? Smooth : Slanted);
        say(p, p.small, 27, 144, 13.5f, litres(s), side, L);
        extra_bars(p, 378, 108, 75, v == 1 ? side : dimc, v == 1 ? p.red : p.accent, off_cell(p), v == 1 ? Smooth : Slanted, true, 13);
    }
    lamp(p, Handbrake, {44, 192}, 10.5f), lamp(p, Engine, {80, 192}, 10.5f), lamp(p, Lights, {384, 192}, 10.5f), lamp(p, Siren, {412, 192}, 10.5f), lamp(p, Alarm, {440, 192}, 10.5f);
}

// ---- Triple: the rev counter in the middle, over a smaller dial on each side. 0: fuel and boost at the sides; 1: speed on the right, fuel on the left; 2: the other way round.
inline void triple(const Pen& p) {
    Canvas& c = p.c; const State& s = p.s; const int v = p.k.variant; const Col ink = p.ink;
    const V m{240, 134}, left{v ? 84.f : 80.f, 154}, right{v ? 396.f : 400.f, 154}, l = v == 2 ? right : left, r = v == 2 ? left : right; const float r_side = v ? 82 : 77, in = inner(p.k.bezel, 126), si = inner(p.k.bezel == Tube ? Chrome : p.k.bezel, r_side);
    const auto small_scale = [&](V o, float from, bool hot_end) { for (int i = 0; i <= 8; ++i) { const float a = from + 140 * float(i) / 8; c.shine = p.glow_of(.05f, .6f), c.line(at(o, a, si * (i % 4 ? .87f : .8f)), at(o, a, si * .97f), i % 4 ? 1.3f : 2.6f, (hot_end ? i > 6 : i < 1) ? p.red : ink); } c.shine = 0; };
    Dial speed{r, si, 215, 235, speed_scale(p), 0, 1, 12.5f};
    if (p.face) {
        const Bezel sb = p.k.bezel == Tube ? Chrome : p.k.bezel;
        ground(p, l, r_side, sb, p.k.face), ground(p, r, r_side, sb, p.k.face);
        small_scale(l, v == 2 ? 265 : 135, v == 2);
        const V e = at(l, v == 2 ? 45 : 135, si * .6f), f = at(l, v == 2 ? 265 : 275, si * .6f);
        say(p, p.f, e.x, e.y, 13, "E", p.red), say(p, p.f, f.x, f.y, 13, "F", ink);
        if (v) speed.from = v == 2 ? 132 : 262, speed.sweep = 146, speed.size *= p.k.font == Michroma ? .75f : 1.f, speed.sc.every = std::max(1, int(speed.sc.top / speed.sc.step / (v == 2 ? 4.f : 5.f) + .5f)), write_scale(p, speed); else small_scale(r, 265, true);
    } else {
        const float aside = v == 2 ? 8 : -8;
        c.shine = p.glow_of(0, .5f), pump(p, {l.x + aside, l.y + 24}, 9, low(s) ? p.red : ink), c.shine = 0, say(p, p.small, l.x + aside, l.y + 45, 12.5f, litres(s), ink);
        needle(p, l, v == 2 ? 45 - 140 * fuel(s) : 135 + 140 * fuel(s), -8, si * .85f, 3.6f, 9);
        Extra e[2]; const int k = extras(s, e);
        if (v) { speed.from = v == 2 ? 132 : 262, speed.sweep = 146; needle(p, r, angle(speed, shown_speed(s)), -8, si * .9f, 4, 10); for (int i = 0; i < k; ++i) say(p, p.small, r.x + (v == 2 ? 6.f : -6.f), r.y + 34 + 14 * float(i), 10, std::string(e[i].name) + " " + num(e[i].v * 100) + "%", ink); }
        else {
            for (int i = 0; i < k; ++i) say(p, p.small, r.x + 8, r.y + 26 + 15 * float(i), 11.5f, std::string(e[i].name) + " " + num(e[i].v * 100) + "%", ink);
            if (!k) say(p, p.small, r.x + 8, r.y + 30, 12, s.temp >= 0 ? num(s.temp) + " C" : "", ink);
            if (k || s.temp >= 0) needle(p, r, 265 + 140 * (k ? sat(e[k - 1].v) : sat((s.temp - 40) / 90)), -8, si * .85f, 3.6f, 9);
        }
    }
    const Dial d = rev_dial(p, m, in, in * .205f);
    if (p.face) {
        // the big one goes over the others, whole: kept apart from them by its shadow
        ground(p, m, 126, p.k.bezel, p.k.face), write_scale(p, d);
        say(p, p.small, m.x, m.y - in * .34f, 11, "x1000 rpm", p.soft(.75f)), maker(p, m.x, m.y - in * .22f, 7.5f);
        c.box(m.x - 42, m.y + 40, 84, 42, 5, hex(0x000000), hex(0x0B0C0D)), c.frame(m.x - 42, m.y + 40, 84, 42, 5, 1, hex(0x4A4D50), hex(0x1B1C1E));
    } else {
        say(p, F[BarlowBold], m.x + 12, m.y + 56, 30, num(shown_speed(s)), kWhite), say(p, F[Barlow], m.x + 12, m.y + 74, 9.5f, unit(s), hex(0xB9BEC3)), say(p, F[BarlowBold], m.x - 28, m.y + 60, 26, gear_of(s), p.accent);
        needle(p, m, angle(d, s.rpm), -20, in * .92f, 5.5f, 16);
    }
    lamps(p, {190, 232}, 25, 0, 7.6f, p.light() && p.n < .5f);
}

// ---- Arch: a low arch of light over the gear. 0: cut into cells, slanted wings; 1: one smooth band, thin; 2: two bands, revs over speed.
inline void arch(const Pen& p) {
    Canvas& c = p.c; const State& s = p.s; const int v = p.k.variant; const V o{240, 208}; const Col ink = p.ink; const Scale sc = rev_scale(p); const float hot = redline(p);
    const auto deg = [&](float x) { return 190 + 160 * sat(x / sc.top); };
    const float a = deg(s.rpm), r = 134, w = v == 0 ? 27.f : v == 1 ? 12.f : 15.f;
    const std::vector<V> rim = v == 1 ? std::vector<V>{{74, 34}, {130, 12}, {350, 12}, {406, 34}, {462, 150}, {450, 256}, {30, 256}, {18, 150}} : v == 2 ? std::vector<V>{{40, 90}, {120, 14}, {360, 14}, {440, 90}, {466, 200}, {420, 262}, {60, 262}, {14, 200}} : std::vector<V>{{60, 60}, {150, 14}, {330, 14}, {420, 60}, {472, 170}, {440, 262}, {40, 262}, {8, 170}};
    if (p.face) {
        c.poly(rim, fade(mix(p.body, kWhite, .05f), solid(p, .55f)), fade(mix(p.body, kBlack, .7f), solid(p, .55f)), 1.5f);
        for (size_t i = 0; i < rim.size(); ++i) c.line(rim[i], rim[(i + 1) % rim.size()], 2, i < 3 || i == 7 ? hex(0xA2A7AE) : hex(0x33363B));
        c.arc(o, r, w, 190, 350, hex(0x1E2126), mix(hex(0x1E2126), p.accent, .12f));
        c.shine = p.glow_of(.1f, .6f), c.arc(o, r + w * .5f + 4.5f, 2.6f, 190, deg(hot), ink, ink), c.arc(o, r + w * .5f + 4.5f, 5, deg(hot), 350, p.red, p.red), c.shine = 0;
        for (int i = 0; i <= int(sc.top / 1000 + .5f); ++i) { const V q = at(o, deg(float(i) * 1000), r + w * .5f + 19); say(p, p.f, q.x, q.y, 18, std::to_string(i), float(i) * 1000 >= hot ? hex(0xFF4A50) : ink); }
        if (v == 2) c.arc(o, r - 20, 6, 190, 350, hex(0x1E2126), hex(0x1E2126));
        c.poly({{122, 204}, {358, 204}, {336, 250}, {144, 250}}, mix(p.dial, kBlack, .04f), mix(p.dial, kBlack, .22f));
        maker(p, 240, 256.5f, 6.5f);
    } else {
        c.shine = .75f, c.arc(o, r, w, 190, a, mix(p.accent, kBlack, .6f), s.rpm >= hot ? hex(0xFF1430) : p.accent);
        if (v == 2) c.shine = .5f, c.arc(o, r - 20, 6, 190, 190 + 160 * frac(shown_speed(s), speed_scale(p).top), fade(ink, .3f), ink);
        c.shine = 0;
        if (v == 0) for (int i = 0; i < 60; ++i) c.line(at(o, 190 + 160 * float(i) / 60, r - 15), at(o, 190 + 160 * float(i) / 60, r + 15), 1.6f, hex(0x050506));
        else c.shine = 1, c.line(at(o, a, r - w * .5f - 5), at(o, a, r + w * .5f + 2), 3, kWhite), c.shine = 0;
        c.shine = .6f, c.text(F[Michroma], 236, 148, v == 2 ? 50 : 62, gear_of(s), kWhite, M, 0, v == 1 ? 0 : .22f), c.shine = 0;
        const Col on = p.light() ? hex(0x0B0C0E) : p.ink;
        c.text(F[Michroma], 262, 226, 28, num(shown_speed(s)), on, R, 0, .15f), c.text(F[Michroma], 272, 231, 12.5f, unit(s), mix(on, p.dial, .25f), L, 0, .15f);
        c.shine = p.glow_of(0, .5f), pump(p, {44, 210}, 8, low(s) ? p.red : ink), c.shine = 0;
        const auto wing = [&](float value, bool right, float inset, Col col) { for (int i = 0; i < 6; ++i) { const float y = 190 - float(i) * 13, x = 24 + inset + float(i) * 6.1f, ww = inset > 0 || value < -1 ? 9.f : 20.f; const bool lit = float(i) + .5f < value * 6 || (!i && value > .02f); const auto q = [&](float xx, float yy) { return V{right ? 480 - xx : xx, yy}; }; c.shine = lit ? .6f : 0, c.poly({q(x, y), q(x + ww, y), q(x + ww + 4.2f, y - 9), q(x + 4.2f, y - 9)}, lit ? col : hex(0x23262B), lit ? col : hex(0x23262B)); } c.shine = 0; };
        wing(fuel(s), false, 0, low(s) ? p.accent : ink), say(p, p.small, 74, 232, 12.5f, litres(s), ink);
        Extra e[2]; const int m = extras(s, e);
        if (m == 1) wing(e[0].v, true, 0, p.accent), say(p, p.small, 432, 210, 11.5f, e[0].name, ink), say(p, p.small, 406, 232, 12.5f, num(e[0].v * 100) + "%", ink);
        if (m == 2) wing(e[0].v, true, 12, p.accent), wing(e[1].v, true, .01f, ink), say(p, p.small, 424, 210, 10.5f, std::string(e[1].tiny) + " " + e[0].tiny, ink), say(p, p.small, 400, 232, 11.5f, num(e[1].v * 100) + " / " + num(e[0].v * 100), ink);
    }
    lamps(p, {184, 188}, 28, 0, 8.3f);
}

// ---- Brackets: a tall curve on each side, like ( ), revs left and speed right, and big figures between them. 0: needles outside; 1: filled bands; 2: straight and angular.
inline void brackets(const Pen& p) {
    Canvas& c = p.c; const State& s = p.s; const int v = p.k.variant; const Col ink = p.ink; const Scale rs = rev_scale(p), ss = speed_scale(p);
    const float cy = 132, R = 150, span = 84;  // each side covers span degrees around the horizontal
    const V cl{184, cy}, cr{296, cy};
    const auto place = [&](bool right, float f, float r) {  // f: 0 at the foot, 1 at the top
        if (v == 2) { const float y = cy + 98 - 196 * f, d = std::fabs(f - .5f) * 2, x = 184 - r + d * d * 26 + (d > .62f ? (d - .62f) * 60 : 0); return V{right ? 480 - x : x, y}; }
        const float a = span / 2 - span * f; return at(right ? cr : cl, right ? a : 180 - a, r); };
    if (p.face) {
        if (p.k.panel == NoPanel || p.k.panel == Glass) c.box(14, 14, 452, 236, 40, fade(mix(p.body, kWhite, .05f), .5f), fade(mix(p.body, kBlack, .6f), .5f)), c.frame(14, 14, 452, 236, 40, 1.6f, hex(0x8C949E, .8f), hex(0x2A2E34, .8f)); else slab(p, 14, 14, 452, 236, 40);
        for (int side = 0; side < 2; ++side) {
            const Scale& sc = side ? ss : rs; const int n = int(sc.top / sc.step + .5f);
            const int cells = 40;
            for (int i = 0; i < cells; ++i) { const float f = float(i) / float(cells), g = float(i + 1) / float(cells); const bool hot = !side && f * sc.top >= redline(p); c.shine = p.glow_of(0, .3f), c.line(place(side, f, R), place(side, g, R), v == 1 ? 13 : 2.2f, hot ? p.red : v == 1 ? hex(0x23272C) : p.soft(.8f)); }
            for (int i = 0; i <= n * 2; ++i) { const float f = float(i) / float(n * 2); c.shine = p.glow_of(.05f, .6f); if (v != 1 || i % 2 == 0) c.line(place(side, f, R - (i % 2 ? 6.f : 11.f)), place(side, f, R), i % 2 ? 1.1f : 2.2f, v == 1 ? hex(0x0A0B0D) : ink);
                if (i % 2 == 0 && i / 2 % (sc.every * (sc.top / sc.step > 12 && sc.every == 1 ? 2 : 1)) == 0) { const V q = place(side, f, R - (side ? 27.f : 23.f)); say(p, p.f, q.x, q.y, (side ? 14 : 18) * (p.k.font == Michroma ? .75f : 1.f), num(sc.step * float(i / 2) / (side ? 1.f : 1000.f)), !side && f * sc.top >= redline(p) ? hex(0xFF4A50) : ink); } }
        }
        c.shine = 0, say(p, p.small, 136, 241, 9, "x1000 rpm", p.soft(.6f)), say(p, p.small, 344, 241, 9, unit(s), p.soft(.6f)), maker(p, 240, 30, 7.5f);
    } else {
        const float fr = frac(s.rpm, rs.top), fs = frac(shown_speed(s), ss.top);
        for (int side = 0; side < 2; ++side) {
            const float f = side ? fs : fr; const Col col = !side && s.rpm >= redline(p) ? p.red : side ? mix(p.accent, kWhite, .25f) : p.accent;
            if (v == 1 || v == 2) { const int m = std::max(1, int(f * 40)); for (int i = 0; i < m && f > .003f; ++i) c.shine = .55f, c.line(place(side, f * float(i) / float(m), R), place(side, f * float(i + 1) / float(m), R), v == 1 ? 13 : 6, fade(col, .35f + .65f * float(i + 1) / float(m))); }
            const V q = place(side, f, R - 14), t = place(side, f, R + 9); c.shine = .9f, c.line(q, t, 4.5f, v == 0 ? p.pin : kWhite, 0, 3), c.shine = 0;
        }
        c.shine = .5f, c.text(p.f, 240, 88, 66, num(shown_speed(s)), mix(kWhite, ink, .3f)), c.shine = 0, say(p, p.small, 240, 124, 12, unit(s), p.soft(.7f));
        say(p, p.f, 240, 158, 34, gear_of(s), p.accent);
        Extra e[2]; const int m = extras(s, e); const float fx = m ? 0 : 37;
        c.shine = p.glow_of(0, .5f), pump(p, {176 + fx, 192}, 7.5f, low(s) ? p.red : ink), c.shine = 0;
        bar(c, 188 + fx, 188, 46, 7, fuel(s), low(s) ? p.red : ink, off_cell(p), Smooth, false, .4f), say(p, p.small, 203 + fx, 206, 11, litres(s), ink);
        for (int i = 0; i < m; ++i) say(p, p.small, 250, m == 1 ? 191.f : 188.f + 16 * float(i), 10, e[i].name, p.soft(.8f), L), bar(c, 286, (m == 1 ? 188.f : 185.f + 16 * float(i)), 26, 7, e[i].v, p.accent, off_cell(p), Smooth);
    }
    lamps(p, {184, 230}, 28, 0, 8);
}

// ---- Strip: a long flat speedometer in its panel. 0: a pointer that slides; 1: a ribbon that fills; 2: a needle that sweeps over a wide, low fan.
inline void strip(const Pen& p) {
    Canvas& c = p.c; const State& s = p.s; const int v = p.k.variant; const Col ink = p.ink; Scale sc = speed_scale(p); if (sc.top / sc.step > 8 && sc.step >= 20) sc.every = 2; const float x0 = 58, x1 = 422;
    const auto x = [&](float q) { return x0 + (x1 - x0) * std::clamp(q / sc.top, 0.f, 1.02f); };
    const float size = p.k.font == Limelight ? 16 : 18;
    const auto fan = [&](float q) { return 222 + 96 * std::clamp(q / sc.top, 0.f, 1.02f); };
    const auto on_fan = [&](float a, float r) { return V{240 + (r + 34) * std::cos(a * kPi / 180) * 1.2f, 214 + r * std::sin(a * kPi / 180) * .78f}; };
    if (p.face) {
        slab(p, 14, 40, 452, 196, 10);
        const auto window = [&](float wx, float wy, float ww, float hh) { c.box(wx, wy, ww, hh, 4, mix(p.dial, kWhite, .04f), mix(p.dial, kBlack, .35f)), c.frame(wx, wy, ww, hh, 4, 2.3f, hex(0xF2F3F4), hex(0x6B6D70)); };
        window(34, 60, 412, 104), window(34, 174, 116, 48), window(160, 174, 124, 48), window(294, 174, 152, 48);
        const int n = int(sc.top / sc.step + .5f), m = sc.minor;
        for (int i = 0; i <= n * m; ++i) {
            const float q = sc.step * float(i) / float(m); const bool b = i % m == 0; c.shine = p.glow_of(0, .8f);
            if (v == 2) c.line(on_fan(fan(q), 172), on_fan(fan(q), b ? 156.f : 164.f), b ? 2.4f : 1.1f, ink); else c.line({x(q), b ? 116.f : 122.f}, {x(q), 132}, b ? 2.4f : 1.1f, ink);
            if (b && i / m % sc.every == 0) { if (v == 2) { const V z = on_fan(fan(q), 141); c.text(p.f, z.x, z.y, size - 1, num(q), ink); } else c.text(p.f, x(q), 97, size, num(q), ink); }
        }
        if (v != 2) c.line({x0, 133}, {x1, 133}, 1.4f, ink);
        if (v == 1) c.shine = 0, c.box(x0, 138, x1 - x0, 8, 1, hex(0x000000), hex(0x26282A)), c.frame(x0, 138, x1 - x0, 8, 1, .8f, p.soft(.5f), p.soft(.5f));
        c.shine = 0, say(p, p.small, v == 2 ? 240 : 56, v == 2 ? 150 : 154, 11, unit(s), ink, v == 2 ? M : L);
        if (p.k.tag[0]) say(p, p.small, v == 2 ? 46 : 424, v == 2 ? 88 : 154, 11, p.k.tag, p.soft(.5f), v == 2 ? L : R);
        if (v == 2) maker(p, 46, 74, 8.5f, L); else maker(p, 240, 74, 8);
        say(p, p.small, 44, 187, 11, s.electric ? "BATT" : "FUEL", ink, L), c.shine = p.glow_of(0, .8f), c.line({46, 207}, {138, 207}, 1.2f, ink);
        for (int i = 0; i <= 4; ++i) c.line({46 + 23 * float(i), i % 2 ? 203.f : 200.f}, {46 + 23 * float(i), 207}, i % 2 ? 1.2f : 2, i ? ink : p.red);
        c.text(p.small, 46, 214, 9, "E", ink), c.text(p.small, 138, 214, 9, "F", ink), c.shine = 0, say(p, p.small, 170, 211, 10, "RPM", ink, L);
    } else {
        const float q = shown_speed(s);
        if (v == 1) c.shine = .5f, c.box(x0, 138.6f, x(q) - x0, 6.8f, 1, p.pin, mix(p.pin, kBlack, .25f)), c.shine = 0;
        else if (v == 2) { const V a = on_fan(fan(q), 122), b = on_fan(fan(q), 170); c.line({a.x + 1.5f, a.y + 2}, {b.x + 1.5f, b.y + 2}, 4, {0, 0, 0, .5f}, 2), c.shine = p.glow_of(.35f, .9f), c.line(a, b, 3.4f, p.pin, 0, 1.6f), c.shine = 0; }
        else { const float px = x(q); c.box(px - .5f, 86, 5, 60, 1.5f, {0, 0, 0, .5f}, {0, 0, 0, .5f}, 2), c.shine = p.glow_of(.35f, .9f), c.box(px - 1.8f, 84, 3.6f, 60, 1.2f, p.pin, mix(p.pin, kBlack, .15f)), c.shine = 0; }
        say(p, p.small, 142, 187, 11.5f, litres(s), ink, R), c.shine = p.glow_of(.35f, .9f), c.box(45 + 92 * fuel(s), 196, 2.6f, 17, 1, p.pin), c.shine = 0;
        const char* const names[] = {"R", "N", "1", "2", "3", "4", "5", "6", "7", "8"}; const int now = s.gear < 0 ? 0 : std::min(s.gear + 1, 9), first = std::max(0, now - 5);
        for (int i = 0; i < 6; ++i) { const int g = first + i; const bool on = g == now; c.shine = on ? p.glow_of(.35f, .9f) : p.glow_of(0, .25f), c.text(p.small, 175 + 19 * float(i), 189, on ? 21 : 15, drive_only(s) && g > 1 ? "D" : names[g], on ? p.pin : p.soft(.65f)); }
        c.shine = 0;
        const float top = rev_top(p);
        for (int i = 0; i < 14; ++i) { const float r = float(i) * top / 14; const bool on = s.rpm > r; c.shine = on ? p.glow_of(.1f, .8f) : 0, c.box(196 + 5.8f * float(i), 206, 4.2f, 10, .8f, on ? (r >= redline(p) ? p.red : ink) : (p.light() ? hex(0, .18f) : hex(0x2A2C29))); }
        c.shine = 0;
        Extra e[2];
        for (int i = 0, m = extras(s, e); i < m; ++i) say(p, p.small, 424 - 100 * float(i), 74, 10.5f, std::string(e[i].name) + " " + num(e[i].v * 100) + "%", p.pin, R);
    }
    lamps(p, {316, 198}, 27, 0, 9.4f, p.light());
}

// ---- Lcd: the electronic dashboards of the eighties. 0: a curve that climbs; 1: two fans of coloured blocks; 2: big figures over a flat bar.
inline void segment(Canvas& c, float x, float y, float w, float h, char ch, Col on, Col off) {
    static const uint8_t map[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
    const uint8_t m = ch >= '0' && ch <= '9' ? map[ch - '0'] : ch == 'R' ? 0x50 : ch == 'N' ? 0x54 : ch == 'D' ? 0x5E : 0; const float t = w * .17f, k = h / 2, g = t * .1f, lean = .1f;
    const auto seg = [&](float ax, float ay, float bx, float by, bool lit) { const auto p = [&](float qx, float qy) { return V{x + qx + (h - qy) * lean, y + qy}; }; c.shine = lit ? .9f : 0, c.line(p(ax, ay), p(bx, by), t, lit ? on : off); };
    seg(t + g, 0, w - t - g, 0, m & 1), seg(w, t + g, w, k - t - g, m & 2), seg(w, k + t + g, w, h - t - g, m & 4), seg(t + g, h, w - t - g, h, m & 8), seg(0, k + t + g, 0, h - t - g, m & 16), seg(0, t + g, 0, k - t - g, m & 32), seg(t + g, k, w - t - g, k, m & 64), c.shine = 0;
}
inline void digits(Canvas& c, float x, float y, float w, float h, float gap, const std::string& t, int n, Col on, Col off) {
    for (int i = 0; i < n; ++i) { const int k = int(t.size()) - n + i; segment(c, x + gap * float(i), y, w, h, k >= 0 ? t[size_t(k)] : ' ', on, off); }
}
inline void lcd(const Pen& p) {
    Canvas& c = p.c; const State& s = p.s; const int v = p.k.variant; const Col on = p.ink, side = p.accent, off = mix(hex(p.k.dial), p.ink, .1f); const float top = rev_top(p), hot = redline(p);
    if (p.face) {
        c.poly({{34, 46}, {446, 46}, {470, 236}, {10, 236}}, mix(p.body, kWhite, .06f), mix(p.body, kBlack, .55f), 2), c.poly({{46, 58}, {434, 58}, {456, 226}, {24, 226}}, p.dial, mix(p.dial, kBlack, .4f));
        if (v != 2) for (int i = 0; i < 11; ++i) { c.line({60 + float(i) * 36, 60}, {54 + float(i) * 37.2f, 224}, .7f, fade(on, .1f)); if (i < 6) c.line({44 - float(i) * 3.4f, 84 + float(i) * 27}, {436 + float(i) * 3.4f, 84 + float(i) * 27}, .7f, fade(on, .1f)); }
        maker(p, 240, 52, 6.5f, M);
        if (p.k.tag[0]) say(p, p.f, v == 0 ? 64 : v == 1 ? 240 : 420, v == 0 ? 192 : v == 1 ? 152 : 76, 9.5f, p.k.tag, fade(side, .85f), v == 0 ? L : v == 1 ? M : R);
    }
    const int thousands = int(top / 1000 + .5f);
    if (v == 0) {
        const auto y_of = [](float f) { return 170 - 92 * std::pow(f, .52f); };
        if (p.face) { for (int i = 0; i <= thousands; ++i) { const float f = float(i) / float(thousands); say(p, F[Barlow], 64 + 236 * f, y_of(f) - 11, 13, std::to_string(i), float(i) * 1000 >= hot ? p.red : side); } c.frame(304, 124, 130, 64, 3, 1.2f, fade(on, .45f), fade(on, .45f)), say(p, p.f, 414, 176, 10, unit(s), on); }
        else {
            for (int i = 0; i < 32; ++i) { const float f = float(i) / 31, r = f * top; const bool lit = s.rpm > r - 1 && s.rpm > 0, red = r >= hot; c.shine = lit ? .75f : 0, c.box(62 + 236 * f, y_of(f), 5.4f, 13 + 13 * f, 1, lit ? (red ? p.red : on) : red ? hex(0x2B1210) : off); }
            digits(c, 312, 136, 18, 40, 28, num(shown_speed(s)), 3, on, off), segment(c, 407, 134, 12, 25, gear_of(s)[0], side, mix(p.dial, side, .1f));
        }
    } else if (v == 1) {  // a fan of blocks on each side: speed and revs
        const auto fan = [&](V o, bool left, float f, float hot_at) { for (int i = 0; i < 24; ++i) { const float q = float(i) / 23, a = left ? 180 + 82 * q : 360 - 82 * q; const bool lit = f > q - .001f && f > .004f, red = q >= hot_at; c.shine = lit ? .7f : 0; const Col base = red ? p.red : q > .62f ? side : on; c.line(at(o, a, 62 + 10 * q), at(o, a, 96 + 12 * q), 5, lit ? base : mix(p.dial, base, .13f)); } c.shine = 0; };
        const Scale sc = speed_scale(p);
        if (!p.face) {
            fan({158, 184}, true, frac(shown_speed(s), sc.top), 2), fan({322, 184}, false, frac(s.rpm, top), hot / top);
            digits(c, 106, 146, 17, 36, 26, num(shown_speed(s)), 3, on, off), digits(c, 312, 150, 11, 26, 17, num(s.rpm / 100), 2, side, mix(p.dial, side, .1f));
            segment(c, 230, 92, 20, 40, gear_of(s)[0], side, mix(p.dial, side, .1f));
        } else say(p, p.f, 144, 196, 10, unit(s), on), say(p, p.f, 334, 192, 10, "x100 rpm", side), say(p, p.f, 240, 76, 9, "GEAR", side);
    } else {
        if (p.face) { say(p, p.f, 296, 160, 14, unit(s), on, L), say(p, p.f, 60, 76, 10, "x1000 rpm", side, L); for (int i = 0; i <= thousands; ++i) say(p, F[Barlow], 62 + 356 * float(i) / float(thousands), 116, 13, std::to_string(i), float(i) * 1000 >= hot ? p.red : side); c.line({56, 126}, {424, 126}, 1, fade(on, .3f)); }
        else {
            for (int i = 0; i < 44; ++i) { const float r = float(i) * top / 44; const bool lit = s.rpm > r, red = r >= hot; c.shine = lit ? .7f : 0, c.box(60 + 8.15f * float(i), 88, 6.2f, 18, 1, lit ? (red ? p.red : on) : red ? hex(0x2B1210) : off); }
            c.shine = 0, digits(c, 176, 136, 26, 56, 38, num(shown_speed(s)), 3, on, off), segment(c, 380, 138, 18, 38, gear_of(s)[0], side, mix(p.dial, side, .1f));
        }
    }
    // the foot is the same for all: fuel, lamps; boost above
    if (p.face) say(p, p.f, 44, 209, 10.5f, s.electric ? "BATT" : "FUEL", side, L);
    else {
        bar(c, 78, 203, 80, 12, fuel(s), low(s) ? p.red : on, off, Cells, false, .6f, 12), say(p, p.f, 228, 209, 11, litres(s), on, R);
        Extra e[2]; const int m = extras(s, e);
        for (int i = 0; i < m; ++i) {
            const float y = v == 0 ? 112 - 17 * float(i) : v == 2 ? 146 + 20 * float(i) : 76 + 14 * float(i), x = v == 0 ? 306 : v == 2 ? 44 : i ? 0.f : 0.f;
            if (v == 1) say(p, p.f, i ? 392 : 88, 76, 10.5f, std::string(e[i].name) + " " + num(e[i].v * 100) + "%", side);
            else say(p, p.f, x, y, 9.5f, e[i].name, side, L), bar(c, x + 38, y - 5, 84, 10, e[i].v, side, mix(p.dial, side, .12f), Cells, false, .6f, 12);
        }
    }
    lamps(p, {270, 209}, 36, 0, 9);
}

// ---- Screen: today's glass dashboards. 0: figures only, thin lines; 1: two rings of light; 2: angular, facing each other; 3: a wide bar over blocks.
inline void screen(const Pen& p) {
    Canvas& c = p.c; const State& s = p.s; const int v = p.k.variant; const Col ink = p.ink, quiet = p.soft(.55f), off = p.light() ? hex(0, .13f) : hex(0x2A2F36); const float rt = rev_top(p), hot = redline(p); const Scale sc = speed_scale(p);
    const float x = 14, y = 44, w = 452, h = 200;
    if (p.face) {
        c.box(x - 4, y - 4, w + 8, h + 8, 25, fade(mix(p.dial, kWhite, .05f), .6f), fade(mix(p.dial, kBlack, .25f), .6f)), c.frame(x - 4, y - 4, w + 8, h + 8, 25, 1.2f, hex(0x9BA2AA), hex(0x33373C));
        if (v == 1) c.disc({112, 136}, 84, mix(p.dial, p.accent, .1f), mix(p.dial, p.accent, .02f)), c.disc({368, 136}, 84, mix(p.dial, p.accent, .1f), mix(p.dial, p.accent, .02f));
        if (v == 0) maker(p, 240, 60, 7.5f);
        else if (v != 3) maker(p, 240, 60, 7);
        else maker(p, 448, 96, 7, R);
    }
    const Col warm = s.rpm >= hot ? p.red : p.accent;
    if (v == 0) {
        if (p.face) c.line({150, 78}, {150, 206}, 1, p.soft(.15f)), c.line({330, 78}, {330, 206}, 1, p.soft(.15f));
        else {
            c.shine = p.glow_of(.1f, .4f), c.text(p.f, 240, 118, 78, num(shown_speed(s)), ink), c.shine = 0, say(p, p.small, 240, 164, 14, unit(s), quiet);
            c.box(170, 186, 140, 5, 2.5f, off), c.shine = .5f, c.box(170, 186, 140 * frac(s.rpm, rt), 5, 2.5f, mix(p.accent, kWhite, .2f), warm), c.shine = 0;
            const char* row = drive_only(s) ? "RND" : "RN"; for (int i = 0; row[i]; ++i) { const bool on = drive_only(s) ? (s.gear < 0 ? 0 : s.gear == 0 ? 1 : 2) == i : (s.gear < 0 ? 0 : 1) == i && s.gear <= 0; say(p, p.f, 60 + 26 * float(i), 92, on ? 20 : 15, std::string(1, row[i]), on ? ink : quiet); }
            if (!drive_only(s)) say(p, p.f, 114, 92, s.gear > 0 ? 24 : 15, s.gear > 0 ? gear_of(s) : "D", s.gear > 0 ? p.accent : quiet);
        }
    } else if (v == 1) {
        const V a{112, 136}, b{368, 136}; const float R = 80;
        if (p.face) for (int k = 0; k < 2; ++k) {
            const V o = k ? b : a; Scale q = k ? rev_scale(p) : sc; const int n = int(q.top / q.step + .5f); if (n > 12) q.every = 2;
            c.arc(o, R, 7, 135, 405, off, off); if (k) c.arc(o, R, 7, 135 + 270 * hot / rt, 405, fade(p.red, .55f), fade(p.red, .55f));
            for (int i = 0; i <= n; ++i) if (i % q.every == 0) { const V z = at(o, 135 + 270 * float(i) / float(n), R - 15); say(p, p.f, z.x, z.y, 11.5f, num(q.step * float(i) / (k ? 1000.f : 1.f)), p.soft(.8f)); }
        } else {
            const float f = frac(shown_speed(s), sc.top), g = frac(s.rpm, rt);
            c.shine = .6f, c.arc(a, R, 7, 135, 135 + 270 * f, mix(p.accent, kBlack, .5f), mix(p.accent, kWhite, .25f)), c.arc(b, R, 7, 135, 135 + 270 * g, mix(p.accent, kBlack, .5f), warm);
            c.shine = 1, c.disc(at(a, 135 + 270 * f, R), 5.5f, kWhite), c.disc(at(b, 135 + 270 * g, R), 5.5f, kWhite), c.shine = 0;
            say(p, p.f, a.x, a.y - 4, p.k.font == Michroma ? 27 : 40, num(shown_speed(s)), ink), say(p, p.small, a.x, a.y + 24, 11, unit(s), quiet), say(p, p.f, b.x, b.y - 4, 42, gear_of(s), ink), say(p, p.small, b.x, b.y + 24, 11, "x1000 rpm", quiet);
        }
    } else if (v == 2) {  // speed left, revs right, each a bent line leaning to the middle
        const auto at_ = [&](bool right, float f) { const V pts[4] = {{150, 206}, {40, 168}, {40, 104}, {150, 72}}; const float t = f * 3; const int i = std::min(2, int(t)); const float u = t - float(i); const V q{mix(pts[i].x, pts[i + 1].x, u), mix(pts[i].y, pts[i + 1].y, u)}; return V{right ? 480 - q.x : q.x, q.y}; };
        const auto trace = [&](bool right, float f0, float f1, float width, Col a, Col b, float shine) { for (int i = 0; i < 30; ++i) { const float g0 = f0 + (f1 - f0) * float(i) / 30, g1 = f0 + (f1 - f0) * float(i + 1) / 30; c.shine = shine, c.line(at_(right, g0), at_(right, g1), width, mix(a, b, float(i) / 30)); } c.shine = 0; };
        if (p.face) {
            trace(false, 0, 1, 8, off, off, 0), trace(true, 0, 1, 8, off, off, 0), trace(true, hot / rt, 1, 8, p.red, p.red, .3f);
            for (int k = 0; k < 2; ++k) { const Scale q = k ? rev_scale(p) : sc; const int n = int(q.top / q.step + .5f); for (int i = 0; i <= n; ++i) if (i % q.every == 0) { V z = at_(k, float(i) / float(n)); const V m{k ? 340.f : 140.f, 138}; const float d = std::hypot(m.x - z.x, m.y - z.y); z = {z.x + (m.x - z.x) / d * 19, z.y + (m.y - z.y) / d * 17}; say(p, p.f, z.x, z.y, 12, num(q.step * float(i) / (k ? 1000.f : 1.f)), p.soft(.85f)); } }
        } else {
            trace(false, 0, frac(shown_speed(s), sc.top), 8, mix(p.accent, kBlack, .5f), mix(p.accent, kWhite, .2f), .5f), trace(true, 0, frac(s.rpm, rt), 8, mix(p.accent, kBlack, .5f), warm, .5f);
            for (int k = 0; k < 2; ++k) { const V z = at_(k, k ? frac(s.rpm, rt) : frac(shown_speed(s), sc.top)); c.shine = 1, c.disc(z, 6, p.pin), c.shine = 0, c.disc(z, 2.4f, kWhite); }
            say(p, p.f, 142, 134, p.k.font == Michroma ? 25 : 36, num(shown_speed(s)), ink), say(p, p.small, 142, 160, 11, unit(s), quiet), say(p, p.f, 340, 134, 42, gear_of(s), ink), say(p, p.small, 340, 160, 11, "x1000 rpm", quiet);
        }
    } else {
        const float bx = 34, bw = 412;
        if (p.face) { for (int i = 0; i <= int(rt / 1000 + .5f); ++i) say(p, p.f, bx + 4 + (bw - 8) * float(i) * 1000 / rt, 82, 13, std::to_string(i), float(i) * 1000 >= hot ? p.red : ink); c.box(32, 104, 132, 96, 9, p.soft(.06f)), c.box(174, 104, 132, 96, 9, p.soft(.06f)), c.box(316, 104, 132, 96, 9, p.soft(.06f)); }
        else {
            for (int i = 0; i < 52; ++i) { const float r = float(i) * rt / 52; const bool lit = s.rpm > r, red = r >= hot; c.shine = lit ? .6f : 0, c.box(bx + 7.92f * float(i), 56, 5.8f, 16, 1.4f, lit ? (red ? p.red : mix(p.accent, kWhite, .3f * float(i) / 52)) : red ? fade(p.red, .25f) : off); }
            c.shine = 0, say(p, p.f, 240, 142, 52, num(shown_speed(s)), ink), say(p, p.small, 240, 180, 12, unit(s), quiet), say(p, p.f, 382, 146, 54, gear_of(s), p.accent), say(p, p.small, 382, 184, 11, "GEAR", quiet);
        }
    }
    // fuel, boost and lamps, where each has room
    if (!p.face) {
        const float fx = v == 0 ? 38 : v == 3 ? 44 : v == 1 ? 205 : 202, fw = v == 0 ? 96 : v == 3 ? 108 : v == 1 ? 70 : 76, fy = v == 0 ? 134 : v == 3 ? 122 : 92;
        c.shine = p.glow_of(0, .4f), pump(p, {fx + 7, fy}, 7.5f, low(s) ? p.red : ink), c.shine = 0, say(p, p.small, fx + fw, fy, 11.5f, litres(s), ink, R), bar(c, fx, fy + 11, fw, 6, fuel(s), low(s) ? p.red : v == 1 || v == 2 ? ink : p.accent, off, Smooth, false, .4f);
        Extra e[2]; const int m = extras(s, e);
        for (int i = 0; i < m; ++i) { const float ex = v == 0 ? 346 : fx, ey = v == 0 ? 100 + 34 * float(i) : v == 3 ? 152 + 26 * float(i) : 126 + 28 * float(i); say(p, p.small, ex, ey, 11, e[i].name, quiet, L), say(p, p.small, ex + (v == 0 ? 96.f : fw), ey, 11, num(e[i].v * 100) + "%", ink, R), bar(c, ex, ey + 9, v == 0 ? 96.f : fw, 5, e[i].v, p.accent, off, Smooth, false, .5f); }
        if (v == 0) {
            float ey = 100 + 34 * float(m);
            if (!s.electric && ey < 170) say(p, p.small, 346, ey, 11, "RPM", quiet, L), say(p, p.small, 442, ey, 12, num(s.rpm), ink, R), ey += 34;
            if (s.temp >= 0 && ey < 170) say(p, p.small, 346, ey, 11, "ENGINE", quiet, L), say(p, p.small, 442, ey, 12, num(s.temp) + " C", ink, R);
        }
    }
    if (v == 3) lamps(p, {184, 222}, 28, 0, 8, p.light()); else lamps(p, {184, 224}, 28, 0, 8, p.light());
}

// ---- Classic: one big round speedometer with the rest around it. 0: small dials at its sides; 1: everything inside the one dial, alone; 2: four small dials in the corners of a square plate.
inline void classic(const Pen& p) {
    Canvas& c = p.c; const State& s = p.s; const int v = p.k.variant; const V o{240, v == 2 ? 128.f : 132.f}; const float R = v == 2 ? 104 : 118, in = inner(p.k.bezel, R); const Col ink = p.ink;
    const Dial d = speed_dial(p, o, in, in * .17f);
    if (p.face) {
        if (v == 0) slab(p, 18, 56, 444, 152, 60); else if (v == 2) slab(p, 34, 12, 412, 232, 14); else slab(p, 100, 2, 280, 268, 60);
        ground(p, o, R, p.k.bezel, p.k.face), write_scale(p, d);
        say(p, p.small, o.x, o.y - in * .42f, 11.5f, unit(s), p.soft(.85f)), maker(p, o.x, o.y - in * .27f, 8.5f);
        if (p.k.tag[0]) say(p, p.small, o.x, o.y + in * .66f, 9, p.k.tag, p.soft(.6f));
    }
    const Bezel sb = p.k.bezel == Tube ? Chrome : p.k.bezel; const float rt = rev_top(p);
    Extra e[2]; const int m = extras(s, e);
    if (v == 0) {
        mini(p, {72, 132}, 46, fuel(s), "E", "F", "", true, true, sb), mini(p, {408, 132}, 46, frac(s.rpm, rt), "0", num(rt / 1000).c_str(), "RPM", false, false, sb);
        if (!p.face) say(p, p.small, 72, 190, 11.5f, litres(s), panel_ink(p));
        if (!p.face && m) say(p, p.small, 408, 190, 11, std::string(e[m - 1].name) + " " + num(e[m - 1].v * 100) + "%", panel_ink(p));
        if (!p.face && m == 2) say(p, p.small, 408, 74, 11, std::string(e[0].name) + " " + num(e[0].v * 100) + "%", panel_ink(p));
    } else if (v == 2) {
        const float r = 32; const V q[4] = {{80, 58}, {400, 58}, {80, 198}, {400, 198}};
        mini(p, q[0], r, fuel(s), "E", "F", "", true, true, sb), mini(p, q[1], r, frac(s.rpm, rt), "0", num(rt / 1000).c_str(), "RPM", false, false, sb), mini(p, q[2], r, s.temp >= 0 ? sat((s.temp - 40) / 90) : -1, "C", "H", "TEMP", false, false, sb);
        if (m) mini(p, q[3], r, e[m - 1].v, "0", "1", e[m - 1].name, false, false, sb);
        else if (p.face) ground(p, q[3], r, sb, Plain), say(p, p.small, q[3].x, q[3].y + 17, 8.5f, "GEAR", ink);
        else say(p, F[BarlowBold], q[3].x, q[3].y - 4, 28, gear_of(s), ink);
        if (!p.face) say(p, p.small, 80, 102, 11.5f, litres(s), panel_ink(p));
        if (!p.face && m == 2) say(p, p.small, 400, 154, 11, std::string(e[0].name) + " " + num(e[0].v * 100) + "%", panel_ink(p));
    } else if (!p.face) {  // inside: fuel left, revs right, as thin arcs
        const float a = in * .48f; const Col off = p.light() ? hex(0, .15f) : hex(0xFFFFFF, .13f);
        c.arc(o, a, 4.5f, 150, 215, off, off), c.arc(o, a, 4.5f, 325, 390, off, off);
        c.shine = p.glow_of(.1f, .6f), c.arc(o, a, 4.5f, 150, 150 + 65 * fuel(s), low(s) ? p.red : p.accent, low(s) ? p.red : p.accent), c.arc(o, a, 4.5f, 390 - 65 * frac(s.rpm, rt), 390, s.rpm > redline(p) ? p.red : p.accent, p.accent), pump(p, at(o, 226, a), 6, ink), c.shine = 0;
        say(p, p.small, at(o, 314, a).x, at(o, 314, a).y, 8.5f, "RPM", ink);
        for (int i = 0; i < m; ++i) say(p, p.small, o.x, o.y + in * .78f - 12 * float(i), 9.5f, std::string(e[i].name) + " " + num(e[i].v * 100) + "%", ink);
    }
    if (!p.face) {
        const float yy = o.y + in * (v == 1 ? .3f : .44f);
        if (v == 1) say(p, p.small, o.x, o.y + in * .5f, 11, litres(s), ink), say(p, F[BarlowBold], o.x - 16, yy, 24, num(shown_speed(s)), ink, M), say(p, F[BarlowBold], o.x + 24, yy, 20, gear_of(s), mix(p.pin, ink, .15f));
        else c.box(o.x - 34, yy - 13, 68, 26, 4, hex(0x0B0B0A)), c.frame(o.x - 34, yy - 13, 68, 26, 4, 1, hex(0x6A6C6E), hex(0x2B2C2D)), say(p, F[BarlowBold], o.x - (v == 2 && !m ? 0 : 9), yy, 21, num(shown_speed(s)), hex(0xF1EDE0)), v == 2 && !m ? void() : say(p, F[BarlowBold], o.x + 23, yy, 19, gear_of(s), hex(0xFF9A3A));
        needle(p, o, angle(d, shown_speed(s)), -in * .16f, in * .95f, in * .05f, in * .11f);
    }
    if (v == 1 && p.k.panel == NoPanel) lamp_strip(p, {240, 268}, 34, 8.5f); else if (v == 1) lamp_strip(p, {240, 264}, 34, 8.5f); else lamp_strip(p, {240, v == 2 ? 260.f : 266.f}, 34, 8.5f);
}

// ---- Truck: speed and revs with two small gauges above each other. 0: small gauges in the middle; 1: one big dial and columns of light; 2: a screen in the middle.
inline void truck(const Pen& p) {
    Canvas& c = p.c; const State& s = p.s; const int v = p.k.variant; const Col ink = p.ink, on = panel_ink(p); Extra e[2]; const int m = extras(s, e);
    if (p.face) slab(p, 8, 20, 464, 218, 16);
    if (v == 1) {
        const V o{126, 126}; const float R = 98, in = inner(p.k.bezel, R); const Dial d = speed_dial(p, o, in, in * .19f);
        if (p.face) { ground(p, o, R, p.k.bezel, p.k.face), write_scale(p, d), say(p, p.small, o.x, o.y - in * .42f, 11.5f, unit(s), p.soft(.85f)), maker(p, o.x, o.y - in * .26f, 7.5f); c.box(238, 36, 216, 152, 8, mix(p.dial, kWhite, .03f), mix(p.dial, kBlack, .35f)), c.frame(238, 36, 216, 152, 8, 1.6f, hex(0xB9BDC2), hex(0x3B3E42)); say(p, p.small, 290, 178, 10.5f, "RPM", ink), say(p, p.small, 336, 178, 10.5f, s.electric ? "BATT" : "FUEL", ink), say(p, p.small, 382, 178, 10.5f, "TEMP", ink); }
        else {
            say(p, F[BarlowBold], o.x, o.y + in * .5f, 30, num(shown_speed(s)), ink), needle(p, o, angle(d, shown_speed(s)), -in * .15f, in * .94f, 5.5f, in * .14f), say(p, F[BarlowBold], 257, 60, 30, gear_of(s), p.pin);
            const float f[3] = {frac(s.rpm, rev_top(p)), fuel(s), s.temp >= 0 ? sat((s.temp - 20) / 110) : 0}, hot = redline(p) / rev_top(p);
            for (int k = 0; k < 3; ++k) for (int i = 0; i < 13; ++i) { const float q = float(i) / 13; const bool lit = f[k] > q, bad = k == 0 ? q >= hot : k == 1 ? low(s) : q > .84f; c.shine = lit ? .6f : 0, c.box(280 + 46 * float(k), 156 - 9.2f * float(i), 22, 6.6f, 1, lit ? (bad ? p.red : p.accent) : p.light() ? hex(0, .13f) : hex(0x2A2E33)); }
            c.shine = 0, say(p, p.small, 430, 60, 11, s.temp >= 0 ? num(s.temp) + " C" : "", ink), say(p, p.small, 346, 204, 13, litres(s), on);
            for (int i = 0; i < m; ++i) say(p, p.small, 430, 100 + 38 * float(i), 10, e[i].name, ink), say(p, F[BarlowBold], 430, 116 + 38 * float(i), 15, num(e[i].v * 100) + "%", p.accent);
        }
    } else {
        const V o[2] = {{104, 124}, {376, 124}}; const float R = 90, in = inner(p.k.bezel, R); const Dial a = speed_dial(p, o[0], in, in * .2f), b = rev_dial(p, o[1], in, in * .25f); const Bezel sb = p.k.bezel == Tube ? Chrome : p.k.bezel;
        if (p.face) ground(p, o[0], R, p.k.bezel, p.k.face), ground(p, o[1], R, p.k.bezel, p.k.face), write_scale(p, a), write_scale(p, b), say(p, p.small, o[0].x, o[0].y - in * .42f, 11, unit(s), p.soft(.85f)), say(p, p.small, o[1].x, o[1].y - in * .42f, 10, "x1000 rpm", p.soft(.8f)), maker(p, o[0].x, o[0].y - in * .25f, 7);
        else say(p, F[BarlowBold], o[0].x, o[0].y + in * .52f, 27, num(shown_speed(s)), ink), say(p, F[BarlowBold], o[1].x, o[1].y + in * .52f, 29, gear_of(s), p.light() ? ink : p.pin), needle(p, o[0], angle(a, shown_speed(s)), -in * .15f, in * .94f, 5, in * .15f), needle(p, o[1], angle(b, s.rpm), -in * .15f, in * .94f, 5, in * .15f);
        if (v == 0) {
            mini(p, {240, 66}, 35, fuel(s), "E", "F", "", true, true, sb), mini(p, {240, 158}, 35, s.temp >= 0 ? sat((s.temp - 40) / 90) : -1, "C", "H", "TEMP", false, false, sb);
            if (!p.face) say(p, p.small, 240, 112, 11.5f, litres(s), on);
            if (!p.face) for (int i = 0; i < m; ++i) say(p, p.small, 240, m == 2 ? 204 + 13 * float(i) : 208.f, 10.5f, std::string(e[i].name) + " " + num(e[i].v * 100) + "%", on);
        } else {
            if (p.face) c.box(202, 40, 76, 160, 6, hex(0x05070A), hex(0x0B0D11)), c.frame(202, 40, 76, 160, 6, 1.2f, hex(0x5C6269), hex(0x1D2024));
            else { const Col w = mix(hex(0xE6EBF0), p.ink, p.light() ? 0 : .4f); c.shine = p.glow_of(0, .4f), pump(p, {240, 58}, 9, low(s) ? p.red : w), c.shine = 0, bar(c, 210, 76, 60, 9, fuel(s), low(s) ? p.red : p.accent, hex(0x2A2E33), Cells), say(p, p.small, 240, 98, 11, litres(s), w); if (s.temp >= 0) say(p, p.small, 240, 124, 10, "ENGINE", fade(w, .6f)), say(p, F[BarlowBold], 240, 140, 15, num(s.temp) + " C", w); for (int i = 0; i < m; ++i) say(p, p.small, 240, 164 + 17 * float(i), 10, std::string(e[i].name) + " " + num(e[i].v * 100) + "%", p.accent); }
        }
    }
    lamp_strip(p, {240, 255}, 36, 9.4f);
}

// ---- Moto: a small cockpit at the right of the space. 0: rev counter and a screen; 1: one chrome dial on the tank; 2: a flat colour screen; 3: a plain strip; 4: two small dials side by side.
inline void moto(const Pen& p) {
    Canvas& c = p.c; const State& s = p.s; const int v = p.k.variant; const Col ink = p.ink; Extra e[2]; const int m = extras(s, e);
    if (v == 0) {
        const V o{206, 128}; const float R = 104, in = inner(p.k.bezel, R); const Dial d = rev_dial(p, o, in, in * .22f);
        if (p.face) c.poly({{250, 44}, {436, 44}, {462, 76}, {446, 206}, {250, 206}}, mix(p.body, kWhite, .08f), mix(p.body, kBlack, .5f), 1), c.poly({{306, 58}, {430, 58}, {448, 80}, {435, 193}, {296, 193}}, mix(hex(0xB9C4BE), hex(0x0A1012), p.n), mix(hex(0x9DABA4), hex(0x05090A), p.n)), ground(p, o, R, p.k.bezel, p.k.face), write_scale(p, d), say(p, p.small, o.x, o.y + in * .5f, 10.5f, "x1000 rpm", p.soft(.7f)), maker(p, o.x, o.y + in * .66f, 7.5f);
        else {
            const Col lcd = mix(hex(0x14201A), p.accent, p.n), off = fade(lcd, .08f);
            needle(p, o, angle(d, s.rpm), -16, in * .93f, 5, 13), digits(c, 322, 72, 20, 42, 31, num(shown_speed(s)), 3, lcd, off), c.text(F[Saira], 428, 124, 11, unit(s), lcd, paint::R), segment(c, 326, 138, 14, 28, gear_of(s)[0], lcd, off);
            if (s.fuel >= 0) bar(c, 356, 140, 72, 9, fuel(s), low(s) ? p.red : lcd, off, Cells), c.text(F[Saira], 428, 160, 11, litres(s), lcd, paint::R);
            if (m) c.text(F[Saira], 428, 178, 10, extras_line(e, m), lcd, paint::R);
        }
        lamp_strip(p, {330, 234}, 32, 8.5f);
    } else if (v == 1) {
        const V o{330, 122}; const float R = 112, in = inner(p.k.bezel, R); const Dial d = speed_dial(p, o, in, in * .18f);
        if (p.face) ground(p, o, R, p.k.bezel, p.k.face), write_scale(p, d), say(p, p.small, o.x, o.y - in * .42f, 11, unit(s), p.soft(.85f)), maker(p, o.x, o.y - in * .26f, 9);
        else {
            const float a = in * .48f; const Col off = p.light() ? hex(0, .15f) : hex(0xFFFFFF, .13f), hot = s.rpm > redline(p) ? p.red : p.accent;
            c.arc(o, a, 4, 152, 215, off, off), c.arc(o, a, 4, 325, 388, off, off), c.shine = p.glow_of(.1f, .6f), c.arc(o, a, 4, 152, 152 + 63 * fuel(s), low(s) ? p.red : p.accent, low(s) ? p.red : p.accent), c.arc(o, a, 4, 388 - 63 * frac(s.rpm, rev_top(p)), 388, hot, hot), pump(p, at(o, 226, a), 6, ink), c.shine = 0, say(p, p.small, at(o, 314, a).x, at(o, 314, a).y, 8.5f, "RPM", ink);
            c.box(o.x - 34, o.y + in * .3f, 68, 26, 4, hex(0x0B0B0A)), c.frame(o.x - 34, o.y + in * .3f, 68, 26, 4, 1, hex(0x6A6C6E), hex(0x2B2C2D)), say(p, F[BarlowBold], o.x - 9, o.y + in * .3f + 13, 21, num(shown_speed(s)), hex(0xF1EDE0)), say(p, F[BarlowBold], o.x + 23, o.y + in * .3f + 13, 19, gear_of(s), hex(0xFF9A3A));
            say(p, p.small, o.x, o.y + in * .66f, 11, litres(s), ink); if (m) say(p, p.small, o.x, o.y + in * .8f, 9, extras_line(e, m), ink);
            needle(p, o, angle(d, shown_speed(s)), -in * .16f, in * .95f, 5, 12);
        }
        lamp_strip(p, {330, 257}, 32, 8.5f);
    } else if (v == 2) {
        const float x = 196, y = 56, w = 270, h = 166, rt = rev_top(p), hot = redline(p);
        if (p.face) { c.box(x - 5, y - 5, w + 10, h + 10, 16, fade(mix(p.dial, kWhite, .05f), .6f), fade(mix(p.dial, kBlack, .25f), .6f)), c.frame(x - 5, y - 5, w + 10, h + 10, 16, 1.2f, hex(0x9BA2AA), hex(0x33373C)); for (int i = 0; i <= int(rt / 1000 + .5f); i += rt > 12000 ? 2 : 1) say(p, p.f, x + 18 + 234 * float(i) * 1000 / rt, y + 42, 11.5f, std::to_string(i), float(i) * 1000 >= hot ? p.red : p.soft(.8f)); maker(p, x + 18, y + h - 12, 7, L); }
        else {
            for (int i = 0; i < 36; ++i) { const float r = float(i) * rt / 36, q = float(i) / 36; const bool lit = s.rpm > r, red = r >= hot; c.shine = lit ? .6f : 0, c.box(x + 16 + 6.6f * float(i), y + 30 - 8 - 10 * q, 5, 8 + 10 * q, 1, lit ? (red ? p.red : p.accent) : p.light() ? hex(0, .12f) : hex(0x2A2F36)); }
            c.shine = 0, say(p, p.f, x + 96, y + 86, 58, num(shown_speed(s)), ink), say(p, p.small, x + 96, y + 122, 12, unit(s), p.soft(.6f)), say(p, p.f, x + 212, y + 84, 50, gear_of(s), p.accent);
            c.shine = p.glow_of(0, .4f), pump(p, {x + 172, y + 124}, 7, low(s) ? p.red : ink), c.shine = 0, bar(c, x + 184, y + 121, 68, 6, fuel(s), low(s) ? p.red : ink, p.light() ? hex(0, .13f) : hex(0x2A2F36), Smooth), say(p, p.small, x + 252, y + 139, 11, litres(s), ink, R);
            if (m) say(p, p.small, x + 252, y + 154, 9.5f, extras_line(e, m), p.accent, R);
        }
        lamp_strip(p, {331, 249}, 32, 8.5f);
    } else if (v == 3) {  // the small rugged computer of a dirt bike or a quad
        const float rt = rev_top(p), hot = redline(p);
        const Col lcd = mix(mix(hex(p.k.ink_n), kWhite, .3f), hex(p.k.ink_n), p.n), off = fade(lcd, .08f), trim = mix(p.body, kWhite, .12f);
        if (p.face) {
            const std::vector<V> rim{{218, 78}, {446, 78}, {468, 98}, {456, 206}, {434, 222}, {230, 222}, {208, 206}, {196, 98}};
            c.poly({{222, 82}, {442, 82}, {464, 102}, {452, 208}, {430, 225}, {234, 225}, {212, 208}, {200, 102}}, {0, 0, 0, .5f}, {0, 0, 0, .5f}, 5);
            c.poly(rim, mix(hex(0x2C2E30), hex(0x141516), p.n), hex(0x08090A), 1.5f);
            for (size_t i = 0; i < rim.size(); ++i) c.line(rim[i], rim[(i + 1) % rim.size()], 1.6f, i < 2 || i == 7 ? hex(0x858A90) : hex(0x2A2C2F));
            c.poly({{205, 108}, {211, 108}, {219, 196}, {213, 200}}, trim, mix(trim, kBlack, .4f)), c.poly({{459, 108}, {453, 108}, {445, 196}, {451, 200}}, trim, mix(trim, kBlack, .4f));
            c.poly({{222, 90}, {442, 90}, {448, 98}, {438, 200}, {226, 200}, {216, 98}}, mix(hex(0x121614), mix(p.dial, kBlack, .4f), p.n), hex(0x060807), 1);
            for (int i = 0; i <= int(rt / 1000 + .5f); i += rt > 8000 ? 2 : 1) say(p, p.small, 232 + 200 * float(i) * 1000 / rt, 131, 9.5f, std::to_string(i), float(i) * 1000 >= hot ? p.red : fade(lcd, .75f));
            for (const V q : {V{226, 212}, V{438, 212}}) c.disc(q, 3.4f, hex(0x9BA0A6), hex(0x34373A)), c.line({q.x - 2, q.y - 1.5f}, {q.x + 2, q.y + 1.5f}, 1, {0, 0, 0, .7f});
            Col name = hex(0xA8ADB3);
            maker(p, 332, 211, 8, M, &name);
        } else {
            for (int i = 0; i < 40; ++i) {
                const float q = float(i) / 40, r = q * rt, tall = 7 + 15 * q; const bool lit = s.rpm > r, red = r >= hot;
                c.shine = lit ? p.glow_of(.25f, .7f) : 0, c.box(232 + 5 * float(i), 122 - tall, 3.6f, tall, .6f, lit ? red ? p.red : lcd : fade(red ? p.red : lcd, .12f));
            }
            c.shine = 0;
            digits(c, 232, 142, 23, 44, 31, num(shown_speed(s)), 3, lcd, off), c.text(F[Saira], 333, 180, 12, unit(s), fade(lcd, .8f), L);
            c.frame(331, 140, 30, 32, 4, 1.2f, fade(lcd, .4f), fade(lcd, .4f)), say(p, F[BarlowBold], 346, 156, 24, gear_of(s), lcd);
            if (s.fuel >= 0) c.shine = p.glow_of(0, .4f), pump(p, {380, 149}, 6, low(s) ? p.red : lcd), c.shine = 0, bar(c, 392, 145, 40, 8, fuel(s), low(s) ? p.red : lcd, fade(lcd, .12f), Cells, false, .4f, 6), c.text(F[Saira], 433, 166, 11, litres(s), lcd, paint::R);
            if (m) c.text(F[Saira], 433, 183, 9.5f, extras_line(e, m), lcd, paint::R);
            else if (s.temp >= 0) c.text(F[Saira], 433, 183, 10.5f, num(s.temp) + " C", fade(lcd, .8f), paint::R);
        }
        lamp_strip(p, {332, 246}, 32, 8.5f);
    } else {
        const V o[2] = {{250, 128}, {404, 128}}; const float R = 72, in = inner(p.k.bezel, R); Dial a = speed_dial(p, o[0], in, in * .21f), b = rev_dial(p, o[1], in, in * .23f);
        if (b.sc.top > 10000) b.sc.every = 2;
        if (a.sc.top > 180) a.sc.every = std::max(a.sc.every, 2);
        if (p.face) { c.box(o[0].x, 112, 154, 34, 8, mix(p.body, kWhite, .1f), mix(p.body, kBlack, .5f)); for (const Dial& d : {a, b}) ground(p, d.o, R, p.k.bezel, p.k.face), write_scale(p, d); say(p, p.small, o[0].x, o[0].y - in * .38f, 10, unit(s), p.soft(.8f)), say(p, p.small, o[1].x, o[1].y - in * .38f, 9, "x1000 rpm", p.soft(.75f)), maker(p, o[1].x, o[1].y + in * .74f, 6.5f); }
        else say(p, F[BarlowBold], o[0].x, o[0].y + in * .5f, 22, num(shown_speed(s)), ink), say(p, F[BarlowBold], o[1].x, o[1].y + in * .46f, 23, gear_of(s), p.light() ? ink : p.pin), needle(p, o[0], angle(a, shown_speed(s)), -10, in * .93f, 4.2f, 10), needle(p, o[1], angle(b, s.rpm), -10, in * .93f, 4.2f, 10);
        if (p.face) c.box(232, 206, 190, 20, 10, hex(0x141517), hex(0x070708)), c.frame(232, 206, 190, 20, 10, 1, hex(0x6E7277), hex(0x2A2C2F));
        else { const Col w = hex(0xE6EBF0); pump(p, {248, 216}, 6, low(s) ? p.red : w), bar(c, 260, 213, 76, 6, fuel(s), low(s) ? p.red : w, hex(0x33383E), Smooth), say(p, p.small, 412, 216, 11, m ? num(fuel(s) * 100) + "%  " + e[0].tiny + " " + num(e[0].v * 100) : litres(s), w, paint::R); }
        lamp_strip(p, {327, 250}, 32, 8.5f);
    }
}

// ---- Cycle: a handlebar computer; also for what is rowed or pushed.
inline void cycle(const Pen& p) {
    Canvas& c = p.c; const State& s = p.s; const float x = 338, y = 168, w = 122, h = 84;
    if (p.face) c.box(x, y + 3, w, h, 16, {0, 0, 0, .5f}, {0, 0, 0, .5f}, 5), c.box(x, y, w, h, 16, mix(p.body, kWhite, .15f), mix(p.body, kBlack, .35f)), c.box(x + 9, y + 9, w - 18, h - 28, 6, mix(hex(0xB9C6B9), p.dial, p.n), mix(hex(0xA2B1A2), mix(p.dial, kBlack, .3f), p.n)), maker(p, x + w / 2, y + h - 10, 7.5f);
    else { const Col lcd = mix(hex(0x152018), p.ink, p.n); digits(c, x + 20, y + 18, 16, 34, 24, num(shown_speed(s)), p.k.vmax > 99 ? 3 : 2, lcd, fade(lcd, .08f)), c.text(F[Saira], x + w - 17, y + 46, 11, p.k.variant ? "kn" : unit(s), lcd, R); }
}

// ---- Marine: white or dark dials with knots. 0: two big ones; 1: one, and a screen; 2: small, for jet skis and dinghies.
inline float knots(const State& s) { return s.kmh * .53996f; }
inline void marine(const Pen& p) {
    Canvas& c = p.c; const State& s = p.s; const int v = p.k.variant; const Col ink = p.ink; Extra e[2]; const int m = extras(s, e); const float kt = std::ceil(float(p.k.vmax) * .54f / 10) * 10; const Scale ks{kt, 10, kt > 60 ? 2 : 5, kt > 90 ? 2 : 1};
    const float R = v == 0 ? 92 : v == 1 ? 104 : 80, in = inner(p.k.bezel, R); const V o{v == 0 ? 106.f : v == 1 ? 128.f : 372.f, v == 2 ? 124.f : 122.f}; const Dial d{o, in, float(p.k.from), float(p.k.sweep), ks, 0, 1, in * .2f};
    if (p.face) {
        if (v == 0) slab(p, 8, 20, 464, 206, 24); else if (v == 1) slab(p, 14, 12, 452, 222, 30);
        ground(p, o, R, p.k.bezel, p.k.face), write_scale(p, d), say(p, p.small, o.x, o.y - in * .42f, 11, "KNOTS", p.soft(.85f)), maker(p, o.x, o.y - in * .26f, 7);
    } else say(p, F[BarlowBold], o.x, o.y + in * .5f, in * .32f, num(knots(s)), ink), needle(p, o, angle(d, knots(s)), -in * .15f, in * .94f, in * .06f, in * .14f);
    const Col on = panel_ink(p);
    if (v == 0) {
        const V q{374, 122}; const Dial b = rev_dial(p, q, in, in * .23f); const Bezel sb = p.k.bezel == Tube ? Chrome : p.k.bezel;
        if (p.face) ground(p, q, R, p.k.bezel, p.k.face), write_scale(p, b), say(p, p.small, q.x, q.y - in * .42f, 10, "x1000 rpm", p.soft(.8f));
        else say(p, F[BarlowBold], q.x, q.y + in * .5f, 26, s.gear < 0 ? "R" : s.gear == 0 ? "N" : "F", ink), needle(p, q, angle(b, s.rpm), -in * .15f, in * .94f, 5, in * .14f);
        mini(p, {240, 92}, 38, fuel(s), "E", "F", "", true, true, sb);
        if (!p.face) { say(p, p.small, 240, 144, 12, litres(s), on); for (int i = 0; i < m; ++i) say(p, p.small, 240, 164 + 14 * float(i), 10.5f, std::string(e[i].name) + " " + num(e[i].v * 100) + "%", on); }
    } else if (v == 1) {
        const float x = 250, y = 34, w = 198, h = 160, rt = rev_top(p);
        if (p.face) c.box(x, y, w, h, 9, hex(0x071018), hex(0x04080C)), c.frame(x, y, w, h, 9, 1.4f, hex(0x9BA2AA), hex(0x33373C)), say(p, F[Saira], x + 14, y + 18, 10.5f, "ENGINE", hex(0x7F93A6), L), say(p, F[Saira], x + 14, y + 66, 10.5f, "HEADING", hex(0x7F93A6), L), say(p, F[Saira], x + 14, y + 114, 10.5f, "FUEL", hex(0x7F93A6), L);
        else {
            const Col w1 = hex(0xE8F2FA); const char* const names[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
            bar(c, x + 14, y + 32, 124, 14, frac(s.rpm, rt), s.rpm > redline(p) ? p.red : p.accent, hex(0x1B2733), Fine), say(p, F[Saira], x + w - 14, y + 18, 13, num(s.rpm) + " rpm", w1, paint::R), say(p, F[BarlowBold], x + 168, y + 40, 24, s.gear < 0 ? "R" : s.gear == 0 ? "N" : "F", p.accent);
            const float hd = s.heading; for (int i = -5; i <= 5; ++i) { const float at_ = std::floor(hd / 10) * 10 + 10 * float(i), dx = (at_ - hd) * 1.7f; if (std::fabs(dx) < 80) c.line({x + w / 2 + dx, y + 84}, {x + w / 2 + dx, y + 90}, 1.2f, fade(w1, .6f)); }
            c.poly({{x + w / 2 - 5, y + 80}, {x + w / 2 + 5, y + 80}, {x + w / 2, y + 86}}, p.accent, p.accent), say(p, F[Saira], x + w - 14, y + 66, 13, num(hd) + " " + names[int(hd / 45 + .5f) & 7], w1, paint::R);
            bar(c, x + 14, y + 128, w - 28, 14, fuel(s), low(s) ? p.red : p.accent, hex(0x1B2733), Cells, false, .5f, 14), say(p, F[Saira], x + w - 14, y + 114, 13, litres(s), w1, paint::R);
            for (int i = 0; i < m; ++i) say(p, p.small, 350, 210 + 13 * float(i), 11, std::string(e[i].name) + " " + num(e[i].v * 100) + "%", on);
        }
    } else if (!p.face) {
        c.shine = p.glow_of(.1f, .6f), c.arc(o, in * .47f, 4, 145, 215, p.light() ? hex(0, .15f) : hex(0xFFFFFF, .13f), hex(0, .15f)), c.arc(o, in * .47f, 4, 145, 145 + 70 * fuel(s), low(s) ? p.red : p.accent, low(s) ? p.red : p.accent), c.shine = 0;
        say(p, p.small, o.x, o.y + in * .74f, 9.5f, litres(s), ink);
    }
    if (v == 2) lamp_strip(p, {372, 226}, 30, 8); else lamp_strip(p, {240, 253}, 36, 9.4f);
}

// The horizon of a glass cockpit, in a window around (0, 0): it stays level while the aircraft pitches and banks.
inline void horizon(Canvas& c, V o, float half_w, float above, float below, float pitch, float roll, bool ground, Col line) {
    const float a = roll * .0174533f, sn = std::sin(a), cs = std::cos(a), per = 1.8f, down = pitch * per;  // per: points to a degree
    const auto put = [&](float x, float y) { return V{o.x + x * cs + y * sn, o.y - x * sn + y * cs}; };  // x along the horizon, y to the ground
    const auto depth = [&](V p) { return (p.x - o.x) * sn + (p.y - o.y) * cs - down; };  // above 0: ground
    if (ground) {
        const V box[] = {{o.x - half_w, o.y - above}, {o.x + half_w, o.y - above}, {o.x + half_w, o.y + below}, {o.x - half_w, o.y + below}};
        std::vector<V> earth;
        for (int i = 0; i < 4; ++i) {
            const V p = box[i], q = box[(i + 1) % 4];
            const float d = depth(p), e = depth(q);
            if (d >= 0) earth.push_back(p);
            if ((d >= 0) != (e >= 0)) earth.push_back({p.x + (q.x - p.x) * d / (d - e), p.y + (q.y - p.y) * d / (d - e)});
        }
        if (earth.size() > 2) c.poly(earth, hex(0x7A5230), hex(0x55371E));
    }
    // a piece of a line, cut off at the window
    const auto rule = [&](float x0, float x1, float y, float width, Col col) {
        V p = put(x0, y), q = put(x1, y);
        float from = 0, to = 1;
        for (const auto& [start, way, lo, hi] : {std::array{p.x, q.x - p.x, o.x - half_w, o.x + half_w}, std::array{p.y, q.y - p.y, o.y - above, o.y + below}}) {
            if (std::fabs(way) < 1e-4f) { if (start < lo || start > hi) return; continue; }
            const float u = (lo - start) / way, w = (hi - start) / way;
            from = std::max(from, std::min(u, w)), to = std::min(to, std::max(u, w));
        }
        if (from < to) c.line({p.x + (q.x - p.x) * from, p.y + (q.y - p.y) * from}, {p.x + (q.x - p.x) * to, p.y + (q.y - p.y) * to}, width, col);
    };
    if (ground) rule(-400, 400, down, 1.5f, kWhite); else rule(-90, -22, down, 1.6f, line), rule(22, 90, down, 1.6f, line);
    for (int i = -9; i <= 9; ++i) if (const float y = down + float(i) * 10 * per; i && std::fabs(y) < 56) rule(i % 2 ? -14.f : -24.f, i % 2 ? 14.f : 24.f, y, 1.2f, fade(line, .8f));
}
// ---- Plane: 0: round dials, airspeed, height and compass; 1: a glass display with moving tapes; 2: green on black, military.
inline void plane(const Pen& p) {
    Canvas& c = p.c; const State& s = p.s; const int v = p.k.variant; const Col ink = p.ink; const float kn = knots(s), ft = s.alt * 3.2808f; Extra e[2]; const int m = extras(s, e);
    if (v == 0) {
        const float R = 74, in = inner(p.k.bezel, R); const float kt = std::ceil(float(p.k.vmax) * .54f / 40) * 40; const V o[3] = {{86, 108}, {240, 108}, {394, 108}};
        const Dial a{o[0], in, -60, 320, {kt, kt > 200 ? 40.f : 20.f, 4, 1}, kt * .86f, 1, in * .21f}, b{o[1], in, -90, 360, {10, 1, 5, 1}, 0, 1, in * .25f};
        if (p.face) {
            slab(p, 4, 22, 472, 208, 14); for (const V& q : o) ground(p, q, R, p.k.bezel, p.k.face);
            write_scale(p, a); write_scale(p, b);
            c.disc(at(o[1], 270, in * .73f), 0.1f, p.dial); say(p, p.small, o[0].x, o[0].y - in * .3f, 9.5f, "AIRSPEED", p.soft(.8f)), say(p, p.small, o[0].x, o[0].y + in * .3f, 9.5f, "KNOTS", p.soft(.8f)), say(p, p.small, o[1].x, o[1].y - in * .32f, 9.5f, "ALT x100 FT", p.soft(.8f)), maker(p, 240, 204, 8);
        } else {
            needle(p, o[0], angle(a, kn), -9, in * .92f, 4.4f, 9);
            c.box(o[1].x - 26, o[1].y + in * .22f, 52, 17, 3, hex(0x0B0B0A)), say(p, F[BarlowBold], o[1].x, o[1].y + in * .22f + 8.5f, 14, num(ft), hex(0xF1EDE0));
            Pen q = p; q.pin = p.light() ? hex(0x15171A) : hex(0xF2F4F6); needle(q, o[1], -90 + 360 * std::fmod(std::max(0.f, ft), 10000.f) / 10000, 0, in * .55f, 7, 0), needle(q, o[1], -90 + 360 * std::fmod(std::max(0.f, ft), 1000.f) / 1000, -9, in * .92f, 4, 9);
            const char* const names[] = {"N", "3", "6", "E", "12", "15", "S", "21", "24", "W", "30", "33"};
            for (int i = 0; i < 36; ++i) { const float g = float(i) * 10 - s.heading - 90; c.shine = p.glow_of(.05f, .6f), c.line(at(o[2], g, in * (i % 3 ? .9f : .85f)), at(o[2], g, in * .98f), i % 3 ? 1 : 2, ink); if (i % 3 == 0) { const V z = at(o[2], g, in * .7f); c.text(p.small, z.x, z.y, 13.5f, names[i / 3], i % 9 ? ink : p.pin); } }
            c.shine = p.glow_of(.2f, .7f), c.poly({{o[2].x, o[2].y - 26}, {o[2].x + 5, o[2].y - 6}, {o[2].x + 24, o[2].y + 6}, {o[2].x + 4, o[2].y + 4}, {o[2].x + 3, o[2].y + 18}, {o[2].x + 9, o[2].y + 24}, {o[2].x - 9, o[2].y + 24}, {o[2].x - 3, o[2].y + 18}, {o[2].x - 4, o[2].y + 4}, {o[2].x - 24, o[2].y + 6}, {o[2].x - 5, o[2].y - 6}}, p.pin, p.pin), c.shine = 0;
            const Col on = panel_ink(p); pump(p, {26, 204}, 7, low(s) ? p.red : on), bar(c, 38, 200, 76, 8, fuel(s), low(s) ? p.red : on, panel_light(p) ? hex(0, .2f) : hex(0x33383E), Smooth), say(p, p.small, 122, 204, 11.5f, litres(s), on, L);
            say(p, p.small, 330, 204, 11, "RPM", on, L), bar(c, 356, 200, 100, 8, frac(s.rpm, rev_top(p)), p.accent, panel_light(p) ? hex(0, .2f) : hex(0x33383E), Smooth);
        }
        lamp_strip(p, {240, 253}, 36, 9.4f);
    } else {
        const float x = 40, y = 20, w = 400, h = 212, cx = 240, cy = 118; const Col line = v == 2 ? ink : hex(0xF2F6FA);
        if (p.face) {
            c.box(x - 8, y - 8, w + 16, h + 16, 16, mix(hex(0x3B3E43), p.body, .5f), hex(0x141518)), c.frame(x - 8, y - 8, w + 16, h + 16, 16, 1.6f, hex(0x9BA2AA), hex(0x33373C));
            c.box(x, y, w, h, 8, v == 2 ? hex(0x040A06) : hex(0x0A1016), v == 2 ? hex(0x020503) : hex(0x05080B));
            if (v == 1) c.box(cx - 92, y + 10, 184, 162, 0, hex(0x2F7FC4), hex(0x9CCBEA));
            c.box(x + 10, y + 10, 62, 162, 4, hex(0xFFFFFF, .08f)), c.box(x + w - 78, y + 10, 68, 162, 4, hex(0xFFFFFF, .08f)), say(p, F[Saira], x + 41, y + 184, 9.5f, "KNOTS", fade(line, .7f)), say(p, F[Saira], x + w - 44, y + 184, 9.5f, "FEET", fade(line, .7f)), maker(p, cx, y - 2, 6.5f);
        } else {
            const float mid = y + 109;  // level with the figures at the sides; the aircraft's mark stays there
            horizon(c, {cx, mid}, 92, 99, 63, s.pitch, s.roll, v == 1, line);
            c.shine = .4f, c.line({cx - 40, mid}, {cx - 14, mid}, 4, p.accent), c.line({cx - 14, mid}, {cx, mid + 8}, 3, p.accent), c.line({cx, mid + 8}, {cx + 14, mid}, 3, p.accent), c.line({cx + 14, mid}, {cx + 40, mid}, 4, p.accent), c.shine = 0;
            const auto tape = [&](float tx, float tw, float value, float step, float per, bool right) { for (int i = -5; i <= 5; ++i) { const float q = std::floor(value / step) * step + step * float(i), yy = cy + 11 - (q - value) * per; if (q < 0 || yy < y + 18 || yy > y + 164) continue; const float a = sat(std::fabs(yy - cy - 11) / 16 - .3f); c.line({right ? tx + 2 : tx + tw - 8, yy}, {right ? tx + 8 : tx + tw - 2, yy}, 1.4f, fade(line, a)), c.text(F[Saira], right ? tx + 12 : tx + tw - 12, yy, 11.5f, num(q), fade(line, a * .85f), right ? L : R); } };
            tape(x + 10, 62, kn, 20, 1.5f, false), tape(x + w - 78, 68, ft, 100, .3f, true);
            c.box(x + 8, cy - 2, 62, 26, 4, hex(0)), c.frame(x + 8, cy - 2, 62, 26, 4, 1.4f, p.accent, p.accent), say(p, F[BarlowBold], x + 40, cy + 11, 21, num(kn), line), c.box(x + w - 76, cy - 2, 68, 26, 4, hex(0)), c.frame(x + w - 76, cy - 2, 68, 26, 4, 1.4f, p.accent, p.accent), say(p, F[BarlowBold], x + w - 42, cy + 11, 20, num(ft), line);
            const char* const names[] = {"N", "3", "6", "E", "12", "15", "S", "21", "24", "W", "30", "33"};
            for (int i = 0; i < 36; ++i) { float dx = float(i) * 10 - s.heading; dx -= 360 * std::round(dx / 360); if (std::fabs(dx) > 38) continue; const float px = cx + dx * 2.3f; c.line({px, y + 178}, {px, y + (i % 3 ? 182.f : 185.f)}, 1.3f, fade(line, .8f)); if (i % 3 == 0) c.text(F[Saira], px, y + 194, 12, names[i / 3], i % 9 ? line : p.accent); }
            c.poly({{cx - 5, y + 173}, {cx + 5, y + 173}, {cx, y + 179}}, p.accent, p.accent), pump(p, {x + 16, y + 200}, 6, low(s) ? p.red : line), bar(c, x + 26, y + 197, 40, 6, fuel(s), low(s) ? p.red : line, hex(0xFFFFFF, .15f), Smooth), say(p, F[Saira], x + 72, y + 200, 10.5f, litres(s), line, L);
            say(p, F[Saira], x + w - 118, y + 200, 10, "N1", fade(line, .7f), L), bar(c, x + w - 100, y + 197, 88, 6, frac(s.rpm, rev_top(p)), p.accent, hex(0xFFFFFF, .15f), Smooth);
            for (int i = 0; i < m; ++i) say(p, F[Saira], cx, y + 24 + 12 * float(i), 10, std::string(e[i].name) + " " + num(e[i].v * 100) + "%", line);
        }
        lamp_strip(p, {240, 260}, 34, 8.6f);
    }
}

// ---- Cart: a small plate for machines and carts. 0: a half dial; 1: figures and bars.
inline void cart(const Pen& p) {
    Canvas& c = p.c; const State& s = p.s; const Col ink = p.ink, on = panel_ink(p); const float x = 230, y = 66, w = 236, h = 150;
    if (p.face) slab(p, x, y, w, h, 14);
    const Scale sc = speed_scale(p); const float rt = rev_top(p); Extra e[2]; const int m = extras(s, e);
    if (p.k.variant == 0) {
        const V o{x + 76, y + 88}; const Dial d{o, 56, 180, 180, sc, 0, 1, 11.5f};
        if (p.face) c.disc(o, 64, mix(p.dial, kWhite, .06f), mix(p.dial, kBlack, .3f)), c.ring(o, 64, 3, hex(0xC9D0D8), hex(0x3B4047)), write_scale(p, d), maker(p, x + w - 14, y + h - 10, 6.5f, R, const_cast<Col*>(&on));
        else say(p, F[BarlowBold], o.x, o.y + 28, 24, num(shown_speed(s)), ink), say(p, p.small, o.x, o.y + 47, 9.5f, unit(s), p.soft(.8f)), needle(p, o, angle(d, shown_speed(s)), -8, 52, 4, 8);
    } else if (p.face) c.box(x + 14, y + 16, 124, 104, 7, mix(hex(0xB4C2B4), p.dial, p.n), mix(hex(0x9BAA9B), mix(p.dial, kBlack, .3f), p.n)), maker(p, x + 76, y + h - 14, 7.5f, M, const_cast<Col*>(&on));
    else { const Col lcd = mix(hex(0x152018), p.ink, p.n); digits(c, x + 34, y + 36, 22, 48, 34, num(shown_speed(s)), 2, lcd, fade(lcd, .08f)), c.text(F[Saira], x + 128, y + 106, 12, unit(s), lcd, R), c.shine = 0; }
    if (!p.face) {
        const float q = x + 150; say(p, F[BarlowBold], q + 35, y + 30, 30, gear_of(s), panel_light(p) ? on : p.pin);
        const Col off = panel_light(p) ? hex(0, .2f) : hex(0xFFFFFF, .16f);
        pump(p, {q + 7, y + 62}, 7, low(s) ? p.red : on), bar(c, q + 18, y + 58, 54, 8, fuel(s), low(s) ? p.red : on, off, Cells), say(p, p.small, q + 72, y + 77, 11, litres(s), on, R);
        say(p, p.small, q, y + 98, 10, "RPM", on, L), bar(c, q + 24, y + 94, 48, 8, frac(s.rpm, rt), s.rpm > redline(p) ? p.red : on, off, Cells); if (s.temp >= 0 && !m) say(p, p.small, q + 72, y + 118, 10.5f, num(s.temp) + " C", on, R); for (int i = 0; i < m; ++i) say(p, p.small, q + 72, y + 116 + 13 * float(i), 10, std::string(e[i].name) + " " + num(e[i].v * 100) + "%", on, R);
    }
    lamp_strip(p, {x + w / 2, 240}, 34, 8.6f);
}

// ---- The boost gauge: a small dial of its own at the left of the instrument, only on what has a turbo or a supercharger.
constexpr float kPod = 41, kPodY = 190;
inline void pod_round(const Pen& p, V o) {
    Canvas& c = p.c; const Bezel b = p.k.bezel == Tube || p.k.bezel == Knurled ? Chrome : p.k.bezel == NoBezel || p.k.bezel == Open ? Thin : p.k.bezel;
    const float in = inner(b, kPod), from = 150, sweep = 240;
    if (p.face) {
        const Face f = p.k.face == TwoTone || p.k.face == Ringed ? Plain : p.k.face;
        ground(p, o, kPod, b, f);
        c.shine = p.glow_of(.05f, .6f);
        c.arc(o, in * .9f, in * .07f, from + sweep * .8f, from + sweep, p.red, p.red);
        for (int i = 0; i <= 10; ++i) { const float a = from + sweep * float(i) / 10; c.line(at(o, a, in * (i % 5 ? .8f : .7f)), at(o, a, in * .94f), i % 5 ? 1.2f : 2.2f, i > 8 ? p.red : p.ink); }
        c.shine = 0;
        say(p, p.small, o.x, o.y + in * .58f, 9.5f, p.s.blower ? "S/C" : "TURBO", p.ink);
    } else needle(p, o, from + sweep * sat(p.s.turbo), -in * .2f, in * .82f, 3.2f, 6.5f);
}
enum PodStyle : uint8_t { Round, Fan, Leds, Pillar, Halo, Chevrons, Stairs };
// Which kind suits the instrument: a needle for what has needles, a bar beside screens and old electronics, light alone beside the newest.
inline PodStyle pod_style(const Look& k) {
    const bool modern = k.font == Orbitron || k.font == Oxanium || k.font == Rajdhani || k.font == Saira || k.font == CondItalic;
    const bool bare = k.bezel == NoBezel || k.bezel == Open || k.bezel == Accent || k.bezel == Thin;
    switch (k.family) {
    case Arch: return Halo;
    case Brackets: return Chevrons;
    case Lcd: return Leds;
    case Screen: return k.variant == 0 ? Pillar : k.variant == 1 ? Halo : k.variant == 2 ? Stairs : Chevrons;
    case Strip: return Fan;
    case Classic: return k.variant == 2 ? Fan : Round;
    case Truck: return modern && bare ? Pillar : k.variant == 1 ? Fan : Round;
    case Cart: return k.variant ? Leds : Round;
    case Moto: return k.variant == 3 ? Leds : k.variant == 2 || k.variant == 4 ? Halo : modern && bare ? Stairs : Round;
    case Marine: return k.variant == 2 ? Leds : Round;
    case Solo: return modern && bare ? Halo : Round;
    default: return modern && bare ? Stairs : Round;
    }
}
inline void pod_plate(const Pen& p, float x, float y, float w, float h, float r, float a) {
    Canvas& c = p.c;
    c.box(x + 1, y + 2, w, h, r, {0, 0, 0, .35f}, {0, 0, 0, .35f}), c.box(x, y, w, h, r, fade(mix(p.dial, kWhite, p.light() ? .2f : .06f), a), fade(mix(p.dial, kBlack, .3f), a));
    c.frame(x, y, w, h, r, 1.2f, fade(p.ink, .35f), fade(p.ink, .15f));
}
inline void pod(const Pen& p, V o) {
    Canvas& c = p.c;
    const PodStyle style = pod_style(p.k);
    if (style == Round) return pod_round(p, o);
    const char* const name = p.s.blower ? "S/C" : "TURBO";
    const float v = sat(p.s.turbo), a = solid(p, .6f);
    const Col on = p.k.family == Lcd || p.k.family == Moto || p.k.family == Cart || p.k.family == Marine ? p.ink : p.accent.r + p.accent.g + p.accent.b < .5f ? p.ink : p.accent, off = fade(p.ink, p.light() ? .16f : .12f);
    const auto part = [&](int i, int n) { return p.face || float(i) + .5f <= v * float(n) || (!i && v > .03f); };  // is this one lit (or being written)
    const auto tone = [&](int i, int n) { return p.face ? off : float(i) >= float(n) * .8f ? p.red : on; };
    if (style == Fan) {  // a plate with a needle that swings over it, as beside a strip speedometer
        const float w = 76, h = 54; const V q{o.x, o.y + 19};
        if (p.face) {
            pod_plate(p, o.x - w / 2, o.y - h / 2, w, h, 5, a);
            c.shine = p.glow_of(.05f, .6f), c.arc(q, 34, 1.4f, 212, 328, p.ink, p.ink), c.arc(q, 31, 3, 305, 328, p.red, p.red);
            for (int i = 0; i <= 8; ++i) { const float g = 212 + 116 * float(i) / 8; c.line(at(q, g, i % 4 ? 30.f : 27.f), at(q, g, 34), i % 4 ? 1.1f : 2, i > 6 ? p.red : p.ink); }
            c.shine = 0, say(p, p.small, o.x, o.y + 19, 9, name, p.ink);
        } else needle(p, q, 212 + 116 * v, 13, 32, 2.6f, 0);
    } else if (style == Leds) {  // a column of cells, as on an old digital panel
        const float w = 46, x = o.x - w / 2 + 10, y = o.y - 38; const int n = 10;
        if (p.face) pod_plate(p, x, y, w, 76, 4, a), say(p, p.small, x + w / 2, o.y + 31, 9, name, p.ink);
        for (int i = 0; i < n; ++i) if (part(i, n)) c.shine = p.face ? 0 : p.glow_of(.3f, .8f), c.box(x + 9, o.y + 18 - 5.6f * float(i), w - 18, 4, .6f, tone(i, n), tone(i, n));
    } else if (style == Pillar) {  // glass that fills, as on a screen
        const float w = 40, x = o.x - w / 2 + 14, y = o.y - 40, top = y + 9, tall = 50;
        if (p.face) {
            pod_plate(p, x, y, w, 80, 10, a), c.box(x + 9, top, 11, tall, 5.5f, off, off), say(p, p.small, x + w / 2, o.y + 30, 9, name, p.ink);
            for (int i = 0; i <= 4; ++i) c.line({x + 25, top + 3 + (tall - 6) * float(i) / 4}, {x + (i % 2 ? 29.f : 32.f), top + 3 + (tall - 6) * float(i) / 4}, 1.2f, i ? p.ink : p.red);
        } else if (v > .02f) { const float q = std::max(8.f, tall * v); c.shine = p.glow_of(.3f, .8f), c.box(x + 9, top + tall - q, 11, q, 5.5f, v > .8f ? p.red : mix(on, kWhite, .25f), on); }
    } else if (style == Halo) {  // an open ring of light
        const float r = 34, from = 140, sweep = 260;
        if (p.face) c.disc(o, 40, fade(p.dial, .62f), fade(mix(p.dial, kBlack, .4f), .62f)), c.ring(o, 40, 1, fade(p.ink, .3f), fade(p.ink, .1f)), c.arc(o, r, 5, from, from + sweep, off, off), c.shine = p.glow_of(.1f, .5f), c.arc(o, r - 6, 1.2f, from + sweep * .8f, from + sweep, p.red, p.red), c.shine = 0, say(p, p.small, o.x, o.y + 1, 11, name, p.ink);
        else if (v > .01f) c.shine = p.glow_of(.4f, .9f), c.arc(o, r, 5, from, from + sweep * v, mix(on, kBlack, .25f), v > .8f ? p.red : on), c.disc(at(o, from + sweep * v, r), 3.6f, mix(v > .8f ? p.red : on, kWhite, .6f));
    } else if (style == Chevrons) {  // arrows that light one after another
        const int n = 6;
        if (p.face) pod_plate(p, o.x - 18, o.y - 41, 58, 82, 9, .6f), say(p, p.small, o.x + 11, o.y + 32, 9.5f, name, p.ink);
        for (int i = 0; i < n; ++i) if (part(i, n)) {
            const float y = o.y + 20 - 10 * float(i), w = 13 + 1.6f * float(i); const V m{o.x + 11, y - 7};
            const Col col = p.face ? fade(p.ink, .2f) : tone(i, n);
            c.shine = p.face ? 0 : p.glow_of(.4f, .9f), c.line({m.x - w, y}, m, 4, col), c.line(m, {m.x + w, y}, 4, col);
        }
    } else {  // steps that grow to the right
        const int n = 9;
        if (p.face) pod_plate(p, o.x - 41, o.y - 33, 82, 74, 8, .6f), say(p, p.small, o.x + 34, o.y + 32, 9.5f, name, p.ink, R);
        for (int i = 0; i < n; ++i) if (part(i, n)) {
            const float x = o.x - 34 + 7.4f * float(i), h = 7 + 4.6f * float(i), base = o.y + 22;
            const Col col = p.face ? fade(p.ink, .2f) : tone(i, n);
            c.shine = p.face ? 0 : p.glow_of(.35f, .85f), c.poly({{x, base}, {x + 5, base}, {x + 5 + h * .12f, base - h}, {x + h * .12f, base - h}}, col, p.face ? col : mix(col, kBlack, .2f));
        }
    }
    c.shine = 0;
}
inline float size_of(const Look& k) {  // the small ones are drawn a little larger
    return k.family == Moto || k.family == Cycle || k.family == Cart || (k.family == Marine && k.variant == 2) || (k.family == Classic && k.variant == 1) ? 1.1f : 1;
}
inline void draw_alone(Canvas& c, const Look& k, const State& s, bool face);
// Where the boost gauge goes: beside whatever this instrument has at its height. x is its middle.
inline float pod_x(const Look& k, const State& s) {
    Canvas c(480, 284, .5f);
    draw_alone(c, k, s, true);
    int left = c.w / 2;
    for (int y = int((kPodY - kPod) / 2); y < int((kPodY + kPod) / 2); ++y)
        for (int x = 0; x < left; ++x)
            if (c.px[size_t(y * c.w + x) * 4 + 3] > .3f) left = x;
    return float(left) * 2 - kPod - 4;
}
inline float room(float pod) { return std::max(0.f, kPod + 6 - pod); }  // what the canvas needs more at its left
inline void draw_alone(Canvas& c, const Look& k, const State& s, bool face) {
    static constexpr void (*all[])(const Pen&) = {twin, solo, triple, arch, brackets, strip, lcd, screen, classic, truck, moto, cycle, marine, plane, cart};
    all[k.family](Pen(c, k, s, face));
}
inline void draw(Canvas& c, const Look& k, const State& s, bool face, float pod_at = 0) {
    const Pen p(c, k, s, face);
    draw_alone(c, k, s, face);
    if (s.turbo >= 0) {
        Pen q = p;  // two kinds keep their colours for a strip or a screen: their gauge is plain black
        if (k.family == Arch) q.dial = hex(0x15171A);
        if (k.family == Moto && k.variant == 3) q.dial = hex(0x101412), q.ink = q.pin = mix(mix(hex(k.ink_n), kWhite, .3f), hex(k.ink_n), p.n);
        pod(q, {pod_at, kPodY});
    }
    c.glow(8.5f, face ? 1.f * p.n + .1f : 1.05f * p.n + .25f);
}
}  // namespace dials
