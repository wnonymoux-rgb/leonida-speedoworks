// Leonida Speedoworks: an instrument of its own for every vehicle.
//   The game's tick reads the vehicle, a worker thread draws the instrument, the overlay's callback shows the last picture.
//   Nothing in the game is written to.
#include "vise.h"

#define NOMINMAX
#include <windows.h>

#define STB_TRUETYPE_IMPLEMENTATION
#include "dials.hpp"

#include <atomic>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <mutex>
#include <sstream>
#include <fstream>
#include <filesystem>
#include <cctype>
#include <string>
#include <thread>
#include <vector>

namespace {
using namespace dials;
constexpr char kName[] = "Leonida Speedoworks", kVersion[] = "1.1";

constexpr Look kLooks[] = {
#include "dials.inc"
};
constexpr uint64_t kFactoryTurbo[] = {
#include "turbo.inc"
};
constexpr uint32_t kTurbos[] = {0xE80A248Au, 0xD8008477u, 0x03B0DBD7u}, kSuperchargers[] = {0x003BB86Cu, 0x12FCDDEEu, 0xA543027Cu};
constexpr uint32_t kBlowers[] = {
#include "blowers.inc"
};
// The last ones in the list, for vehicles that are not in it.
enum Spare { Modern, OldTimer, Bike, Bicycle, Boat, Aeroplane, Helicopter, HeavyTruck, kSpares };
constexpr int kSpare = int(std::size(kLooks)) - kSpares;

const vise_host_api_v1* g_host = nullptr;
vise_handle_t g_tick{}, g_hud{}, g_shop_event{};

void log(vise_log_level_t level, const std::string& s) {
    const std::string t = "[leonida-speedoworks] " + s;
    g_host->log(g_host->ctx, level, {t.data(), t.size()});
}

// ---- settings --------------------------------------------------------------------------------------
struct Settings {
    bool enabled = true, mph = false;
    float scale = 1, opacity = 1, right = 300, bottom = 40;
    int place = 0;  // 0 right, 1 middle, 2 left
    int night = 0;  // 0 by the clock, 1 always, 2 never
    int fps = 40;
};
std::mutex g_lock;  // everything the threads share
Settings g_set;
std::wstring g_ini;
FILETIME g_ini_time{};

constexpr char kIniText[] =
    "; Leonida Speedoworks: every vehicle has its own instrument.\r\n"
    "; Save this file while you play: changes show within two seconds.\r\n"
    "\r\n[Dials]\r\n"
    "enabled = 1\r\n"
    "; kmh or mph (mph also shows the fuel in gallons)\r\nunits = kmh\r\n"
    "; size: 1.0 is normal, 0.5 to 2.0\r\nscale = 1.0\r\n"
    "; right, middle or left of the lower edge, and the distance from the edges\r\nposition = right\r\nmargin_side = 300\r\nmargin_bottom = 40\r\n"
    "; 0.2 to 1.0\r\nopacity = 1.0\r\n"
    "; dial lighting: auto (at night), always or never\r\nlighting = auto\r\n"
    "; pictures a second, 15 to 60\r\nfps = 40\r\n"
    "\r\n; Vehicles from other mods get a standard dial. To give one the dial of a vehicle of the game, write\r\n"
    ";   its_model_name = tailgater2\r\n"
    "; or one of: modern, classic, bike, bicycle, boat, plane, helicopter, truck\r\n[Addons]\r\n";

float number(const wchar_t* key, float otherwise, float lo, float hi) {
    wchar_t v[64];
    GetPrivateProfileStringW(L"Dials", key, L"", v, 64, g_ini.c_str());
    wchar_t* end = v;
    const float f = std::wcstof(v, &end);
    return end == v || !std::isfinite(f) ? otherwise : std::clamp(f, lo, hi);
}
int choice(const wchar_t* key, std::initializer_list<const wchar_t*> names) {
    wchar_t v[64];
    GetPrivateProfileStringW(L"Dials", key, L"", v, 64, g_ini.c_str());
    int i = 0;
    for (const wchar_t* n : names) {
        if (!_wcsicmp(v, n)) return i;
        ++i;
    }
    return 0;
}
FILETIME written(const std::wstring& path) {
    WIN32_FILE_ATTRIBUTE_DATA a{};
    return GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &a) ? a.ftLastWriteTime : FILETIME{};
}
// A model's name in the game: MurmurHash3 x64 128 of it in lower case, the low half.
uint64_t key_of(std::string s) {
    for (char& c : s) c = char(tolower(uint8_t(c)));
    const auto rot = [](uint64_t x, int r) { return x << r | x >> (64 - r); };
    const auto mixed = [](uint64_t k) { return k ^= k >> 33, k *= 0xff51afd7ed558ccd, k ^= k >> 33, k *= 0xc4ceb9fe1a85ec53, k ^ k >> 33; };
    constexpr uint64_t c1 = 0x87c37b91114253d5, c2 = 0x4cf5ad432745937f;
    uint64_t h1 = 0, h2 = 0;
    const size_t n = s.size(), blocks = n / 16;
    s.resize((blocks + 1) * 16, '\0');
    for (size_t i = 0; i <= blocks; ++i) {
        uint64_t k1, k2;
        memcpy(&k1, &s[i * 16], 8), memcpy(&k2, &s[i * 16 + 8], 8);
        h1 ^= rot(k1 * c1, 31) * c2;
        if (i < blocks) h1 = (rot(h1, 27) + h2) * 5 + 0x52dce729;
        h2 ^= rot(k2 * c2, 33) * c1;
        if (i < blocks) h2 = (rot(h2, 31) + h1) * 5 + 0x38495ab5;
    }
    h1 ^= n, h2 ^= n, h1 += h2, h2 += h1, h1 = mixed(h1), h2 = mixed(h2);
    return h1 + h2;
}
int find(uint64_t key) {
    for (int i = 0; i < kSpare; ++i)
        if (kLooks[i].key == key) return i;
    return -1;
}
struct Addon { uint64_t key; int look; };
std::vector<Addon> g_addons;  // the tick's own
uint64_t g_model = 0;         // the vehicle that is driven; 0: look again

void read_settings() {
    if (const DWORD a = GetFileAttributesW(g_ini.c_str()); a == INVALID_FILE_ATTRIBUTES)
        if (FILE* f = _wfopen(g_ini.c_str(), L"wb")) fwrite(kIniText, 1, sizeof kIniText - 1, f), fclose(f);
    Settings s;
    s.enabled = GetPrivateProfileIntW(L"Dials", L"enabled", 1, g_ini.c_str()) != 0;
    s.mph = choice(L"units", {L"kmh", L"mph"}) == 1;
    s.scale = number(L"scale", 1, .5f, 2), s.opacity = number(L"opacity", 1, .2f, 1);
    s.right = number(L"margin_side", 300, 0, 2000), s.bottom = number(L"margin_bottom", 40, 0, 1200);
    s.place = choice(L"position", {L"right", L"middle", L"left"}), s.night = choice(L"lighting", {L"auto", L"always", L"never"});
    s.fps = int(number(L"fps", 40, 15, 60));
    g_addons.clear();
    static wchar_t text[32768];
    GetPrivateProfileSectionW(L"Addons", text, DWORD(std::size(text)), g_ini.c_str());
    constexpr const wchar_t* spare[] = {L"modern", L"classic", L"bike", L"bicycle", L"boat", L"plane", L"helicopter", L"truck"};
    for (const wchar_t* p = text; *p; p += wcslen(p) + 1) {
        std::string line;
        for (const wchar_t* q = p; *q; ++q)
            if (*q > 32 && *q < 127) line += char(*q);
        const size_t e = line.find('=');
        if (line[0] == ';' || e == std::string::npos || !e) continue;
        const std::string to = line.substr(e + 1);
        int look = find(key_of(to));
        for (int i = 0; i < kSpares; ++i)
            if (!_wcsicmp(std::wstring(to.begin(), to.end()).c_str(), spare[i])) look = kSpare + i;
        if (look >= 0) g_addons.push_back({key_of(line.substr(0, e)), look});
        else log(VISE_LOG_WARN, "ini: there is no dial called \"" + to + "\"");
    }
    g_ini_time = written(g_ini), g_model = 0;
    const std::lock_guard l(g_lock);
    g_set = s;
}

// ---- the game --------------------------------------------------------------------------------------
uint64_t call(uint64_t native, std::initializer_list<uint64_t> args, uint64_t otherwise = 0, uint64_t* second = nullptr) {
    vise_native_ctx_v1 c{};
    c.size = sizeof c;
    for (const uint64_t a : args) c.args[c.arg_count++] = a;
    if (g_host->invoke_native(g_host->ctx, native, &c) != VISE_OK) return otherwise;
    if (second) *second = c.returns[1];
    return c.return_count ? c.returns[0] : otherwise;
}
bool yes(uint64_t native, std::initializer_list<uint64_t> args) { return call(native, args) & 0xFF; }
float real(uint64_t native, std::initializer_list<uint64_t> args, float otherwise) {
    const uint32_t bits = uint32_t(call(native, args, 0xFFFFFFFF));
    float f;
    memcpy(&f, &bits, 4);
    return std::isfinite(f) ? f : otherwise;
}

// Engine and gearbox have no natives: they are read where the game keeps them. Only in the build this was made for, and
// only when the lookups in it look as they did there; otherwise the dials do with what the natives tell.
// Found by the ViceHook and Kerosene authors (MIT).
struct Machine { bool known = false; float rpm = 0, redline = 0, load = 0, temp = -1, nitro = -1; int gear = 0; bool electric = false, shifting = false, steps = false; };
uintptr_t g_image = 0;  // 0: natives only
bool g_voice = false;   // the sound of the turbo can be looked up
bool g_feed = false;    // the phone's notices on the screen can be looked up
bool peek(uintptr_t at, void* to, size_t n) {
    SIZE_T got = 0;
    return at >= 0x10000 && at < 0x800000000000 && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(at), to, n, &got) && got == n;
}
template <class T> T at_(const uint8_t* block, size_t offset) {
    T v;
    return memcpy(&v, block + offset, sizeof v), v;
}
constexpr uint32_t kVehicleOf = 0xD35050, kNoGearbox = 0x575280, kGearboxOf = 0x5056860, kDriveOf = 0x50572A0;
constexpr uint32_t kSoundsOf = 0x506C3D0, kSoundNamed = 0x4DD9C70, kTurboSound = 0x662EF90;
constexpr uint32_t kUiObject = 0x1540FD0, kUiNames = 0x9E24948, kUiLock = 0xAAD44E0, kTakeLock = 0x4B40, kGiveLock = 0x4D9DAB0;
void look_at_image() {
    vise_target_image_info_v1 t{};
    t.size = sizeof t;
    if (g_host->target_image(g_host->ctx, &t) != VISE_OK || !t.base_address) return log(VISE_LOG_WARN, "game image not known: natives only");
    const auto same = [&](uint32_t rva, std::initializer_list<uint8_t> bytes) {
        uint8_t b[24];
        return rva + bytes.size() < t.image_size && peek(uintptr_t(t.base_address) + rva, b, bytes.size()) && !memcmp(b, bytes.begin(), bytes.size());
    };
    const std::initializer_list<uint8_t> lookup = {0x89, 0xC8, 0x25, 0, 0, 0x3E, 0, 0x3D, 0, 0, 4, 0, 0x75, 0x3A, 0x81, 0xE1};
    const bool ok = same(kVehicleOf, {0x56, 0x48, 0x83, 0xEC, 0x20, 0xE8, 0x76, 0x22, 0x70, 0xFF, 0x48, 0x85, 0xC0}) &&
                    same(kVehicleOf + 0x15, {0xBA, 0xA9, 0xAA, 0x20, 0xF8, 0x48, 0x89, 0xF1, 0xFF, 0x50, 0x08}) && same(kGearboxOf, lookup) && same(kDriveOf, lookup) &&
                    same(kNoGearbox, {0x89, 0xC8, 0x25, 0, 0, 0x3E, 0, 0x3D, 0, 0, 4, 0, 0x75});
    if (ok) g_image = uintptr_t(t.base_address);
    uintptr_t steps[2]{};
    g_voice = ok && same(kSoundsOf, {0xE9, 0x4B, 0x6D, 0xD6, 0xFF}) && same(0x83D711, {0x48, 0x8B, 0x01, 0xFF, 0x90, 0x60, 0x01, 0, 0, 0x48, 0x89, 0xC1, 0xBA, 0x3E, 0x9F, 0xCB, 0x63, 0xE8, 0x49, 0xC5, 0x59, 0x04}) &&
              same(kSoundNamed, {0x48, 0x83, 0xEC, 0x28, 0xE8, 0x17, 0, 0, 0}) && same(0xA9F3B5, {0xC5, 0xFA, 0x10, 0x56, 0x68, 0x48, 0x8B, 0x4E, 0x40, 0xBA, 0xF8, 0x02, 0xCF, 0x5E}) &&
              peek(uintptr_t(t.base_address) + kTurboSound + 0x10, &steps[0], 8) && peek(uintptr_t(t.base_address) + kTurboSound + 0x30, &steps[1], 8) &&
              steps[0] == uintptr_t(t.base_address) + 0xA9F3A0 && steps[1] == uintptr_t(t.base_address) + 0x4538DC0;
    g_feed = ok && t.image_size > kUiLock + 64 && same(kUiObject, {0x56, 0x48, 0x83, 0xEC, 0x30, 0x85, 0xC9, 0x0F, 0x84, 0x8D, 0, 0, 0, 0x89, 0xCE}) && same(0x1A1B1D8, {0x8B, 0x05, 0x6A, 0x97, 0x40, 0x08, 0x4C, 0x8B, 0x35, 0x6B, 0x97, 0x40, 0x08});
    log(ok ? VISE_LOG_INFO : VISE_LOG_WARN, "game " + std::string(t.build.data ? t.build.data : "", t.build.data ? t.build.len : 0) + (ok ? ": engine and gearbox can be read" : ": not the build this was made for, natives only"));
}
// How loud the turbo whistles right now, 0 to 1: the needle goes with what is heard. -1: no such sound here. Found by the Kerosene authors (MIT).
float whistle(const uint64_t (&car)[2]) {
    if (!g_voice) return -1;
    alignas(16) uint64_t handle[2] = {car[0], car[1]};
    uint32_t id = 0;
    if (!peek(reinterpret_cast<uintptr_t (*)(const uint64_t*)>(g_image + kVehicleOf)(handle) + 0x9C, &id, 4) || !id) return -1;
    const uintptr_t owner = reinterpret_cast<uintptr_t (*)(uint32_t)>(g_image + kSoundsOf)(id);
    uintptr_t table = 0, get = 0, whose = 0, type = 0;
    if ((owner & 7) || !peek(owner, &table, 8) || !peek(table + 0x160, &get, 8) || get < g_image + 0x1000 || get >= g_image + 0x5F41000) return -1;
    const uintptr_t sounds = reinterpret_cast<uintptr_t (*)(uintptr_t)>(get)(owner);
    if (sounds < 0x10000 || (sounds & 7)) return -1;
    const uintptr_t turbo = reinterpret_cast<uintptr_t (*)(uintptr_t, uint32_t)>(g_image + kSoundNamed)(sounds, 0x63CB9F3E);
    float level = -1;
    if ((turbo & 7) || !peek(turbo, &type, 8) || type != g_image + kTurboSound || !peek(turbo + 0x40, &whose, 8) || whose != owner || !peek(turbo + 0x68, &level, 4)) return -1;
    return level >= 0 && level <= 4 ? std::min(1.f, level) : -1;
}
// Messages and calls come up at the bottom right, where the dial stands. How many are there: the length of the list the
// game's own screen shows (UiNotificationsDataProvider; found by the VISE authors, MIT). Only looked at, never changed. -1: not known.
struct Feed { int count = -1; uint32_t changes = 0; };
Feed feed() {
    Feed f;
    if (!g_feed) return f;
    constexpr uint32_t name = 0x82EA56E5, type = 0x16978FA7;
    uint32_t groups = 0, hash = name;
    uintptr_t names = 0;
    if (!peek(g_image + kUiNames, &groups, 4) || !groups || groups > 4096 || (groups & (groups - 1)) || !peek(g_image + kUiNames + 8, &names, 8)) return f;
    hash = (hash ^ hash >> 16) * 0x85EBCA6B, hash = (hash ^ hash >> 13) * 0xC2B2AE35, hash ^= hash >> 16;
    uint32_t handle = 0;
    for (uint32_t i = 0; i < groups && !handle; ++i) {
        uint8_t group[0x190];
        if (!peek(names + uintptr_t(((hash >> 7) + i) & (groups - 1)) * sizeof group, group, sizeof group)) return f;
        bool last = false;
        for (size_t slot = 0; slot < 16; ++slot) {
            last |= group[slot] == 0x80;
            if (group[slot] != (hash & 0x7F) || at_<uint32_t>(group, 0x10 + slot * 0x18) != name) continue;
            uint32_t bound[3];  // handle, owner, type
            if (!peek(at_<uintptr_t>(group, 0x18 + slot * 0x18) + 0x4C0, bound, sizeof bound) || (bound[0] & 0x8000000F) != 0x80000002 || bound[2] != type) return f;
            handle = bound[0];
            break;
        }
        if (last) break;
    }
    if (!handle) return f;
    const auto lock = [](uint32_t rva) { reinterpret_cast<void (*)(void*)>(g_image + rva)(reinterpret_cast<void*>(g_image + kUiLock)); };
    lock(kTakeLock);
    const uintptr_t o = reinterpret_cast<uintptr_t (*)(uint32_t)>(g_image + kUiObject)(handle);
    uintptr_t kind = 0, list = 0;
    uint32_t id = 0, n[2]{};
    if (peek(o, &kind, 8) && peek((kind & 0x00FFFFFFFFFFFFFF) + 0x18, &id, 4) && id == type && peek(o + 0x28, &list, 8) && peek(list + 0x10, n, 8) && n[0] <= 64) f.count = int(n[0]), f.changes = n[1];
    lock(kGiveLock);
    return f;
}
Machine machine(const uint64_t (&car)[2]) {
    Machine m;
    if (!g_image) return m;
    alignas(16) uint64_t handle[2] = {car[0], car[1]};
    const uintptr_t vehicle = reinterpret_cast<uintptr_t (*)(const uint64_t*)>(g_image + kVehicleOf)(handle);
    uint32_t id = 0;
    if (!peek(vehicle + 0x9C, &id, 4) || !id) return m;
    const auto part = [&](uint32_t rva) { return reinterpret_cast<uintptr_t (*)(uint32_t)>(g_image + rva)(id); };
    if (part(kNoGearbox)) return m;
    uint8_t box[0x100], drive[0xF8], engine[0x120];
    const uintptr_t d = part(kDriveOf);
    if ((d & 7) || !peek(d, drive, sizeof drive)) return m;
    const uintptr_t e = at_<uintptr_t>(drive, 0xF0);
    if ((e & 7) || !peek(e, engine, sizeof engine)) return m;
    constexpr float per_minute = 9.549297f;
    m.rpm = at_<float>(engine, 0x34) * per_minute, m.redline = at_<float>(engine, 0x70) * per_minute;
    m.load = at_<float>(engine, 0x44), m.temp = at_<float>(engine, 0x68), m.electric = engine[0xED] != 0;
    if (!(m.rpm >= 0 && m.rpm < 60000) || !(m.redline > 100 && m.redline < 60000)) return Machine{};
    if (!(m.load > -100 && m.load < 100)) m.load = 0;
    if (!(m.temp > -60 && m.temp < 400)) m.temp = -1;
    if (const float full = at_<float>(drive, 0xA8), left = at_<float>(drive, 0xA4); full > 0 && full < 1e6f && left >= 0) m.nitro = std::min(1.f, left / full);
    m.known = true, m.gear = kSomeGear;
    const uintptr_t g = part(kGearboxOf);
    if (!(g & 7) && peek(g + 0x10, box, sizeof box)) {
        const int count = at_<int>(box, 0xD4), first = at_<int>(box, 0xE8), back = at_<int>(box, 0xE4), now = at_<int>(box, 0xC4);
        if (count >= 1 && count <= 16 && first >= 0 && first < count && back >= -1 && back < first && now >= 0 && now < count) m.gear = now == back ? -1 : std::max(0, now - first + 1);
        m.steps = box[0xF5] == 0;
        const int next = at_<int>(box, 0xCC);
        m.shifting = m.steps && m.gear > 0 && next >= first && next < count && next != now;
    }
    return m;
}

// What the tick last saw. The worker follows it.
struct Seen {
    State s;
    int look = -1;
    bool dark = false;       // the clock says so
    bool off = false;        // the engine stands still: nothing is shown
    bool dump = false;       // the pressure is let go: the needle drops quickly
    bool refill = false;     // after a change of gear the turbo still spins: it is soon back
    bool notified = false;   // a message or a call at the bottom right
    uint32_t vehicle = 0;    // counts the vehicles got into
    ULONGLONG at = 0;        // when; 0: nothing to show
};
Seen g_seen;
std::atomic<float> g_needle{0};  // where the boost needle stands in the picture

// A change of gear shuts the throttle for a moment: the pressure goes and builds up again.
struct Change {
    int gear = 0, from = 0, to = 0, said = 0;
    double cut = -9, began = -9;       // until when, since when
    bool busy = false, told = true;
    float high = 0, low = 0;
} g_change;

struct Slow { double next = 0; bool nitro = false, boost = false, electric = false, sure = false; float tank = 0; };
double g_now = 0, g_file_at = 0, g_said_at = 0, g_still = 0;
uint64_t g_car[2]{};
Slow g_slow;
Seen g_mine;  // the tick's own copy
int g_timer = 0;
bool g_said = false, g_flying = false, g_fresh = false;

int standard(uint64_t model) {
    const auto is = [&](uint64_t native) { return yes(native, {model}); };
    if (is(0xD7CA5AE9D45F5198)) return kSpare + Bicycle;
    if (is(0xDEDA33888CCE42E0) || is(0xEAFCEB0E8164EABF)) return kSpare + Bike;
    if (is(0xA48BC4EA86630383) || is(0xB9874E62FB539C94)) return kSpare + Boat;
    if (is(0x6241EB3F464A92E9)) return kSpare + Helicopter;
    if (is(0x535078529427C5E3)) return kSpare + Aeroplane;
    if (is(0x3E120E8B03F73707)) return -1;  // trains
    const int year = int(call(0xE88BDD93351703EB, {model}));
    return kSpare + (year > 1900 && year < 1990 ? OldTimer : Modern);
}
// The player drives and looks at the road: no cutscene, no fade, no phone in the hand, no cinematic camera, not down.
// Down on the d-pad, held: the game blurs the world and shows what is around. No native tells, so the button itself is
// looked at, on the pad and on the keyboard, where Vodka Continued's bindings.ini says which key it is.
std::vector<int> g_look_keys{VK_DOWN}, g_gas_keys{'W'};
FILETIME g_keys_time{};
void read_keys() {
    const std::wstring file = g_ini.substr(0, g_ini.find_last_of(L"\\/")) + L"\\..\\bindings.ini";
    const FILETIME t = written(file);
    if (!(t.dwLowDateTime | t.dwHighDateTime) || !CompareFileTime(&t, &g_keys_time)) return;
    g_keys_time = t;
    std::ifstream in{std::filesystem::path(file)};
    for (std::string line; std::getline(in, line);) {
        std::string s;
        for (const char c : line) if (!std::isspace(static_cast<unsigned char>(c))) s += char(std::tolower(static_cast<unsigned char>(c)));
        auto* const to = s.rfind("dpaddown=", 0) == 0 ? &g_look_keys : s.rfind("moveup=", 0) == 0 ? &g_gas_keys : nullptr;
        if (!to) continue;
        to->clear();
        std::istringstream names(s.substr(s.find('=') + 1));
        for (std::string n; std::getline(names, n, ',');) {
            static const std::pair<const char*, int> known[] = {{"up", VK_UP}, {"down", VK_DOWN}, {"left", VK_LEFT}, {"right", VK_RIGHT}, {"space", VK_SPACE}, {"tab", VK_TAB}, {"enter", VK_RETURN}, {"backspace", VK_BACK}, {"shift", VK_SHIFT}, {"ctrl", VK_CONTROL}, {"alt", VK_MENU}, {"capslock", VK_CAPITAL},
                {"mouse1", VK_LBUTTON}, {"mouse2", VK_RBUTTON}, {"mouse3", VK_MBUTTON}, {"mouse4", VK_XBUTTON1}, {"mouse5", VK_XBUTTON2}, {"pageup", VK_PRIOR}, {"pagedown", VK_NEXT}, {"home", VK_HOME}, {"end", VK_END}, {"insert", VK_INSERT}, {"delete", VK_DELETE}};
            if (n.size() == 1 && std::isalnum(static_cast<unsigned char>(n[0]))) to->push_back(std::toupper(static_cast<unsigned char>(n[0])));
            for (const auto& [name, code] : known) if (n == name) to->push_back(code);
        }
    }
    std::string says = "keys: look around";
    for (const int k : g_look_keys) says += " " + std::to_string(k);
    says += ", gas";
    for (const int k : g_gas_keys) says += " " + std::to_string(k);
    log(VISE_LOG_INFO, says);
}
bool held(const std::vector<int>& keys) {
    DWORD id = 0;
    if (!GetWindowThreadProcessId(GetForegroundWindow(), &id) || id != GetCurrentProcessId()) return false;
    return std::any_of(keys.begin(), keys.end(), [](int k) { return GetAsyncKeyState(k) < 0; });
}
bool pad_down() {
    struct Pad { DWORD packet; WORD buttons; BYTE rest[10]; };
    using Get = DWORD(WINAPI*)(DWORD, Pad*);
    static Get get = nullptr;
    static double look = 0;
    static int which = -1;
    if (which < 0) {  // asking for a pad that isn't there takes time: now and then only
        if (g_now < look) return false;
        look = g_now + 3;
        for (const wchar_t* dll : {L"xinput1_4.dll", L"xinput1_3.dll", L"xinput9_1_0.dll"})
            if (const HMODULE m = get ? nullptr : GetModuleHandleW(dll)) get = reinterpret_cast<Get>(reinterpret_cast<void*>(GetProcAddress(m, "XInputGetState")));
        for (DWORD i = 0; get && i < 4 && which < 0; ++i) if (Pad p{}; !get(i, &p)) which = int(i);
        if (which < 0) return false;
    }
    Pad p{};
    if (get(DWORD(which), &p)) return which = -1, false;
    return p.buttons & 2;
}
bool looking_around() {
    static double since = -1, until = 0;
    static int said = 0;
    const bool key = held(g_look_keys), down = key || pad_down();
    if (!down) since = -1;
    else if (since < 0) since = g_now;
    if (down && g_now - since > .15) {
        if (g_now >= until && said < 10) ++said, log(VISE_LOG_INFO, std::string("looking around: ") + (key ? "key" : "pad") + ", the game's map " + (yes(0x6A8DA5B50C5DE432, {0, 0xE31C6A41}) ? "1" : "0") + ", menu down " + (yes(0x6A8DA5B50C5DE432, {0, 0x4403F97F}) ? "1" : "0"));
        until = g_now + .3;
    }
    return g_now < until;
}
bool watching(const uint64_t (&ped)[2]) {
    const bool away[] = {yes(0x5729033625EDA6F2, {}), yes(0x20D007B80AB8D37F, {}), yes(0x184772FFFD0C6410, {}), yes(0xE2EB7E2EB1B8BA6C, {ped[0], ped[1]}), yes(0x7D0DA88AD501AD08, {ped[0], ped[1], 0}),
                         yes(0xCE552407408387F8, {}), yes(0x7A1B32DF74B52D9A, {}), yes(0x7736AFC7CCE82124, {ped[0], ped[1], 1}), looking_around()};
    const bool view[] = {yes(0xB7CB1BED799F158E, {}), yes(0x7989721DEFD1FBB7, {}), yes(0x6BA55EF6A2A154F5, {})};
    int seen = 0, bit = 1;
    bool hide = false, look = false;
    for (const bool b : away) seen |= b ? bit : 0, bit <<= 1, hide |= b;
    for (const bool b : view) seen |= b ? bit : 0, bit <<= 1, look |= b;
    static int last = -1, said = 0;
    if (seen != last && said < 60) {
        last = seen, ++said;
        char b[240];
        snprintf(b, sizeof b, "view: cutscene %d, faded %d, fading %d, phone camera %d, phone %d, cinematic %d, idle %d, down %d, looking around %d | game camera %d, vehicle camera %d, first person %d", away[0], away[1], away[2], away[3], away[4], away[5], away[6], away[7], away[8], view[0], view[1], view[2]);
        log(VISE_LOG_INFO, b);
    }
    return look && !hide;
}
// Is a message or a call on the screen? One that never goes away (the list says so, the screen perhaps not) counts for a while only.
bool notified() {
    static Feed before{-2, 0};
    static double until = 0;
    static int said = 0;
    const Feed f = feed();
    if (f.count != before.count || f.changes != before.changes) {
        if (f.count > 0) until = g_now + 20;
        if (said < 40) ++said, log(VISE_LOG_INFO, f.count < 0 ? "messages on the screen: can't be seen" : "messages on the screen: " + std::to_string(f.count) + " (change " + std::to_string(f.changes) + ")");
        before = f;
    }
    return f.count > 0 && g_now < until;
}
void slow_reads(const uint64_t (&car)[2]) {
    State& s = g_mine.s;
    alignas(16) float room[4]{}, left[4]{};
    call(0x9D3825FF88C2ACF0, {car[0], car[1], reinterpret_cast<uint64_t>(room), reinterpret_cast<uint64_t>(left)});
    const bool tank = room[0] > .01f && room[0] < 1e6f && left[0] >= 0;
    s.tank = tank ? room[0] : 0, s.fuel = tank ? std::min(1.f, left[0] / room[0]) : -1;
    s.handbrake = yes(0x2BDACD959D4223F0, {car[0], car[1]}), s.engine = yes(0xD33613CFE552CF8A, {car[0], car[1]});
    s.siren = yes(0x2BD8340A7E0612F6, {car[0], car[1]}), s.alarm = yes(0xBADBA0A62170658B, {car[0], car[1]});
    s.lights = yes(0x67AB7A0838693A63, {car[0], car[1], 0xE3A0BAC9}) ? 2 : yes(0x67AB7A0838693A63, {car[0], car[1], 0xC6A2C4F2}) ? 1 : 0;
    g_slow.nitro = yes(0xCAC43A3DF62352DD, {car[0], car[1]});
    const auto part = [&](uint32_t slot) { return uint32_t(call(0x5F92584040AFFA8B, {car[0], car[1], slot})); };
    const auto among = [](const auto& list, auto what) { return std::find(std::begin(list), std::end(list), what) != std::end(list); };
    // The induction slot holds one part, which takes the place of what the car left the factory with.
    const uint32_t induction = part(0xDA2AA669);
    bool turbo = among(kTurbos, induction), blower = among(kSuperchargers, induction);
    static uint32_t before[2]{};
    uint32_t on_hood = 0;
    if (!turbo && !blower)  // hood, engine bay, bodywork, air intakes, styling, exterior props
        for (const uint32_t slot : {0x659DA09Bu, 0xFB653F49u, 0x63E56DDFu, 0xBA5DEDEEu, 0x11AF89BAu, 0x232D2B5Fu}) if (const uint32_t p = part(slot); among(kBlowers, p)) blower = true, on_hood = p;
    if (!turbo && !blower) turbo = among(kFactoryTurbo, g_model);
    g_slow.boost = turbo || blower, s.blower = blower;
    if (before[0] != (induction ^ uint32_t(g_model)) || before[1] != on_hood) {
        before[0] = induction ^ uint32_t(g_model), before[1] = on_hood;
        char b[160];
        snprintf(b, sizeof b, "parts of %016llX: induction %08X, blower %08X, hood %08X: %s", static_cast<unsigned long long>(g_model), induction, on_hood, part(0x659DA09B), blower ? "supercharger" : turbo ? "turbo" : "neither");
        log(VISE_LOG_INFO, b);
    }
    const int hour = int(call(0x3D4E6E6637D30DF7, {}, 12)), minute = int(call(0x47DC2440B1E9DDCE, {}));
    const float clock = float(hour) + float(minute) / 60;
    g_mine.dark = clock >= 20 || clock < 6.25f || (s.lights && (clock >= 17.5f || clock < 8));
}
std::string hexa(uint64_t v) {
    char b[20];
    return snprintf(b, sizeof b, "%016llX", static_cast<unsigned long long>(v)), b;
}
// What a drive showed, for vise.log: one line for each vehicle, so that a wrong value or a scale that is too short can be found later.
struct Drive {
    double time = 0;
    float kmh = 0, limit = 0, rpm = 0, redline = 0, load = 0, cool = 999, hot = -1, fuel_from = -1, fuel_to = -1, boost = -1, nitro = -1, pitch = 0, roll = 0;
    int low = 99, high = -99, look = -1, lights = 0;
    bool blower = false, handbrake = false, siren = false, alarm = false, known = false;
} g_drive;
void drive_seen(const State& s, const Machine& m, double dt) {
    Drive& d = g_drive;
    d.time += dt, d.look = g_mine.look, d.kmh = std::max(d.kmh, s.kmh), d.rpm = std::max(d.rpm, s.rpm), d.redline = std::max(d.redline, s.redline), d.load = std::max(d.load, m.load), d.known |= m.known;
    if (s.temp >= 0) d.cool = std::min(d.cool, s.temp), d.hot = std::max(d.hot, s.temp);
    if (s.fuel >= 0) d.fuel_from = d.fuel_from < 0 ? s.fuel : d.fuel_from, d.fuel_to = s.fuel;
    if (s.gear != kSomeGear) d.low = std::min(d.low, s.gear), d.high = std::max(d.high, s.gear);
    d.boost = std::max(d.boost, s.turbo), d.nitro = std::max(d.nitro, s.nitro), d.lights = std::max(d.lights, s.lights), d.pitch = std::max(d.pitch, std::fabs(s.pitch)), d.roll = std::max(d.roll, std::fabs(s.roll));
    d.blower |= s.blower, d.handbrake |= s.handbrake, d.siren |= s.siren, d.alarm |= s.alarm;
}
void drive_over() {
    const Drive d = g_drive;
    g_drive = {};
    if (d.time < 5 || d.look < 0 || !g_model) return;
    const Look& k = kLooks[d.look];
    std::string odd;
    if (d.kmh > std::max(float(k.vmax), d.limit)) odd += " SPEED-OVER-SCALE";
    if (d.redline > 500 && d.rpm > d.redline * 1.1f) odd += " RPM-OVER-SCALE";
    if (d.known && d.kmh > 40 && d.high < 2 && k.family < Cycle) odd += " GEAR-STUCK";
    if (d.known && d.kmh > 40 && d.rpm < 100 && k.family < Cycle) odd += " NO-RPM";
    if (d.known && d.kmh > 40 && d.load <= 0 && k.family < Cycle) odd += " NO-LOAD";
    char b[500];
    snprintf(b, sizeof b, "drove %016llX: dial %d, %.0f s, top %.0f km/h of %d (game says %.0f), %.0f rpm, redline %.0f, gears %d to %d, load %.2f, %.0f to %.0f C, fuel %.3f to %.3f, %s %.2f, nitro %.2f, lights %d, handbrake %d, siren %d, alarm %d, tilt %.0f/%.0f, check:%s",
             static_cast<unsigned long long>(g_model), d.look, d.time, double(d.kmh), int(k.vmax), double(d.limit), double(d.rpm), double(d.redline), d.low, d.high, double(d.load), double(d.cool), double(d.hot), double(d.fuel_from), double(d.fuel_to),
             d.blower ? "supercharger" : "turbo", double(d.boost), double(d.nitro), d.lights, d.handbrake, d.siren, d.alarm, double(d.pitch), double(d.roll), odd.empty() ? " fine" : odd.c_str());
    log(VISE_LOG_INFO, b);
}
// The game's mod shops. VISE tells when one opens its door for a vehicle and while it shows its parts, never when the
// vehicle leaves. So the dial stays away until the car has rolled a way: counted from the last word of the shop and
// from the first stop after it, which is the parking place inside.
constexpr float kOutOfShop = 25;  // metres
struct Shop { bool in = false, stopped = false; float rolled = 0; double since = 0, on_foot = 0; } g_shop;
int g_shop_said = 0;
void VISE_CALL on_shop(void*, vise_str_view_t, vise_str_view_t) {
    if (!g_shop.in && g_shop_said < 20) ++g_shop_said, log(VISE_LOG_INFO, "mod shop: hidden");
    if (!g_shop.in) g_shop.since = g_now;
    g_shop.in = true, g_shop.stopped = false, g_shop.rolled = 0, g_shop.on_foot = 0;
}
void shop_left(const char* how) {
    char b[100];
    snprintf(b, sizeof b, "mod shop: left %s after %.0f s", how, g_now - g_shop.since);
    if (g_shop_said < 20) ++g_shop_said, log(VISE_LOG_INFO, b);
    g_shop = {};
}
bool in_shop(const uint64_t (&car)[2], double dt) {
    if (!g_shop.in) return false;
    g_shop.on_foot = 0;
    const float speed = std::clamp(real(0x5ACC207E04945AEF, {car[0], car[1]}, 0), 0.f, 100.f);  // metres a second
    if (speed < .3f && !g_shop.stopped) g_shop.stopped = true, g_shop.rolled = 0;
    if (speed >= .3f) g_shop.rolled += speed * float(dt);
    if (g_shop.rolled > kOutOfShop) shop_left("by car");
    return g_shop.in;
}
void nothing() {
    g_mine.at = 0;
    const std::lock_guard l(g_lock);
    g_seen.at = 0;
}
void VISE_CALL on_tick(void*, double dt) {
    if (!(dt > 0 && dt < 5)) dt = 0;
    g_now += dt;
    if (g_now >= g_file_at) {
        g_file_at = g_now + 2;
        if (const FILETIME t = written(g_ini); (t.dwLowDateTime | t.dwHighDateTime) && CompareFileTime(&t, &g_ini_time)) read_settings(), log(VISE_LOG_INFO, "settings read again");
        read_keys();
    }
    bool on;
    {
        const std::lock_guard l(g_lock);
        on = g_set.enabled;
    }
    if (!on) return nothing();
    // While the game's own clock stands, it is paused.
    if (const int timer = int(call(0x582C0998B0981713, {})); timer != g_timer) g_timer = timer, g_still = 0;
    else if ((g_still += dt) > .2 && timer) return nothing();
    uint64_t ped[2]{}, car[2]{}, driver[2]{};
    ped[0] = call(0x6471F11FF69D8A77, {}, 0, &ped[1]);
    if (!(ped[0] | ped[1])) return nothing();
    car[0] = call(0xE5D157829F6B52FE, {ped[0], ped[1], 0}, 0, &car[1]);
    if (!(car[0] | car[1]) && g_shop.in && (g_shop.on_foot += dt) > 3) shop_left("on foot");
    if (!(car[0] | car[1])) return drive_over(), g_model = 0, g_car[0] = g_car[1] = 0, nothing();
    if (in_shop(car, dt)) return nothing();
    if (!watching(ped)) return nothing();
    if (car[0] != g_car[0] || car[1] != g_car[1] || !g_model) {
        const uint64_t model = call(0x6DEF2C9A2589560C, {car[0], car[1]});
        if (!model) return nothing();
        const bool other = car[0] != g_car[0] || car[1] != g_car[1];
        if (other) drive_over();
        g_car[0] = car[0], g_car[1] = car[1], g_model = model;
        g_mine.look = find(model);
        if (g_mine.look < 0) g_mine.look = standard(model);
        for (const Addon& a : g_addons)
            if (a.key == model) g_mine.look = a.look;
        if (other) g_mine.s = {}, ++g_mine.vehicle, g_fresh = true, g_said = false, g_said_at = g_now + 4;
        g_slow = {};
        g_flying = g_mine.look >= 0 && (kLooks[g_mine.look].family == Plane || kLooks[g_mine.look].family == Marine);
    }
    if (g_mine.look < 0) return nothing();
    driver[0] = call(0x8F49AC9944BF22DD, {car[0], car[1], uint64_t(int64_t(-1))}, 0, &driver[1]);
    if (driver[0] != ped[0] || driver[1] != ped[1]) return nothing();
    if (g_now >= g_slow.next) slow_reads(car), g_mine.notified = notified(), g_slow.next = g_now + .12;
    State& s = g_mine.s;
    s.kmh = std::clamp(real(0x5ACC207E04945AEF, {car[0], car[1]}, 0), 0.f, 1500.f) * 3.6f;
    const Machine m = machine(car);
    if (m.known) s.rpm = m.rpm, s.redline = m.redline, s.gear = m.gear, s.electric = g_slow.sure ? g_slow.electric : m.electric, s.temp = s.electric ? -1 : m.temp;  // a wrecked engine would claim to be electric
    if (m.known && s.engine && m.rpm > 0 && !g_slow.sure) g_slow.sure = true, g_slow.electric = m.electric;
    if (!m.known) {
        const float r = real(0xC69FD0AC27EBDCDC, {car[0], car[1]}, -1);
        s.rpm = r > 0 && r < 60000 ? r : 0, s.redline = 0, s.temp = -1;
        s.gear = yes(0x065EEE33E7F82B83, {car[0], car[1]}) ? -1 : kSomeGear;
    }
    if (!s.engine) s.gear = 0, s.rpm = m.known ? s.rpm : 0;
    s.nitro = m.known && m.nitro >= 0 && (g_slow.nitro || m.nitro > 0) ? m.nitro : -1;
    // The game keeps no pressure that can be read. A turbo's needle goes with its sound, or, where that can't be heard, with the pedal and the revs:
    // it needs some before it wakes up. A supercharger hangs on the crankshaft and pushes from idle, in step with the revs, as long as the pedal is down.
    // The pedal counts, not only the pull of the engine: revved on the spot it hardly pulls at all.
    const float red = s.redline > 0 ? s.redline : float(kLooks[g_mine.look].red), turns = s.rpm / red, spool = sat((turns - .215f) / .265f);  // full from about half the revs
    static float revs_before = 0, climb = 0;
    static bool pedal_seen = false;  // pad or keyboard give the pedal here, so that no pedal means no gas
    g_mine.dump = g_mine.refill = false;
    s.turbo = -1;
    if (g_slow.boost && m.known && !s.electric) {
        const float key = held(g_gas_keys) ? 1.f : 0.f;  // where the pad stays silent for the keyboard
        const float pedal = std::max(key, std::max(sat(real(0x13ADF63AA47B2F63, {0, 0x5B9FD4E2}, 0)), sat(real(0xACD84A9C13C36472, {0, 0x5B9FD4E2}, 0)))), rise = float((s.rpm - revs_before) / std::max(.001, dt));
        climb = std::max(rise > red * .06f && s.rpm > red * .2f ? 1.f : 0.f, climb - float(dt) * 4);  // revs that climb say so too, whatever gives the gas
        revs_before = s.rpm;
        const float effort = std::max({pedal, sat(m.load), climb});
        const float heard = s.blower ? -1 : whistle(car);
        pedal_seen |= pedal > .3f;
        const bool lifted = pedal_seen && pedal < .1f && m.load < .5f;  // an engine that pulls hard has gas, whatever the pedal says
        s.turbo = !s.engine || lifted ? 0 : s.blower ? effort * sat(.25f + .75f * turns) : std::max(heard, effort * spool * spool * (3 - 2 * spool));
        // Gears: cut from the moment the gearbox is on its way to the next one, for half a second at most, and a little after it is in.
        Change& c = g_change;
        const bool counts = m.steps && s.gear > 0 && c.gear > 0 && s.kmh > 5;
        const bool begins = counts && m.shifting && !c.busy, arrives = counts && s.gear != c.gear;
        if (begins || (arrives && g_now > c.began + .7)) {
            c.began = g_now, c.cut = g_now + (begins ? .5 : .26);
            c.from = c.gear, c.high = c.low = g_needle, c.told = false;
        }
        if (arrives) c.cut = std::max(g_now + .12, std::min(c.cut, c.began + .26)), c.to = s.gear;
        c.busy = m.shifting, c.gear = s.gear;
        const bool cut = g_now < c.cut;
        if (cut) s.turbo *= s.blower ? .55f : .12f;
        g_mine.dump = cut || lifted || !s.engine, g_mine.refill = !cut && g_now < c.cut + 1.5;
        if (!c.told) {
            c.low = std::min(c.low, float(g_needle));
            if (g_now > c.cut + .9) {
                char b[160];
                snprintf(b, sizeof b, "gear %d to %d: boost needle %.2f, down to %.2f, %.2f a second later%s", c.from, s.gear, double(c.high), double(c.low), double(g_needle), lifted ? " (gas off)" : "");
                if (c.told = true; c.high > .3f && c.said < 25) ++c.said, log(VISE_LOG_INFO, b);
            }
        }
        // What the needle did while standing, for the log
        static double from = 0;
        static float most[4]{};  // pedal, sound, revs, needle
        static int said = 0;
        if (s.kmh < 3 && pedal > .1f) {
            if (from <= 0) from = g_now, std::fill(std::begin(most), std::end(most), -1.f);
            most[0] = std::max(most[0], pedal), most[1] = std::max(most[1], heard), most[2] = std::max(most[2], turns), most[3] = std::max(most[3], s.turbo);
        } else if (from > 0) {
            char b[160];
            snprintf(b, sizeof b, "revved on the spot: %s, pedal %.2f, sound %.2f, revs %.2f, needle %.2f", s.blower ? "supercharger" : "turbo", double(most[0]), double(most[1]), double(most[2]), double(most[3]));
            if (g_now - from > .3 && said < 20) ++said, log(VISE_LOG_INFO, b);
            from = 0;
        }
    }
    else g_change.gear = 0, g_change.busy = false, g_change.told = true;
    if (g_flying) {
        uint64_t high = 0;
        call(0x6C660BB25792A0F9, {car[0], car[1]}, 0, &high);  // x, y | z
        const uint32_t bits = uint32_t(high);
        float z;
        memcpy(&z, &bits, 4), s.alt = std::isfinite(z) ? std::clamp(z, 0.f, 20000.f) : 0;
        const uint64_t tilt = call(0x3CD34B701F635079, {car[0], car[1], 2});  // radians: pitch, roll | heading
        float turned[2];
        memcpy(turned, &tilt, 8);
        for (float& a : turned) a = std::isfinite(a) && std::fabs(a) < 7 ? a * 57.29578f : 0;
        s.pitch = turned[0], s.roll = turned[1];
        s.heading = std::fmod(720 - real(0x91D0AAF83DCF226A, {car[0], car[1]}, 0), 360.f);  // the game counts the other way round
    }
    if (g_drive.limit <= 0) g_drive.limit = std::max(.1f, real(0x6EAD60F401AD0CBB, {car[0], car[1]}, 0) * 3.6f);
    s.limit = g_drive.limit;
    drive_seen(s, m, dt);
    static double stood = 0;  // a stall of a moment doesn't count; what is pedalled has no engine
    stood = s.engine || (g_mine.look >= 0 && kLooks[g_mine.look].family == Cycle) ? 0 : stood + dt;
    g_mine.off = stood > .4 || (stood > 0 && g_mine.off);
    if (g_fresh && stood > 0) g_mine.off = true;
    g_fresh = false;
    g_mine.at = GetTickCount64();
    {
        const std::lock_guard l(g_lock);
        g_seen = g_mine;
    }
    if (!g_said && g_now >= g_said_at) {
        g_said = true;
        char b[400];
        snprintf(b, sizeof b, "model %s: dial %d%s, %.0f km/h, %.0f rpm of %.0f, gear %d, load %.2f, %.0f C, fuel %.2f of %.1f, nitro %.2f, %s %.2f, lights %d (state %d), handbrake %d, engine %d, night %d%s", hexa(g_model).c_str(), g_mine.look,
                 g_mine.look >= kSpare ? " (standard)" : "", double(s.kmh), double(s.rpm), double(s.redline), s.gear, double(m.load), double(s.temp), double(s.fuel), double(s.tank), double(s.nitro), s.blower ? "supercharger" : "turbo", double(s.turbo), s.lights, int(call(0x869C1F4818C690F1, {car[0], car[1]})), s.handbrake,
                 s.engine, g_mine.dark, m.known ? "" : " [natives only]");
        log(VISE_LOG_INFO, b);
    }
}

// ---- the drawing -----------------------------------------------------------------------------------
struct Picture { std::vector<uint8_t> px; int w = 0, h = 0; uint64_t number = 0; float opacity = 0; };
Picture g_picture;                     // the last one done
std::atomic<float> g_height{0};        // of the screen
std::atomic<bool> g_stop{false};
std::thread g_worker;

struct Faces {  // what doesn't move, by day and by night
    int look = -1;
    float scale = 0, red = 0;
    bool mph = false, electric = false, boost = false, blower = false;
    float limit = 0, pod = 0;
    std::vector<float> day, night, now;
    float n = -1;
};
void lay(Canvas& top, const std::vector<float>& under, std::vector<uint8_t>& out) {  // the moving parts over the face; to 8 bits, colours not multiplied
    out.resize(top.px.size());
    for (size_t i = 0; i < out.size(); i += 4) {
        const float* const a = &top.px[i];
        const float* const b = &under[i];
        const float k = 1 - a[3], w = a[3] + b[3] * k;
        if (w <= .002f) { out[i] = out[i + 1] = out[i + 2] = out[i + 3] = 0; continue; }
        const float f = 255 / w;
        for (size_t q = 0; q < 3; ++q) out[i + q] = uint8_t(std::min(255.f, (a[q] + b[q] * k) * f + .5f));
        out[i + 3] = uint8_t(std::min(255.f, w * 255 + .5f));
    }
}
void follow(float& v, float to, float dt, float tau) { v += (to - v) * (1 - std::exp(-dt / tau)); }
void draw_all() {
    Faces faces;
    Canvas canvas(480, 284, 1);
    State s;  // as shown
    std::vector<uint8_t> out;
    uint32_t vehicle = 0;
    float shown = 0, sweep = -1, clock = 0, eased = -1;
    bool was_on = true, empty = true;
    LARGE_INTEGER hz, last, now;
    QueryPerformanceFrequency(&hz), QueryPerformanceCounter(&last);
    while (!g_stop) {
        Seen seen;
        Settings set;
        {
            const std::lock_guard l(g_lock);
            seen = g_seen, set = g_set;
        }
        QueryPerformanceCounter(&now);
        const float dt = std::clamp(float(now.QuadPart - last.QuadPart) / float(hz.QuadPart), .001f, .1f);
        last = now, clock = std::fmod(clock + dt, 3600.f);
        const float height = g_height;
        const bool show = seen.at && !seen.off && GetTickCount64() - seen.at < 250 && seen.look >= 0 && height >= 200;
        shown = std::clamp(shown + (show ? dt / .22f : -dt / .15f), 0.f, 1.f);
        if (!show && shown <= 0) {
            if (!empty) {
                const std::lock_guard l(g_lock);
                g_picture.opacity = 0, empty = true;
            }
            if (seen.at && seen.off) vehicle = seen.vehicle, s = seen.s, eased = s.turbo, was_on = false, sweep = -1;  // the needles greet the driver when it starts
            Sleep(40);
            continue;
        }
        const float dark = set.night == 1 || (set.night == 0 && seen.dark) ? 1.f : 0.f;
        if (seen.at && seen.vehicle != vehicle) {  // another vehicle: its needles start where they belong
            vehicle = seen.vehicle, s = seen.s, eased = s.turbo, s.night = dark, was_on = s.engine, sweep = -1;
        }
        if (seen.at) {
            const State& to = seen.s;
            const float night = s.night, t = clock;
            State next = to;
            next.kmh = s.kmh, next.rpm = s.rpm, next.fuel = s.fuel, next.turbo = s.turbo, next.nitro = s.nitro, next.temp = s.temp, next.alt = s.alt, next.heading = s.heading, next.pitch = s.pitch, next.roll = s.roll;
            follow(next.kmh, to.kmh, dt, .07f), follow(next.rpm, to.rpm, dt, .045f), follow(next.alt, to.alt, dt, .15f);
            const auto or_none = [&](float& v, float target, float tau) { if (target < 0 || v < 0) v = target; else follow(v, target, dt, tau); };
            or_none(next.fuel, to.fuel, .5f), or_none(next.temp, to.temp, .6f), or_none(next.nitro, to.nitro, .08f);
            // Pressure builds and falls softly, also when the gears change: the needle follows a value that itself follows.
            if (to.turbo < 0 || s.turbo < 0) next.turbo = eased = to.turbo;
            else {
                const bool falls = to.turbo < eased, quick = falls && seen.dump;
                follow(eased, to.turbo, dt, quick ? .07f : to.blower ? .14f : falls ? .24f : seen.refill ? .2f : .32f);
                follow(next.turbo, eased, dt, quick ? .06f : to.blower ? .1f : seen.refill ? .1f : .16f);
            }
            g_needle = next.turbo;
            float turn = std::fmod(to.heading - next.heading + 540, 360.f) - 180;
            next.heading = std::fmod(next.heading + turn * (1 - std::exp(-dt / .1f)) + 360, 360.f);
            const float bank = std::fmod(to.roll - next.roll + 900, 360.f) - 180;
            next.roll = std::fmod(next.roll + bank * (1 - std::exp(-dt / .08f)) + 900, 360.f) - 180, follow(next.pitch, to.pitch, dt, .08f);
            next.night = std::clamp(night + (dark > night ? dt : -dt) / 1.5f, std::min(night, dark), std::max(night, dark));
            next.t = t, next.mph = set.mph;
            s = next;
            if (s.engine && !was_on && to.kmh < 8) sweep = 0;  // the key is turned: the needles go up and back once
            was_on = s.engine;
        }
        // the face
        const Look& k = kLooks[std::clamp(seen.look, 0, int(std::size(kLooks)) - 1)];
        const float scale = std::clamp(height / 1440 * set.scale * .95f * size_of(k), .25f, 4.f), red = std::round(s.redline / 100);
        if (show || faces.look < 0)
            if (faces.look != seen.look || faces.scale != scale || faces.red != red || faces.mph != s.mph || faces.electric != s.electric || faces.boost != (s.turbo >= 0) || faces.blower != s.blower || faces.limit != s.limit) {
                faces.boost = s.turbo >= 0, faces.blower = s.blower, faces.limit = s.limit, faces.pod = faces.boost ? pod_x(k, s) : 480;
                faces.look = seen.look, faces.scale = scale, faces.red = red, faces.mph = s.mph, faces.electric = s.electric, faces.n = -1;
                for (int i = 0; i < 2; ++i) {
                    Canvas c(480, 284, scale, room(faces.pod));
                    State f = s;
                    f.night = float(i);
                    draw(c, k, f, true, faces.pod);
                    (i ? faces.night : faces.day) = std::move(c.px);
                }
                canvas = Canvas(480, 284, scale, room(faces.pod));
            }
        if (faces.n != s.night) {
            faces.n = s.night, faces.now.resize(faces.day.size());
            for (size_t i = 0; i < faces.now.size(); ++i) faces.now[i] = faces.day[i] + (faces.night[i] - faces.day[i]) * faces.n;
        }
        State v = s;
        if (sweep >= 0 && (sweep += dt / 1.3f) < 1) {
            const float up = std::sin(sweep * kPi), top = (s.redline > 0 ? s.redline * 1.1f : float(k.rmax));
            v.rpm = std::max(v.rpm, top * up), v.kmh = std::max(v.kmh, float(k.vmax) * up), v.turbo = v.turbo >= 0 ? std::max(v.turbo, up) : -1;
        } else sweep = -1;
        std::fill(canvas.px.begin(), canvas.px.end(), 0.f), std::fill(canvas.em.begin(), canvas.em.end(), 0.f), canvas.shine = 0;
        draw(canvas, kLooks[faces.look], v, false, faces.pod);
        lay(canvas, faces.now, out);
        {
            const std::lock_guard l(g_lock);
            g_picture.px.swap(out), g_picture.w = canvas.w, g_picture.h = canvas.h, ++g_picture.number, g_picture.opacity = shown * shown * (3 - 2 * shown) * set.opacity, empty = false;
        }
        QueryPerformanceCounter(&now);
        const int spent = int((now.QuadPart - last.QuadPart) * 1000 / hz.QuadPart);
        Sleep(DWORD(std::max(1, 1000 / set.fps - spent)));
    }
}

// ---- the overlay -----------------------------------------------------------------------------------
constexpr float kAboveMessages = 380;  // of 1440: room for a message of six lines
void VISE_CALL on_hud(void*, const vise_draw_api_v1* d) {
    static uint32_t canvas = 0;
    static int w = 0, h = 0, failed = 0;
    static uint64_t number = 0;
    if (!d || d->size < offsetof(vise_draw_api_v1, destroy_canvas) + sizeof(void*) || !d->create_canvas || failed > 20) return;
    g_height = d->viewport_height;
    const std::lock_guard l(g_lock);
    if (g_picture.opacity <= 0 || g_picture.px.empty()) return;
    if (g_seen.at && GetTickCount64() - g_seen.at > 600) return;  // the ticks have stopped: paused, or loading
    if (canvas && (w != g_picture.w || h != g_picture.h)) d->destroy_canvas(d->ctx, canvas), canvas = 0;
    if (!canvas) {
        canvas = d->create_canvas(d->ctx, uint32_t(g_picture.w), uint32_t(g_picture.h)), w = g_picture.w, h = g_picture.h, number = 0;
        if (!canvas) {
            if (++failed == 20) log(VISE_LOG_ERROR, "the overlay gives no canvas: the dials can't be shown");
            return;
        }
    }
    if (number != g_picture.number) {
        if (!d->update_canvas(d->ctx, canvas, g_picture.px.data(), g_picture.px.size(), uint32_t(w) * 4)) { d->destroy_canvas(d->ctx, canvas), canvas = 0, ++failed; return; }
        number = g_picture.number;
    }
    const float unit = d->viewport_height / 1440, fw = float(w), fh = float(h);
    const float x = g_set.place == 1 ? (d->viewport_width - fw) / 2 : g_set.place == 2 ? g_set.right * unit : d->viewport_width - fw - g_set.right * unit;
    // Out of the way of a message: up, and down again when it is gone.
    static float lift = 0;
    static ULONGLONG then = 0;
    const ULONGLONG t = GetTickCount64();
    const float dt = std::min(.1f, float(t - then) / 1000);
    then = t, lift = std::clamp(lift + (g_seen.at && g_seen.notified && g_set.place == 0 ? dt : -dt) / .35f, 0.f, 1.f);
    const float bottom = g_set.bottom + std::max(0.f, kAboveMessages - g_set.bottom) * lift * lift * (3 - 2 * lift);
    if (d->draw_canvas(d->ctx, canvas, std::floor(x), std::floor(d->viewport_height - fh - bottom * unit), fw, fh, 1, 1, 1, g_picture.opacity)) failed = 0;
}

#define FONT(name, file) extern "C" const uint8_t name[], name##_end[]; asm(".section .rdata,\"dr\"\n.globl " #name "\n.balign 16\n" #name ":\n.incbin \"fonts/" file ".ttf\"\n.globl " #name "_end\n" #name "_end:\n.byte 0\n.text\n");
}  // namespace
FONT(f_barlow, "Barlow-Medium") FONT(f_barlow_b, "Barlow-SemiBold") FONT(f_cond, "BarlowCondensed-Medium") FONT(f_cond_i, "BarlowCondensed-SemiBoldItalic") FONT(f_michroma, "Michroma-Regular")
FONT(f_saira, "Saira") FONT(f_oxanium, "Oxanium") FONT(f_jost, "Jost") FONT(f_arimo, "Arimo") FONT(f_limelight, "Limelight-Regular") FONT(f_rajdhani, "Rajdhani-SemiBold") FONT(f_orbitron, "Orbitron")
FONT(f_righteous, "Righteous-Regular") FONT(f_oswald, "Oswald") FONT(f_poiret, "PoiretOne-Regular")

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info) {
    if (!vise_host_compatible(host) || !info) return VISE_ERR_ABI_MISMATCH;
    *info = {sizeof *info, VISE_ABI_MAJOR, VISE_ABI_MINOR, {kName, strlen(kName)}, {kVersion, strlen(kVersion)}, {"Wnonymoux", 9}};
    if (g_host) return VISE_ERR_ALREADY_REGISTERED;
    g_host = host;
    const std::pair<const uint8_t*, const uint8_t*> fonts[kFonts] = {{f_barlow, f_barlow_end}, {f_barlow_b, f_barlow_b_end}, {f_cond, f_cond_end}, {f_cond_i, f_cond_i_end}, {f_michroma, f_michroma_end}, {f_saira, f_saira_end}, {f_oxanium, f_oxanium_end}, {f_jost, f_jost_end},
        {f_arimo, f_arimo_end}, {f_limelight, f_limelight_end}, {f_rajdhani, f_rajdhani_end}, {f_orbitron, f_orbitron_end}, {f_righteous, f_righteous_end}, {f_oswald, f_oswald_end}, {f_poiret, f_poiret_end}};
    for (int i = 0; i < kFonts; ++i)
        if (!F[size_t(i)].load({fonts[i].first, fonts[i].second})) return g_host = nullptr, VISE_ERR_INTERNAL;
    F[Poiret].heavier = .8f;
    wchar_t path[1024];
    HMODULE me = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&on_tick), &me);
    const DWORD n = GetModuleFileNameW(me, path, 1024);
    if (n < 5 || n >= 1024) return g_host = nullptr, VISE_ERR_UNAVAILABLE;
    g_ini.assign(path, n), g_ini.replace(g_ini.size() - 4, 4, L".ini");
    read_settings();
    read_keys();
    look_at_image();
    if (const vise_status_t st = host->register_tick(host->ctx, on_tick, nullptr, &g_tick); st != VISE_OK) return g_host = nullptr, st;
    if (const vise_status_t st = host->register_hud(host->ctx, on_hud, nullptr, &g_hud); st != VISE_OK) return host->unregister_tick(host->ctx, g_tick), g_host = nullptr, st;
    constexpr char shop[] = "vise:vehicle_shop";
    if (host->subscribe_event(host->ctx, {shop, sizeof shop - 1}, on_shop, nullptr, &g_shop_event) != VISE_OK) g_shop_event = {}, log(VISE_LOG_WARN, "VISE doesn't tell about mod shops: the dial stays on in them");
    g_stop = false, g_worker = std::thread(draw_all);
    SetThreadPriority(HANDLE(g_worker.native_handle()), THREAD_PRIORITY_BELOW_NORMAL);
    log(VISE_LOG_INFO, std::string(kVersion) + " ready, " + std::to_string(kSpare) + " vehicles and " + std::to_string(int(kSpares)) + " standard dials");
    return VISE_OK;
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host) {
    if (!g_host) return;
    if (g_shop_event.id) host->unsubscribe_event(host->ctx, g_shop_event);
    host->unregister_hud(host->ctx, g_hud), host->unregister_tick(host->ctx, g_tick);
    g_stop = true;
    if (g_worker.joinable()) g_worker.join();
    g_host = nullptr;
}
