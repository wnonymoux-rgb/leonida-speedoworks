// Draws dials to PNG: preview <fonts> <out> <scale> [names file]  -- every look by day and by night
#define STB_TRUETYPE_IMPLEMENTATION
#include "dials.hpp"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#include <chrono>
#include <fstream>
#include <iterator>
#include <atomic>
#include <cstdlib>
#include <thread>
using namespace dials;
struct Named { const char* name; Look k; float tank; bool electric; int extras; };
static const Named kAll[] = {
#include LOOKS
};
int main(int argc, char** argv) {
    const std::string fonts = argv[1], out = argv[2]; const float scale = std::stof(argv[3]);
    const char* const files[] = {"Barlow-Medium", "Barlow-SemiBold", "BarlowCondensed-Medium", "BarlowCondensed-SemiBoldItalic", "Michroma-Regular", "Saira", "Oxanium", "Jost", "Arimo", "Limelight-Regular", "Rajdhani-SemiBold", "Orbitron", "Righteous-Regular", "Oswald", "PoiretOne-Regular"};
    for (int i = 0; i < kFonts; ++i) { std::ifstream f(fonts + "/" + files[i] + ".ttf", std::ios::binary); if (!F[i].load({std::istreambuf_iterator<char>(f), {}})) printf("font %s?\n", files[i]); }
    F[Poiret].heavier = .8f;
    std::atomic<int> next{0}; const int total = int(std::size(kAll)) * 2; double live = 0;
    std::vector<std::thread> pool;
    for (int w = 0; w < 4; ++w) pool.emplace_back([&] { for (int j; (j = next++) < total;) {
        const Named& d = kAll[j / 2]; const int k = j % 2; State s;
        const float hot = d.k.red, f = k ? .8f : .42f;
        s.kmh = float(d.k.vmax) * (k ? .56f : .27f), s.rpm = hot * f, s.redline = 0, s.gear = d.electric ? 1 : k ? 4 : 2, s.fuel = k ? .48f : .75f, s.tank = d.tank, s.temp = 88, s.electric = d.electric;
        if (d.k.family == Cycle) s.fuel = -1, s.tank = 0;
        if ((getenv("ALL") ? 3 : d.extras) & 1) s.turbo = k ? .8f : .3f;
        if ((getenv("ALL") ? 3 : d.extras) & 2) s.nitro = k ? .45f : 1;
        s.handbrake = !k, s.lights = k, s.siren = k, s.alarm = !k, s.alt = k ? 412 : 95, s.heading = k ? 212 : 47, s.pitch = k ? 7 : -4, s.roll = k ? 24 : -12, s.blower = getenv("SC"), s.night = float(k), s.t = .1f;
        const float pod = s.turbo >= 0 ? pod_x(d.k, s) : 480; const float sz = scale * size_of(d.k); Canvas a(480, 284, sz, room(pod)), b(480, 284, sz, room(pod)); draw(a, d.k, s, true, pod); draw(b, d.k, s, false, pod);
        std::vector<uint8_t> px(size_t(a.w * a.h * 4));
        for (size_t i = 0; i < px.size(); i += 4) { const float al = b.px[i + 3]; float o[4]; for (int q = 0; q < 4; ++q) o[q] = b.px[i + q] + a.px[i + q] * (1 - al); for (int q = 0; q < 3; ++q) px[i + q] = uint8_t(sat(o[3] > 0 ? o[q] / o[3] : 0) * 255 + .5f); px[i + 3] = uint8_t(sat(o[3]) * 255 + .5f); }
        stbi_write_png((out + "/" + d.name + (k ? "-night" : "-day") + ".png").c_str(), a.w, a.h, 4, px.data(), a.w * 4);
    } });
    for (auto& t : pool) t.join();
}
