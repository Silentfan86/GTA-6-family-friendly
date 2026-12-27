// Laesst gta-6-family-friendly.cpp unveraendert gegen eine nachgestellte Spielwelt laufen.
#include "../src/gta-6-family-friendly.cpp"
#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>
struct Ende {};
struct W { std::string key; };
static uint64_t zeit = 100000; static std::map<std::wstring, std::wstring> ini; static DWORD mixer = 0x80008000;
static uint64_t id; static std::vector<uint64_t> a; static uint64_t ret[16];
static bool cam = true, faded, imAuto, mission; static int skips, drawn, removed, decals; static std::set<uint64_t> bloodCleared, ids;
struct P { Vector3 o; bool auto_, tot; }; static std::map<uint64_t, P> peds; static std::map<uint64_t, uint32_t> inv;  // guid -> key
static uint32_t hand = kFaust; static std::set<uint64_t> nocoll; static std::set<uint32_t> disabled; static bool removable = true; static uint32_t holster = 0; static bool klebtAnMir = false; static int versucht = 0; static std::set<uint32_t> besitz;
static uint64_t ichId = 1; static std::vector<std::string> logs, toasts; static std::function<void()> schritt; static void (*mainFn)();
static bool firingOff; static int fehler; static KeyboardHandler kb; static void (*unload)(); static std::vector<VhMenuItem> menue;
struct Auto { Vector3 o; int schloss; }; static std::map<uint64_t, Auto> autos; static std::map<uint64_t, uint64_t> sitzt;  // Figur -> Auto
static std::set<uint64_t> missionsFigur; static Vector3 ich0; static uint64_t meinAuto = 500; static int warp, stern, maxStern = 5, polIgn = 0, cops = 1, abbruch, gelesen; static bool jacking, fahrer = true;
static std::vector<uint32_t> aktiv; static int leseFehler; static std::map<std::string, VhEventHandler> ereignis;
static bool gun(uint32_t k) { return k == 0x7F0243FE || k == 0x63701876; }
static uint64_t kMaxGet, kStern, kPolIgn, kCops;
static std::map<uint64_t, uint32_t> traegt; static std::set<uint64_t> klebt, unsichtbar, tankSicher; struct Ding { Vector3 o; uint32_t art; uint64_t an; }; static std::map<uint64_t, Ding> dinge;
static std::vector<std::pair<uint32_t, uint32_t>> theke; static bool bytesFalsch; static void* umleitung; static int echt;
static std::set<uint64_t> kampf, stur, taub, entwaffnet; static std::vector<uint64_t> sanft, hart; static uint64_t uebergangen; static int schaden = 1;
static std::set<uint64_t> alarmAus, kurz; static std::vector<uint64_t> motorAn; static int stunde = 23, minute = 10, uhrSteht; static uint32_t wetter = 77; static bool wetterFest;
static DWORD vorn = 42; static bool altTaste, gestartet; static std::vector<int> tasten; static uint64_t skriptAb;
static BYTE statik[0x400]; static std::set<uint32_t> taetig; static std::map<uint32_t, std::map<uint32_t, int>> sperrt; static bool nieBestaetigt;
// Waffenliste, Artikelkatalog, Aktionen, Schubser, Clubs
static int listen, listeFehlt, verweigert; static std::set<uint32_t> gruende; static std::map<uint32_t, std::map<int, int>> aktion; static std::set<uint64_t> gemenge;
static Vector3 club{7000, 7000, 10}; static int innen = 0; static bool flaecheAn; static BYTE saetze[3 * 0x68]; static BYTE katalog[0x68]; static BYTE* katalogZeiger = katalog;
static uint32_t& marke(int i) { return *(uint32_t*)(saetze + i * 0x68 + 0x20); }
static struct KatalogAnlegen { KatalogAnlegen() { const uint32_t k[] = {0x29E48687, 0x63701876, 0x7F0243FE}; for (int i = 0; i < 3; i++) memcpy(saetze + i * 0x68, &k[i], 4), memcpy(saetze + i * 0x68 + 0x10, &k[i], 4), marke(i) = 0x104; marke(1) = 0x10D; BYTE* z = saetze; const uint16_t n = 3; memcpy(katalog + 0x58, &z, 8), memcpy(katalog + 0x60, &n, 2); } } katalogAnlegen;
static uint32_t listenArt; static bool listeBlind; static std::vector<std::pair<uint64_t, uint32_t>> liste() { std::vector<std::pair<uint64_t, uint32_t>> l; const auto dazu = [&](uint64_t g, uint32_t k) { if ((k == 0x3BB4EDF6 || k == 0x29E48687 ? joaat("tool") : joaat("Weapon")) == listenArt) l.push_back({g, k}); }; for (auto& i : inv) dazu(i.first, i.second); if (holster && !listeBlind) dazu(777, holster); return l; }
extern "C" {
UINT SendInput(UINT, INPUT* e, int) { if (e->ki.wVk != VK_RETURN) abort(); tasten.push_back(e->ki.dwFlags); return 1; } HWND GetForegroundWindow() { return nullptr; }
DWORD GetWindowThreadProcessId(HWND, DWORD* p) { *p = vorn; return 1; } DWORD GetCurrentProcessId() { return 42; } SHORT GetAsyncKeyState(int) { return altTaste ? (SHORT)0x8000 : 0; }
void Sleep(DWORD ms) { zeit += ms; if (skriptAb && zeit >= skriptAb) g_skriptLaeuft = true; } HANDLE CreateThread(void*, size_t, DWORD (*f)(void*), void*, DWORD, DWORD*) { gestartet = f == startThread; return (HANDLE)1; }
int CloseHandle(HANDLE) { return 1; } int GetModuleHandleExW(DWORD, const wchar_t*, HMODULE*) { return 1; } void FreeLibraryAndExitThread(HMODULE, DWORD) { abort(); }
uint64_t GetTickCount64() { return zeit; } int QueryPerformanceFrequency(LARGE_INTEGER* f) { f->QuadPart = 1000; return 1; } int QueryPerformanceCounter(LARGE_INTEGER* t) { t->QuadPart = (int64_t)zeit; return 1; }
DWORD GetModuleFileNameW(HMODULE, wchar_t* b, DWORD) { wcscpy(b, L"C:\\Games\\GTA 6\\vodka\\mods\\gta-6-family-friendly.asi"); return wcslen(b); }
static bool alteGeladen, alteIniDa = true; HMODULE GetModuleHandleW(const wchar_t* n) { if (wcscmp(n, L"GewaltfreiVI.asi")) abort(); return alteGeladen ? (HMODULE)2 : nullptr; }
DWORD GetFileAttributesW(const wchar_t* n) { if (wcscmp(n, L"C:\\Games\\GTA 6\\vodka\\mods\\GewaltfreiVI.ini")) abort(); return alteIniDa ? 32 : INVALID_FILE_ATTRIBUTES; }
DWORD GetPrivateProfileSectionW(const wchar_t* s, wchar_t* o, DWORD, const wchar_t* f) { if (!wcsstr(f, L"\\GewaltfreiVI.ini")) abort(); static const wchar_t e[] = L"BlutEntfernen=1\0VorhandeneWaffenLoeschen=0\0MissionsAbstand=30\0", o1[] = L"Ort00=-9000.0 9000.0 5.0\0"; const bool a = !wcscmp(s, L"GewaltfreiVI"), b = !wcscmp(s, L"EigeneSperren"); o[0] = o[1] = 0; if (a) memcpy(o, e, sizeof e); if (b) memcpy(o, o1, sizeof o1); return a || b; }
UINT GetPrivateProfileIntW(const wchar_t* s, const wchar_t* k, int d, const wchar_t* f) { if (wcscmp(f, L"C:\\Games\\GTA 6\\vodka\\mods\\gta-6-family-friendly.ini")) abort(); auto i = ini.find(std::wstring(s) + L"/" + k); return i == ini.end() ? d : (UINT)wcstoul(i->second.c_str(), 0, 10); }
DWORD GetPrivateProfileStringW(const wchar_t* s, const wchar_t* k, const wchar_t* d, wchar_t* o, DWORD n, const wchar_t*) { auto i = ini.find(std::wstring(s) + L"/" + k); std::wstring v = i == ini.end() ? d : i->second; wcsncpy(o, v.c_str(), n); return v.size(); }
int WritePrivateProfileStringW(const wchar_t* s, const wchar_t* k, const wchar_t* v, const wchar_t*) { std::wstring p = std::wstring(s) + L"/"; if (!k) { for (auto i = ini.begin(); i != ini.end();) i = i->first.rfind(p, 0) == 0 ? ini.erase(i) : ++i; } else ini[p + k] = v; return 1; }
HMODULE LoadLibraryExW(const wchar_t*, void*, DWORD) { return (HMODULE)1; }
static UINT nd() { return 1; } static UINT gv(UINT_PTR, DWORD* v) { *v = mixer; return 0; } static UINT sv(UINT_PTR, DWORD v) { mixer = v; return 0; }
void* GetProcAddress(HMODULE, const char* n) { return !strcmp(n, "waveOutGetNumDevs") ? (void*)nd : !strcmp(n, "waveOutGetVolume") ? (void*)gv : (void*)sv; }
void scriptRegister(HMODULE, void (*m)()) { mainFn = m; } void scriptUnregister(HMODULE) {} void unloadHandlerRegister(HMODULE, void (*h)()) { unload = h; }
void keyboardHandlerRegister(KeyboardHandler h) { kb = h; } void keyboardHandlerUnregister(KeyboardHandler) {}
void nativeInit(uint64_t i) { id = i; a.clear(); ids.insert(i); } void nativePush64(uint64_t c) { a.push_back(c); }
uint64_t* nativeCall() {
    memset(ret, 0, sizeof ret); auto V = [&](Vector3 v) { memcpy(ret, &v, 16); };
    switch (id) {
    case 0xB7CB1BED799F158E: ret[0] = cam; break;                                     // IS_GAMEPLAY_CAM_RENDERING
    case 0x6471F11FF69D8A77: ret[0] = ichId; break;                                   // PLAYER_PED_ID
    case 0x045C4FA1175DA798: if ((uint32_t)a[1] == 0xCDC4E4E9) { float f; memcpy(&f, &a[2], 4); if (f == 1.0f) skips++; ret[0] = 1; } break;
    case 0xF863094301664992: disabled.insert((uint32_t)a[1]); break;
    case 0x2A060376D68F6D60: firingOff = true; break;
    case 0xE2DA35F466854298: ret[0] = a[0] == ichId ? imAuto : peds.count(a[0]) && peds[a[0]].auto_; break;
    case 0xE5D157829F6B52FE: ret[0] = a[0] == ichId ? (imAuto ? meinAuto : 0) : sitzt.count(a[0]) ? sitzt[a[0]] : 0; break;
    case 0x8F49AC9944BF22DD: ret[0] = a[0] == meinAuto ? (fahrer ? ichId : 77) : 0; for (auto& p : sitzt) if (p.second == a[0]) ret[0] = p.first; break;
    case 0x8832864DA60C0E9A: ret[0] = 0; break;
    case 0xB24B442EEC7E6F09: ret[0] = missionsFigur.count(a[0]); break;
    case 0xF8A2AA2669087595: autos[a[0]].schloss = (int)a[2]; break;
    case 0xB0DB962C379802EB: ret[0] = autos[a[0]].schloss; break;
    case 0xA71ADD9A96D61DDE: if (a.size() != 5) abort(); ((uint64_t*)a[2])[0] = 0x80000000; ((uint64_t*)a[2])[1] = 9000 + a[0]; ret[0] = traegt.count(a[0]) && a[3] == 1; break;
    case 0x635344FA7BEFA8BF: ret[0] = dinge.count(a[0]) ? dinge[a[0]].art : 0; break;
    case 0x75A99B7EA928EC77: ret[0] = dinge.count(a[0]) ? dinge[a[0]].an : 0; break; case 0xD225B15A307E896E: ret[0] = peds.count(a[0]) || a[0] == ichId; break;
    case 0x37B27ED0E86B4B03: a[2] ? (void)unsichtbar.erase(a[0]) : (void)unsichtbar.insert(a[0]); break; case 0x650F4A03C4C6F56C: ret[0] = 8000 + a[0]; break;
    case 0x5DFFE3EBA86A0418: tankSicher.insert(a[0]); break;
    case 0xAF1B44ADE11A2AB3: alarmAus.insert(a[0]); break;
    case 0xEF7185CF3B34C7C6: case 0xE0EF4FFB6A7C23C7: if (a.size() != 3 || a[2]) abort(); kurz.insert(a[0]); break;
    case 0x3465D18749B305EB: motorAn.push_back(a[0]); break;
    case 0x3D4E6E6637D30DF7: ret[0] = stunde; break; case 0x47DC2440B1E9DDCE: ret[0] = minute; break;
    case 0x04D21127C5AD3A60: stunde = (int)a[0], minute = (int)a[1]; break; case 0x6D40C881B2E5A6F3: uhrSteht = (int)a[0]; break;
    case 0x4358CD16B414BD51: case 0x09D5557CAEFDE2C9: ret[0] = wetter; break;
    case 0x01F6A4A5A6E8B0E5: if (a.size() != 7) abort(); wetter = (uint32_t)a[0], wetterFest = true; break; case 0xECE1B51627A201A3: wetterFest = false; break;
    case 0xD1F0E9882BD42914: ret[0] = autos.count(a[0]) || peds.count(a[0]) || dinge.count(a[0]) || a[0] == ichId; break;
    case 0xE2049E25B51B006E: ret[0] = jacking; break;
    case 0x834CDF67555CB075: if (a[0] == ichId) abbruch++, jacking = false; else hart.push_back(a[0]), kampf.erase(a[0]); break;
    case 0xE9500D321E10C3ED: if (a.size() != 4) abort(); sanft.push_back(a[0]); if (!stur.count(a[0])) kampf.erase(a[0]); break;
    case 0x9959D871B7A60E03: if (a[2]) abort(); ret[0] = kampf.count(a[0]); break; case 0xE152AEA6B1DF64D3: ret[0] = 0; break;
    case 0x9268240B607556B2: a[2] ? (void)taub.insert(a[0]) : (void)taub.erase(a[0]); break;
    case 0x76DA47ADCB9CF589: uebergangen = a[2] ? a[0] : 0; break; case 0x22BE8DAB99B9F212: schaden = 0; break; case 0x2E29C3C0B91A9583: schaden = 1; break;
    case 0xF9F5FD94F97BC258: { if (a.size() != 9) abort(); memcpy(&ich0, &a[2], 12); if (!imAuto) ich0.z += 1; warp++; break; }
    case 0x6D738559B1B46693: stern = 0; break;
    case 0x11DC91E6D75B42D3: maxStern = (int)a[0]; break;
    case 0x7DDC3C721FC840F9: if (a.size() != 5 || a[4] != 1) abort(); if (a[2] == 500) nocoll.insert(a[0]); break;
    case 0x5A5BA7E8701DD98A: bloodCleared.insert(a[0]); break;
    case 0xFD6FD4BF7921A605: { float r; memcpy(&r, &a[2], 4); if (r != 5.0f) abort(); decals++; break; }
    case 0x7736AFC7CCE82124: ret[0] = peds[a[0]].tot; break;
    case 0x465FE2ABC5781BB4: if (a[0] != ichId) { if (traegt.count(a[0]) && a[3] == 1) *(uint32_t*)a[2] = traegt[a[0]]; break; } *(uint32_t*)a[2] = hand; ret[0] = 1; break;
    case 0xAB6883F352096D4D: if (a[0] == ichId) hand = (uint32_t)a[2]; else entwaffnet.insert(a[0]); break;
    case 0x114246A28FA41D68: ret[0] = gun((uint32_t)a[0]); break;
    case 0x2BDFBF256A6C7C23: ret[0] = (uint32_t)a[0] == 0x29E48687 || (uint32_t)a[0] == kFaust; break;
    case 0x5C09919CEC2DCB5D: ret[0] = 7; break;
    case 0xB83308C90AD426B4: case 0xEB3717478467AFF9: { auto* o = (uint64_t*)a[id == 0xB83308C90AD426B4 ? 2 : 3]; if (holster && a[0] == ichId) o[0] = 0x80000000, o[1] = 777; break; }
    case 0x3B546F7668FF1710: { auto* o = (uint64_t*)a[2]; if (((uint64_t*)a[1])[1] == 777 && holster) o[0] = 0x80000000, o[1] = 777, *(uint32_t*)(o + 2) = holster, ret[0] = 1; break; }
    case 0x770BD74372134FD0: ret[0] = a[0] == ichId && besitz.count((uint32_t)a[2]); break;
    case 0xE7A37576779202C1: { if (a.size() != 5) abort(); auto k = (uint32_t)a[2]; if (besitz.count(k) && (uint32_t)a[3] == 0xD7E2D44A) ((uint64_t*)a[4])[0] = 0x80000000, ((uint64_t*)a[4])[1] = 5000 + (k & 0xFF), ret[0] = 1; break; }
    case 0x60C53ABAFCC11B47: ret[0] = (uint32_t)a[2] == 0x1D2757A5 ? inv.size() : 0; break;
    case 0x4DA0A53541FEDA8E: { auto i = inv.begin(); std::advance(i, a[3]); auto* o = (uint64_t*)a[4]; o[1] = i->first; o[2] = i->second; ret[0] = 1; break; }
    case 0xC1A5C0029BF076F3: { if (a.size() != 3 || a[0] != 7) abort(); const auto* f = (uint32_t*)a[1]; for (int i = 0; i < 14; i++) if (i != 8 && f[i] != (i >= 9 && i < 13 ? 0u : 0xFFFFFFFFu)) abort(); if (f[8] != joaat("Weapon") && f[8] != joaat("tool")) abort(); listenArt = f[8]; if (listen || listeFehlt) { ret[0] = (uint64_t)-1; break; } listen++; *(int*)a[2] = (int)liste().size(); ret[0] = 2; break; }
    case 0x2C0326487D05DB3C: { if (a[0] != 2 || !listen) abort(); const auto l = liste(); auto* o = (uint64_t*)a[2]; o[0] = 0x80000000, o[1] = l.at(a[1]).first, o[2] = l.at(a[1]).second | 0xABull << 32; ret[0] = 1; break; }
    case 0xE6BD179ABD5D0CC5: if (a[0] != 2 || !listen) abort(); listen--; ret[0] = 1; break;
    case 0x0F91BE31F8AE2B9E: if (a.size() != 4 || a[0]) abort(); aktion[(uint32_t)a[1]][(int)a[2]] = (int)a[3]; break;
    case 0x72CA8A3B6BECD283: ret[0] = gemenge.count(a[0]); break;
    case 0xA89B909E4BE89767: ret[0] = innen; break; case 0xA3B96F8F322C9361: if (a.size() != 2) abort(); ret[0] = 77; break;
    case 0x07DF407B3A0722FF: ret[0] = flaecheAn ? 5 : 0; break; case 0x0EC7D28323E8FF56: if (a.size() != 3 || a[0] != 5) abort(); ret[0] = flaecheAn; break;
    case 0x46672075B8E14E2E: if (a.size() != 1) abort(); if ((uint32_t)a[0] == 0xF3CCA870) V(club); else V({-7000, float((uint32_t)a[0] >> 24) * 200, 10}); break;
    case 0x6E7EEB7AAE3C48EA: { auto* g = (uint64_t*)a[2]; if (a[0] != ichId) { if (g[1] != 9000 + a[0]) abort(); if (!klebt.count(a[0])) traegt.erase(a[0]); break; } if (g[0] != 0x80000000) abort(); gruende.insert((uint32_t)a[3]);
        if (g[1] == 777) { versucht++; if (klebtAnMir || ((uint32_t)a[3] != 0x644AFCBE && (uint32_t)a[3] != 0x673B6580) || (holster == 0x63701876 && marke(1) & 9)) verweigert++; else holster = 0; break; } if (g[1] >= 5000 && g[1] < 5256) { for (auto k : std::set<uint32_t>(besitz)) if (5000 + (k & 0xFF) == g[1]) besitz.erase(k); break; } if (removable) { inv.erase(g[1]); removed++; } break; }
    case 0xB08642659114809D: if (a.size() != 3) abort(); sperrt[(uint32_t)a[0]][(uint32_t)a[1]] = (int)a[2]; break;
    case 0xA2BD4F18E965537B: { if (a.size() != 1) abort(); const auto k = (uint32_t)a[0]; if (taetig.insert(k).second) ret[0] = k; const uint32_t h = 2027569674; memcpy(statik + 0x3F4, &h, 4); if (sperrt[k].count(h) && !nieBestaetigt) statik[0x3FC] = 1; break; }
    case 0xEB6E2CA502645108: if (a.size() != 1) abort(); taetig.erase((uint32_t)a[0]); statik[0x3FC] = 0; break;
    default:
        if (id == kMaxGet) ret[0] = maxStern;
        if (id == kStern) ret[0] = stern;
        if (id == kPolIgn) polIgn = (int)a[2];
        if (id == kCops) cops = (int)a[0];
        if (a.size() == 3 && (a[0] == ichId || a[0] == meinAuto)) V(ich0);
        if (a.size() == 3 && autos.count(a[0]) && a[0] != meinAuto) V(autos[a[0]].o);
        if (a.size() == 3 && dinge.count(a[0])) V(dinge[a[0]].o);
        if (a.size() == 3 && peds.count(a[0])) V(peds[a[0]].o);                         // GET_ENTITY_COORDS
        extern uint64_t kFaded; if (id == kFaded) ret[0] = faded;
    }
    return ret;
}
void scriptWait(DWORD) { zeit += 16; schritt(); }
void drawRect(float, float, float w, float h, uint32_t c) { if (w == 1 && h == 1 && c == 0xFF) drawn++; } void drawText(const char*, float, float, float, uint32_t, int) {}
void showNotification(const char* t) { toasts.push_back(t); } void logLine(const char* t) { logs.push_back(t); }
int menuPageAdd(HMODULE, const char*) { return 1; } int menuItemAdd(int, const VhMenuItem* m) { menue.push_back(*m); return menue.size() - 1; }
int eventSubscribe(HMODULE, const char* n, VhEventHandler h, void*) { ereignis[n] = h; return 1; }
static NativeWatcher merker; int getFlowActiveNodes(uint32_t* o, int cap) { gelesen++; if (leseFehler) return leseFehler--, -1; int n = 0; for (auto k : aktiv) if (n < cap) o[n++] = k; return n; } BOOL nativeWatch(uint64_t i, NativeWatcher w) { if (i == 0xA57D0A7C46C570F5) merker = w; return 1; } int getPluginCount() { return 2; } int getPluginInfo(int i, char* n, int, uint32_t*) { strcpy(n, i ? "ViceMenu.asi" : "gta-6-family-friendly.asi"); return 1; } float getPluginTime(int, float* m) { *m = 1; return 0.5f; }
static int zustand; BOOL getFlowState(VhFlow* f) { zustand++; *f = {1, !mission, 0, 1}; return 1; }
void* getGameImage(size_t* g) { static char bild[1]; *g = 0xB000000; return bild; }
int scriptList(uint32_t* o, uint32_t*, int cap) { if (cap < 2) abort(); o[0] = 5, o[1] = 6; return 2; } void* scriptStatics(uint32_t t, uint32_t m) { if (m != 0x17CA1D94) abort(); return t == 6 ? statik : nullptr; }
static std::map<int, void*> haken; BOOL memWrite(void* an, const void* von, size_t n) { if (an < saetze || an >= saetze + sizeof saetze) abort(); memcpy(an, von, n); return 1; }
BOOL memRead(const void* von, void* o, size_t n) { if (von >= saetze && von < saetze + sizeof saetze) return memcpy(o, von, n), 1; if (von >= katalog && von < katalog + sizeof katalog) return memcpy(o, von, n), 1; if (von >= statik && von < statik + sizeof statik) return memcpy(o, von, n), 1; size_t g; const size_t ort = (const char*)von - (char*)getGameImage(&g); if (ort == 0xABB75A0) return memcpy(o, &katalogZeiger, 8), 1; memcpy(o, ort == kAusstattung ? kAusstattungBytes : ort == kVergabe ? kVergabeBytes : ort == kPostenSchluessel ? kPostenSchluesselBytes : ort == kLache ? kLacheBytes : ort == kWunde ? kWundeBytes : ort == kKlang ? kKlangBytes : kExplosionBytes, n); if (bytesFalsch) ((char*)o)[n / 2]++; return 1; }
int hookInstall(HMODULE, void*, void* d, void** e, const void* b, int) { if (b == kAusstattungBytes) { haken[4] = d; *e = (void*)+[](void*, void*, void*, void*, void*, uint8_t x, uint32_t y) { if (x != 3 || y != 9) abort(); echt += 10000; }; return 5; } if (b == kVergabeBytes) { haken[5] = d; *e = (void*)+[](void*, const BYTE*, void*) -> uint8_t { return 1; }; return 6; } if (b == kLacheBytes) { haken[1] = d; *e = (void*)+[](const void*) { echt += 100; }; return 2; } if (b == kKlangBytes) { haken[3] = d; *e = (void*)+[](uint32_t, uint32_t, void*) { return 7; }; return 4; } if (b == kWundeBytes) { haken[2] = d; *e = (void*)+[](void*, uint32_t, float, float, uint8_t, uint8_t, uint8_t) { echt += 1000; }; return 3; } umleitung = d; *e = (void*)+[](const int*, void*, uint8_t) -> uint64_t { echt++; return 1; }; return 1; }
int shopItems(uint32_t, uint32_t* o, int cap) { int n = 0; for (auto& t : theke) if (n < cap) o[n * 2] = t.first, o[n * 2 + 1] = t.second, n++; return n; }
BOOL shopItemRemove(uint32_t, uint32_t i, uint32_t c) { auto x = std::find(theke.begin(), theke.end(), std::make_pair(i, c)); if (x == theke.end()) return 0; theke.erase(x); return 1; }
BOOL shopItemAdd(uint32_t, uint32_t i, uint32_t c) { theke.push_back({i, c}); return 1; }
int worldGetAll(int art, Entity* o, int cap) { int n = 0; if (art == VH_WORLD_OBJECTS) { for (auto& d : dinge) if (n < cap) o[n++] = Entity{d.first, 0}; return n; } if (art == VH_WORLD_VEHICLES) { for (auto& p : autos) if (n < cap) o[n++] = Entity{p.first, 0}; return n; } for (auto& p : peds) if (n < cap) o[n++] = Entity{p.first, 0}; return n; }
}
#include <regex>
#include <cmath>
static float naechster = 1e9f; static Start lab = [] { for (auto& s : kStarts) if (s.knoten == 0xAA6777D0) return s; abort(); }();
#include <fstream>
#include <iterator>
uint64_t kFaded;
static void ok(const char* t, bool b) { printf("%s  %s\n", b ? "OK    " : "FEHLER", t); fehler += !b; }
int main() {
    { std::ifstream f(SDK "/inc/natives.h"); std::string s((std::istreambuf_iterator<char>(f)), {}); std::smatch m; std::regex_search(s, m, std::regex("IS_SCREEN_FADED_OUT\\(\\) \\{ return vh::invoke<BOOL>\\(0x([0-9A-F]+)")); kFaded = std::stoull(m[1], 0, 16);
      auto hol = [&](const char* n) { std::smatch k; if (!std::regex_search(s, k, std::regex(std::string(" ") + n + "\\([^\\n]*?0x([0-9A-F]+)ull"))) abort(); return std::stoull(k[1], 0, 16); };
      kMaxGet = hol("GET_MAX_WANTED_LEVEL"), kStern = hol("GET_PLAYER_WANTED_LEVEL"), kPolIgn = hol("SET_POLICE_IGNORE_PLAYER"), kCops = hol("SET_CREATE_RANDOM_COPS"); }
    ini[L"Intern/Lautstaerke0"] = L"1717986918"; mixer = 0;  // letzter Lauf stuerzte stumm ab
    for (uint64_t i = 0; i < 60; i++) peds[1000 + i] = {{float(i), 2, 0}, i % 10 == 0, i % 7 == 0};
    peds[5000] = {{900, 0, 0}, false, true}; inv = {{11, kFaust}, {12, 0x7F0243FE}};
    ini[L"Einstellungen/VorhandeneWaffenLoeschen"] = L"1"; ini[L"Einstellungen/KeinGreifen"] = L"1"; theke = {{0x63701876, 5}, {0x12345678, 6}, {0x29E48687, 7}, {0x0208AC5F, 8}};
    DllMain((HMODULE)1, DLL_PROCESS_ATTACH, 0);
    {   // Umbenennung: Einstellungen der alten INI uebernehmen
        const auto vorher = ini; alteGeladen = true; ok("Alte Mod noch geladen: nichts uebernommen", !alteIni() && ini == vorher); alteGeladen = false; alteIniDa = false; ok("Keine alte INI: nichts geaendert", !alteIni() && ini == vorher); alteIniDa = true;
        iniUebernehmen(); ok("Alte INI: Einstellungen und eigene Sperren uebernommen, neue Schalter bleiben", ini[L"Einstellungen/VorhandeneWaffenLoeschen"] == L"0" && ini[L"Einstellungen/BlutEntfernen"] == L"1" && ini[L"Einstellungen/KeinGreifen"] == L"1" && ini[L"EigeneSperren/Ort00"] == L"-9000.0 9000.0 5.0");
        ini[L"Einstellungen/BlutEntfernen"] = L"0"; ok("Nur einmal, spaetere Aenderungen bleiben", !alteIni() && ini[L"Einstellungen/BlutEntfernen"] == L"0"); ini[L"Einstellungen/BlutEntfernen"] = L"1"; logs.clear(); }
    {   // ---- Startbildschirm
        const uint64_t z0 = zeit; skriptAb = zeit + 20000; startBestaetigen();
        ok("Start: Eingabetaste alle 1,6 s, jeder Druck losgelassen", tasten.size() >= 20 && tasten.size() <= 28 && tasten.size() % 2 == 0 && tasten.back() == KEYEVENTF_KEYUP);
        ok("Thread gestartet", gestartet); ok("Hoert auf, sobald das Spiel laeuft", zeit - z0 < 20500); tasten.clear(); g_skriptLaeuft = false; skriptAb = zeit + 9000; vorn = 7; startBestaetigen();
        ok("Anderes Fenster vorn: kein Tastendruck", tasten.empty()); vorn = 42; altTaste = true; g_skriptLaeuft = false; skriptAb = zeit + 9000; startBestaetigen();
        ok("Alt gehalten: kein Tastendruck", tasten.empty()); altTaste = false; g_skriptLaeuft = false; skriptAb = 0; const uint64_t z1 = zeit; startBestaetigen();
        ok("Gibt nach 3 Minuten auf", zeit - z1 < 182000); tasten.clear(); ini[L"Einstellungen/StartAutomatisch"] = L"0"; startBestaetigen(); ok("Schalter aus: kein Tastendruck", tasten.empty());
        ini.erase(L"Einstellungen/StartAutomatisch"); logs.clear(); }
    int n = 0; int s0 = 0, d0 = 0;
    schritt = [&] {
        n++;
        if (n == 1) { ok("Absturz waehrend stumm: Lautstaerke beim Start wiederhergestellt", mixer == 1717986918 && !ini.count(L"Intern/Lautstaerke0")); ok("Menueseite mit 23 Schaltern", menue.size() == 23); mixer = 0x80008000; }
        if (n == 20) { ok("Zu Fuss: Kollision bleibt normal", nocoll.empty()); ok("Freies Spiel: keine Skip-Eingabe, kein Schwarz", !skips && !drawn); ok("Feuern gesperrt", firingOff); ok("Fahrzeugwaffen gesperrt, Schlag-/Interaktionstaste frei", disabled.count(0xF4330038) && !disabled.count(0x07CE1E61)); imAuto = true; }
        if (n == 40) { ok("Im Auto: alle 54 Fussgaenger in der Naehe ohne Kollision (mehr als 20)", nocoll.size() == 54); ok("Insassen und weit entfernte ausgenommen", !nocoll.count(1000) && !nocoll.count(5000)); ok("Blut: gesunde Passanten werden nicht laufend gesaeubert", bloodCleared.size() <= 1); imAuto = false; }
        if (n == 41 + 200) nocoll.clear();
        {   // Handy
            auto zeilen = [](const char* t) { int z = 0; for (auto& l : logs) z += l.find(t) != std::string::npos; return z; };
            auto ton = [](uint32_t name) { return ((Klang)haken[3])(3, name, nullptr); };
            if (n == 30) { ok("Handy: Hinweise und eingehende Anrufe gesperrt, sonst nichts", taetig == std::set<uint32_t>{kRuhe} && sperrt[kRuhe] == std::map<uint32_t, int>{{1640085183u, 2}, {2027569674u, 2}} && statik[0x3FC] == 1);
                ok("Handy: vom Spiel bestaetigt, einmal im Protokoll", zeilen("Handy-Ruhe aktiv") == 1);
                ok("Handy: drei Toene stumm, andere Klaenge nicht", ton(391984250u) == -1 && ton((uint32_t)-1804230500) == -1 && ton((uint32_t)-1241599931) == -1 && ton(796671000u) == 7); }
            if (n == 1200) { ok("Handy: Toene gezaehlt, keine weitere Anmeldung", zeilen("3 Handytoene verhindert") == 1 && zeilen("Handy-Ruhe aktiv") == 1); taetig.clear(), sperrt.clear(), statik[0x3FC] = 0; }
            if (n == 1600) { ok("Handy: nach dem Laden neu angemeldet", taetig.count(kRuhe) && sperrt[kRuhe].size() == 2 && statik[0x3FC] == 1); nieBestaetigt = true; menue[O_HANDY].callback(1, 19, 0, menue[O_HANDY].ctx); }
            if (n == 1610) { ok("Handy: Schalter aus, alles wie im Original", taetig.empty() && !statik[0x3FC] && ton(391984250u) == 7); menue[O_HANDY].callback(1, 19, 1, menue[O_HANDY].ctx); }
            if (n == 1649) ok("Handy: Schalter wieder an", taetig.count(kRuhe) && ton(391984250u) == -1);
            if (n == 7429) ok("Handy: fehlende Bestaetigung steht einmal im Protokoll", zeilen("vom Spiel aber nicht bestaetigt") == 1);
        }
        if (n == 241) ok("Gestuerzte: hoechstens einer je 0,5 s gesaeubert", decals >= 1 && decals <= 8 && (int)bloodCleared.size() <= decals + 1);
        if (n == 1295) ok("Jeder Gestuerzte genau zweimal, danach Ruhe", decals == 18);
        if (n == 250) { ok("3 s nach dem Aussteigen: Kollision wieder normal", nocoll.empty()); hand = 0x7F0243FE; disabled.clear(); }
        if (n == 262) { ok("Gezogene Waffe wird weggesteckt", hand == kFaust && disabled.count(0x07CE1E61)); ok("Vorhandene Pistole bleibt im Spielstand", inv.count(12)); inv[13] = 0x63701876; }
        if (n == 300) { ok("Aufgenommene Waffe wieder entfernt", !inv.count(13) && removed == 1); inv[14] = 0x12345678; }
        if (n == 340) { ok("Unbekannter Gegenstand (keine Waffe) bleibt", inv.count(14)); inv = {{21, kFaust}, {22, 0x29E48687}, {23, 0x63701876}}; ichId = 2; }
        if (n == 640) { ok("Figurenwechsel: Waffen der zweiten Figur nicht geloescht", inv.size() == 3); faded = true; inv[24] = 0x7F0243FE; }
        if (n == 650) faded = false;
        if (n == 950) { ok("Spielstand geladen (Blende): Bestand nicht geloescht", inv.size() == 4); cam = false; s0 = skips; }
        if (n == 1000) { ok("Szenenkamera ausserhalb einer Mission: Skip ja, Schwarz nein", skips > s0 && !drawn); cam = true; }
        if (n == 1200) { mission = true; (mission = true, g_missionPruefen = true); cam = false; }
        if (n == 1300) { ok("Szene in Mission: schwarz und stumm", drawn > 50 && mixer == 0 && ini.count(L"Intern/Lautstaerke0")); d0 = drawn; kb(VK_NEXT, 1, 0, 0, 0, 0, 0); }
        if (n == 1310) { ok("Bild ab: Bild und Ton zurueck", drawn <= d0 + 1 && mixer == 0x80008000 && !ini.count(L"Intern/Lautstaerke0")); cam = true; }
        if (n == 1312) cam = false;
        if (n == 1330) { ok("Kameraschnitt: Freigabe gilt weiter", drawn <= d0 + 1); cam = true; }
        if (n == 1600) cam = false;
        if (n == 1650) { ok("Naechste Szene ist wieder schwarz", drawn > d0 + 20); unload(); ok("Entladen mitten in der Szene: Ton zurueck", mixer == 0x80008000); cam = true; mission = false; (mission = false, g_missionPruefen = true); }
        // ---- Fahrzeuge
        if (n == 1700) { ok("Missionsstand nur bei Anlass gelesen, kein Ereignis abonniert, das dauernd sucht", zustand >= 3 && zustand <= 14 && !ereignis.count("mission_started") && !ereignis.count("mission_ended")); zustand = 0; gelesen = 0; peds.clear(); autos.clear(); sitzt.clear(); disabled.clear();
            peds[1] = {{3, 0, 0}, true, false}; ichId = 2; sitzt[1] = 601; autos[601] = {{3, 0, 0}, 1}; peds[3] = {{60, 0, 0}, true, false}; sitzt[3] = 602; missionsFigur = {3}; autos[602] = {{60, 0, 0}, 1}; autos[603] = {{20, 0, 0}, 1}; }
        if (n == 1720) { ok("Besetztes Auto: Tueren zu, Einsteigen gesperrt", autos[601].schloss == 2 && disabled.count(joaat("INPUT_ENTER"))); ok("Taxi/Begleiter (Skriptfigur) und leeres Auto bleiben offen", autos[602].schloss == 1 && autos[603].schloss == 1); ich0 = {19, 0, 0}; }
        if (n == 1740) disabled.clear();
        if (n == 1745) { ok("Neben dem leeren Auto: Einsteigen erlaubt", !disabled.count(joaat("INPUT_ENTER"))); jacking = true; }
        if (n == 1750) { ok("Herausziehen wird abgebrochen", abbruch == 1); peds[1].auto_ = false; sitzt.erase(1); }
        if (n == 1750 + 3000) ok("Fahrer kurz ausgestiegen: nach 48 s noch gesperrt", autos[601].schloss == 2);
        if (n == 1750 + 4200) { ok("67 s freies Spiel: keine einzige teure Abfrage", zustand == 0 && gelesen == 0); ok("Nach 67 s wieder ein herumstehendes Auto", autos[601].schloss == 1); peds.clear(); sitzt.clear(); }
        // ---- Polizei
        if (n == 6000) { ok("Polizei aus: hoechstens 0 Sterne, ignoriert, keine neuen Streifen", maxStern == 0 && polIgn == 1 && cops == 0); stern = 3; }
        if (n == 6002) ok("Sterne sofort geloescht", stern == 0);
        // ---- Missionen. Lab Fees angeboten, Gone Fishing nicht
        if (n == 6003) { aktiv = {0xAA6777D0}; gelesen = 0; ich0 = {5000, 5000, 5}; }
        if (n == 6010) { ok("Weit weg von Missionen: keine teure Abfrage", gelesen == 0); ok("Gespraeche gesperrt", disabled.count(joaat("INPUT_INTERACT_LOCKON")) && disabled.count(joaat("INPUT_TALK"))); leseFehler = 3; ich0 = {lab.x - 150, lab.y, lab.z}; imAuto = true; warp = 0; toasts.clear(); }
        if (n > 6110 && n <= 6300) ich0.x += 1.2f;  // 270 km/h auf den Startpunkt zu
        if (n > 6110 && n <= 6300) naechster = std::min(naechster, hypotf(ich0.x - lab.x, ich0.y - lab.y));
        if (n == 6301) { char d[200]; snprintf(d, sizeof d, "Auto prallt an der Sperre ab (naechster Abstand %.1f m, %d-mal, %d Abfragen)", naechster, warp, gelesen); ok(d, naechster >= 28 && warp > 0 && gelesen <= 6); ok("Meldung nennt die Mission", !toasts.empty() && toasts[0] == "Mission gesperrt: Lab Fees");
            ich0 = {lab.x - 31, lab.y, lab.z}; }
        if (n == 6310) { imAuto = false; naechster = 1e9f; }
        if (n > 6320 && n <= 6500) ich0.x += 0.1f, naechster = std::min(naechster, hypotf(ich0.x - lab.x, ich0.y - lab.y));
        if (n == 6501) { ok("Knapp davor geparkt und zu Fuss weiter: kommt auch nicht durch", naechster >= 29); ok("Zurueckgesetzt auf gleicher Hoehe", fabsf(ich0.z - lab.z) < 0.01f); faded = true; ich0 = {lab.x, lab.y, lab.z}; warp = 0; }
        if (n == 6510) faded = false;
        if (n == 6550) { ok("Spielstand mitten im Startbereich geladen: Spieler wird nicht eingesperrt", warp == 0); ich0.x -= 60; }
        if (n > 6560 && n <= 6800) ich0.x += 0.2f;
        if (n == 6801) { ok("Danach ist der Bereich zu", warp > 0); aktiv.clear(); (mission = true, g_missionPruefen = true); }
        if (n == 7000) (mission = false, g_missionPruefen = true);
        if (n == 7200) { warp = 0; ich0 = {lab.x - 40, lab.y, lab.z}; }
        if (n > 7200 && n <= 7400) ich0.x += 0.3f;
        if (n == 7401) { ok("Mission nicht mehr angeboten: Ort frei zugaenglich", warp == 0); toasts.clear(); disabled.clear(); (mission = true, g_missionPruefen = true); }
        if (n == 7410) { ok("Mission startet doch: ein Hinweis, Gespraeche wieder frei", toasts.size() == 1 && !disabled.count(joaat("INPUT_TALK"))); (mission = false, g_missionPruefen = true);
            autos[604] = {{ich0.x + 3, ich0.y, ich0.z}, 1}; peds[4] = {autos[604].o, true, false}; sitzt[4] = 604; }
        if (n == 7430) { bool zu = autos[604].schloss == 2; unload(); ok("Entladen: Tueren und Polizei wie vorher", zu && autos[604].schloss == 1 && maxStern == 5 && polIgn == 0 && cops == 1 && taetig.empty()); }
        // ---- eigene und gelernte Orte
        if (n == 7440) { warp = 0; aktiv.clear(); imAuto = false; ich0 = {-9050, 9000, 5}; g_missionen = Missionen(); g_missionen.laden(); }
        if (n > 7440 && n <= 7600) ich0.x += 0.3f;
        if (n == 7601) { ok("Eigene Sperre aus der INI wirkt", warp > 0 && ich0.x < -9029); kb(VK_PRIOR, 1, 0, 0, 0, 0, 0); }
        if (n == 7603) { ok("Bild auf am Rand: Sperre entfernt, auch in der INI", !ini.count(L"EigeneSperren/Ort00")); warp = 0; ich0 = {-9000, 9000, 5}; }
        if (n == 7610) { ok("Ort danach frei", warp == 0); kb(VK_PRIOR, 1, 0, 0, 0, 0, 0); }
        if (n == 7615) { ok("Bild auf: Ort gesperrt und gespeichert, Spieler nicht eingesperrt", ini[L"EigeneSperren/Ort00"] == L"-9000.0 9000.0 5.0" && warp == 0); ich0.x -= 50; }
        if (n > 7620 && n <= 7750) ich0.x += 0.3f;
        if (n == 7751) { ok("Nach dem Verlassen ist er zu", warp > 0); ich0 = {3000, 9500, 5}; aktiv = {0x435658D4}; warp = 0; toasts.clear(); }
        if (n == 8500) cam = false;                                             // Szene beginnt am Startort ...
        if (n == 8505) ich0 = {4000, 9500, 5};                                  // ... und versetzt den Spieler
        if (n == 8520) { cam = true; (mission = true, g_missionPruefen = true); }
        if (n == 8600) { ok("Mission ohne bekannten Ort: Startort (vor der Szene) gelernt", ini[L"EigeneSperren/Ort01"] == L"3000.0 9500.0 5.0"); (mission = false, g_missionPruefen = true); ich0 = {2950, 9500, 5}; }
        if (n > 8700 && n <= 8870) ich0.x += 0.3f;
        if (n == 8871) { ok("Beim naechsten Mal ist er gesperrt", warp > 0); aktiv = {0x92396B93}; ich0 = {5000, 9500, 5}; }
        if (n == 9500) (mission = true, g_missionPruefen = true);
        if (n == 9505) { ok("Selbststarter: kein Ort gelernt", !ini.count(L"EigeneSperren/Ort02")); aktiv = {0x435658D4}; (mission = false, g_missionPruefen = true); }
        if (n == 9520) (mission = true, g_missionPruefen = true);
        if (n == 9525) { ok("Kurz nach dem Laden oder einer Mission: nichts gelernt", !ini.count(L"EigeneSperren/Ort02")); (mission = false, g_missionPruefen = true); }
        if (n == 9535) zustand = 0;
        if (n > 9535 && n < 9595) { uint64_t w[1] = {0}; merker(0, w, 1, nullptr); }
        if (n == 9599) ok("Missionsmerker in jedem Bild gesetzt: trotzdem nur eine Abfrage", zustand <= 1);
        if (n == 9600) { menue[O_WAFFEN].callback(1, 4, 0, menue[O_WAFFEN].ctx); hand = 0x7F0243FE; firingOff = false; }
        if (n == 9610) { ok("Schalter aus: Waffen wieder nutzbar, in INI gespeichert", hand == 0x7F0243FE && !firingOff && ini[L"Einstellungen/WaffenSperren"] == L"0");
            // ---- aufschliessen und Mittag
            ok("Mittag: 12:00, Uhr steht, klarer Himmel dauerhaft", stunde == 12 && minute == 0 && uhrSteht == 1 && wetter == joaat("AM_Clear") && wetterFest);
            wetter = joaat("AM_Thunder_Storm"), stunde = 3; imAuto = false; peds.clear(); sitzt.clear(); missionsFigur.clear(); alarmAus.clear(); kurz.clear(); motorAn.clear(); autos.clear();
            auto hin = [&](uint64_t k, float x, int st) { autos[k] = {{ich0.x + x, ich0.y, ich0.z}, st}; };
            hin(701, 3, 7), hin(702, 5, 2), hin(703, 6, 1), hin(704, 60, 7), hin(705, 8, 2), hin(706, 9, 10), hin(707, 10, 2), hin(708, 12, 5);
            missionsFigur = {705}; peds[9] = {autos[707].o, true, false}; sitzt[9] = 707; }
        if (n == 9640) { ok("Gewitter und Nacht sofort wieder weg", wetter == joaat("AM_Clear") && stunde == 12);
            ok("Verschlossene leere Autos offen, Alarm aus, kein Kurzschliessen", autos[701].schloss == 1 && autos[702].schloss == 1 && autos[708].schloss == 1 && alarmAus.count(701) && kurz.count(701));
            ok("Offene, weit entfernte und vom Skript gesperrte unveraendert", !alarmAus.count(703) && autos[704].schloss == 7 && autos[705].schloss == 2 && autos[706].schloss == 10);
            ok("Besetztes Auto bleibt zu", autos[707].schloss == 2 && !alarmAus.count(707)); meinAuto = 701; imAuto = true; fahrer = true; }
        if (n == 9670) ok("Motor laeuft nicht sofort an", motorAn.empty());
        if (n == 9760) { ok("Nach 1 s am Steuer: Motor genau einmal angelassen", motorAn == std::vector<uint64_t>{701}); imAuto = false; meinAuto = 500; peds.clear(); sitzt.clear(); }
        if (n == 9790) { meinAuto = 703; imAuto = true; motorAn.clear(); }
        if (n == 9900) { ok("Auto, das schon offen war: Motor bleibt unberuehrt", motorAn.empty()); faded = true; }
        if (n == 9930) { ok("Blende (Laden, Schlafen): Uhr laeuft", uhrSteht == 0); stunde = 6; faded = false; }
        if (n == 9960) { ok("Danach wieder Mittag", stunde == 12 && uhrSteht == 1); imAuto = false; menue[O_AUFSCHLIESSEN].callback(1, 12, 0, menue[O_AUFSCHLIESSEN].ctx); menue[O_MITTAG].callback(1, 13, 0, menue[O_MITTAG].ctx); autos[702].schloss = 7; }
        if (n == 9990) { ok("Schalter aus: Autos bleiben verschlossen, Uhr und Wetter frei", autos[702].schloss == 7 && uhrSteht == 0 && !wetterFest);
            // ---- keine Angriffe
            ok("Spieler wird uebergangen, Schlaege von Figuren ohne Schaden", uebergangen == ichId && schaden == 0);
            peds.clear(); sitzt.clear(); missionsFigur.clear(); sanft.clear(); hart.clear(); taub.clear(); disabled.clear(); auto P2 = [&](uint64_t k, float x, bool f, bool t) { peds[k] = {{ich0.x + x, ich0.y, ich0.z}, f, t}; };
            P2(21, 2, false, false), P2(22, 3, false, false), P2(23, 4, true, false), P2(24, 5, false, false), P2(25, 6, false, true), P2(26, 300, false, false); kampf = {21, 22, 23, 25, 26}; stur = {22}; }
        if (n == 10020) { ok("Handwerker laesst ab, ohne Werkzeug in der Hand", !kampf.count(21) && entwaffnet.count(21) && taub.count(21) && !std::count(hart.begin(), hart.end(), 21));
            ok("Wer weitermacht, wird hart gestoppt", !kampf.count(22) && std::count(hart.begin(), hart.end(), 22) == 1);
            ok("Fahrzeuginsasse wird nicht aus dem Auto geworfen", !kampf.count(23) && !std::count(hart.begin(), hart.end(), 23));
            ok("Friedliche, tote und weit entfernte Figuren unberuehrt", !taub.count(24) && !taub.count(25) && !taub.count(26));
            ok("Eigene Schlaege gesperrt", disabled.count(joaat("INPUT_MELEE_ATTACK")) && disabled.count(joaat("INPUT_MELEE_GRAPPLE")) && !disabled.count(joaat("INPUT_ATTACK"))); }
        if (n == 11000) ok("Nach 15 s noch ruhig", taub.count(21));
        if (n == 12000) { ok("Nach 30 s wieder normal", taub.empty()); kampf = {21}; }
        if (n == 12020) { ok("Neuer Angriff: wieder beendet", kampf.empty() || !kampf.count(21)); menue[O_FRIEDLICH].callback(1, 14, 0, menue[O_FRIEDLICH].ctx); }
        if (n == 12040) { ok("Schalter aus: alles zurueckgesetzt", taub.empty() && !uebergangen && schaden == 1);
            // ---- keine Explosionen, keine Waffen
            const int daten[4] = {5}; auto knall = (Explosion)umleitung; ok("Explosion verhindert, Original nicht aufgerufen", knall && knall(daten, nullptr, 0) == 0 && echt == 0);
            ok("Tanks in der Naehe gesichert", tankSicher.size() > 0);
            ok("Waffenladen: Pistole und Schlaeger weg, Munition und Golfschlaeger noch da", theke == std::vector<std::pair<uint32_t, uint32_t>>{{0x12345678, 6}, {0x0208AC5F, 8}});
            peds.clear(); kampf.clear(); auto P3 = [&](uint64_t k, float x, uint32_t w) { peds[k] = {{ich0.x + x, ich0.y, ich0.z}, false, false}; traegt[k] = w; };
            P3(31, 2, 0x63701876), P3(32, 3, 0x0208AC5F), P3(33, 4, 0x7F0243FE), P3(34, 300, 0x7F0243FE); klebt = {33};
            Vector3 hier = ich0; dinge[8101] = {hier, 0x63701876, 0}; dinge[8102] = {hier, 0, 0}; dinge[8103] = {hier, 0x665A20B5, 0}; dinge[8104] = {hier, 0x63701876, 31}; dinge[8105] = {{hier.x + 500, hier.y, hier.z}, 0x63701876, 0};
            menue[O_WAFFEN].callback(1, 4, 1, menue[O_WAFFEN].ctx); inv = {{51, kFaust}, {52, 0x7F0243FE}, {53, 0x12345678}, {54, 0x0208AC5F}}; }
        if (n == 12700) { ok("Knall steht im Protokoll", std::count(logs.begin(), logs.end(), "GTA 6 family-friendly: Explosion verhindert, Art 5 (bisher 1)") == 1);
            ok("Passant mit Pistole entwaffnet", !traegt.count(31)); ok("Golfer behaelt den Schlaeger, weit Entfernte unberuehrt", traegt.count(32) && traegt.count(34));
            ok("Laesst sie sich nicht wegnehmen, wird sie unsichtbar", unsichtbar.count(8033));
            ok("Herumliegende Pistole versteckt, Basketball und Moebel nicht", unsichtbar.count(8101) && !unsichtbar.count(8102) && !unsichtbar.count(8103) && !unsichtbar.count(8105));
            ok("Schalter aus: vorhandene Pistole bleibt im Inventar", inv.count(52)); menue[O_VORHANDENE].callback(1, 17, 1, menue[O_VORHANDENE].ctx); faded = true; }
        if (n == 12710) faded = false;
        if (n == 13100) { ok("Schalter an: eigene Pistole geloescht, Faust, Unbekanntes und Golfschlaeger bleiben", !inv.count(52) && inv.count(51) && inv.count(53) && inv.count(54));
            menue[O_EXPLOSIONEN].callback(1, 15, 0, menue[O_EXPLOSIONEN].ctx); menue[O_WELTWAFFEN].callback(1, 16, 0, menue[O_WELTWAFFEN].ctx); }
        if (n == 13101) { holster = 0x7F0243FE; bloodCleared.clear();
            ok("Blutlache und Wunde verhindert, Original nicht aufgerufen", haken.size() == 5); int d = 0, vorher = echt; ((Lache)haken[1])(&d); ((Wunde)haken[2])(&d, 1, 1, 1, 0, 0, 0); ok("Beide Blutfunktionen tun nichts", echt == vorher); }
        if (n == 13420) { ok("Pistole im Holster (nicht im Waffenrad) entfernt", !holster); bool z = false; for (auto& l : logs) z |= l.find("0x7F0243FE ist weg (Versuch 1)") != std::string::npos; ok("Grund \"sold\", beim ersten Versuch weg, steht im Protokoll", z && gruende == std::set<uint32_t>{0x644AFCBE}); versucht = 0;
            klebtAnMir = true; holster = 0x63701876; }
        if (n == 15500) { int z = 0; for (auto& l : logs) z += l.find("0x63701876 bleibt, 9 Versuche mit 3 Gruenden") != std::string::npos; ok("Verweigerte Waffe: 9 Versuche mit allen Gruenden, dann Ruhe, einmal im Protokoll", z == 1 && holster && versucht == 9 && gruende.size() == 3);
            ok("Schutzmarke im Katalog geloest, sonst nichts veraendert", marke(1) == 0x104 && marke(0) == 0x104 && marke(2) == 0x104); }
        if (n == 15510) { const int daten[4] = {5}; ok("Schalter aus: Explosionen wie im Original", ((Explosion)umleitung)(daten, nullptr, 0) == 1 && echt == 1); int d = 0; ((Lache)haken[1])(&d); ((Wunde)haken[2])(&d, 1, 1, 1, 0, 0, 0); ok("Blut bleibt aus, wenn nur Explosionen erlaubt sind", echt == 1);
            ok("Schalter aus: Waffen wieder sichtbar und im Laden", !unsichtbar.count(8101) && theke.size() == 4);
            // ----
            klebtAnMir = false; holster = 0; logs.clear(); toasts.clear(); peds.clear(); traegt.clear(); kampf.clear(); hart.clear(); sanft.clear(); taub.clear(); aktion.clear(); disabled.clear(); ich0 = {6900, 7000, 10}; warp = 0; imAuto = false; aktiv.clear();
            menue[O_WELTWAFFEN].callback(1, 16, 1, menue[O_WELTWAFFEN].ctx); g_postenSchluessel = [](void* p, uint32_t* k) { *k = *(uint32_t*)p; }; }
        if (n == 15560) { uint32_t pistole = 0x5875B5DC, hammer = 0x3BB4EDF6, angel = 0xCCCA787D, faust = kFaust; echt = 0; auto gib = [&](uint32_t& k) { ((Ausstattung)haken[4])(&k, nullptr, nullptr, nullptr, nullptr, 3, 9); }; gib(pistole);
            ok("Ausstattung: Pistole wird ausgelassen", echt == 0); gib(hammer), gib(angel), gib(faust); ok("Ausstattung: Hammer, Angel und Faust wie immer", echt == 30000);
            BYTE anfrage[48] = {}; auto vergib = [&](uint32_t k) { memcpy(anfrage + 0x10, &k, 4); return (int)((Vergabe)haken[5])(nullptr, anfrage, nullptr); }; ok("Skripte: Jagdmesser und Schrotflinte nein, Hammer ja", !vergib(0x6B992EEE) && !vergib(0xE33BF980) && vergib(hammer) == 1);
            ok("Aktionen: 12 abgeschaltet, beide Schalter", aktion.size() == 12 && aktion[0x966204C2] == std::map<int, int>{{0, 1}, {1, 1}} && aktion[0xFDEBC079][1] == 1); ok("Eigenes Schubsen gesperrt nur mit KeineAngriffe", !disabled.count(joaat("INPUT_SHOVE")));
            menue[O_GREIFEN].callback(1, 20, 0, menue[O_GREIFEN].ctx); menue[O_WELTWAFFEN].callback(1, 16, 0, menue[O_WELTWAFFEN].ctx); holster = 0x7F0243FE; }
        if (n == 15565) { uint32_t pistole = 0x5875B5DC; echt = 0; ((Ausstattung)haken[4])(&pistole, nullptr, nullptr, nullptr, nullptr, 3, 9); ok("Schalter aus: Ausstattung und Aktionen wie im Original", echt == 10000 && aktion.size() == 12 && aktion[0x966204C2] == std::map<int, int>{{0, 0}, {1, 0}});
            menue[O_GREIFEN].callback(1, 20, 1, menue[O_GREIFEN].ctx); menue[O_WELTWAFFEN].callback(1, 16, 1, menue[O_WELTWAFFEN].ctx); }
        if (n > 15565 && n < 15800 && n % 70 == 0) holster = 0x7F0243FE;   // das Spiel gibt sie immer wieder aus
        if (n == 15900) { int z = 0, w = 0; for (auto& l : logs) z += l.find("wieder entfernt, das Spiel hatte sie neu ausgegeben") != std::string::npos, w += l.find("0x7F0243FE gefunden") != std::string::npos; ok("Neu ausgegebene Waffe jedes Mal wieder weg, hoechstens dreimal gemeldet", !holster && z >= 1 && z <= 3 && w <= 1);
            listeFehlt = 1; inv[61] = 0x29E48687; }
        if (n == 15970) { inv.erase(61); }
        if (n == 15980) { ok("Keine Inventarliste: Waffenrad als Ersatz", !inv.count(61)); listeFehlt = 0; ok("Jede Liste sofort zurueckgegeben", listen == 0);
            peds[41] = {{ich0.x + 2, ich0.y, ich0.z}, false, false}; peds[42] = {{ich0.x + 20, ich0.y, ich0.z}, false, false}; peds[43] = {{ich0.x + 3, ich0.y, ich0.z}, false, false}; hart.clear(); }
        if (n == 16010) { ok("Friedliche Nachbarn unberuehrt", hart.empty()); gemenge = {41, 42}; }
        if (n == 16011) { ok("Schubser im selben Bild beendet, nur der direkt daneben", hart == std::vector<uint64_t>{41} && taub.count(41)); }
        if (n == 16022) { ok("Danach hoechstens alle 0,2 s", hart.size() == 1); gemenge.clear(); menue[O_SCHUBSEN].callback(1, 21, 0, menue[O_SCHUBSEN].ctx); }
        if (n == 16030) { gemenge = {41}; hart.clear(); }
        if (n == 16060) { ok("Schalter aus: kein Eingriff", hart.empty()); gemenge.clear(); peds.clear(); menue[O_SCHUBSEN].callback(1, 21, 1, menue[O_SCHUBSEN].ctx); naechster = 1e9f; warp = 0; toasts.clear(); }
        const float abst = hypotf(ich0.x - club.x, ich0.y - club.y);
        if (n > 16060 && n <= 17100) { ich0.x += 0.12f; innen = hypotf(ich0.x - club.x, ich0.y - club.y) < 20 ? 77 : 0; naechster = std::min(naechster, abst); }
        if (n == 17101) { char d[160]; snprintf(d, sizeof d, "Club zu Fuss: kommt nicht hinein (naechster Abstand %.1f m, %d-mal, zuletzt %.1f m)", naechster, warp, abst); ok(d, naechster > 19 && warp > 1 && abst > 19 && !toasts.empty() && toasts[0] == "Club gesperrt: Jack of Hearts"); warp = 0; ich0 = {6900, 6990, 10}; imAuto = true; innen = 0; }
        if (n > 17101 && n <= 17400) ich0.x += 0.8f;
        if (n == 17401) { ok("Im Auto vor der Tuer vorbei: kein Eingriff", warp == 0); imAuto = false; ich0 = {7000, 7024, 10}; innen = 88; }
        if (n == 17500) { ok("Nachbarhaus bleibt offen", warp == 0); innen = 0; ich0 = {6950, 7000, 10}; faded = true; }
        if (n == 17510) { ich0 = {7002, 7000, 10}; innen = 77; faded = false; }
        if (n == 17600) { ok("Im Club geladen: nicht festgehalten", warp == 0); ich0 = {6970, 7000, 10}; innen = 0; }
        if (n > 17700 && n <= 17900) { ich0.x += 0.12f; innen = abst < 20 ? 77 : 0; }
        if (n == 17901) { ok("Nach dem Verlassen ist er zu", warp > 0); warp = 0; innen = 0; flaecheAn = true; ich0 = {6970, 7000, 10}; }
        if (n == 18100) { ok("Kein Platz draussen: gibt nach 30 Bildern auf, statt festzuhalten", warp == 29); flaecheAn = false; menue[O_CLUBS].callback(1, 22, 0, menue[O_CLUBS].ctx); warp = 0; }
        if (n > 18200 && n <= 18500) { ich0.x += 0.12f; innen = 77; }
        if (n == 18501) { ok("Schalter aus: Club offen", warp == 0); }
        if (n == 18502) { inv[71] = 0x29E48687, inv[72] = 0x3BB4EDF6; logs.clear(); toasts.clear(); }
        if (n == 18600) { ok("Schlagwaffe aus der Artikelart Werkzeug weg, Hammer bleibt", !inv.count(71) && inv.count(72)); inv.clear(); holster = 0x7F0243FE; logs.clear(); toasts.clear(); }
        if (n == 18700) { ok("Letzte Waffe weg, Liste danach leer", !holster); listeBlind = true; holster = 0x7F0243FE; }
        if (n == 18700 + 2200) { ok("Fehlt sie in der Liste, findet sie die Gegenprobe", !holster); listeBlind = false; klebtAnMir = true; holster = 0x7F0243FE; logs.clear(); toasts.clear(); }
        if (n == 21500) { bool z = false; for (auto& l : logs) z |= l.find("ist weg") != std::string::npos || l.find("wieder entfernt") != std::string::npos; ok("Verweigert: kein falsches \"weg\", keine falsche Meldung", holster && !z && !std::count(toasts.begin(), toasts.end(), "Waffe entfernt")); klebtAnMir = false; holster = 0; }
        if (n == 21510) {
            umleitung = nullptr; bytesFalsch = true; haken.clear(); Explosionen().start(); Weltwaffen().start(); ok("Anderer Spielcode: kein Eingriff", !umleitung && haken.empty()); throw Ende{}; }
    };
    try { mainFn(); } catch (Ende&) {}
    puts("--- Protokoll"); for (auto& l : logs) puts(l.c_str());
    if (FILE* f = fopen("/tmp/ids.txt", "w")) { for (auto i : ids) fprintf(f, "%016lX\n", i); fclose(f); }
    printf("%d Fehler\n", fehler); return fehler != 0;
}
