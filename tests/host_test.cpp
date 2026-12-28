// The plugin with a pretend VISE and a pretend game: what it reads, what it draws, when it hides. Usage: host_test.exe [film]
#include "vise.h"
#include <windows.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
struct Car { uint64_t model = 0; float kmh = 0, rpm = 0, red = 7000, load = 0, fuel = .6f, tank = 60, nitro = -1; int gear = 1, next = -9; bool cvt = false; bool engine = true, hand = false, siren = false, alarm = false, electric = false; int lights = 0; uint32_t blower = 0, hood = 0; };
static Car car; static bool in_car = false, driver = true, cutscene = false, phone = false, cinema = false, down = false, image_ok = true, trap = false; static float gas = 0, whistling = -1; static int hour = 12, timer_ = 0; static float heading = 0, z = 0, pitch = 0, roll = 0;
static int good = 0, bad = 0, natives = 0; static std::string last_log, summary, hints, gears; static std::map<uint64_t, int> odd;
static vise_event_fn shop_event; static bool unheard = false; static vise_tick_fn tick; static vise_hud_fn hud;
static void VISE_CALL lg(void*, vise_log_level_t l, vise_str_view_t m) { last_log.assign(m.data, m.len); if (last_log.find("drove") != std::string::npos) summary = last_log; if (last_log.find("boost needle") != std::string::npos) gears = last_log; if (last_log.find("key hints") != std::string::npos) hints = last_log; printf("   log%d %s\n", int(l), last_log.c_str()); }
static vise_status_t VISE_CALL reg(void*, vise_tick_fn f, void*, vise_handle_t* h) { tick = f; *h = {1, 1}; return VISE_OK; }
static vise_status_t VISE_CALL unreg(void*, vise_handle_t) { return VISE_OK; }
static vise_status_t VISE_CALL reghud(void*, vise_hud_fn f, void*, vise_handle_t* h) { hud = f; *h = {2, 1}; return VISE_OK; }
static vise_status_t VISE_CALL sub(void*, vise_str_view_t n, vise_event_fn f, void*, vise_handle_t* h) { if (std::string(n.data, n.len) == "vise:vehicle_shop") shop_event = f; *h = {3, 1}; return VISE_OK; }
static vise_status_t VISE_CALL unsub(void*, vise_handle_t h) { unheard = h.id == 3; return VISE_OK; }
static uint64_t bits(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static vise_status_t VISE_CALL nat(void*, uint64_t h, vise_native_ctx_v1* c) {
    ++natives; c->return_count = 2; c->returns[0] = c->returns[1] = 0; uint64_t& r = c->returns[0];
    switch (h) {
    case 0x6471F11FF69D8A77: r = 11, c->returns[1] = 22; break;
    case 0xE5D157829F6B52FE: if (in_car) r = 33, c->returns[1] = car.model; break;
    case 0x6DEF2C9A2589560C: r = car.model; break;
    case 0x8F49AC9944BF22DD: r = driver ? 11 : 5, c->returns[1] = 22; break;
    case 0x5ACC207E04945AEF: r = bits(car.kmh / 3.6f); break;
    case 0xC69FD0AC27EBDCDC: r = bits(car.rpm); break;
    case 0x9D3825FF88C2ACF0: *reinterpret_cast<float*>(c->args[2]) = car.tank, *reinterpret_cast<float*>(c->args[3]) = car.tank * car.fuel; break;
    case 0x2BDACD959D4223F0: r = car.hand; break; case 0xD33613CFE552CF8A: r = car.engine; break; case 0x2BD8340A7E0612F6: r = car.siren; break; case 0xBADBA0A62170658B: r = car.alarm; break;
    case 0x67AB7A0838693A63: r = c->args[2] == 0xE3A0BAC9 ? car.lights > 1 : car.lights > 0; break; case 0x869C1F4818C690F1: r = car.lights; break;
    case 0xCAC43A3DF62352DD: r = car.nitro >= 0; break; case 0x5F92584040AFFA8B: r = c->args[2] == 0xDA2AA669 ? car.blower : c->args[2] == 0x659DA09B ? car.hood : 0; break;
    case 0x3D4E6E6637D30DF7: r = hour; break; case 0x47DC2440B1E9DDCE: r = 0; break; case 0x582C0998B0981713: r = timer_; break;
    case 0x5729033625EDA6F2: r = cutscene; break; case 0x7D0DA88AD501AD08: r = phone && c->arg_count == 3; break; case 0xCE552407408387F8: r = cinema; break; case 0x7736AFC7CCE82124: r = down; break; case 0xB7CB1BED799F158E: r = 1; break;
    case 0x6EAD60F401AD0CBB: r = bits(car.kmh / 3.6f + 10); break; case 0x3CD34B701F635079: { const float t[2] = {pitch, roll}; memcpy(&r, t, 8); break; }
    case 0x91D0AAF83DCF226A: r = bits(heading); break; case 0x6C660BB25792A0F9: c->returns[1] = bits(z); break;
    case 0x065EEE33E7F82B83: r = car.gear < 0; break; case 0xDEDA33888CCE42E0: r = c->args[0] == 0xB1CE; break;
    case 0x13ADF63AA47B2F63: r = bits(c->args[1] == 0x5B9FD4E2 ? gas : 0); break; case 0xACD84A9C13C36472: break;
    default: ++odd[h];
    }
    return VISE_OK;
}
// ---- a game image with only the few functions that are called ----
static uint8_t* image; static uint8_t box[0x200], drive[0x100], engine[0x120], vehicle[0x100];
static void put(uint32_t rva, std::vector<uint8_t> b) { memcpy(image + rva, b.data(), b.size()); }
static void give(uint32_t rva, void* p) { uint8_t b[11] = {0x48, 0xB8}; memcpy(b + 2, &p, 8), b[10] = 0xC3; memcpy(image + rva, b, 11); }
static void* of_type() { return vehicle; }
static void* table[2] = {nullptr, reinterpret_cast<void*>(&of_type)};
static uint8_t names[4 * 0x190], bound[0x500], provider[0x40], klass[0x20], list_[0x20]; static int locks = 0; static bool stray = false;
static void take(void*) { ++locks; } static void leave(void*) { --locks; }
template <class T> static void at(uint8_t* b, size_t o, T v) { memcpy(b + o, &v, sizeof v); }
static void messages(uint32_t n) { at(list_, 0x10, n), at<uint32_t>(list_, 0x14, *reinterpret_cast<uint32_t*>(list_ + 0x14) + 1); }
static void* provider_of(uint32_t h) { if (locks != 1 || h != 0xB00006F2) stray = true; return provider; }
static void go(uint32_t rva, void* p) { uint8_t b[12] = {0x48, 0xB8}; memcpy(b + 2, &p, 8), b[10] = 0xFF, b[11] = 0xE0; memcpy(image + rva, b, 12); }
static void make_feed() {
    go(0x4B40, reinterpret_cast<void*>(&take)), go(0x4D9DAB0, reinterpret_cast<void*>(&leave));
    // the real function's first bytes, then on to ours: undo push and sub first
    put(0x1540FD0, {0x56, 0x48, 0x83, 0xEC, 0x30, 0x85, 0xC9, 0x0F, 0x84, 0x8D, 0, 0, 0, 0x89, 0xCE, 0x48, 0x83, 0xC4, 0x30, 0x5E}), go(0x1540FE4, reinterpret_cast<void*>(&provider_of));
    put(0x1A1B1D8, {0x8B, 0x05, 0x6A, 0x97, 0x40, 0x08, 0x4C, 0x8B, 0x35, 0x6B, 0x97, 0x40, 0x08});
    uint32_t k = 0x82EA56E5; k = (k ^ k >> 16) * 0x85EBCA6B, k = (k ^ k >> 13) * 0xC2B2AE35, k ^= k >> 16;
    memset(names, 0x80, sizeof names); uint8_t* g = names + ((k >> 7) & 3) * 0x190; memset(g, 1 + (k & 0x3F), 16); for (int i = 0; i < 16; ++i) at<uint32_t>(g, 0x10 + size_t(i) * 0x18, 5);  // a full group, then the next
    g = names + ((k >> 7) + 1 & 3) * 0x190; g[3] = k & 0x7F; at<uint32_t>(g, 0x10 + 3 * 0x18, 0x82EA56E5), at(g, 0x18 + 3 * 0x18, static_cast<void*>(bound));
    at<uint32_t>(bound, 0x4C0, 0xB00006F2), at<uint32_t>(bound, 0x4C4, 7), at<uint32_t>(bound, 0x4C8, 0x16978FA7);
    at(provider, 0, uint64_t(klass) | 0xA500000000000000ull), at<uint32_t>(klass, 0x18, 0x16978FA7), at(provider, 0x28, static_cast<void*>(list_));
    at<uint32_t>(image, 0x9E24948, 4), at(image, 0x9E24950, static_cast<void*>(names));
}
static uint8_t manager_[0xC10], row_[3][0x200], linked_[0xBE0]; static void* rows_[3] = {row_[0], row_[1], row_[2]};
static void key_hints(uint32_t n) { at(manager_, 0xBF4, n); }
static void make_hints() {
    put(0x4224167, {0x48, 0x8B, 0x05, 0xAA, 0xFC, 0x78, 0x06, 0x8B, 0x88, 0xF4, 0x0B, 0, 0, 0x48, 0x8B, 0x90, 0xF8, 0x0B, 0, 0}), put(0xBC324E, {0x48, 0x8B, 0x3C, 0xCA, 0x44, 0x39, 0x47, 0x24, 0x74, 0x13});
    at(image, 0xA9B3E18, static_cast<void*>(manager_)), at<uint32_t>(manager_, 0xBF0, 64), at(manager_, 0xBF8, static_cast<void*>(rows_));
    at<uint32_t>(row_[0], 0x24, 0xBD4A4D8D), at<uint32_t>(row_[1], 0x24, 0x11), row_[1][0xDC] = 0x10, at(row_[1], 0x1F0, static_cast<void*>(linked_)); at<uint32_t>(row_[2], 0x24, 0x22), row_[2][0xDC] = 0x10, at(row_[2], 0x1F0, reinterpret_cast<void*>(0x12345678000ull));
}
static uint8_t owner_[0x20], sounds_[0x20], turbo_[0x80]; static void* methods[0x40];
static void* owner_of(uint32_t id) { return id == 7 ? owner_ : nullptr; }
static void* sounds_of(void* o) { return o == owner_ ? sounds_ : nullptr; }
static void* sound_named(void* s, uint32_t n) { return s == sounds_ && n == 0x63CB9F3E && whistling >= 0 ? turbo_ : nullptr; }
static void make_sounds() {
    put(0x506C3D0, {0xE9, 0x4B, 0x6D, 0xD6, 0xFF}), go(0x506C3D5 + int32_t(0xFFD66D4B), reinterpret_cast<void*>(&owner_of));
    put(0x83D711, {0x48, 0x8B, 0x01, 0xFF, 0x90, 0x60, 0x01, 0, 0, 0x48, 0x89, 0xC1, 0xBA, 0x3E, 0x9F, 0xCB, 0x63, 0xE8, 0x49, 0xC5, 0x59, 0x04});
    put(0x4DD9C70, {0x48, 0x83, 0xEC, 0x28, 0xE8, 0x17, 0, 0, 0, 0x48, 0x83, 0xC4, 0x28, 0xC3}), go(0x4DD9C90, reinterpret_cast<void*>(&sound_named));
    put(0xA9F3B5, {0xC5, 0xFA, 0x10, 0x56, 0x68, 0x48, 0x8B, 0x4E, 0x40, 0xBA, 0xF8, 0x02, 0xCF, 0x5E}), go(0x2000, reinterpret_cast<void*>(&sounds_of));
    at(image, 0x662EFA0, static_cast<void*>(image + 0xA9F3A0)), at(image, 0x662EFC0, static_cast<void*>(image + 0x4538DC0));
    methods[0x160 / 8] = image + 0x2000, at(owner_, 0, static_cast<void*>(methods)), at(turbo_, 0, static_cast<void*>(image + 0x662EF90)), at(turbo_, 0x40, static_cast<void*>(owner_));
}
static void make_image() {
    image = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0xAB00000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE));
    const std::vector<uint8_t> lookup = {0x89, 0xC8, 0x25, 0, 0, 0x3E, 0, 0x3D, 0, 0, 4, 0, 0x75, 0x3A, 0x81, 0xE1};
    put(0x5056860, lookup), give(0x5056860 + 0x48, box), put(0x50572A0, lookup), give(0x50572A0 + 0x48, drive), put(0x575280, lookup), give(0x575280 + 0x48, nullptr);
    put(0xD35050, {0x56, 0x48, 0x83, 0xEC, 0x20, 0xE8, 0x76, 0x22, 0x70, 0xFF, 0x48, 0x85, 0xC0, 0xEB, 0x06}), put(0xD35065, {0xBA, 0xA9, 0xAA, 0x20, 0xF8, 0x48, 0x89, 0xF1, 0xFF, 0x50, 0x08, 0x48, 0x83, 0xC4, 0x20, 0x5E, 0xC3}), give(0xD3505A + int32_t(0xFF702276), table);
    make_feed(), make_sounds(), make_hints(); if (!image_ok) image[0x5056860] = 0x90;
}
static void set_memory() {
    at(turbo_, 0x68, whistling); at<uint32_t>(vehicle, 0x9C, 7); uint8_t* g = box + 0x10; at(g, 0xD4, 7), at(g, 0xE8, 1), at(g, 0xE4, 0), at(g, 0xC4, car.gear < 0 ? 0 : car.gear), at(g, 0xCC, car.next == -9 ? (car.gear < 0 ? 0 : car.gear) : car.next), g[0xF5] = car.cvt;
    at(drive, 0xF0, static_cast<void*>(engine)), at(drive, 0xA8, car.nitro >= 0 ? 4.f : 0.f), at(drive, 0xA4, std::max(0.f, car.nitro) * 4); if (trap) at(drive, 0xF0, reinterpret_cast<void*>(0x12345678000ull));
    at(engine, 0x34, car.rpm / 9.549297f), at(engine, 0x70, car.red / 9.549297f), at(engine, 0x74, 80.f), at(engine, 0x44, car.load), at(engine, 0x68, 88.f), engine[0xED] = car.electric;
}
static vise_status_t VISE_CALL target(void*, vise_target_image_info_v1* o) { o->base_address = uint64_t(image), o->image_size = 0xAB00000, o->build = {"1.0.2.1", 7}; return VISE_OK; }
static vise_status_t VISE_CALL no() { return VISE_ERR_UNAVAILABLE; }
// ---- the overlay ----
static std::vector<uint8_t> px; static int cw, ch, canvases = 0, uploads = 0, draws = 0; static float dx, dy, alpha = 0;
static uint32_t VISE_CALL mk(void*, uint32_t w, uint32_t h) { cw = int(w), ch = int(h); return uint32_t(++canvases); }
static int32_t VISE_CALL up(void*, uint32_t, const uint8_t* p, size_t n, uint32_t) { px.assign(p, p + n); ++uploads; return n == size_t(cw * ch * 4); }
static int32_t VISE_CALL dr(void*, uint32_t, float x, float y, float, float, float, float, float, float a) { dx = x, dy = y, alpha = a; ++draws; return 1; }
static void VISE_CALL rm(void*, uint32_t) {}
static vise_draw_api_v1 api{};
static void run(double seconds, bool ticking = true) {  // in real time, 40 a second
    for (int i = 0; i < int(seconds * 40); ++i) { if (ticking) timer_ += 25, set_memory(), tick(nullptr, .025); alpha = 0, hud(nullptr, &api); Sleep(25); }
}
static void save(const char* name) { if (!px.empty()) stbi_write_png((std::string("shot-") + name + ".png").c_str(), cw, ch, 4, px.data(), cw * 4); }
static void check(bool ok, const char* w) { printf("%s %s\n", ok ? "ok  " : "FAIL", w); ok ? ++good : ++bad; fflush(stdout); }
static bool said(const char* w) { return last_log.find(w) != std::string::npos; }
static double cpu() { FILETIME a, b, k, u; GetProcessTimes(GetCurrentProcess(), &a, &b, &k, &u); return double((uint64_t(k.dwHighDateTime) << 32 | k.dwLowDateTime) + (uint64_t(u.dwHighDateTime) << 32 | u.dwLowDateTime)) / 1e7; }
#include "keys.inc"
int main(int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : ""; image_ok = mode != "other"; make_image();
    vise_host_api_v1 h{}; void** p = reinterpret_cast<void**>(&h); for (size_t i = 1; i < sizeof h / 8; ++i) p[i] = reinterpret_cast<void*>(&no);
    h.size = sizeof h, h.abi_major = VISE_ABI_MAJOR, h.abi_minor = VISE_ABI_MINOR, h.ctx = nullptr, h.log = lg, h.register_tick = reg, h.unregister_tick = unreg, h.invoke_native = nat, h.register_hud = reghud, h.unregister_hud = unreg, h.target_image = target, h.subscribe_event = sub, h.unsubscribe_event = unsub;
    api.size = sizeof api, api.viewport_width = 2560, api.viewport_height = 1440, api.create_canvas = mk, api.update_canvas = up, api.draw_canvas = dr, api.destroy_canvas = rm;
    DeleteFileA("LeonidaSpeedoworks.ini");
    { FILE* f = fopen("../bindings.ini", "w"); fputs("DpadDown = Down, Mouse4\nMoveUp = W\nA = Shift\n", f); fclose(f); } CreateDirectoryA("plugins", nullptr);
    HMODULE m = LoadLibraryA("LeonidaSpeedoworks.asi"); if (!m) return printf("load: %lu\n", GetLastError()), 1;
    vise_plugin_info_v1 info{}; info.size = sizeof info;
    const auto init = reinterpret_cast<vise_status_t(VISE_CALL*)(const vise_host_api_v1*, vise_plugin_info_v1*)>(reinterpret_cast<void*>(GetProcAddress(m, "vise_plugin_init")));
    check(init(&h, &info) == VISE_OK, "starts");
    if (mode == "film") {
        api.viewport_height = 2160, api.viewport_width = 3840;
        FILE* f = fopen("film.rgba", "wb"); struct Leg { uint64_t key; bool turbo, night; float red; int kind; };
        const Leg legs[] = {{K_comet7, 1, 0, 9000, 0}, {K_cypher, 0, 1, 7000, 0}, {K_tempesta, 0, 0, 8500, 0}, {K_emperor, 0, 1, 4600, 0}, {K_futo, 0, 0, 7500, 0}, {K_gauntlet4, 0, 1, 6400, 0}, {K_sovereign107, 0, 0, 5600, 0}, {K_neon, 0, 1, 15000, 1}};
        in_car = true; int frames = 0;
        for (const Leg& l : legs) {
            car = {}, car.model = l.key, car.red = l.red, car.electric = l.kind == 1, car.nitro = l.key == K_tempesta || l.key == K_gauntlet4 ? 1.f : -1.f, hour = l.night ? 22 : 12, car.lights = l.night, car.engine = false, car.hand = true, car.fuel = .8f;
            for (int i = 0; i < 4.5 * 30; ++i) {
                const float t = float(i) / 30; car.engine = t > .4f, car.hand = t < 1.7f;
                const float d = std::max(0.f, t - 1.8f), shift = .62f; const int g = std::min(5, 1 + int(d / shift)); const float q = std::fmod(d, shift) / shift;
                car.gear = l.kind ? 1 : g, car.kmh = 235 * (1 - std::exp(-d * .5f)) * (l.red < 5000 ? .55f : 1); car.rpm = !car.engine ? 0 : d <= 0 ? l.red * .13f : l.kind ? l.red * .8f * (1 - std::exp(-d * .7f)) : l.red * (g == 1 ? .3f + .65f * q : .68f + .29f * q); car.load = d > 0 ? .95f : .05f; if (car.nitro >= 0 && d > .8f) car.nitro = std::max(.1f, 1 - (d - .8f) * .4f);
                timer_ += 33, set_memory(), tick(nullptr, 1. / 30), hud(nullptr, &api); Sleep(33);
                if (cw) { std::vector<uint8_t> o(px); for (size_t k = 3; k < o.size(); k += 4) o[k] = uint8_t(o[k] * alpha); const int size[2] = {cw, ch}; fwrite(size, 4, 2, f), fwrite(o.data(), 1, o.size(), f), ++frames; }
            }
        }
        printf("film %dx%d, %d frames\n", cw, ch, frames); fclose(f); fflush(stdout); TerminateProcess(GetCurrentProcess(), 0);
    }
    if (mode != "second") {
    run(.5); check(draws == 0, "nothing on foot");
    in_car = true, car.model = K_cypher, car.kmh = 87, car.rpm = 4200, car.gear = 3, car.load = .8f;
    const double c0 = cpu(); const int u0 = uploads, n0 = natives; run(5); const double used = cpu() - c0;
    printf("   %d pictures, %.1f natives a tick, %.1f%% of one core\n", uploads - u0, double(natives - n0) / 200, used / 5 * 100);
    check(alpha == 1 && uploads - u0 > 100, "Cypher shows"); check(dx == 2560 - 456 - 300 && dy == 1440 - 270 - 40, "bottom right"); save("cypher-day");
    if (!image_ok) {  // the other half of the time is for the mod shop
        check(shop_event != nullptr, "asks VISE for the mod shops");
        const auto shop = [] { const char n[] = "vise:vehicle_shop", j[] = "{\"vehicle\":1,\"shop_types\":[2,11,16]}"; shop_event(nullptr, {n, sizeof n - 1}, {j, sizeof j - 1}); };
        const Car was = car; const std::string line = last_log;
        car.kmh = 18; shop(); run(.5); check(alpha == 0, "hidden as the shop opens its door");
        run(2); car.kmh = 0; run(1); check(alpha == 0, "hidden while parked inside");
        for (int i = 0; i < 3; ++i) shop(), run(1); check(alpha == 0, "hidden while parts are looked at");
        run(4); check(alpha == 0, "hidden when the shop says nothing for a while");
        car.kmh = 18; run(3); check(alpha == 0, "hidden on the way out"); run(3); check(alpha == 1 && said("left by car"), "back on the road");
        shop(); run(.5); check(alpha == 0, "a second visit"); in_car = false; run(1); in_car = true; run(.5); check(alpha == 0, "out and in again inside: still hidden");
        in_car = false; run(3.5); check(said("left on foot"), "left on foot"); in_car = true; run(.6); check(alpha == 1, "the next car has its dial");
        car = was; last_log = line;
    }
    if (!image_ok) { check(said("natives only") && said("4200 rpm of 0, gear 99"), "another game build: natives only"); printf("%d ok, %d failed\n", good, bad); fflush(stdout); TerminateProcess(GetCurrentProcess(), bad); }
    check(said("87 km/h, 4200 rpm of 7000, gear 3") && said("fuel 0.60 of 60.0"), "values read"); 
    hour = 23, car.lights = 1; run(2); save("cypher-night"); 
    driver = false; run(.6); check(alpha == 0, "a passenger sees none"); driver = true; run(.6); check(alpha == 1, "back at the wheel");
    cutscene = true; run(.6); check(alpha == 0, "hidden in a cutscene"); cutscene = false; run(.6);
    { auto& button = *reinterpret_cast<volatile unsigned short*>(reinterpret_cast<void*>(GetProcAddress(LoadLibraryA("xinput1_4.dll"), "pad_buttons"))); run(3.2);
      button = 2; run(.1); button = 0; run(.3); check(alpha == 1, "a tap down on the d-pad changes nothing"); button = 2; run(.7); check(alpha == 0, "hidden while looking around"); button = 0; run(.9); check(alpha == 1, "back when it is let go"); }
    phone = true; run(.6); check(alpha == 0, "hidden with the phone in the hand"); phone = false; run(.6); check(alpha == 1, "back when it is put away");
    cinema = true; run(.6); check(alpha == 0, "hidden while the camera is cinematic"); cinema = false; down = true; run(.6); check(alpha == 0, "hidden when the player is down"); down = false; run(.6);
    const float home = dy; messages(1); run(.8); check(alpha == 1 && dy == 1440 - 270 - 380, "steps up for a message"); messages(0); run(.8); check(dy == home, "and down again"); messages(1); run(.5); for (int i = 0; i < 800; ++i) timer_ += 25, set_memory(), tick(nullptr, .025); run(.8); check(dy == home, "a message that never goes counts for a while only"); messages(0); check(!stray && !locks, "the lock is given back");
    car.engine = false; run(1.2); check(alpha == 0, "hidden while the engine is off"); car.engine = true; run(.6); check(alpha == 1, "there when it starts");
    car.engine = false; run(.2); car.engine = true; run(.3); check(alpha == 1, "a short stall changes nothing");
    run(1, false); check(alpha == 0, "hidden when the ticks stop"); run(.6); check(alpha == 1, "and back");
    car = {}, car.model = K_akane, car.kmh = 120, car.rpm = 6000, car.load = 1, car.gear = 4, car.blower = 0xE80A248A, car.nitro = .5f; run(4.6); check(said("nitro 0.50, turbo 1.00"), "nitro and boost"); save("akane");
    run(1); { const Car was = car; car = {}, car.model = K_futo, run(.8); last_log = summary; check( said("turbo 1.00, nitro 0.50") && said("top 120 km/h of 260 (game says 156)") && said("check: fine"), "a drive is summed up in the log"); car = was; run(4.6); }
    }
    if (mode == "first") { printf("%d ok, %d failed\n", good, bad); fflush(stdout); TerminateProcess(GetCurrentProcess(), bad); }
    in_car = true;
    const auto pressure = [&](uint64_t model, uint32_t induction, uint32_t hood, float rpm) { car = {}; car.model = K_futo; run(.3); car.model = model, car.kmh = 40, car.rpm = rpm, car.load = 1, car.gear = 2, car.blower = induction, car.hood = hood; run(4.6); };
    const auto revs = [&](uint32_t induction, float rpm, float sound) { car = {}, car.model = K_gauntlet4, car.kmh = 0, car.gear = 0, car.rpm = 900, car.blower = induction, gas = 0, whistling = sound < 0 ? -1 : 0; run(.6); gas = 1, car.rpm = rpm, whistling = sound; run(.6); gas = 0, whistling = -1; run(.1); };
    car = {}, car.model = K_gauntlet4, car.kmh = 25, car.rpm = 1000, car.load = -.7f, car.blower = 0xA543027C; run(.6); for (int i = 0; i < 40; ++i) car.rpm += 60, run(.026); save("climbing"); run(4); check(said("supercharger 0.00"), "without the pedal the pressure falls");
    revs(0xE80A248A, 6000, -1); check(said("spot: turbo, pedal 1.00, sound -1.00, revs 0.86, needle 1.00"), "revved on the spot, a turbo pushes");
    revs(0xE80A248A, 1500, .4f); check(said("sound 0.40, revs 0.21, needle 0.40"), "its needle goes with its sound");
    revs(0xA543027C, 3500, -1); check(said("spot: supercharger") && said("needle 0.62"), "revved on the spot, a supercharger pushes");
    pressure(K_gauntlet4, 0, 0, 1500); check(said("turbo -1.00"), "no gauge without a turbo or supercharger"); check(cw == 456, "and no room for one");
    pressure(K_manchez, 0, 0, 7000); check(cw == 502, "a small dial is a tenth larger"); save("manchez");
    pressure(K_gauntlet4, 0xE80A248A, 0, 1500); check(said("turbo 0.00"), "a fitted turbo sleeps at low revs");
    pressure(K_gauntlet4, 0xA543027C, 0, 1500); check(said("supercharger 0.41"), "a fitted supercharger pushes at low revs"); check(cw > 456 && dx + cw == 2260, "its gauge makes room at the left"); save("gauntlet4-sc");
    pressure(K_gauntlet4, 0, 0xA0F2CF47, 7000); check(said("supercharger 1.00"), "a supercharger on the hood counts");
    pressure(K_banshee, 0, 0, 7000); check(said("turbo 1.00"), "a turbo from the factory");
    pressure(K_banshee, 0x12FCDDEE, 0, 7000); check(said("supercharger 1.00"), "a supercharger takes the place of the factory turbo");
    {   // gears: the needle falls and comes back
        const auto numbers = [&](float& a, float& b, float& c) { const size_t i = gears.rfind("needle "); a = b = c = -1; if (i != std::string::npos) sscanf(gears.c_str() + i, "needle %f, down to %f, %f", &a, &b, &c); printf("   needle %.2f %.2f %.2f\n", double(a), double(b), double(c)); };
        const auto pulls = [&](uint32_t part) { car = {}; car.model = K_futo; run(.3); car = {}, car.model = K_gauntlet4, car.kmh = 80, car.rpm = 6000, car.load = 1, car.gear = 2, car.blower = part; gas = 1; gears.clear(); run(2.5); };
        float a, b, c;
        pulls(0xE80A248A); car.next = 3; run(.2); car.gear = 3, car.next = -9, car.rpm = 4600; run(1.6); numbers(a, b, c);
        check(a > .9f && b < .35f && c > .8f, "turbo: a change of gear drops the needle, then it fills again");
        gears.clear(); car.gear = 4; run(1.6); numbers(a, b, c); check(a > .9f && b < .4f && c > .8f, "the same without word of it beforehand");
        gears.clear(); car.next = 5; run(2.2); numbers(a, b, c); check(b < .3f && c > .8f, "a gear that never comes doesn't hold it down");
        car.next = -9; gears.clear(); car.cvt = true; run(.2); car.gear = 5; run(1.6); check(gears.empty(), "a gearbox without steps doesn't cut");
        pulls(0xA543027C); car.gear = 3; run(1.6); numbers(a, b, c); check(a > .8f && b > .4f && b < a - .15f && c > .8f, "supercharger: a small dip only");
        pulls(0xE80A248A); gears.clear(); car.gear = 3; run(.05); gas = 0, car.load = -.3f; run(.35); car.gear = 4; run(1.6); numbers(a, b, c); check(c < .05f, "gas off: it falls and stays down");
        gas = 0;
    }
    car.gear = -1, car.kmh = 12; run(.6); save("reverse");
    trap = true; run(.5); check(alpha == 1, "a pointer that leads nowhere does no harm"); trap = false;
    car = {}, car.model = K_neon, car.electric = true, car.red = 15000, car.rpm = 7000; run(1); save("neon");
    car = {}, car.model = K_maverick, z = 120, heading = 300; car.rpm = 380, car.red = 400, car.kmh = 150; run(1.2); save("maverick");
    car = {}, car.model = K_swift, car.rpm = 380, car.red = 400, car.kmh = 200, pitch = 8 / 57.3f, roll = 25 / 57.3f; run(1.2); save("swift"); pitch = roll = 0;
    car = {}, car.model = 0x123456, car.kmh = 66, car.rpm = 3000; run(4.6); check(said("(standard)"), "an addon car gets the standard dial"); save("addon");
    car.model = 0xB1CE; run(1); save("addon-bike");
    WritePrivateProfileStringA("Addons", "MyCar", "futo", ".\\LeonidaSpeedoworks.ini"), WritePrivateProfileStringA("Dials", "units", "mph", ".\\LeonidaSpeedoworks.ini"), WritePrivateProfileStringA("Dials", "scale", "1.5", ".\\LeonidaSpeedoworks.ini"), WritePrivateProfileStringA("Dials", "position", "left", ".\\LeonidaSpeedoworks.ini");
    car.model = K_mycar; run(6.8); check(cw == 684 && dx == 300, "ini: size and place change while playing"); check(said("dial") && !said("(standard)"), "ini: an addon with a dial of the game"); save("ini");
    api.viewport_height = 1080, api.viewport_width = 1920; run(.5); check(cw == 513, "another screen");
    for (size_t i = 0; i < sizeof kAll / 8; ++i) { car.model = kAll[i]; run(.05); } check(alpha > 0, "all vehicles, one after another");
    WritePrivateProfileStringA("Dials", "enabled", "0", ".\\LeonidaSpeedoworks.ini"); run(2.8); check(alpha == 0, "ini: switched off");
    reinterpret_cast<void(VISE_CALL*)(const vise_host_api_v1*)>(reinterpret_cast<void*>(GetProcAddress(m, "vise_plugin_shutdown")))(&h); check(unheard, "stops, and no longer listens for the shops");
    for (auto& [k, n] : odd) printf("   other native %016llX x%d\n", (unsigned long long)k, n);
    printf("%d ok, %d failed\n", good, bad); fflush(stdout); TerminateProcess(GetCurrentProcess(), bad);
}
