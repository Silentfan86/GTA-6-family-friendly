// GTA 6 family-friendly: ViceHook-Plugin (.asi) fuer GTA VI, Build 1.0.2.1, nur Story-Modus (offline).
//
//   1. Zwischensequenzen: loest die spieleigene Ueberspring-Eingabe aus; was sich nicht ueberspringen laesst, wird
//      waehrend Missionen schwarz und stumm geschaltet.
//   2. Fussgaenger: keine Kollision mit dem Fahrzeug des Spielers.
//   3. Waffen: nicht benutzbar; neu aufgenommene werden wieder aus dem Inventar entfernt.
//   4. Blut: Blutlachen und Wunden entstehen nicht, was sonst noch auftaucht, wird laufend entfernt.
//   5. Missionen: unsichtbare Sperre um die Startpunkte angebotener Missionen, Gespraeche mit Figuren gesperrt.
//   6. Fahrzeuge: besetzte lassen sich nicht entwenden, nur herumstehende.
//   7. Polizei: kein Fahndungslevel, Polizisten ignorieren den Spieler.
//   8. Verschlossene leere Fahrzeuge in der Naehe werden aufgeschlossen, ohne Scheibe und Kurzschliessen.
//   9. Immer Mittag bei klarem Himmel.
//  10. Niemand greift an: Figuren uebergehen den Spieler, begonnene Kaempfe werden beendet, eigene Schlaege gesperrt.
//  11. Keine Explosionen: Die zentrale Explosionsfunktion des Spiels wird umgeleitet und tut nichts.
//  12. Keine Waffen: weder im Inventar noch bei Figuren, am Boden oder im Waffenladen. Figuren bekommen gar keine mehr:
//      Ausstattung und Waffenvergabe der Skripte lassen Waffen aus. Sportgeraete und Werkzeug bleiben.
//  13. Startbildschirm "Kontoauswahl (Y) / Player (A)": bestaetigt von selbst mit der Eingabetaste (bei VODKA = A).
//  14. Handy-Ruhe: keine Hinweise, kein Klingeln, keine eingehenden Anrufe. Selbst benutzen geht weiter.
//  15. "Greifen" und andere Uebergriffe auf Figuren werden nicht mehr angeboten.
//  16. Niemand schubst den Spieler: Setzt jemand neben ihm zum Handgemenge an, wird das im selben Augenblick beendet.
//  17. Clubs mit Taenzerinnen sind zu: Wer hineingeht, steht wieder draussen.
//
// Fast alles laeuft ueber die Natives des Spiels. Es werden keine Spieldateien veraendert. Nur 4, 11, 12 und 14 greifen in den
// laufenden Spielcode ein (hookInstall von ViceHook), und nur, wenn dort genau die Bytes von Build 1.0.2.1 stehen.
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <cwchar>

#include "missionen.h"
#include "natives.h"

namespace {

constexpr uint32_t joaat(const char* s) {
    uint32_t h = 0;
    for (; *s; ++s) {
        const char c = *s >= 'A' && *s <= 'Z' ? static_cast<char>(*s + 32) : *s;
        h += static_cast<uint8_t>(c), h += h << 10, h ^= h >> 6;
    }
    h += h << 3, h ^= h >> 11, h += h << 15;
    return h;
}

HMODULE g_modul;

// ---- Einstellungen (gta-6-family-friendly.ini neben der .asi, dazu eine Menueseite) ----------------------------------------
struct Option {
    const wchar_t* name;
    const char* text;
    int wert;
    int menue;
};
enum { O_SZENEN, O_DUNKEL, O_STUMM, O_FUSSGAENGER, O_WAFFEN, O_ENTFERNEN, O_BLUT, O_MISSIONEN, O_GESPRAECHE, O_FAHRZEUGE, O_POLIZEI, O_LERNEN, O_AUFSCHLIESSEN, O_MITTAG, O_FRIEDLICH, O_EXPLOSIONEN, O_WELTWAFFEN, O_VORHANDENE, O_START, O_HANDY, O_GREIFEN, O_SCHUBSEN, O_CLUBS, O_ANZAHL };
Option g_opt[O_ANZAHL] = {
    {L"ZwischensequenzenUeberspringen", "Zwischensequenzen überspringen", 1, -1},
    {L"RestAbdunkeln", "Nicht überspringbare Szenen schwärzen", 1, -1},
    {L"RestStummschalten", "Geschwärzte Szenen stummschalten", 1, -1},
    {L"FussgaengerOhneKollision", "Fußgänger ohne Kollision", 1, -1},
    {L"WaffenSperren", "Waffen sperren", 1, -1},
    {L"NeueWaffenEntfernen", "Neu aufgenommene Waffen entfernen", 1, -1},
    {L"BlutEntfernen", "Kein Blut", 1, -1},
    {L"MissionenSperren", "Missionen sperren", 1, -1},
    {L"GespraecheSperren", "Gespräche mit Figuren sperren", 1, -1},
    {L"BesetzteFahrzeugeSperren", "Besetzte Fahrzeuge sperren", 1, -1},
    {L"PolizeiAus", "Polizei ausschalten", 1, -1},
    {L"MissionsorteLernen", "Unbekannte Missionsorte merken", 1, -1},
    {L"FahrzeugeAufschliessen", "Verschlossene Fahrzeuge aufschließen", 1, -1},
    {L"ImmerMittag", "Immer Mittag und Sonnenschein", 1, -1},
    {L"KeineAngriffe", "Keine Angriffe und Schlägereien", 1, -1},
    {L"KeineExplosionen", "Keine Explosionen", 1, -1},
    {L"KeineWaffenInDerWelt", "Keine Waffen in der Welt", 1, -1},
    {L"VorhandeneWaffenLoeschen", "Vorhandene eigene Waffen löschen", 1, -1},
    {L"StartAutomatisch", "Beim Start automatisch Player wählen", 1, -1},
    {L"HandyRuhe", "Handy: keine Hinweise und Anrufe", 1, -1},
    {L"KeinGreifen", "Greifen und Überfallen nicht anbieten", 1, -1},
    {L"KeinSchubsen", "Niemand schubst dich", 1, -1},
    {L"ClubsSperren", "Clubs mit Tänzerinnen sperren", 1, -1},
};
int g_taste = VK_NEXT;  // Bild ab: zeigt eine geschwaerzte Szene doch an
int g_tasteOrt = VK_PRIOR;  // Bild auf: eigenen Ort sperren oder wieder freigeben
int g_abstand = 30;  // Meter um einen Missionsstart
int g_seite;
wchar_t g_ini[MAX_PATH];

bool an(int o) { return g_opt[o].wert != 0; }

void iniPfad() {
    const DWORD n = GetModuleFileNameW(g_modul, g_ini, MAX_PATH);
    wchar_t* punkt = n && n < MAX_PATH ? wcsrchr(g_ini, L'.') : nullptr;
    if (!punkt || punkt - g_ini + 5 > MAX_PATH) {
        g_ini[0] = 0;
        return;
    }
    wcscpy(punkt, L".ini");
}

// Vor der Veroeffentlichung hiess die Mod GewaltfreiVI. Liegt deren INI noch daneben, gelten einmalig deren Einstellungen und eigene Sperren.
constexpr const wchar_t* kAlteMod = L"GewaltfreiVI.asi";

bool alteModGeladen() { return GetModuleHandleW(kAlteMod) != nullptr; }

bool alteIni() {
    if (!g_ini[0] || alteModGeladen() || GetPrivateProfileIntW(L"Uebernahme", L"Erledigt", 0, g_ini)) return false;
    wchar_t alt[MAX_PATH];
    wcscpy(alt, g_ini);
    wchar_t* name = wcsrchr(alt, L'\\');
    if (!name || name + 18 > alt + MAX_PATH) return false;
    wcscpy(name + 1, L"GewaltfreiVI.ini");
    if (GetFileAttributesW(alt) == INVALID_FILE_ATTRIBUTES) return false;
    static wchar_t t[32768];
    static constexpr const wchar_t* kTeile[][2] = {{L"GewaltfreiVI", L"Einstellungen"}, {L"EigeneSperren", L"EigeneSperren"}, {L"Intern", L"Intern"}};
    for (auto& teil : kTeile) {
        if (!GetPrivateProfileSectionW(teil[0], t, 32768, alt)) continue;
        for (wchar_t* z = t; *z;) {  // "Name=Wert", je mit Null beendet
            wchar_t* weiter = z + wcslen(z) + 1;
            if (wchar_t* gleich = wcschr(z, L'='); gleich && *z != L';') *gleich = 0, WritePrivateProfileStringW(teil[1], z, gleich + 1, g_ini);
            z = weiter;
        }
    }
    WritePrivateProfileStringW(L"Uebernahme", L"Erledigt", L"1", g_ini);
    logLine("GTA 6 family-friendly: Einstellungen und Sperren aus GewaltfreiVI.ini uebernommen");
    return true;
}

// Startbildschirm-Thread und Skript brauchen beide die INI, uebernommen wird nur einmal
void iniUebernehmen() { static const bool einmal = alteIni(); (void)einmal; }

void iniLaden() {
    if (!g_ini[0]) return;
    iniUebernehmen();
    for (auto& o : g_opt) o.wert = static_cast<int>(GetPrivateProfileIntW(L"Einstellungen", o.name, o.wert, g_ini));
    g_tasteOrt = static_cast<int>(GetPrivateProfileIntW(L"Einstellungen", L"TasteOrtSperren", g_tasteOrt, g_ini));
    g_abstand = static_cast<int>(GetPrivateProfileIntW(L"Einstellungen", L"MissionsAbstand", g_abstand, g_ini));
    if (g_abstand < 5 || g_abstand > 150) g_abstand = 30;
    g_taste = static_cast<int>(GetPrivateProfileIntW(L"Einstellungen", L"TasteSzeneZeigen", g_taste, g_ini));
}

void menueWahl(int, int, int wert, void* ctx) {
    Option& o = *static_cast<Option*>(ctx);
    o.wert = wert;
    if (g_ini[0]) WritePrivateProfileStringW(L"Einstellungen", o.name, wert ? L"1" : L"0", g_ini);
}

void menueAnlegen() {
    g_seite = menuPageAdd(g_modul, "GTA 6 family-friendly");
    if (!g_seite) return;
    for (auto& o : g_opt) {
        VhMenuItem m{};
        m.size = sizeof(m), m.kind = VH_ITEM_TOGGLE, m.label = o.text, m.value = o.wert != 0;
        m.callback = menueWahl, m.ctx = &o;
        o.menue = menuItemAdd(g_seite, &m);
    }
}

// ---- Lautstaerke des Spiels im Windows-Mixer (nur dieser Prozess) --------------------------------------------------
// Windows merkt sich diese Lautstaerke. Deshalb steht der alte Wert in der INI, solange stumm ist: Stuerzt das Spiel
// dabei ab, stellt der naechste Start ihn wieder her.
class Stumm {
public:
    void start() {
        HMODULE w = LoadLibraryExW(L"winmm.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!w) return;
        anzahl_ = reinterpret_cast<Anzahl>(reinterpret_cast<void*>(GetProcAddress(w, "waveOutGetNumDevs")));
        lesen_ = reinterpret_cast<Lesen>(reinterpret_cast<void*>(GetProcAddress(w, "waveOutGetVolume")));
        setzen_ = reinterpret_cast<Setzen>(reinterpret_cast<void*>(GetProcAddress(w, "waveOutSetVolume")));
        if (!anzahl_ || !lesen_ || !setzen_) {
            setzen_ = nullptr;
            return;
        }
        if (!g_ini[0]) return;
        geraete_ = anzahlGeraete();
        for (UINT i = 0; i < geraete_; i++) alt_[i] = GetPrivateProfileIntW(L"Intern", schluessel(i), 0, g_ini);
        aus();
    }
    void setze(bool stumm) {
        if (!setzen_ || stumm == stumm_) return;
        stumm ? ein() : aus();
    }

private:
    using Anzahl = UINT(WINAPI*)();
    using Lesen = UINT(WINAPI*)(UINT_PTR, DWORD*);
    using Setzen = UINT(WINAPI*)(UINT_PTR, DWORD);
    static constexpr UINT kMax = 8;
    Anzahl anzahl_ = nullptr;
    Lesen lesen_ = nullptr;
    Setzen setzen_ = nullptr;
    DWORD alt_[kMax] = {};
    UINT geraete_ = 0;
    bool stumm_ = false;
    wchar_t name_[24] = {};

    UINT anzahlGeraete() { return anzahl_() < kMax ? anzahl_() : kMax; }
    const wchar_t* schluessel(UINT i) {
        wcscpy(name_, L"Lautstaerke0");
        name_[11] = static_cast<wchar_t>(L'0' + i);
        return name_;
    }
    void ein() {
        stumm_ = true;
        geraete_ = anzahlGeraete();
        for (UINT i = 0; i < geraete_; i++) {
            alt_[i] = 0;
            if (lesen_(i, &alt_[i]) != 0 || !alt_[i]) {
                alt_[i] = 0;
                continue;
            }
            if (g_ini[0]) {
                wchar_t zahl[16];
                zahlText(alt_[i], zahl);
                WritePrivateProfileStringW(L"Intern", schluessel(i), zahl, g_ini);
            }
            setzen_(i, 0);
        }
    }
    void aus() {
        stumm_ = false;
        bool etwas = false;
        for (UINT i = 0; i < geraete_; i++)
            if (alt_[i]) setzen_(i, alt_[i]), alt_[i] = 0, etwas = true;
        if (etwas && g_ini[0]) WritePrivateProfileStringW(L"Intern", nullptr, nullptr, g_ini);
    }
    static void zahlText(DWORD v, wchar_t* out) {
        wchar_t t[16];
        int n = 0;
        do t[n++] = static_cast<wchar_t>(L'0' + v % 10), v /= 10;
        while (v);
        while (n) *out++ = t[--n];
        *out = 0;
    }
} g_stumm;

// ---- Zwischensequenzen ---------------------------------------------------------------------------------------------
constexpr Hash kUeberspringen = joaat("INPUT_SKIP_CUTSCENE");
static_assert(joaat("Default") == 0xE4DF46D5u, "Grund, den das Spiel selbst beim Entfernen angibt");
static_assert(kUeberspringen == 0xCDC4E4E9u, "steht so in der Steuerungstabelle von Build 1.0.2.1");

std::atomic<bool> g_zeigen{false};        // Taste gedrueckt: diese Szene doch zeigen
bool g_mission;
std::atomic<bool> g_ortTaste{false};
Vector3 g_ortVorSzene;                    // wo der Spieler stand, bevor die letzte Szenenkamera anging
uint64_t g_szeneZuletzt;                  // wann diese Szene zuletzt lief

bool g_angebotAlt = true;                 // was angeboten wird, kann sich geaendert haben
std::atomic<bool> g_missionPruefen{true}; // der Missionsstand kann sich geaendert haben

// Nur Wechsel zaehlen: Ein Skript koennte den Merker in jedem Bild setzen
void missionsMerker(uint64_t, const uint64_t* args, int argc, const uint64_t*) {
    static std::atomic<int> alt{-1};
    const int neu = argc > 0 && static_cast<uint32_t>(args[0]) != 0;
    if (alt.exchange(neu) != neu) g_missionPruefen.store(true, std::memory_order_relaxed);
}
void figurNeu(const char*, const char*, void*) { g_missionPruefen.store(true, std::memory_order_relaxed), g_angebotAlt = true; }

// Millisekunden mit Nachkommastellen, fuer die Messung unten
double ms() {
    static const double takt = [] { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return 1000.0 / static_cast<double>(f.QuadPart); }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) * takt;
}

// Laeuft eine Mission? Die Antwort steht nur im Skriptspeicher, und ihn zu durchsuchen haelt das Spiel an (bis 300 ms).
// ViceHooks Ereignisse mission_started und mission_ended tun das bis zu zweimal je Sekunde: Sie machten fruehe Fassungen
// ruckelig und werden deshalb nicht benutzt. Gesucht wird nur, wenn es einen Anlass gibt: nach dem Laden, wenn ein
// Spielskript den Missionsmerker setzt, bei Szenen und Blenden, waehrend einer Mission alle 10 s, sonst alle 5 min.
class Missionsstand {
public:
    void frame(uint64_t jetzt, bool szene, uint64_t szeneSeit) {
        const bool blende = CAM::IS_SCREEN_FADED_OUT();
        if (blende && !blende_) g_missionPruefen.store(true);
        if (szene != szene_) g_missionPruefen.store(true), nochmal_ = szene;
        if (szene && nochmal_ && jetzt - szeneSeit > 1500) g_missionPruefen.store(true), nochmal_ = false;
        blende_ = blende, szene_ = szene;
        const uint64_t alter = jetzt - zuletzt_;
        const bool faellig = !bekannt_ || g_missionPruefen.load() || alter > (g_mission ? 10000u : 300000u);
        const double pause = dauer_ * 100 > 1000 ? dauer_ * 100 : 1000;  // auch bei vielen Anlaessen hoechstens 1 % der Zeit
        if (!faellig || (zuletzt_ && static_cast<double>(alter) < (bekannt_ ? pause : 5000))) return;
        g_missionPruefen.store(false);
        zuletzt_ = jetzt;
        const double t0 = ms();
        VhFlow f{};
        const bool gelesen = getFlowState(&f);
        dauer_ = ms() - t0, anzahl_++;
        if (dauer_ > laengste_) laengste_ = dauer_;
        if (!gelesen || f.busy) return;
        bekannt_ = true;
        const bool laeuft = f.running && !f.ticking;
        if (laeuft != g_mission) g_angebotAlt = true;
        g_mission = laeuft;
    }
    int anzahl_ = 0;
    double laengste_ = 0;

private:
    bool bekannt_ = false, blende_ = false, szene_ = false, nochmal_ = false;
    uint64_t zuletzt_ = 0;
    double dauer_ = 0;
} g_missionsstand;

class Szenen {
public:
    void frame(uint64_t jetzt, Ped ich) {
        const bool kamera = !CAM::IS_GAMEPLAY_CAM_RENDERING() && !CAM::IS_CINEMATIC_CAM_RENDERING() && !CAM::IS_CINEMATIC_IDLE_CAM_RENDERING();

        if (kamera && !aktiv_) {
            aktiv_ = true, beginn_ = jetzt, angenommen_ = false, geschwaerzt_ = false;
            if (jetzt - ende_ > 2000) g_zeigen = false, g_ortVorSzene = ort_;  // ein Kameraschnitt ist noch dieselbe Szene
        }
        if (!kamera && aktiv_) {
            aktiv_ = false, ende_ = jetzt;
            protokoll(jetzt - beginn_);
        }
        g_missionsstand.frame(jetzt, aktiv_, beginn_);
        if (aktiv_) g_szeneZuletzt = jetzt;
        else if (ich.valid()) ort_ = ENTITY::GET_ENTITY_COORDS(ich, FALSE);

        if (an(O_SZENEN) && kamera) {
            // "Gedrueckt halten": 2,5 s halten, kurz loslassen, wieder halten
            if (jetzt % 2800 < 2500)
                for (int pad = 0; pad < 3; pad++) angenommen_ |= PAD::SET_CONTROL_VALUE_NEXT_FRAME(pad, kUeberspringen, 1.0f) != FALSE;
        }

        // Schwarz nur waehrend Missionen: ausserhalb benutzen auch Laeden und Menues eigene Kameras. RestAbdunkeln=2 immer.
        const bool dunkel = an(O_DUNKEL) && kamera && (g_mission || g_opt[O_DUNKEL].wert == 2) && jetzt - beginn_ >= 100 &&
                            !g_zeigen && !CAM::IS_SCREEN_FADED_OUT();
        if (dunkel) {
            geschwaerzt_ = true;
            drawRect(0, 0, 1, 1, 0x000000FF);
            drawText("Zwischensequenz gesperrt", 0.5f, 0.46f, 0.030f, 0xC8C8C8FF, 1);
            drawText(g_taste == VK_NEXT ? "Falls du hier etwas tun musst: Taste „Bild ab“ zeigt das Bild" : "Falls du hier etwas tun musst: Die eingestellte Taste zeigt das Bild",
                     0.5f, 0.51f, 0.018f, 0x808080FF, 1);
        }
        g_stumm.setze(dunkel && an(O_STUMM));
    }
    bool laeuft() const { return aktiv_; }

private:
    bool aktiv_ = false, angenommen_ = false, geschwaerzt_ = false;
    Vector3 ort_;
    uint64_t beginn_ = 0, ende_ = 0;

    void protokoll(uint64_t dauer) {
        if (dauer < 300) return;
        char t[220];
        snprintf(t, sizeof(t), "GTA 6 family-friendly: Szenenkamera %.1f s, Mission %s, Skip-Eingabe %s, geschwaerzt %s", dauer / 1000.0,
                 g_mission ? "ja" : "nein", angenommen_ ? "angenommen" : "nicht angenommen", geschwaerzt_ ? "ja" : "nein");
        logLine(t);
    }
} g_szenen;

// ---- Figuren in der Naehe ------------------------------------------------------------------------------------------
struct Figur {
    Ped ped;
    bool imFahrzeug;
};
constexpr int kFiguren = 700;  // der Vorrat des Spiels fasst 600
Entity g_alle[kFiguren];
Figur g_nah[kFiguren];
int g_nahAnzahl;
Ped g_dicht[12];  // zu Fuss und hoechstens 6 m entfernt
int g_dichtAnzahl;

void figurenSuchen(Ped ich, float radius) {
    int n = worldGetAll(VH_WORLD_PEDS, g_alle, kFiguren);
    if (n > kFiguren) n = kFiguren;
    const Vector3 hier = ENTITY::GET_ENTITY_COORDS(ich, FALSE);
    g_nahAnzahl = g_dichtAnzahl = 0;
    for (int i = 0; i < n; i++) {
        const Ped p = g_alle[i];
        if (!p.valid() || p == ich) continue;
        const Vector3 o = ENTITY::GET_ENTITY_COORDS(p, FALSE);
        const float dx = o.x - hier.x, dy = o.y - hier.y, dz = o.z - hier.z;
        const float weit = dx * dx + dy * dy + dz * dz;
        if (weit > radius * radius) continue;
        const bool imFahrzeug = PED::IS_PED_IN_ANY_VEHICLE(p, FALSE, FALSE, FALSE) != FALSE;
        g_nah[g_nahAnzahl++] = {p, imFahrzeug};
        if (!imFahrzeug && weit < 36 && g_dichtAnzahl < 12) g_dicht[g_dichtAnzahl++] = p;
    }
}

// Alle Fahrzeuge des Spiels aufzuzaehlen kostet Zeit. Darum eine Liste fuer alle, hoechstens alle 0,6 s neu.
constexpr int kAutos = 700;
Entity g_alleAutos[kAutos];
Vehicle g_autos[kAutos];
int g_autoAnzahl;

void autosSuchen(Ped ich, float radius) {
    int n = worldGetAll(VH_WORLD_VEHICLES, g_alleAutos, kAutos);
    if (n > kAutos) n = kAutos;
    const Vector3 hier = ENTITY::GET_ENTITY_COORDS(ich, FALSE);
    g_autoAnzahl = 0;
    for (int i = 0; i < n; i++) {
        const Vector3 o = ENTITY::GET_ENTITY_COORDS(g_alleAutos[i], FALSE);
        if ((o.x - hier.x) * (o.x - hier.x) + (o.y - hier.y) * (o.y - hier.y) <= radius * radius) g_autos[g_autoAnzahl++] = g_alleAutos[i];
    }
}

// ---- Fussgaenger ohne Kollision ------------------------------------------------------------------------------------
class Durchfahren {
public:
    void frame(Ped ich, uint64_t jetzt) {
        if (!an(O_FUSSGAENGER)) return;
        if (PED::IS_PED_IN_ANY_VEHICLE(ich, FALSE, FALSE, FALSE)) {
            const Vehicle f = PED::GET_VEHICLE_PED_IS_USING(ich, FALSE);
            if (f.valid()) fahrzeug_ = f, bis_ = jetzt + 3000;  // rollt es nach dem Aussteigen weiter, gilt es noch 3 s
        }
        if (!fahrzeug_.valid() || jetzt > bis_) return;
        // Reihenfolge ist wichtig: Das Spiel fuehrt je Objekt eine Liste mit hoechstens 20 Partnern. Der Eintrag gehoert
        // deshalb zum Fussgaenger, nicht zum Fahrzeug. TRUE: gilt nur kurz und muss in jedem Bild erneuert werden.
        for (int i = 0; i < g_nahAnzahl; i++) {
            if (g_nah[i].imFahrzeug) continue;
            ENTITY::SET_ENTITY_NO_COLLISION_ENTITY(g_nah[i].ped, fahrzeug_, TRUE);
            ENTITY::SET_ENTITY_NO_COLLISION_ENTITY(g_nah[i].ped, ich, TRUE);  // Fahrer auf Motorrad und Fahrrad
        }
    }

private:
    Vehicle fahrzeug_;
    uint64_t bis_ = 0;
} g_durchfahren;

// ---- Waffen --------------------------------------------------------------------------------------------------------
constexpr Hash kFaust = 0x5595784F;  // "Unarmed" im Itemkatalog
// Nur Waffen-Eingaben. INPUT_ATTACK haengt auch an anderem und wird deshalb nur mit Waffe in der Hand gesperrt.
constexpr Hash kGesperrt[] = {
    joaat("INPUT_VEH_ATTACK"), joaat("INPUT_VEH_AIM"), joaat("INPUT_VEH_PASSENGER_ATTACK"), joaat("INPUT_VEH_PASSENGER_AIM"),
    joaat("INPUT_VEH_CAR_ATTACK"), joaat("INPUT_VEH_CAR_AIM"), joaat("INPUT_VEH_BOAT_ATTACK"), joaat("INPUT_VEH_BOAT_AIM"),
    joaat("INPUT_VEH_DRAFT_ATTACK"), joaat("INPUT_VEH_DRAFT_AIM"), joaat("INPUT_VEH_FLY_ATTACK"),
    joaat("INPUT_VEH_SELECT_NEXT_WEAPON"), joaat("INPUT_VEH_SELECT_PREV_WEAPON"), joaat("INPUT_VEH_FLY_SELECT_NEXT_WEAPON"),
    joaat("INPUT_VEH_FLY_SELECT_PREV_WEAPON"), joaat("INPUT_DETONATE"), joaat("INPUT_QUICK_THROW"), joaat("INPUT_TOGGLE_HOLSTER"),
    joaat("INPUT_SELECT_NEXT_WEAPON"), joaat("INPUT_SELECT_PREV_WEAPON"), joaat("INPUT_SELECT_WEAPON_MELEE"),
    joaat("INPUT_SELECT_WEAPON_HANDGUN"), joaat("INPUT_SELECT_WEAPON_SHOTGUN"), joaat("INPUT_SELECT_WEAPON_SMG"),
    joaat("INPUT_SELECT_WEAPON_AUTO_RIFLE"), joaat("INPUT_SELECT_WEAPON_SNIPER"), joaat("INPUT_SELECT_WEAPON_HEAVY"),
    joaat("INPUT_SELECT_WEAPON_SPECIAL"),
};

// Zaehlt fuer das Spiel als Waffe, ist aber Handwerkszeug: darf es geben, zuschlagen laesst sich damit nicht
constexpr Hash kWerkzeug[] = {
    0x3BB4EDF6, 0xF59F9D17, 0x573FE73A, 0x92B24A47, 0x72E7B75C, 0x027DF103,                          // Haemmer
    0x6531E559, 0x535741A4, 0xC64CC482, 0xDC972F17, 0x2ADA4BA0, 0xD39BACD9,                          // Schraubenschluessel, Rohrzangen, Brecheisen
    0xFB1F3128, 0x57DF654F, 0xCD41EFD4, 0x44B3E022, 0xA2FB1CAE, 0x25DCBACC,                          // Schaufeln, Spaten, Benzinkanister, Billardqueue
};
// Zaehlt fuer das Spiel als Waffe, ist aber Sportgeraet oder etwas zum Schauen
constexpr Hash kHarmlos[] = {
    0x665A20B5, 0xCCCA787D, 0x300AEA9F, 0x0208AC5F, 0x2B14D923, 0x1D1EABBB, 0x6D3C24F6, 0x74FBF8D2,  // Basketball, Angel, Football, Golf
    0x7B806ACE, 0xC35C9BF1, 0x48281305, 0x9BFBEA47, 0xB77A8708,                                      // Tennis, Volleyball, Frisbee, Osterei
    0x9B1C613C, 0xA120AF7B, 0xA6023444, 0xEBA4BBDE, 0xD17E2826,                                      // Fernglas, Kamera, Taschenlampe, Metalldetektor
};

// Alle bekannten Waffen ausser Werkzeug und Sportgeraet (Namen: ViceHook, menu/weaponlist.h), aufsteigend. Damit pruefen die
// beiden Eingriffe unten auf beliebigen Threads, ohne das Spiel zu fragen.
constexpr Hash kVerboten[] = {
    0x01B42DD9, 0x13A8DC79, 0x1CDD313E, 0x1F1A340C, 0x1FEF3CBD, 0x218CBD7D, 0x241C85A2, 0x25EAE03C, 0x298D4E30, 0x29E48687,
    0x29EB8AE0, 0x2E40179C, 0x2EDAFB4B, 0x2F824957, 0x304358ED, 0x362C337E, 0x3A7F4DE1, 0x3B209582, 0x3DB03763, 0x3DEF9F33,
    0x40C2BFB8, 0x42A2194A, 0x4969611C, 0x517AB3F0, 0x5694B416, 0x5875B5DC, 0x58A6DAA2, 0x5DD5E66D, 0x5DDF8E20, 0x5EA6E528,
    0x62315124, 0x63701876, 0x63900E61, 0x6B992EEE, 0x6EE185AC, 0x7115D13A, 0x73C0E6BD, 0x77080F3E, 0x78F78BAD, 0x796A1F2A,
    0x7F0243FE, 0x817F229B, 0x82ACE2D4, 0x8A47693C, 0x8A545EC9, 0x8D6185FC, 0x98E79C22, 0x9A605B86, 0x9B877501, 0x9C7767FE,
    0x9FCAD864, 0xA0F6D6A7, 0xA13BCF8E, 0xA17B7528, 0xA4C51AAE, 0xA856495A, 0xA96D4140, 0xACBF3E81, 0xB0942FB7, 0xB371B958,
    0xB46F4EFE, 0xBB98E9A9, 0xC24E18BF, 0xC4E9D4ED, 0xCECD88AB, 0xCF339C0D, 0xD1882243, 0xD20C3144, 0xD5B28DE0, 0xDD26FA33,
    0xE33BF980, 0xE685E32F, 0xE9578D10, 0xEC26DA4A, 0xED6E6008, 0xEDDA1BF8, 0xF238661C, 0xF2FB85F4, 0xF591E1D5, 0xF6A49C8C,
    0xF6F083A9,
};
constexpr int kVerbotenAnzahl = sizeof(kVerboten) / sizeof(kVerboten[0]);
constexpr bool aufsteigend() {
    for (int i = 1; i < kVerbotenAnzahl; i++)
        if (kVerboten[i - 1] >= kVerboten[i]) return false;
    return true;
}
static_assert(aufsteigend(), "verboten() sucht durch Halbieren");
constexpr bool verboten(Hash k) {
    int a = 0, b = kVerbotenAnzahl;
    while (a < b) {
        const int m = (a + b) / 2;
        if (kVerboten[m] < k) a = m + 1;
        else b = m;
    }
    return a < kVerbotenAnzahl && kVerboten[a] == k;
}

class Waffen {
public:
    // Schuss-, Wurf- und Schlagwaffen. Fernglas, Sets, Sportgeraete und Werkzeug zaehlen nicht.
    bool istWaffe(Hash k) { return art(k) == 2; }
    // Womit sich zuschlagen oder schiessen laesst: Waffen und Werkzeug
    bool gefaehrlich(Hash k) { return art(k) != 0; }

    void frame(Ped ich, uint64_t jetzt, bool szene) {
        if (!an(O_WAFFEN)) {
            bestandBekannt_ = false;
            return;
        }
        PLAYER::DISABLE_PLAYER_FIRING(0, TRUE);  // wirkt in diesem Build immer auf den Spieler selbst
        for (Hash h : kGesperrt) PAD::DISABLE_CONTROL_ACTION(0, h, TRUE);

        const Hash hand = inDerHand(ich);
        if (hand && hand != kFaust && gefaehrlich(hand)) {
            PAD::DISABLE_CONTROL_ACTION(0, joaat("INPUT_ATTACK"), TRUE);
            if (!szene && jetzt >= naechstesWegstecken_ && istWaffe(hand)) {
                naechstesWegstecken_ = jetzt + 150;
                WEAPON::SET_CURRENT_PED_WEAPON(ich, kFaust, TRUE, 0, FALSE, FALSE, 0);
                melden(jetzt, "Waffen sind gesperrt");
            }
        }
        bestand(ich, jetzt, szene);
    }

private:
    struct Stueck {
        Hash key;
        uint64_t guid[2];
    };
    static constexpr int kMerken = 256, kStuecke = 256;
    Hash bekannt_[kMerken] = {};
    int bekanntAnzahl_ = 0;
    bool bestandBekannt_ = false, gelistet_ = false;
    Ped wer_;
    uint64_t ruhigSeit_ = 0, naechsterBestand_ = 0, naechstesWegstecken_ = 0, naechsteMeldung_ = 0, naechsteProbe_ = 0;
    int leer_ = 0;
    struct { Hash key; int art; } art_[64] = {};
    struct Genommen { Hash key; int versuche, zurueck; bool weg; uint64_t wieder; int fehlt; } genommen_[32] = {};

    int art(Hash k) {
        auto& a = art_[k & 63];
        if (a.key != k) {
            a.key = k;
            a.art = k && k != kFaust ? 2 : 0;
            for (Hash h : kHarmlos) a.art = k == h ? 0 : a.art;
            if (a.art && (WEAPON::_IS_WEAPON_BINOCULARS(k) || WEAPON::_IS_WEAPON_KIT(k) ||
                          !(WEAPON::IS_WEAPON_A_GUN(k) || WEAPON::_IS_WEAPON_THROWABLE(k) || WEAPON::IS_WEAPON_MELEE_WEAPON(k)))) a.art = 0;
            if (a.art)
                for (Hash h : kWerkzeug) a.art = k == h ? 1 : a.art;
        }
        return a.art;
    }
    static Hash inDerHand(Ped p) {
        uint64_t h[2] = {};
        WEAPON::GET_CURRENT_PED_WEAPON(p, reinterpret_cast<Any>(h), 0, FALSE);
        return static_cast<Hash>(h[0]);
    }
    void melden(uint64_t jetzt, const char* t) {
        if (jetzt < naechsteMeldung_) return;
        naechsteMeldung_ = jetzt + 6000;
        showNotification(t);
    }
    bool bekannt(Hash k) const {
        for (int i = 0; i < bekanntAnzahl_; i++)
            if (bekannt_[i] == k) return true;
        return false;
    }
    void merken(Hash k) {
        if (!bekannt(k) && bekanntAnzahl_ < kMerken) bekannt_[bekanntAnzahl_++] = k;
    }
    // Der ganze Bestand einer Art, auch Weggestecktes: die gefilterte Inventarliste der Spielskripte. Filter: 14 Werte, -1 = egal,
    // bei +0x20 die Art (0x1420A14AB: Katalogsatz +0x10, in den Skripten f_8), bei +0x24 eine Nummer (0 = egal). Bei
    // +0x10 steht die Unterart, nicht die Art. Das Spiel hat nur fuenf solcher Listen, darum sofort
    // zurueckgeben. Rueckgabe: neue Anzahl in out, -1 = keine Liste bekommen.
    static int alle(int inv, Hash welche, Stueck* out, int n) {
        uint32_t filter[14];
        for (auto& f : filter) f = 0xFFFFFFFF;
        filter[8] = welche;
        for (int i = 9; i < 13; i++) filter[i] = 0;
        int anzahl = 0;
        const int liste = INVENTORY::_INVENTORY_CREATE_ITEM_COLLECTION_WITH_FILTER(inv, reinterpret_cast<Any>(filter), reinterpret_cast<Any>(&anzahl));
        if (liste < 0) return -1;
        for (int i = 0; i < anzahl && n < kStuecke; i++) {
            uint64_t r[16] = {};  // 0x40 Bytes: Nummer, bei +0x10 der Schluessel
            if (!INVENTORY::_INVENTORY_GET_ITEM_FROM_COLLECTION_INDEX(liste, i, reinterpret_cast<Any>(r))) continue;
            if (r[1] && static_cast<Hash>(r[2])) out[n++] = {static_cast<Hash>(r[2]), {r[0], r[1]}};
        }
        INVENTORY::_INVENTORY_RELEASE_ITEM_COLLECTION(liste);
        return n;
    }
    // Ersatz, falls es keine Liste gibt: was im Waffenrad steckt, vier Faecher eines Elternteils im Inventar (Aufbau: ViceHook,
    // research/weapon-wheel.md)
    static int rad(int inv, Stueck* out) {
        uint64_t eltern[8] = {0x80000000, 0xBF370DB056C8D3CBull};
        int n = 0;
        static constexpr Hash kFaecher[] = {0x1D2757A5, 0x2AE8F328, 0xB0D77466, 0x7A78C04D};
        for (Hash fach : kFaecher) {
            const int m = INVENTORY::INVENTORY_GET_CHILDREN_IN_SLOT_COUNT(inv, reinterpret_cast<Any>(eltern), fach);
            for (int i = 0; i < m && i < 64 && n < kStuecke; i++) {
                uint64_t r[16] = {};
                INVENTORY::_INVENTORY_GET_INVENTORY_ITEM_EQUIPPED_IN_SLOT(inv, reinterpret_cast<Any>(eltern), fach, i, reinterpret_cast<Any>(r));
                if (r[1] && static_cast<Hash>(r[2])) out[n++] = {static_cast<Hash>(r[2]), {0x80000000, r[1]}};
            }
        }
        return n;
    }
    // Gegenprobe ohne Liste: die Stellen am Koerper und was das Spiel fuer die beste Waffe haelt. Faengt ab, was der Liste entgeht.
    int einzeln(Ped ich, int inv, Stueck* out, int n) {
        static constexpr int kStellen[] = {0, 1, 2, 3, 9, 10};
        const auto dazu = [&](Hash k, const uint64_t* g) {
            if (!k || !g[1] || !istWaffe(k) || n >= kStuecke) return;
            for (int i = 0; i < n; i++)
                if (out[i].guid[1] == g[1]) return;
            out[n++] = {k, {g[0], g[1]}};
        };
        for (int stelle : kStellen) {
            uint64_t h[2] = {}, guid[8] = {};
            WEAPON::GET_CURRENT_PED_WEAPON(ich, reinterpret_cast<Any>(h), stelle, FALSE);
            const Hash k = static_cast<Hash>(h[0]);
            if (k && k != kFaust && vh::invoke<BOOL>(0xA71ADD9A96D61DDEull, ich, reinterpret_cast<Any>(guid), stelle, FALSE)) dazu(k, guid);
        }
        for (int q = 0; q < 8; q++) {
            uint64_t guid[8] = {}, r[16] = {};
            const BOOL a = q & 1, b = q >> 1 & 1;
            if (q < 4) WEAPON::GET_BEST_PED_SHORTARM_GUID(ich, reinterpret_cast<Any>(guid), a, b);
            else WEAPON::_GET_BEST_PED_WEAPON_IN_INVENTORY(ich, a, reinterpret_cast<Any>(guid), b);
            if (guid[1] && INVENTORY::INVENTORY_GET_INVENTORY_ITEM(inv, reinterpret_cast<Any>(guid), reinterpret_cast<Any>(r), TRUE)) dazu(static_cast<Hash>(r[2]), guid);
        }
        return n;
    }
    // Artikel mit einer der Marken 1 oder 8 im Katalog gibt das Spiel nie her. Bei Waffen faellt die Marke weg, nur im Speicher.
    // Katalog: bei +0x58 die Saetze zu 0x68 Bytes, nach Schluessel geordnet, bei +0x60 ihre Zahl; im Satz bei +0x10 noch
    // einmal der Schluessel, bei +0x20 die Marken. Rueckgabe: die Marken vorher, -1 = nicht lesbar.
    static int markeLoesen(Hash k) {
        size_t groesse = 0;
        BYTE* bild = static_cast<BYTE*>(getGameImage(&groesse));
        BYTE *katalog = nullptr, *saetze = nullptr;
        uint16_t n = 0;
        if (!bild || groesse < 0xABB75A8 || !memRead(bild + 0xABB75A0, &katalog, 8) || !katalog) return -1;
        if (!memRead(katalog + 0x58, &saetze, 8) || !memRead(katalog + 0x60, &n, 2) || !saetze) return -1;
        for (int a = 0, b = n; a < b;) {
            const int m = (a + b) / 2;
            BYTE satz[0x28];
            if (!memRead(saetze + size_t{0x68} * m, satz, sizeof(satz))) return -1;
            uint32_t key, nochmal, marken;
            memcpy(&key, satz, 4), memcpy(&nochmal, satz + 0x10, 4), memcpy(&marken, satz + 0x20, 4);
            if (key == k) {
                if (nochmal != k) return -1;
                const uint32_t frei = marken & ~9u;
                if (frei != marken) memWrite(saetze + size_t{0x68} * m + 0x20, &frei, 4);
                return static_cast<int>(marken & 0x7FFFFFFF);
            }
            if (key < k) a = m + 1;
            else b = m;
        }
        return -1;
    }
    Genommen& akte(Hash k) {
        Genommen* frei = &genommen_[k & 31];
        for (auto& g : genommen_) {
            if (g.key == k) return g;
            if (!g.key) frei = &g;
        }
        *frei = {k, 0, 0, false, 0, 0};
        return *frei;
    }
    // Bestimmte Waffen (die vom Koerper der Spielfigur) gibt das Spiel nur her, wenn der Auftrag als Grund "sold" nennt oder den
    // Grund, mit dem es selbst Waffenbestaende leert. Alles andere wird angenommen und dann stillschweigend verweigert; so
    // scheiterten fruehe Fassungen mit "Default". Der Auftrag laeuft im Hintergrund: Ob er gewirkt hat, zeigt die naechste Liste.
    void nehmen(Ped ich, Stueck& s, uint64_t jetzt) {
        static constexpr Hash kGruende[] = {joaat("sold"), 0x673B6580, joaat("Default")};
        auto& g = akte(s.key);
        if (g.weg || g.fehlt) {  // war schon weg: Das Spiel hat sie wieder ausgegeben
            g.weg = false, g.versuche = 0, g.fehlt = 0;
            if (++g.zurueck > 30) g.versuche = 9;
        }
        if (g.versuche >= 9 || jetzt < g.wieder) return;
        g.wieder = jetzt + 1000;
        const int marken = g.versuche % 3 == 0 ? markeLoesen(s.key) : 0;
        const Hash grund = kGruende[g.versuche++ / 3];
        const int antwort = WEAPON::_REMOVE_WEAPON_FROM_PED_BY_GUID(ich, reinterpret_cast<Any>(s.guid), grund);
        char t[190];
        if (g.versuche == 1 && !g.zurueck) {
            snprintf(t, sizeof(t), "GTA 6 family-friendly: Waffe 0x%08X gefunden, wird entfernt (Auftrag 0x%08X, Marken 0x%X)", static_cast<unsigned>(s.key), static_cast<unsigned>(antwort),
                     static_cast<unsigned>(marken));
            logLine(t);
        } else if (g.versuche == 9) {
            snprintf(t, sizeof(t), "GTA 6 family-friendly: Waffe 0x%08X bleibt, 9 Versuche mit 3 Gruenden (Auftrag 0x%08X, Marken 0x%X). Sie ist weiter gesperrt",
                     static_cast<unsigned>(s.key), static_cast<unsigned>(antwort), static_cast<unsigned>(marken));
            logLine(t);
        }
    }
    // Was nach einem Versuch zweimal nicht mehr in der Liste steht, ist wirklich weg
    void abhaken(const Stueck* s, int n, uint64_t jetzt) {
        for (auto& g : genommen_) {
            if (!g.key || !g.versuche || g.weg) continue;
            bool da = false;
            for (int i = 0; i < n && !da; i++) da = s[i].key == g.key;
            g.fehlt = da ? 0 : g.fehlt + 1;
            if (g.fehlt < 2) continue;
            g.weg = true, g.fehlt = 0;
            if (g.zurueck > 3) continue;
            char t[150];
            snprintf(t, sizeof(t), g.zurueck ? "GTA 6 family-friendly: Waffe 0x%08X wieder entfernt, das Spiel hatte sie neu ausgegeben (%d. Mal)" : "GTA 6 family-friendly: Waffe 0x%08X ist weg (Versuch %d)",
                     static_cast<unsigned>(g.key), g.zurueck ? g.zurueck : g.versuche);
            logLine(t);
            melden(jetzt, "Waffe entfernt");
        }
    }
    // Entfernt, was im laufenden Spiel neu dazukommt, und mit VorhandeneWaffenLoeschen auch alles, was schon da war. Ohne
    // diesen Schalter bleiben vorhandene Waffen im Spielstand (und gesperrt): Nach Laden, Figurenwechsel und Szenen wird
    // der Bestand dann erst neu gelesen.
    void bestand(Ped ich, uint64_t jetzt, bool szene) {
        if (!an(O_ENTFERNEN) || ich != wer_ || szene || CAM::IS_SCREEN_FADED_OUT()) {
            if (ich != wer_)
                for (auto& g : genommen_) g = {};
            wer_ = ich, bestandBekannt_ = false, ruhigSeit_ = jetzt, leer_ = 0;
            return;
        }
        if (jetzt - ruhigSeit_ < 3000 || jetzt < naechsterBestand_) return;
        naechsterBestand_ = jetzt + 500;
        Stueck s[kStuecke];
        const int inv = INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED(ich);
        // Artikelarten "Waffe" und "Werkzeug": Schlagwaffen koennen unter beiden stehen
        int n = alle(inv, joaat("weapon"), s, 0);
        const bool liste = n >= 0;
        if (liste) n = std::max(n, alle(inv, joaat("tool"), s, n));
        else n = rad(inv, s);
        const int gelistet = n;
        // Ohne Liste jedes Mal, sonst alle 30 s: Findet die Gegenprobe etwas, das der Liste fehlt, wird es trotzdem entfernt
        if ((!liste || jetzt >= naechsteProbe_) && an(O_VORHANDENE)) {
            naechsteProbe_ = jetzt + 30000;
            n = einzeln(ich, inv, s, n);
        } else if (liste && offen()) n = einzeln(ich, inv, s, n);
        if (!n && !bestandBekannt_ && ++leer_ < 20) return;  // Inventar vielleicht noch nicht da: erst nach 10 s gilt es als leer
        if (!bestandBekannt_) {
            bekanntAnzahl_ = 0;
            for (int i = 0; i < n; i++) merken(s[i].key);
            bestandBekannt_ = true;
            if (!gelistet_) protokoll(s, n, liste, n - gelistet);
        }
        for (int i = 0; i < n; i++)
            if (istWaffe(s[i].key) && (an(O_VORHANDENE) || !bekannt(s[i].key))) nehmen(ich, s[i], jetzt);
        abhaken(s, n, jetzt);
    }
    // Laeuft gerade ein Entfernen? Dann muss jede Runde gleich gruendlich zaehlen, sonst hiesse "nicht in der Liste" schon "weg"
    bool offen() const {
        for (auto& g : genommen_)
            if (g.key && g.versuche && g.versuche < 9 && !g.weg) return true;
        return false;
    }
    // Einmal je Spielstart: was da ist
    void protokoll(const Stueck* s, int n, bool liste, int dazu) {
        gelistet_ = true;
        char t[230];
        int l = snprintf(t, sizeof(t), "GTA 6 family-friendly: Waffenbestand (%s, %d aus der Gegenprobe): %d Eintraege, davon Waffen:", liste ? "Liste" : "nur Waffenrad", dazu, n), z = 0;
        for (int i = 0; i < n; i++) {
            if (!istWaffe(s[i].key) || l > 215) continue;
            l += snprintf(t + l, sizeof(t) - l, " 0x%08X", static_cast<unsigned>(s[i].key)), z++;
        }
        if (!z) snprintf(t + l, sizeof(t) - l, " keine");
        logLine(t);
    }
} g_waffen;

// ---- Blut ----------------------------------------------------------------------------------------------------------
// Jede Blutlache geht durch die eine Funktion (void, Daten*), jede Verletzung am Koerper (Schrammen, Blut, Wunden) durch
// die andere (void, Figur, Art, ...). Beide tun mit BlutEntfernen nichts mehr. Spritzer schaltet zusaetzlich die Datei
// vfxbloodinfo im Paket "loose" ab. Was dann noch entsteht, wird weggewischt.
constexpr size_t kLache = 0x57C4360, kWunde = 0x1564C90;
constexpr BYTE kLacheBytes[96] = {
    0x8A, 0x05, 0x28, 0xAE, 0x1E, 0x05, 0x0A, 0x05, 0x20, 0xAE, 0x1E, 0x05, 0x75, 0x38, 0x48, 0x8D, 0x05, 0x7B, 0xAD, 0x1E, 0x05, 0x48, 0xBA, 0x00,
    0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x48, 0x89, 0x90, 0x98, 0x00, 0x00, 0x00, 0xC5, 0xFC, 0x10, 0x01, 0xC5, 0xFC, 0x10, 0x49, 0x20, 0xC5,
    0xFC, 0x10, 0x51, 0x40, 0xC5, 0xFC, 0x11, 0x00, 0xC5, 0xFC, 0x11, 0x48, 0x20, 0xC5, 0xFC, 0x11, 0x50, 0x40, 0xC5, 0xF8, 0x77, 0xC3, 0x8A, 0x05,
    0x82, 0xAE, 0x1E, 0x05, 0x0A, 0x05, 0x7A, 0xAE, 0x1E, 0x05, 0x75, 0x09, 0x48, 0x8D, 0x05, 0xD5, 0xAD, 0x1E, 0x05, 0xEB, 0xB8, 0x8A, 0x05, 0x0B,
};
constexpr BYTE kWundeBytes[96] = {
    0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x68, 0xC5, 0xF8, 0x29, 0x7C, 0x24, 0x50, 0xC5, 0xF8, 0x29, 0x74, 0x24, 0x40,
    0x48, 0x85, 0xC9, 0x0F, 0x84, 0x69, 0x01, 0x00, 0x00, 0xC5, 0xF8, 0x28, 0xF3, 0xC5, 0xF8, 0x28, 0xFA, 0x89, 0xD7, 0x48, 0x89, 0xCE, 0xE8, 0x3D,
    0x58, 0x3D, 0xFF, 0x84, 0xC0, 0x0F, 0x85, 0x4F, 0x01, 0x00, 0x00, 0x89, 0xF9, 0xE8, 0xCE, 0x21, 0x99, 0x03, 0x48, 0x85, 0xC0, 0x0F, 0x84, 0x3F,
    0x01, 0x00, 0x00, 0xF6, 0x40, 0x04, 0x02, 0x48, 0x89, 0xC7, 0x74, 0x10, 0x48, 0x89, 0xF1, 0xE8, 0x84, 0x83, 0x35, 0xFF, 0x84, 0xC0, 0x0F, 0x85,
};
using Lache = void (*)(const void*);
using Wunde = void (*)(void*, uint32_t, float, float, uint8_t, uint8_t, uint8_t);
Lache g_lacheEcht;
Wunde g_wundeEcht;
std::atomic<bool> g_blutAus{false};
std::atomic<int> g_lachen{0}, g_wunden{0};

// Beide laufen auf beliebigen Threads des Spiels: nur Zaehler
void lacheStatt(const void* daten) {
    if (!g_blutAus.load(std::memory_order_relaxed)) return g_lacheEcht(daten);
    g_lachen.fetch_add(1, std::memory_order_relaxed);
}
void wundeStatt(void* figur, uint32_t art, float a, float b, uint8_t c, uint8_t d, uint8_t e) {
    if (!g_blutAus.load(std::memory_order_relaxed)) return g_wundeEcht(figur, art, a, b, c, d, e);
    g_wunden.fetch_add(1, std::memory_order_relaxed);
}

template <size_t N> bool einhaengen(size_t ort, const BYTE (&bytes)[N], void* statt, void** echt) {
    size_t groesse = 0;
    BYTE ist[N] = {};
    BYTE* spiel = static_cast<BYTE*>(getGameImage(&groesse));
    BYTE* ziel = spiel && groesse > ort + N ? spiel + ort : nullptr;
    if (!ziel || !memRead(ziel, ist, N) || memcmp(ist, bytes, N)) return false;
    return hookInstall(g_modul, ziel, statt, echt, bytes, 64) > 0;
}

class Blut {
public:
    void start() {
        const bool a = einhaengen(kLache, kLacheBytes, reinterpret_cast<void*>(lacheStatt), reinterpret_cast<void**>(&g_lacheEcht));
        const bool b = einhaengen(kWunde, kWundeBytes, reinterpret_cast<void*>(wundeStatt), reinterpret_cast<void**>(&g_wundeEcht));
        char t[120];
        snprintf(t, sizeof(t), "GTA 6 family-friendly: Blutlachen %s, Wunden %s", a ? "abgefangen" : "nicht abfangbar", b ? "abgefangen" : "nicht abfangbar");
        logLine(t);
    }
    // Einmal je Suchlauf: merken, wer gestuerzt ist. Alle laufend zu saeubern waere teuer (14 ms am Stueck)
    void suchen(Ped ich, uint64_t jetzt) {
        g_blutAus.store(an(O_BLUT), std::memory_order_relaxed);
        if (!an(O_BLUT)) return;
        if (jetzt >= naechsterSpieler_) {
            naechsterSpieler_ = jetzt + 10000;
            PED::CLEAR_PED_BLOOD_DAMAGE(ich);
        }
        for (int i = 0; i < g_nahAnzahl; i++) {
            const Ped p = g_nah[i].ped;
            if (PED::IS_PED_RAGDOLL(p) || PED::IS_PED_DEAD_OR_DYING(p, TRUE)) merken(p, jetzt);
        }
        if (jetzt < naechsteZeile_) return;
        naechsteZeile_ = jetzt + 60000;
        const int l = g_lachen.exchange(0), w = g_wunden.exchange(0);
        if (!l && !w) return;
        char t[120];
        snprintf(t, sizeof(t), "GTA 6 family-friendly: Blut verhindert: %d Lachen, %d Wunden in der letzten Minute", l, w);
        logLine(t);
    }
    // Zur Sicherheit wird jeder Gestuerzte einmal nach 1 s und einmal nach 5 s gesaeubert, insgesamt hoechstens einer je 0,5 s
    void frame(uint64_t jetzt) {
        if (!an(O_BLUT) || jetzt < naechstesWischen_) return;
        for (auto& g : gestuerzt_) {
            if (!g.ped.valid() || g.gewischt > 1 || jetzt - g.seit < (g.gewischt ? 5000u : 1000u)) continue;
            g.gewischt++;
            naechstesWischen_ = jetzt + 500;
            if (!ENTITY::DOES_ENTITY_EXIST(g.ped)) {
                g.gewischt = 2;
                return;
            }
            PED::CLEAR_PED_BLOOD_DAMAGE(g.ped);
            // Nur rund um Gestuerzte, sonst verschwaenden ueberall auch Reifenspuren
            GRAPHICS::REMOVE_DECALS_IN_RANGE(ENTITY::GET_ENTITY_COORDS(g.ped, FALSE), 5.0f);
            return;
        }
    }

private:
    struct { Ped ped; uint64_t seit, zuletzt; int gewischt; } gestuerzt_[12] = {};
    uint64_t naechstesWischen_ = 0, naechsteZeile_ = 0, naechsterSpieler_ = 0;

    void merken(Ped p, uint64_t jetzt) {
        auto* alt = &gestuerzt_[0];
        for (auto& g : gestuerzt_) {
            if (g.ped == p) {
                if (jetzt - g.zuletzt > 10000) g.seit = jetzt, g.gewischt = 0;  // erneut gestuerzt
                g.zuletzt = jetzt;
                return;
            }
            if (g.zuletzt < alt->zuletzt) alt = &g;
        }
        *alt = {p, jetzt, jetzt, 0};
    }
} g_blut;

// ---- Handy ---------------------------------------------------------------------------------------------------------
// Das Spiel kennt "Taetigkeiten", die sich gegenseitig sperren. Seine Missionen halten damit Handyhinweise und eingehende
// Anrufe zurueck (story000 0x2D2D8, Stufe 2 = auch Laufendes beenden). Die Mod meldet eine eigene Taetigkeit an, die
// genau diese beiden sperrt. Damit entfaellt auch, dass die Figur von selbst zum Handy greift: Das tut sie nur bei einem
// Hinweis (gamemodes 0x2E8BD2) oder einem angenommenen Anruf (0x5F3AF). Selbst telefonieren und das Handy oeffnen sind
// eigene Taetigkeiten und bleiben frei.
constexpr uint64_t kSperrtAuch = 0xB08642659114809Dull, kBeginnen = 0xA2BD4F18E965537Bull, kBeenden = 0xEB6E2CA502645108ull;
constexpr uint32_t kEingehend = joaat("incomingcalls"), kHinweise = 2027569674u, kRuhe = 0x35469C18u;  // eigene Kennung, nicht aendern
static_assert(kEingehend == 1640085183u, "steht so in den Spielskripten von Build 1.0.2.1");
constexpr uint32_t kSpielmodi = 0x17CA1D94;  // Skriptprogramm mit der Hinweisverwaltung

// Dazu die Toene selbst, falls doch ein Hinweis durchkommt: alle Skriptklaenge laufen hier durch (Klangsatz, Name, Angaben).
// -1 = kein Klang, damit rechnen die Skripte.
constexpr size_t kKlang = 0x4C0E9C0;
constexpr BYTE kKlangBytes[77] = {
    0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x4C, 0x89, 0xC6, 0x89, 0xD7, 0x89, 0xCB, 0xE8, 0xED, 0xF9, 0xEC, 0xFC, 0x48, 0x89, 0x05, 0x0E, 0x53,
    0xEC, 0x05, 0x89, 0xD8, 0x48, 0x8D, 0x15, 0x8D, 0xED, 0xE3, 0x05, 0x48, 0x8D, 0x0D, 0xC6, 0xFD, 0xE3, 0x05, 0x48, 0x6B, 0xC0, 0x68, 0x4C, 0x8B,
    0x06, 0x48, 0x01, 0xC2, 0x83, 0xFB, 0x28, 0x48, 0x0F, 0x42, 0xCA, 0x49, 0x83, 0xC0, 0x08, 0x89, 0xFA, 0x48, 0x83, 0xC4, 0x20, 0x5B, 0x5F, 0x5E,
    0xE9, 0x13, 0x40, 0xC5, 0xFF};
using Klang = int (*)(uint32_t, uint32_t, void*);
Klang g_klangEcht;
std::atomic<bool> g_handyRuhe{false};
std::atomic<int> g_toene{0};
int klangStatt(uint32_t satz, uint32_t name, void* angaben) {
    // Hinweis, Hinweis mit Vibration, Anruf mit Vibration
    if (!g_handyRuhe.load(std::memory_order_relaxed) || (name != 391984250u && name != 2490736796u && name != 3053367365u)) return g_klangEcht(satz, name, angaben);
    g_toene.fetch_add(1, std::memory_order_relaxed);
    return -1;
}

class Handy {
public:
    void start() {
        logLine(einhaengen(kKlang, kKlangBytes, reinterpret_cast<void*>(klangStatt), reinterpret_cast<void**>(&g_klangEcht)) ? "GTA 6 family-friendly: Handytoene abgefangen"
                                                                                                                              : "GTA 6 family-friendly: Handytoene nicht abfangbar");
    }
    void frame(uint64_t jetzt) {
        g_handyRuhe.store(an(O_HANDY), std::memory_order_relaxed);
        if (an(O_HANDY) != aktiv_) naechste_ = 0;
        if (jetzt < naechste_) return;
        naechste_ = jetzt + 5000;
        if (!an(O_HANDY)) return zurueck();
        // Laeuft sie schon, kommt 0 zurueck und nichts passiert. Nach dem Laden kann das Spiel sie beendet haben.
        // Dann sind auch die Sperren weg: beenden, neu setzen, beginnen, in der Reihenfolge der Spielskripte.
        if (vh::invoke<int>(kBeginnen, kRuhe)) {
            vh::invoke<void>(kBeenden, kRuhe);
            vh::invoke<void>(kSperrtAuch, kRuhe, kHinweise, 2);
            vh::invoke<void>(kSperrtAuch, kRuhe, kEingehend, 2);
            vh::invoke<int>(kBeginnen, kRuhe);
            pruefungen_ = 0;
        }
        aktiv_ = true;
        if (pruefungen_ < 12) pruefen();
        if (const int n = g_toene.exchange(0)) {
            char t[100];
            snprintf(t, sizeof(t), "GTA 6 family-friendly: %d Handytoene verhindert", n);
            logLine(t);
        }
    }
    void zurueck() {
        g_handyRuhe.store(false);
        if (!aktiv_) return;
        vh::invoke<void>(kBeenden, kRuhe);
        aktiv_ = false;
    }

private:
    bool aktiv_ = false;
    uint64_t naechste_ = 0;
    int pruefungen_ = 0;

    // Die Hinweisverwaltung merkt sich selbst, dass sie gesperrt ist (Byte 0x3FC neben dem Namen der Taetigkeit). Nur fuers Protokoll.
    void pruefen() {
        uint32_t ids[128];
        int n = scriptList(ids, nullptr, 128);
        if (n > 128) n = 128;
        for (int i = 0; i < n; i++) {
            const BYTE* s = static_cast<const BYTE*>(scriptStatics(ids[i], kSpielmodi));
            uint32_t name = 0;
            BYTE gesperrt = 0;
            if (!s || !memRead(s + 0x3F4, &name, 4) || name != kHinweise || !memRead(s + 0x3FC, &gesperrt, 1) || !gesperrt) continue;
            pruefungen_ = 99;
            logLine("GTA 6 family-friendly: Handy-Ruhe aktiv, das Spiel haelt Hinweise und Anrufe zurueck");
            return;
        }
        if (++pruefungen_ == 12) logLine("GTA 6 family-friendly: Handy-Ruhe angemeldet, vom Spiel aber nicht bestaetigt");
    }
} g_handy;

// ---- Missionen -----------------------------------------------------------------------------------------------------
constexpr Hash kGespraech[] = {
    joaat("INPUT_INTERACT_LOCKON"), joaat("INPUT_INTERACT_LOCKON_TOGGLE"), joaat("INPUT_INTERACT_LOCKON_POS"), joaat("INPUT_INTERACT_LOCKON_NEG"),
    joaat("INPUT_INTERACT_LOCKON_ROB"), joaat("INPUT_INTERACT_LOCKON_Y"), joaat("INPUT_INTERACT_LOCKON_A"), joaat("INPUT_INTERACT_POS"),
    joaat("INPUT_INTERACT_NEG"), joaat("INPUT_TALK"),
};

// Eine Mission startet beim Betreten ihres Startbereichs oder durch Ansprechen. Ein bereits gestartetes Missionsskript
// laesst sich von aussen nicht sauber beenden. Darum haelt eine unsichtbare Sperre den Spieler vorher draussen: Wer sie
// beruehrt, steht wieder dort, wo er einen Augenblick zuvor war.
class Missionen {
public:
    void laden() {
        if (!g_ini[0]) return;
        for (int i = 0; i < kEigene; i++) {
            wchar_t name[16], t[96];
            schluessel(i, name);
            if (!GetPrivateProfileStringW(L"EigeneSperren", name, L"", t, 96, g_ini)) break;
            wchar_t* p = t;
            Vector3 o;
            o.x = wcstof(p, &p), o.y = wcstof(p, &p), o.z = wcstof(p, &p);
            eigene_[eigeneAnzahl_++] = o;
        }
    }
    void frame(Ped ich, uint64_t jetzt, bool szene) {
        if (g_mission) {
            if (an(O_MISSIONEN) && !gemeldet_) {
                gemeldet_ = true;
                gestartet(ich, jetzt);
            }
            neu_ = true, freiGewesen_ = false, freiSeit_ = 0;
            return;
        }
        gemeldet_ = false;
        // Mindestens 10 s freies Spiel am Stueck: Vorher ist nach dem Laden nicht sicher, ob schon eine Mission laeuft
        if (!freiSeit_ || (!freiGewesen_ && (szene || CAM::IS_SCREEN_FADED_OUT()))) freiSeit_ = jetzt;
        else if (jetzt - freiSeit_ > 10000) freiGewesen_ = true;
        if (an(O_GESPRAECHE) && !szene)
            for (Hash h : kGespraech) PAD::DISABLE_CONTROL_ACTION(0, h, TRUE);
        if (!an(O_MISSIONEN) || szene || CAM::IS_SCREEN_FADED_OUT()) {
            neu_ = true;
            return;
        }
        Entity wer = ich;
        const Vehicle f = PED::GET_VEHICLE_PED_IS_USING(ich, FALSE);
        if (f.valid()) {
            if (VEHICLE::GET_PED_IN_VEHICLE_SEAT(f, -1) != ich) {  // Mitfahrer: ein Taxi wird nicht zurueckgesetzt
                neu_ = true;
                return;
            }
            wer = f;
        }
        const Vector3 o = ENTITY::GET_ENTITY_COORDS(wer, FALSE);
        if (g_ortTaste.exchange(false)) ortTaste(o);
        if (nah(o) && (jetzt - gelesen_ > 300000 || !gelesen_ || (g_angebotAlt && jetzt - gelesen_ > pause_))) lesen(jetzt);

        bool frei = true;
        for (int i = 0; i < kAnzahl; i++) {
            const Start& s = kStarts[i];
            if (offen_[i] && !pruefen(o, {s.x, s.y, s.z}, drin_[i], frei)) {
                zurueck(wer, jetzt, s.titel);
                return;
            }
        }
        for (int i = 0; i < eigeneAnzahl_; i++) {
            if (!pruefen(o, eigene_[i], eigeneDrin_[i], frei)) {
                zurueck(wer, jetzt, nullptr);
                return;
            }
        }
        // Beim Ein- und Aussteigen sofort merken: Sonst kaeme durch, wer knapp vor der Sperre parkt und zu Fuss weitergeht
        if (neu_ || wer != sicherWer_ || (frei && jetzt - sicherSeit_ >= 250)) sicher_ = o, sicherSeit_ = jetzt, sicherWer_ = wer;
        neu_ = false;
    }

private:
    static constexpr int kAnzahl = sizeof(kStarts) / sizeof(kStarts[0]);
    bool offen_[kAnzahl] = {}, drin_[kAnzahl] = {};
    bool neu_ = true, gemeldet_ = false;  // neu_: es gibt noch keinen Platz zum Zuruecksetzen
    Vector3 sicher_;
    Entity sicherWer_;
    uint64_t sicherSeit_ = 0, gelesen_ = 0, naechsteMeldung_ = 0, pause_ = 5000;
    int fehler_ = 0, knotenAnzahl_ = 0;
    bool freiGewesen_ = false;
    uint64_t freiSeit_ = 0;
    uint32_t knoten_[5000] = {};

    static constexpr int kEigene = 64;
    Vector3 eigene_[kEigene];
    bool eigeneDrin_[kEigene] = {};
    int eigeneAnzahl_ = 0;

    // Eine Sperre pruefen. false: Der Spieler ist gerade von aussen hineingeraten.
    bool pruefen(const Vector3& o, const Vector3& s, bool& drin, bool& frei) const {
        const float r = static_cast<float>(g_abstand);
        const float d2 = (o.x - s.x) * (o.x - s.x) + (o.y - s.y) * (o.y - s.y), dz = o.z - s.z;
        const bool hoehe = dz > -15 && dz < 15;
        if (hoehe && d2 < (r + 3) * (r + 3)) frei = false;
        if (!hoehe || d2 >= r * r) {
            drin = false;
            return true;
        }
        if (neu_) drin = true;  // schon drin beim Laden oder Freischalten: nicht einsperren und nicht wegsetzen
        return drin;
    }

    static void schluessel(int i, wchar_t* out) {
        wcscpy(out, L"Ort00");
        out[3] = static_cast<wchar_t>(L'0' + i / 10), out[4] = static_cast<wchar_t>(L'0' + i % 10);
    }
    void speichern() const {
        if (!g_ini[0]) return;
        WritePrivateProfileStringW(L"EigeneSperren", nullptr, nullptr, g_ini);
        for (int i = 0; i < eigeneAnzahl_; i++) {
            char t[96];
            wchar_t name[16], w[96];
            snprintf(t, sizeof(t), "%.1f %.1f %.1f", eigene_[i].x, eigene_[i].y, eigene_[i].z);
            int n = 0;
            do w[n] = static_cast<wchar_t>(t[n]);
            while (t[n++]);
            schluessel(i, name);
            WritePrivateProfileStringW(L"EigeneSperren", name, w, g_ini);
        }
    }
    int eigeneNahe(const Vector3& o, float abstand) const {
        for (int i = 0; i < eigeneAnzahl_; i++) {
            const Vector3& s = eigene_[i];
            const float dz = o.z - s.z;
            if (dz > -15 && dz < 15 && (o.x - s.x) * (o.x - s.x) + (o.y - s.y) * (o.y - s.y) < abstand * abstand) return i;
        }
        return -1;
    }
    bool hinzufuegen(const Vector3& o) {
        if (eigeneAnzahl_ >= kEigene) return false;
        eigene_[eigeneAnzahl_] = o, eigeneDrin_[eigeneAnzahl_++] = true;  // drin: wirkt, sobald der Spieler weg war
        speichern();
        return true;
    }
    void ortTaste(const Vector3& o) {
        const int i = eigeneNahe(o, static_cast<float>(g_abstand) + 10);
        if (i >= 0) {
            eigene_[i] = eigene_[--eigeneAnzahl_], eigeneDrin_[i] = eigeneDrin_[eigeneAnzahl_];
            speichern();
            showNotification("Eigene Sperre entfernt");
        } else {
            showNotification(hinzufuegen(o) ? "Ort gesperrt. Er ist zu, sobald du ihn verlässt" : "Mehr als 64 eigene Sperren gehen nicht");
        }
    }
    bool angeboten(uint32_t knoten) const {
        for (int k = 0; k < knotenAnzahl_; k++)
            if (knoten_[k] == knoten) return true;
        return false;
    }
    // Eine Mission laeuft trotz Sperre. War eine im Angebot, deren Startort unbekannt ist und die nicht von selbst
    // startet, wird der Ort gemerkt: Nach dem Abbrechen ist er beim naechsten Mal gesperrt.
    void gestartet(Ped ich, uint64_t jetzt) {
        const bool ausSzene = g_szeneZuletzt && jetzt - g_szeneZuletzt < 60000;
        const Vector3 o = ausSzene ? g_ortVorSzene : ENTITY::GET_ENTITY_COORDS(ich, FALSE);
        lesen(jetzt);
        char t[260];
        snprintf(t, sizeof(t), "GTA 6 family-friendly: Mission laeuft trotz Sperre, Ort %.1f %.1f %.1f%s", o.x, o.y, o.z, ausSzene ? " (vor der Szene)" : "");
        logLine(t);
        bool unbekannt = false;
        for (const OhneOrt& m : kOhneOrt) {
            if (!angeboten(m.knoten)) continue;
            unbekannt = true;
            snprintf(t, sizeof(t), "GTA 6 family-friendly:   angeboten ohne bekannten Ort: %08X %s", static_cast<unsigned>(m.knoten), m.titel);
            logLine(t);
        }
        // freiGewesen_: Beim Laden mitten in einer Mission ist der Ort nicht der Startort
        if (an(O_LERNEN) && unbekannt && freiGewesen_ && eigeneNahe(o, static_cast<float>(g_abstand)) < 0 && hinzufuegen(o))
            showNotification("Mission läuft: bitte im Pausenmenü beenden. Der Startort ist ab jetzt gesperrt");
        else
            showNotification("Eine Mission läuft. Abbrechen: Pausenmenü, Mission beenden");
    }

    static bool nah(const Vector3& o) {
        for (const Start& s : kStarts)
            if ((o.x - s.x) * (o.x - s.x) + (o.y - s.y) * (o.y - s.y) < 200.f * 200.f) return true;
        return false;
    }
    // Welche Missionen gerade angeboten werden. Teuer (siehe oben), deshalb nur in der Naehe eines Startpunkts.
    void lesen(uint64_t jetzt) {
        gelesen_ = jetzt;
        int n = getFlowActiveNodes(knoten_, 5000);
        if (n < 0) {  // gerade nicht lesbar: Die alte Liste gilt weiter, bald neu versuchen, nach 20 Fehlern seltener
            g_angebotAlt = true, pause_ = ++fehler_ < 20 ? 400 : 10000;
            return;
        }
        fehler_ = 0, pause_ = 5000;
        g_angebotAlt = false;
        if (n > 5000) n = 5000;
        knotenAnzahl_ = n;
        for (int i = 0; i < kAnzahl; i++) {
            bool ja = false;
            for (int k = 0; k < n && !ja; k++) ja = knoten_[k] == kStarts[i].knoten;
            if (ja && !offen_[i]) drin_[i] = true;  // wird beim naechsten Bild ausserhalb wieder geloescht
            offen_[i] = ja;
        }
    }
    void zurueck(Entity wer, uint64_t jetzt, const char* titel) {
        Vector3 z = sicher_;
        const bool fuss = PED::IS_PED_IN_ANY_VEHICLE(PLAYER::PLAYER_PED_ID(), FALSE, FALSE, FALSE) == FALSE;
        if (fuss) z.z -= 1.0f;  // Figuren setzt das Spiel mit den Fuessen auf den Punkt, gemessen wird 1 m hoeher
        ENTITY::SET_ENTITY_VELOCITY(wer, Vector3{});
        ENTITY::SET_ENTITY_COORDS(wer, z, FALSE, FALSE, FALSE, FALSE, -1.0f);
        if (jetzt < naechsteMeldung_) return;
        naechsteMeldung_ = jetzt + 5000;
        char t[160];
        snprintf(t, sizeof(t), titel ? "Mission gesperrt: %s" : "Eigene Sperre (Bild auf entfernt sie)%s", titel ? titel : "");
        showNotification(t);
    }
} g_missionen;

// ---- Besetzte Fahrzeuge --------------------------------------------------------------------------------------------
// SET_VEHICLE_DOORS_LOCKED_FOR_ALL_PLAYERS waere naheliegend, ist in Build 1.0.2.1 aber leer. Darum drei Stufen:
// Tuerschloss, Einsteigen-Taste gesperrt, und Abbruch, falls doch jemand herausgezogen wird.
class Besetzt {
public:
    void suchen(Ped ich, uint64_t jetzt) {
        if (!an(O_FAHRZEUGE)) {
            alleOeffnen();
            sperren_ = false;
            return;
        }
        const Vehicle meins = PED::GET_VEHICLE_PED_IS_USING(ich, FALSE);
        if (meins.valid()) eigenes_ = meins;
        for (int i = 0; i < g_nahAnzahl; i++) {
            if (!g_nah[i].imFahrzeug || ENTITY::IS_ENTITY_A_MISSION_ENTITY(g_nah[i].ped)) continue;  // Taxifahrer, Begleiter
            const Vehicle f = PED::GET_VEHICLE_PED_IS_USING(g_nah[i].ped, FALSE);
            if (f.valid() && f != eigenes_) merken(f, jetzt);
        }
        for (auto& e : liste_) {
            // Auch wer nur kurz aussteigt oder fluechtet, verliert sein Fahrzeug nicht: noch 60 s gesperrt
            if (e.fahrzeug.valid() && jetzt - e.zuletzt > 60000) oeffnen(e);
        }
        naechstes(ich);
    }
    void frame(Ped ich, uint64_t jetzt) {
        if (!an(O_FAHRZEUGE)) return;
        if (sperren_) PAD::DISABLE_CONTROL_ACTION(0, joaat("INPUT_ENTER"), TRUE);
        if (jetzt >= naechsterAbbruch_ && PED::IS_PED_JACKING(ich)) {
            naechsterAbbruch_ = jetzt + 500;
            TASK::CLEAR_PED_TASKS_IMMEDIATELY(ich, FALSE, FALSE);
            showNotification("Besetzte Fahrzeuge sind gesperrt");
        }
    }
    void alleOeffnen() {
        for (auto& e : liste_)
            if (e.fahrzeug.valid()) oeffnen(e);
    }
    bool gesperrt(const Vehicle& f) const {
        for (auto& e : liste_)
            if (e.fahrzeug == f) return true;
        return false;
    }

private:
    struct Eintrag {
        Vehicle fahrzeug;
        uint64_t zuletzt = 0;
        int schloss = 0;
    };
    Eintrag liste_[256];
    Vehicle eigenes_;
    bool sperren_ = false;
    uint64_t naechsterAbbruch_ = 0;

    void merken(const Vehicle& f, uint64_t jetzt) {
        Eintrag *leer = nullptr, *alt = &liste_[0];
        for (auto& e : liste_) {
            if (e.fahrzeug == f) {
                e.zuletzt = jetzt;
                return;
            }
            if (!leer && !e.fahrzeug.valid()) leer = &e;
            if (e.zuletzt < alt->zuletzt) alt = &e;
        }
        if (!leer) oeffnen(*alt), leer = alt;
        leer->fahrzeug = f, leer->zuletzt = jetzt, leer->schloss = VEHICLE::GET_VEHICLE_DOOR_LOCK_STATUS(f);
        VEHICLE::SET_VEHICLE_DOORS_LOCKED(f, 2);
    }
    static void oeffnen(Eintrag& e) {
        if (ENTITY::DOES_ENTITY_EXIST(e.fahrzeug)) VEHICLE::SET_VEHICLE_DOORS_LOCKED(e.fahrzeug, e.schloss);
        e = Eintrag{};
    }
    // Einsteigen sperren, wenn das naechstgelegene Fahrzeug ein gesperrtes ist
    void naechstes(Ped ich) {
        sperren_ = false;
        if (PED::IS_PED_IN_ANY_VEHICLE(ich, FALSE, FALSE, FALSE)) return;
        const Vector3 o = ENTITY::GET_ENTITY_COORDS(ich, FALSE);
        float best = 12.f * 12.f;
        for (int i = 0; i < g_autoAnzahl; i++) {
            if (!ENTITY::DOES_ENTITY_EXIST(g_autos[i])) continue;
            const Vector3 p = ENTITY::GET_ENTITY_COORDS(g_autos[i], FALSE);
            const float d = (p.x - o.x) * (p.x - o.x) + (p.y - o.y) * (p.y - o.y) + (p.z - o.z) * (p.z - o.z);
            if (d < best) best = d, sperren_ = gesperrt(g_autos[i]);
        }
    }
} g_besetzt;

// ---- Verschlossene Fahrzeuge aufschliessen -------------------------------------------------------------------------
// Dieselben Schritte wie die spieleigene Routine fuer ein aufgeschlossenes Fahrzeug (game+0x36F60C0): Schloss auf 1
// (offen), Alarm aus, beide Merker "muss kurzgeschlossen werden" weg. Die zwei Natives dafuer haben noch keinen Namen.
class Aufschliessen {
public:
    void suchen(Ped ich, uint64_t jetzt) {
        if (!an(O_AUFSCHLIESSEN)) return;
        const Vehicle meins = PED::GET_VEHICLE_PED_IS_USING(ich, FALSE);
        if (PED::IS_PED_IN_ANY_VEHICLE(ich, FALSE, FALSE, FALSE)) {
            motor(ich, meins, jetzt);
            return;
        }
        seit_ = 0;
        const Vector3 o = ENTITY::GET_ENTITY_COORDS(ich, FALSE);
        for (int i = 0; i < g_autoAnzahl; i++) {
            const Vehicle f = g_autos[i];
            if (!ENTITY::DOES_ENTITY_EXIST(f)) continue;
            const Vector3 p = ENTITY::GET_ENTITY_COORDS(f, FALSE);
            if ((p.x - o.x) * (p.x - o.x) + (p.y - o.y) * (p.y - o.y) + (p.z - o.z) * (p.z - o.z) > 30.f * 30.f) continue;
            const int s = VEHICLE::GET_VEHICLE_DOOR_LOCK_STATUS(f);
            if (!verschlossen(s) || g_besetzt.gesperrt(f)) continue;
            // Von Skripten verschlossene (Ausstellungsstuecke, Missionen) nur, wenn sie zum Aufbrechen gedacht sind
            if (!aufbrechbar(s) && ENTITY::IS_ENTITY_A_MISSION_ENTITY(f)) continue;
            if (VEHICLE::GET_PED_IN_VEHICLE_SEAT(f, -1).valid() || VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(f) > 0) continue;
            VEHICLE::SET_VEHICLE_ALARM(f, FALSE);
            VEHICLE::SET_VEHICLE_DOORS_LOCKED(f, 1);
            VEHICLE::_0xEF7185CF3B34C7C6(f, FALSE);
            VEHICLE::_0xE0EF4FFB6A7C23C7(f, FALSE);
            offen_[naechster_++ % kOffen] = f;
            if (gemeldet_ < 20) {
                gemeldet_++;
                char t[80];
                snprintf(t, sizeof(t), "GTA 6 family-friendly: Fahrzeug aufgeschlossen (Schloss war %d)", s);
                logLine(t);
            }
        }
    }

private:
    static constexpr int kOffen = 64;
    Vehicle offen_[kOffen];
    unsigned naechster_ = 0;
    int gemeldet_ = 0;
    uint64_t seit_ = 0;
    bool gestartet_ = false;

    // Werte wie in GTA V: 0 und 1 offen, 4 Spieler eingeschlossen, 6 Tueren zu, 9 und 10 vom Skript bewusst gesperrt
    static bool verschlossen(int s) { return s > 1 && s != 4 && s != 6 && s != 9 && s != 10; }
    static bool aufbrechbar(int s) { return s == 5 || s == 7 || s == 20; }
    // Schluessellose Autos brauchen sonst den Key Cloner: Motor einmal anlassen, wenn der Spieler am Steuer sitzt
    void motor(Ped ich, const Vehicle& f, uint64_t jetzt) {
        if (!f.valid() || VEHICLE::GET_PED_IN_VEHICLE_SEAT(f, -1) != ich) {
            seit_ = 0;
            return;
        }
        if (!seit_) seit_ = jetzt, gestartet_ = false;
        if (gestartet_ || jetzt - seit_ < 1000) return;
        gestartet_ = true;
        for (auto& e : offen_) {
            if (e != f) continue;
            VEHICLE::SET_VEHICLE_ENGINE_ON(f, TRUE, TRUE, FALSE);
            e = Vehicle{};
        }
    }
} g_aufschliessen;

// ---- Keine Angriffe ------------------------------------------------------------------------------------------------
class Friedlich {
public:
    void suchen(Ped ich, uint64_t jetzt) {
        for (auto& e : ruhig_)
            if (e.ped.valid() && jetzt >= e.bis) freigeben(e);
        if (!an(O_FRIEDLICH)) {
            if (aktiv_) zurueck();
            return;
        }
        if (!aktiv_ || ich != wer_ || jetzt >= naechstes_) {
            naechstes_ = jetzt + 5000;
            if (aktiv_ && ich != wer_ && ENTITY::DOES_ENTITY_EXIST(wer_)) spieler(wer_, FALSE);
            aktiv_ = true, wer_ = ich;
            spieler(ich, TRUE);
            PED::SET_AI_MELEE_WEAPON_DAMAGE_MODIFIER(0.0f);  // falls doch ein Schlag trifft, bevor der Kampf beendet ist
        }
        for (int i = 0; i < g_nahAnzahl; i++) {
            const Ped p = g_nah[i].ped;
            if (!PED::IS_PED_IN_COMBAT(p, Entity{}) && !PED::IS_PED_IN_MELEE_COMBAT(p)) continue;
            if (PED::IS_PED_DEAD_OR_DYING(p, TRUE)) continue;
            beruhigen(p, g_nah[i].imFahrzeug, jetzt);
        }
    }
    void frame(Ped ich, uint64_t jetzt) {
        // Ein Schubser dauert keine halbe Sekunde, die Suche oben kaeme zu spaet. Darum in jedem Bild ein Blick auf die Figuren
        // direkt nebenan: Wer zum Handgemenge ansetzt, hoert im selben Bild wieder auf, bevor er trifft.
        if (an(O_SCHUBSEN))
            for (int i = 0; i < g_dichtAnzahl; i++) {
                const Ped p = g_dicht[i];
                if (PED::IS_PED_RUNNING_MELEE_TASK(p) && !PED::IS_PED_DEAD_OR_DYING(p, TRUE)) beruhigen(p, false, jetzt, true);
            }
        if (!an(O_FRIEDLICH)) return;
        static constexpr Hash kSchlaege[] = {
            joaat("INPUT_MELEE_ATTACK"), joaat("INPUT_MELEE_ATTACK_LIGHT"), joaat("INPUT_MELEE_ATTACK_HEAVY"), joaat("INPUT_MELEE_FIRE"),
            joaat("INPUT_MELEE_COUNTER"), joaat("INPUT_MELEE_GRAPPLE"), joaat("INPUT_MELEE_GRAPPLE_ATTACK"),
            joaat("INPUT_MELEE_GRAPPLE_ATTACK_LIGHT"), joaat("INPUT_MELEE_GRAPPLE_ATTACK_HEAVY"), joaat("INPUT_SHOVE"),
        };
        for (Hash h : kSchlaege) PAD::DISABLE_CONTROL_ACTION(0, h, TRUE);
        if (PED::IS_PED_IN_MELEE_COMBAT(ich)) PAD::DISABLE_CONTROL_ACTION(0, joaat("INPUT_ATTACK"), TRUE);
    }
    void zurueck() {
        for (auto& e : ruhig_)
            if (e.ped.valid()) freigeben(e);
        if (!aktiv_) return;
        aktiv_ = false;
        if (ENTITY::DOES_ENTITY_EXIST(wer_)) spieler(wer_, FALSE);
        PED::RESET_AI_MELEE_WEAPON_DAMAGE_MODIFIER();
    }

private:
    struct Eintrag {
        Ped ped;
        uint64_t bis = 0, hart = 0;
    };
    Eintrag ruhig_[128];
    Ped wer_;
    bool aktiv_ = false;
    uint64_t naechstes_ = 0;
    int gemeldet_ = 0, geschubst_ = 0;

    static void spieler(Ped p, BOOL ja) {
        PLAYER::SET_EVERYONE_IGNORE_PLAYER(p, ja);
        PLAYER::SET_DISABLE_AMBIENT_MELEE_MOVE(p, ja);
    }
    static void freigeben(Eintrag& e) {
        if (ENTITY::DOES_ENTITY_EXIST(e.ped)) PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(e.ped, FALSE);
        e = Eintrag{};
    }
    // Erst sanft, beim naechsten Durchgang (0,2 s spaeter) hart: Die Figur laesst ab und geht wieder ihrer Wege. 30 s lang
    // reagiert sie auf nichts, sonst finge sie gleich wieder an.
    void beruhigen(Ped p, bool imFahrzeug, uint64_t jetzt, bool sofort = false) {
        Eintrag *e = nullptr, *alt = &ruhig_[0];
        for (auto& x : ruhig_) {
            if (x.ped == p) {
                e = &x;
                break;
            }
            if (!x.ped.valid()) alt = &x;
            else if (alt->ped.valid() && x.bis < alt->bis) alt = &x;
        }
        if (e && sofort && jetzt < e->hart) return;
        const bool neu = !e;
        if (neu) {
            if (alt->ped.valid()) freigeben(*alt);
            e = alt, e->ped = p;
        }
        e->bis = jetzt + 30000;
        PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(p, TRUE);
        WEAPON::SET_CURRENT_PED_WEAPON(p, kFaust, TRUE, 0, FALSE, FALSE, 0);
        // Hart beendet wuerde das Spiel Insassen aus dem Fahrzeug setzen
        if (sofort) {
            e->hart = jetzt + 200;
            TASK::CLEAR_PED_TASKS_IMMEDIATELY(p, FALSE, FALSE);
            if (neu && geschubst_ < 20) geschubst_++, logLine("GTA 6 family-friendly: Schubser oder Handgemenge neben dir beendet");
            return;
        }
        if (neu || imFahrzeug) TASK::CLEAR_PED_TASKS(p, TRUE, FALSE);
        else TASK::CLEAR_PED_TASKS_IMMEDIATELY(p, FALSE, FALSE);
        if (neu && gemeldet_ < 20) {
            gemeldet_++;
            logLine(imFahrzeug ? "GTA 6 family-friendly: Angreifer im Fahrzeug beruhigt" : "GTA 6 family-friendly: Angreifer beruhigt");
        }
    }
} g_friedlich;

// ---- Keine Explosionen ---------------------------------------------------------------------------------------------
// Jede Explosion des Spiels (Fahrzeuge, Zapfsaeulen, Gasflaschen, Geschosse, Skripte) laeuft durch diese eine Funktion:
// uint64 (const Daten*, void*, bool). Die Art steht vorn in den Daten. 0 heisst "keine entstanden", das kennt der Rest.
constexpr size_t kExplosion = 0x2518FE0;
constexpr BYTE kExplosionBytes[96] = {
    0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0x48, 0x02, 0x00, 0x00, 0xC5, 0x78, 0x29, 0x94, 0x24,
    0x30, 0x02, 0x00, 0x00, 0xC5, 0x78, 0x29, 0x8C, 0x24, 0x20, 0x02, 0x00, 0x00, 0xC5, 0x78, 0x29, 0x84, 0x24, 0x10, 0x02, 0x00, 0x00, 0xC5, 0xF8,
    0x29, 0xBC, 0x24, 0x00, 0x02, 0x00, 0x00, 0xC5, 0xF8, 0x29, 0xB4, 0x24, 0xF0, 0x01, 0x00, 0x00, 0x48, 0x89, 0xCF, 0x48, 0x8D, 0x0D, 0x8E, 0xC4,
    0x12, 0x05, 0x45, 0x89, 0xC7, 0x49, 0x89, 0xD5, 0xE8, 0xAB, 0x46, 0xBE, 0xFD, 0x48, 0x8B, 0x4F, 0x20, 0x48, 0x85, 0xC9, 0x74, 0x0F, 0x48, 0x8B,
};
using Explosion = uint64_t (*)(const int*, void*, uint8_t);
Explosion g_explosionEcht;
std::atomic<bool> g_explosionenAus{false};
std::atomic<int> g_explosionenZahl{0}, g_explosionArt{-1};

// Laeuft auf beliebigen Threads des Spiels: nur Zaehler
uint64_t explosionStatt(const int* daten, void* a, uint8_t b) {
    if (!g_explosionenAus.load(std::memory_order_relaxed)) return g_explosionEcht(daten, a, b);
    g_explosionArt.store(*daten, std::memory_order_relaxed);
    g_explosionenZahl.fetch_add(1, std::memory_order_relaxed);
    return 0;
}

class Explosionen {
public:
    void start() {
        size_t groesse = 0;
        BYTE ist[sizeof(kExplosionBytes)] = {};
        BYTE* spiel = static_cast<BYTE*>(getGameImage(&groesse));
        BYTE* ziel = spiel && groesse > kExplosion + sizeof(ist) ? spiel + kExplosion : nullptr;
        const bool passt = ziel && memRead(ziel, ist, sizeof(ist)) && !memcmp(ist, kExplosionBytes, sizeof(ist));
        const int id = passt ? hookInstall(g_modul, reinterpret_cast<void*>(ziel), reinterpret_cast<void*>(explosionStatt),
                                           reinterpret_cast<void**>(&g_explosionEcht), kExplosionBytes, 64) : 0;
        logLine(id > 0 ? "GTA 6 family-friendly: Explosionen abgefangen" : "GTA 6 family-friendly: Explosionen liessen sich nicht abfangen, nur Fahrzeuge sind geschuetzt");
    }
    void suchen(uint64_t jetzt) {
        g_explosionenAus.store(an(O_EXPLOSIONEN), std::memory_order_relaxed);
        const int zahl = g_explosionenZahl.load(std::memory_order_relaxed);
        if (zahl != gemeldet_ && zeilen_ < 30) {
            char t[100];
            snprintf(t, sizeof(t), "GTA 6 family-friendly: Explosion verhindert, Art %d (bisher %d)", g_explosionArt.load(std::memory_order_relaxed), zahl);
            logLine(t);
            zeilen_++;
        }
        gemeldet_ = zahl;
        if (!an(O_EXPLOSIONEN) || jetzt < naechstes_) return;
        naechstes_ = jetzt + 1000;
        // Damit Fahrzeuge gar nicht erst so weit kommen: Tank und Motor fangen kein Feuer
        for (int i = 0; i < g_autoAnzahl; i++) {
            if (!ENTITY::DOES_ENTITY_EXIST(g_autos[i])) continue;
            VEHICLE::SET_DISABLE_VEHICLE_PETROL_TANK_DAMAGE(g_autos[i], TRUE);
            VEHICLE::SET_DISABLE_VEHICLE_PETROL_TANK_FIRES(g_autos[i], TRUE);
            VEHICLE::SET_DISABLE_VEHICLE_ENGINE_FIRES(g_autos[i], TRUE);
        }
    }

private:
    int gemeldet_ = 0, zeilen_ = 0;
    uint64_t naechstes_ = 0;
} g_explosionen;

// ---- Keine Waffen in der Welt --------------------------------------------------------------------------------------
// Zwei Stellen, durch die Figuren ihre Waffen bekommen. Beide duerfen von sich aus "nichts" ergeben, genau das tun sie bei
// Waffen jetzt immer:
//   Ausstattung (Posten, Figur, Grund, Eintrag, Auftrag, ...): ein Posten der Grundausstattung, die jede Figur beim Entstehen hat
//   Vergabe (Figur*, Anfrage*, Ergebnis*): die Pruefung, bevor ein Skript einer Figur etwas gibt; Schluessel bei +0x10
constexpr size_t kAusstattung = 0x1011FB0, kVergabe = 0x192DA80, kPostenSchluessel = 0x2EBD830;
constexpr BYTE kAusstattungBytes[64] = {
    0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0xC8, 0x01, 0x00, 0x00, 0xB8, 0x00, 0x00, 0x38, 0x00,
    0x23, 0x82, 0xE8, 0x00, 0x00, 0x00, 0x49, 0x89, 0xD6, 0x49, 0x89, 0xCC, 0x4C, 0x89, 0x4C, 0x24, 0x20, 0x3D, 0x00, 0x00, 0x18, 0x00, 0x75, 0x0C,
    0x41, 0xF6, 0x44, 0x24, 0x28, 0x10, 0x0F, 0x85, 0xCC, 0x05, 0x00, 0x00, 0x41, 0x8B, 0x8E, 0x9C,
};
constexpr BYTE kVergabeBytes[64] = {
    0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0x28, 0x02, 0x00, 0x00, 0x48, 0x89, 0xD7, 0x48, 0x8B,
    0x01, 0x48, 0x8B, 0x51, 0x08, 0x48, 0x89, 0x44, 0x24, 0x50, 0x48, 0x89, 0x54, 0x24, 0x58, 0x48, 0x85, 0xC0, 0x0F, 0x84, 0x8B, 0x02, 0x00, 0x00,
    0x49, 0x89, 0xCD, 0x48, 0x8D, 0x4C, 0x24, 0x50, 0x4C, 0x89, 0xC6, 0xE8, 0x80, 0x08, 0x94, 0x03,
};
constexpr BYTE kPostenSchluesselBytes[32] = {
    0x56, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x89, 0xD6, 0xE8, 0x63, 0xBF, 0x7A, 0xFE, 0x48, 0x85, 0xC0, 0x74, 0x05, 0x8B, 0x40, 0x20, 0xEB, 0x02, 0x31,
    0xC0, 0x89, 0x06, 0x48, 0x83, 0xC4, 0x20, 0x5E,
};
using Ausstattung = void (*)(void*, void*, void*, void*, void*, uint8_t, uint32_t);
using Vergabe = uint8_t (*)(void*, const BYTE*, void*);
using PostenSchluessel = void (*)(void*, uint32_t*);
Ausstattung g_ausstattungEcht;
Vergabe g_vergabeEcht;
PostenSchluessel g_postenSchluessel;
std::atomic<bool> g_ohneWaffen{false};
std::atomic<int> g_weggelassen{0};

// Beide laufen auf beliebigen Threads des Spiels
void ausstattungStatt(void* posten, void* figur, void* grund, void* eintrag, void* auftrag, uint8_t b, uint32_t c) {
    if (g_ohneWaffen.load(std::memory_order_relaxed)) {
        uint32_t k = 0;
        g_postenSchluessel(posten, &k);
        if (verboten(k)) {
            g_weggelassen.fetch_add(1, std::memory_order_relaxed);
            return;
        }
    }
    g_ausstattungEcht(posten, figur, grund, eintrag, auftrag, b, c);
}
uint8_t vergabeStatt(void* figur, const BYTE* anfrage, void* ergebnis) {
    if (g_ohneWaffen.load(std::memory_order_relaxed)) {
        uint32_t k;
        memcpy(&k, anfrage + 0x10, 4);
        if (verboten(k)) {
            g_weggelassen.fetch_add(1, std::memory_order_relaxed);
            return 0;
        }
    }
    return g_vergabeEcht(figur, anfrage, ergebnis);
}

class Weltwaffen {
public:
    void start() {
        size_t groesse = 0;
        BYTE ist[sizeof(kPostenSchluesselBytes)] = {};
        BYTE* bild = static_cast<BYTE*>(getGameImage(&groesse));
        if (bild && groesse > kPostenSchluessel + sizeof(ist) && memRead(bild + kPostenSchluessel, ist, sizeof(ist)) && !memcmp(ist, kPostenSchluesselBytes, sizeof(ist))) {
            g_postenSchluessel = reinterpret_cast<PostenSchluessel>(reinterpret_cast<void*>(bild + kPostenSchluessel));
            ausstattung_ = einhaengen(kAusstattung, kAusstattungBytes, reinterpret_cast<void*>(ausstattungStatt), reinterpret_cast<void**>(&g_ausstattungEcht));
        }
        const bool vergabe = einhaengen(kVergabe, kVergabeBytes, reinterpret_cast<void*>(vergabeStatt), reinterpret_cast<void**>(&g_vergabeEcht));
        logLine(ausstattung_ && vergabe ? "GTA 6 family-friendly: Waffenausgabe an Figuren abgefangen"
                : ausstattung_ || vergabe ? "GTA 6 family-friendly: Waffenausgabe an Figuren nur teilweise abfangbar, der Rest wird entwaffnet"
                                          : "GTA 6 family-friendly: Waffenausgabe an Figuren nicht abfangbar, sie werden entwaffnet");
    }
    void suchen(Ped ich, uint64_t jetzt) {
        if (!an(O_WELTWAFFEN)) {
            zurueck();
            return;
        }
        aktiv_ = true;
        g_ohneWaffen.store(true, std::memory_order_relaxed);
        figuren();
        gegenstaende(ich, jetzt);
        laden(jetzt);
        if (jetzt < naechsteZahl_) return;
        naechsteZahl_ = jetzt + 300000;
        if (const int n = g_weggelassen.exchange(0)) {
            char t[120];
            snprintf(t, sizeof(t), "GTA 6 family-friendly: %d Waffen gar nicht erst an Figuren ausgegeben", n);
            logLine(t);
        }
    }
    void zurueck() {
        g_ohneWaffen.store(false);
        if (!aktiv_) return;
        aktiv_ = false;
        for (auto& e : versteckt_)
            if (e.valid()) {
                if (ENTITY::DOES_ENTITY_EXIST(e)) ENTITY::SET_ENTITY_VISIBLE(e, TRUE);
                e = Entity{};
            }
        for (int i = 0; i < warenAnzahl_; i++) shopItemAdd(kTheke, waren_[i][0], waren_[i][1]);
        warenAnzahl_ = 0, ladenFertig_ = false;
    }

private:
    static constexpr uint32_t kTheke = 0x15812A9B;  // die Theke der Waffenlaeden
    static constexpr int kObjekte = 6000, kVersteckt = 256, kWaren = 512;
    Entity objekte_[kObjekte], versteckt_[kVersteckt];
    int objektAnzahl_ = 0, objektNr_ = 0, figurNr_ = 0, warenAnzahl_ = 0, zeilen_ = 0;
    unsigned verstecktNr_ = 0;
    uint32_t waren_[kWaren][2];
    bool aktiv_ = false, ladenFertig_ = false, ausstattung_ = false;
    uint64_t naechsteObjekte_ = 0, naechsterLaden_ = 0, naechsteZahl_ = 0;
    struct { Ped ped; int n; } versuche_[32];

    void protokoll(const char* was, Hash k) {
        if (zeilen_ >= 40) return;
        zeilen_++;
        char t[100];
        snprintf(t, sizeof(t), "GTA 6 family-friendly: %s 0x%08X", was, static_cast<unsigned>(k));
        logLine(t);
    }
    // Haende, Holster und Ruecken, reihum. Bekommen Figuren gar keine Waffen mehr, reichen 2 je Bild fuer den Rest.
    void figuren() {
        static constexpr int kStellen[] = {0, 1, 2, 3, 9, 10};
        const int jeBild = ausstattung_ ? 2 : 5;
        for (int z = 0; z < jeBild && z < g_nahAnzahl; z++) {
            if (++figurNr_ >= g_nahAnzahl) figurNr_ = 0;
            const Ped p = g_nah[figurNr_].ped;
            for (int stelle : kStellen) {
                uint64_t h[2] = {}, guid[8] = {};
                WEAPON::GET_CURRENT_PED_WEAPON(p, reinterpret_cast<Any>(h), stelle, FALSE);
                const Hash k = static_cast<Hash>(h[0]);
                if (!k || !g_waffen.istWaffe(k)) continue;
                // GET_PED_WEAPON_GUID_AT_ATTACH_POINT: Im SDK steht der Zeiger als int, das schnitte ihn ab
                if (!vh::invoke<BOOL>(0xA71ADD9A96D61DDEull, p, reinterpret_cast<Any>(guid), stelle, FALSE)) continue;
                auto& v = versuche_[(p.a ^ p.a >> 5 ^ p.b) & 31];
                if (!(v.ped == p)) v.ped = p, v.n = 0;
                if (++v.n > 10) {  // laesst sich nicht wegnehmen: wenigstens unsichtbar
                    const Entity o = WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX(p, stelle);
                    if (o.valid()) verstecken(o);
                    continue;
                }
                WEAPON::_REMOVE_WEAPON_FROM_PED_BY_GUID(p, reinterpret_cast<Any>(guid), joaat("Default"));
                if (v.n == 1) protokoll("Figur entwaffnet:", k);
            }
        }
    }
    void verstecken(const Entity& o) {
        for (auto& e : versteckt_)
            if (e == o) return;
        ENTITY::SET_ENTITY_VISIBLE(o, FALSE);
        versteckt_[verstecktNr_++ % kVersteckt] = o;
    }
    // Lose Waffen (am Boden, auf Tischen, in Verstecken) werden unsichtbar und lassen sich nicht aufsammeln. Geloescht werden
    // sie nicht: Spielskripte koennten sie noch verwalten. Reihum, damit nichts ruckelt.
    void gegenstaende(Ped ich, uint64_t jetzt) {
        if (objektNr_ >= objektAnzahl_) {
            if (jetzt < naechsteObjekte_) return;
            // Der Vorrat fasst 27500 Objekte. Je laenger das Aufzaehlen dauert, desto seltener: hoechstens 0,03 % der Zeit
            const double t0 = ms();
            objektAnzahl_ = worldGetAll(VH_WORLD_OBJECTS, objekte_, kObjekte);
            const double pause = (ms() - t0) * 4000;
            naechsteObjekte_ = jetzt + (pause < 10000 ? 10000 : pause > 30000 ? 30000 : static_cast<uint64_t>(pause)), objektNr_ = 0;
            if (objektAnzahl_ > kObjekte) objektAnzahl_ = kObjekte;
        }
        const Vector3 hier = ENTITY::GET_ENTITY_COORDS(ich, FALSE);
        for (int z = 0; z < 100 && objektNr_ < objektAnzahl_; z++) {
            const Entity o = objekte_[objektNr_++];
            if (!ENTITY::DOES_ENTITY_EXIST(o)) continue;
            const Hash k = _UNNAMED::_0x635344FA7BEFA8BF(o);  // Waffenart eines Objekts, 0 bei allem anderen
            if (!k || !g_waffen.istWaffe(k)) continue;
            const Vector3 p = ENTITY::GET_ENTITY_COORDS(o, FALSE);
            if ((p.x - hier.x) * (p.x - hier.x) + (p.y - hier.y) * (p.y - hier.y) > 100.f * 100.f) continue;
            const Entity traeger = ENTITY::GET_ENTITY_ATTACHED_TO(o);
            if (traeger.valid() && ENTITY::IS_ENTITY_A_PED(traeger)) continue;  // darum kuemmert sich figuren()
            bool neu = true;
            for (auto& e : versteckt_) neu = neu && !(e == o);
            if (!neu) continue;
            verstecken(o);
            OBJECT::BLOCK_PICKUP_FROM_PLAYER_COLLECTION(o, TRUE);
            protokoll("Herumliegende Waffe versteckt:", k);
        }
    }
    void laden(uint64_t jetzt) {
        if (ladenFertig_ || jetzt < naechsterLaden_) return;
        naechsterLaden_ = jetzt + 5000;
        static uint32_t liste[2048];
        int n = shopItems(kTheke, liste, 1024);
        if (n <= 0) return;  // Katalog noch nicht geladen
        if (n > 1024) n = 1024;
        for (int i = 0; i < n && warenAnzahl_ < kWaren; i++) {
            if (!g_waffen.istWaffe(liste[i * 2])) continue;
            if (!shopItemRemove(kTheke, liste[i * 2], liste[i * 2 + 1])) continue;
            waren_[warenAnzahl_][0] = liste[i * 2], waren_[warenAnzahl_++][1] = liste[i * 2 + 1];
        }
        ladenFertig_ = true;
        char t[100];
        snprintf(t, sizeof(t), "GTA 6 family-friendly: %d von %d Artikeln aus den Waffenlaeden genommen", warenAnzahl_, n);
        logLine(t);
    }
} g_weltwaffen;

// ---- Uebergriffe auf Figuren nicht anbieten ------------------------------------------------------------------------
// Jede Aktion, die das Spiel mit Taste und Beschriftung anbietet, hat eine Kennung (playeractions.zmt) und zwei Schalter: 1 blendet
// sie aus, 0 macht sie unbenutzbar. Die Spielskripte schalten so in Missionen Aktionen ab.
constexpr Hash kAktionen[] = {
    0x966204C2, 0xD3397B24,  // Greifen
    0x285C3051, 0xFDEBC079,  // Schubsen
    0x098747D9, 0x1E649769,  // Angreifen, Hinrichten
    0xB60931BC, 0x65F8B695,  // Ausrauben, Laden ausrauben
    0xAC0EA196, 0xD36C97A9,  // Fesseln, Nach Waffe greifen
    0x021BBFDF, 0x10FD3C9F,  // Langwaffen nehmen, Befestigte Waffe abfeuern
};

class Aktionen {
public:
    // Je Bild hoechstens eine Kennung, alle 5 s von vorn: Nach dem Laden stehen die Schalter wieder auf Anfang
    void frame(uint64_t jetzt) {
        if (!an(O_GREIFEN)) {
            zurueck();
            return;
        }
        if (nr_ >= kAnzahl) {
            if (jetzt < naechste_) return;
            nr_ = 0;
        }
        aktiv_ = true;
        schalten(kAktionen[nr_++], TRUE);
        if (nr_ == kAnzahl) naechste_ = jetzt + 5000;
    }
    void zurueck() {
        if (!aktiv_) return;
        aktiv_ = false, nr_ = 0;
        for (Hash h : kAktionen) schalten(h, FALSE);
    }

private:
    static constexpr int kAnzahl = sizeof(kAktionen) / sizeof(kAktionen[0]);
    int nr_ = 0;
    bool aktiv_ = false;
    uint64_t naechste_ = 0;
    static void schalten(Hash h, BOOL aus) {
        PLAYER::_MODIFY_PLAYER_UI_PROMPT(0, h, 1, aus);
        PLAYER::_MODIFY_PLAYER_UI_PROMPT(0, h, 0, aus);
    }
} g_aktionen;

// ---- Clubs ---------------------------------------------------------------------------------------------------------
// Die Lokale mit Taenzerinnen und Nachtclubs. Ihre Lage kennt das Spiel selbst (Ortsnummer, daraus Koordinaten und Flaeche).
// Autos fahren draussen ungehindert vorbei: Zurueckgesetzt wird nur, wer zu Fuss im Gebaeude oder direkt an der Tuer steht.
class Clubs {
public:
    void frame(Ped ich, uint64_t jetzt, bool szene) {
        if (!an(O_CLUBS) || g_mission || szene || CAM::IS_SCREEN_FADED_OUT()) {
            neu_ = true;
            return;
        }
        if (offen_ && jetzt >= naechste_) orteLesen(jetzt);
        const Vector3 o = ENTITY::GET_ENTITY_COORDS(ich, FALSE);
        const Club* drin = nullptr;
        bool nah = false, direktDavor = false;
        for (const Club& c : clubs_) {
            const float dx = o.x - c.o.x, dy = o.y - c.o.y, dz = o.z - c.o.z, d2 = dx * dx + dy * dy;
            if (!c.da || d2 > 100.f * 100.f || dz > 40 || dz < -40) continue;
            nah = true, direktDavor = d2 + dz * dz < 8 * 8;
            if (imClub(ich, o, c, d2, dz)) drin = &c;
            break;
        }
        const bool fuss = !nah || PED::IS_PED_IN_ANY_VEHICLE(ich, FALSE, FALSE, FALSE) == FALSE;
        // Beim Laden schon drin oder kein Platz draussen, der hilft: nicht festhalten, erst wieder sperren, wenn er draussen war
        if (drin && fuss && !neu_ && !eingelassen_ && ++amStueck_ < 30) {
            hinaus(ich, jetzt, *drin, o);
            return;
        }
        if (drin && fuss) eingelassen_ = true;
        if (!drin) eingelassen_ = false, amStueck_ = 0;
        if (neu_) platz_[0] = platz_[1] = o, platzSeit_ = jetzt;
        neu_ = false;
        // Zurueck geht es zum vorletzten Platz: sicher vor der Tuer. Auch im Auto zaehlt nur, was ausserhalb liegt
        if (drin || direktDavor || jetzt - platzSeit_ < (nah ? 700 : 2000)) return;
        platz_[1] = platz_[0], platz_[0] = o, platzSeit_ = jetzt;
    }

private:
    struct Club {
        uint32_t ort;
        const char* name;
        float radius;  // VYB liegt in einem Hotel: Lobby und Bar bleiben offen
        Vector3 o;
        bool da;
    };
    Club clubs_[5] = {
        {0xF3CCA870, "Jack of Hearts", 45, {}, false},
        {0x263E0D6A, "Delights", 45, {}, false},
        {0xA8A68D7B, "NINE1NINE", 45, {}, false},
        {0x9864A5FC, "VYB", 25, {}, false},
        {0x142B7313, "The Vault", 45, {}, false},
    };
    Vector3 platz_[2];
    bool neu_ = true, eingelassen_ = false, offen_ = true;
    uint64_t platzSeit_ = 0, naechste_ = 0, naechsteMeldung_ = 0;
    int zeilen_ = 0, runden_ = 0, amStueck_ = 0;

    static bool imClub(Ped ich, const Vector3& o, const Club& c, float d2, float dz) {
        if (d2 > c.radius * c.radius || dz > 15 || dz < -15) return false;
        if (d2 + dz * dz < 5 * 5) return true;
        if (const int hier = INTERIOR::GET_INTERIOR_FROM_ENTITY(ich)) {
            const int dort = INTERIOR::GET_INTERIOR_AT_COORDS(c.o);
            if (dort ? hier == dort : d2 < 25 * 25) return true;  // Nachbarhaeuser bleiben offen
        }
        const int flaeche = _UNNAMED::_0x07DF407B3A0722FF(static_cast<int>(c.ort));
        return flaeche > 0 && SCRIPT::VI_IS_POINT_IN_AREA(flaeche, o);
    }
    void orteLesen(uint64_t jetzt) {
        naechste_ = jetzt + 5000;
        int fehlen = 0;
        char t[200];
        for (Club& c : clubs_) {
            if (c.da) continue;
            c.o = _UNNAMED::_0x46672075B8E14E2E(static_cast<int>(c.ort));
            c.da = c.o.x != 0 || c.o.y != 0;
            if (!c.da) {
                fehlen++;
                continue;
            }
            snprintf(t, sizeof(t), "GTA 6 family-friendly: Club gesperrt: %s bei %.1f %.1f %.1f", c.name, static_cast<double>(c.o.x), static_cast<double>(c.o.y), static_cast<double>(c.o.z));
            logLine(t);
        }
        if (!fehlen) offen_ = false;
        else if (++runden_ == 24) {  // zwei Minuten lang nichts
            offen_ = false;
            snprintf(t, sizeof(t), "GTA 6 family-friendly: %d von 5 Clubs nicht gefunden, sie bleiben offen", fehlen);
            logLine(t);
        }
    }
    void hinaus(Ped ich, uint64_t jetzt, const Club& c, const Vector3& o) {
        Vector3 z = platz_[1];
        z.z -= 1.0f;  // Figuren setzt das Spiel mit den Fuessen auf den Punkt, gemessen wird 1 m hoeher
        ENTITY::SET_ENTITY_VELOCITY(ich, Vector3{});
        ENTITY::SET_ENTITY_COORDS(ich, z, FALSE, FALSE, FALSE, FALSE, -1.0f);
        platz_[0] = platz_[1], platzSeit_ = jetzt;
        if (jetzt < naechsteMeldung_) return;
        naechsteMeldung_ = jetzt + 5000;
        char t[200];
        snprintf(t, sizeof(t), "Club gesperrt: %s", c.name);
        showNotification(t);
        if (zeilen_++ >= 10) return;
        snprintf(t, sizeof(t), "GTA 6 family-friendly: aus %s zurueckgesetzt, war bei %.1f %.1f %.1f", c.name, static_cast<double>(o.x), static_cast<double>(o.y), static_cast<double>(o.z));
        logLine(t);
    }
} g_clubs;

// ---- Immer Mittag --------------------------------------------------------------------------------------------------
class Mittag {
public:
    void frame(Ped ich, uint64_t jetzt, bool szene) {
        if (!an(O_MITTAG)) {
            zurueck();
            return;
        }
        if (jetzt < naechstes_) return;
        naechstes_ = jetzt + 250;
        // Beim Laden, Schlafen oder in Szenen rechnet das Spiel selbst mit der Uhr: dann nicht festhalten
        if (szene || CAM::IS_SCREEN_FADED_OUT()) {
            if (steht_) CLOCK::PAUSE_CLOCK(FALSE, FALSE);
            steht_ = false;
            return;
        }
        if (CLOCK::GET_CLOCK_HOURS() != 12 || CLOCK::GET_CLOCK_MINUTES() != 0) CLOCK::SET_CLOCK_TIME(12, 0, 0, FALSE);
        const Hash soll = g_opt[O_MITTAG].wert == 2 ? joaat("AM_Sunny") : joaat("AM_Clear");
        const bool passt = MISC::GET_PREV_WEATHER_TYPE_HASH_NAME() == soll || MISC::GET_NEXT_WEATHER_TYPE_HASH_NAME() == soll;
        if (!passt || !steht_ || ich != wer_) MISC::SET_WEATHER_TYPE(soll, TRUE, TRUE, TRUE, 0.0f, TRUE, FALSE);  // sofort und dauerhaft
        if (!steht_ || jetzt >= pause_) CLOCK::PAUSE_CLOCK(TRUE, FALSE), pause_ = jetzt + 2000;
        steht_ = aktiv_ = true, wer_ = ich;
    }
    void zurueck() {
        if (!aktiv_) return;
        aktiv_ = steht_ = false;
        CLOCK::PAUSE_CLOCK(FALSE, FALSE);
        MISC::CLEAR_WEATHER_TYPE_PERSIST();
    }

private:
    bool aktiv_ = false, steht_ = false;
    Ped wer_;
    uint64_t naechstes_ = 0, pause_ = 0;
} g_mittag;

// ---- Polizei -------------------------------------------------------------------------------------------------------
class Polizei {
public:
    void frame(Ped ich, uint64_t jetzt) {
        if (!an(O_POLIZEI)) {
            zurueck(ich);
            return;
        }
        if (!aktiv_) {
            aktiv_ = true, naechstes_ = 0;
            const int m = PLAYER::GET_MAX_WANTED_LEVEL();
            vorher_ = m > 0 ? m : 5;
        }
        if (PLAYER::GET_PLAYER_WANTED_LEVEL(ich) > 0) PLAYER::CLEAR_PLAYER_WANTED_LEVEL(ich);
        if (jetzt < naechstes_) return;
        naechstes_ = jetzt + 500;  // Spielskripte setzen das gelegentlich zurueck
        PLAYER::CLEAR_PLAYER_WANTED_LEVEL(ich);
        PLAYER::SET_MAX_WANTED_LEVEL(0);
        PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(ich, TRUE);
        PLAYER::SET_POLICE_IGNORE_PLAYER(ich, TRUE);
        PED::SET_CREATE_RANDOM_COPS(FALSE);
    }
    void zurueck(Ped ich) {
        if (!aktiv_) return;
        aktiv_ = false;
        PLAYER::SET_MAX_WANTED_LEVEL(vorher_);
        PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(ich, FALSE);
        PLAYER::SET_POLICE_IGNORE_PLAYER(ich, FALSE);
        PED::SET_CREATE_RANDOM_COPS(TRUE);
    }

private:
    bool aktiv_ = false;
    int vorher_ = 5;
    uint64_t naechstes_ = 0;
} g_polizei;

// ---- Startbildschirm -----------------------------------------------------------------------------------------------
// Auf diesem Bildschirm laufen noch keine Spielskripte, deshalb ein eigener Thread. Ein echter Tastendruck von Windows, denn
// den Controller-Druck von ViceHook (skip_intro) liest VODKA 0.9.1 nicht. Nur, solange das Spielfenster vorn ist, und nur bis
// die Skripte des Spiels laufen.
std::atomic<bool> g_skriptLaeuft{false}, g_startAus{false};

void eingabetaste(bool loslassen) {
    INPUT e{};
    e.type = INPUT_KEYBOARD;
    e.ki.wVk = VK_RETURN, e.ki.wScan = 0x1C;
    e.ki.dwFlags = loslassen ? KEYEVENTF_KEYUP : 0;
    SendInput(1, &e, sizeof(e));
}

void startBestaetigen() {
    if (g_ini[0] && !GetPrivateProfileIntW(L"Einstellungen", g_opt[O_START].name, 1, g_ini)) return;
    const uint64_t beginn = GetTickCount64();
    const auto fertig = [&] { return g_skriptLaeuft.load() || g_startAus.load() || GetTickCount64() - beginn > 180000; };
    int gedrueckt = 0;
    while (!fertig()) {
        DWORD prozess = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &prozess);
        // Mit Alt zusammen waere es "Vollbild umschalten"
        if (prozess == GetCurrentProcessId() && !(GetAsyncKeyState(VK_MENU) & 0x8000)) {
            eingabetaste(false);
            Sleep(120);
            eingabetaste(true);
            gedrueckt++;
        }
        for (int i = 0; i < 15 && !fertig(); i++) Sleep(100);
    }
    char t[120];
    snprintf(t, sizeof(t), "GTA 6 family-friendly: Startbildschirm, Eingabetaste %d-mal gedrueckt in %d s", gedrueckt, static_cast<int>((GetTickCount64() - beginn) / 1000));
    logLine(t);
}

// Der Thread haelt die DLL selbst fest: Beim Entladen darf nicht auf ihn gewartet werden (unloadHandlerRegister)
DWORD WINAPI startThread(void*) {
    HMODULE ich = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<const wchar_t*>(startThread), &ich)) return 0;
    iniUebernehmen();
    if (!alteModGeladen()) startBestaetigen();
    FreeLibraryAndExitThread(ich, 0);
}

// ---- Messung -------------------------------------------------------------------------------------------------------
// Wie lange die Mod das Spiel je Bild aufhaelt. Steht nach 1 min und danach alle 5 min in ViceHook.log.
class Messung {
public:
    void beginn() { t0_ = teil_ = ms(); }
    void teil(const char* name) {
        const double t = ms(), d = t - teil_;
        teil_ = t;
        if (d <= teilMax_) return;
        teilMax_ = d, teilName_ = name;
    }
    void ende(uint64_t jetzt) {
        teil("Missionen und Clubs");
        const double d = ms() - t0_;
        summe_ += d, bilder_++;
        if (d > hoechstens_) hoechstens_ = d;
        if (d > 3) ueber3_++;
        if (!naechste_) naechste_ = jetzt + 60000;
        if (jetzt < naechste_) return;
        naechste_ = jetzt + 300000;
        char t[220];
        snprintf(t, sizeof(t), "GTA 6 family-friendly: Zeit je Bild %.2f ms, laengstes %.1f ms (%s), ueber 3 ms: %d von %d Bildern, Missionsstand %d-mal gelesen (laengstes %.1f ms)",
                 summe_ / bilder_, hoechstens_, teilName_, ueber3_, bilder_, g_missionsstand.anzahl_, g_missionsstand.laengste_);
        logLine(t);
        for (int i = 0; i < getPluginCount(); i++) {  // auch die anderen Mods, der laengste Wert gilt fuer die letzten 2 s
            char name[80] = "";
            uint32_t fehler = 0;
            float laengstes = 0;
            getPluginInfo(i, name, sizeof(name), &fehler);
            const float mittel = getPluginTime(i, &laengstes);
            if (mittel < 0) continue;
            snprintf(t, sizeof(t), "GTA 6 family-friendly:   %s %.2f ms je Bild, laengstes %.1f ms", name, static_cast<double>(mittel), static_cast<double>(laengstes));
            logLine(t);
        }
        summe_ = hoechstens_ = teilMax_ = 0, teilName_ = "", bilder_ = ueber3_ = 0, g_missionsstand.anzahl_ = 0, g_missionsstand.laengste_ = 0;
    }

private:
    double t0_ = 0, summe_ = 0, hoechstens_ = 0, teil_ = 0, teilMax_ = 0;
    const char* teilName_ = "";
    int bilder_ = 0, ueber3_ = 0;
    uint64_t naechste_ = 0;
} g_messung;

// ---- Ablauf --------------------------------------------------------------------------------------------------------
void taste(DWORD vk, WORD, BYTE, BOOL, BOOL, BOOL, BOOL losgelassen) {
    if (!losgelassen && static_cast<int>(vk) == g_taste && g_szenen.laeuft()) g_zeigen = true;
    if (!losgelassen && static_cast<int>(vk) == g_tasteOrt) g_ortTaste = true;
}

void aufraeumen() {
    g_startAus.store(true);
    g_stumm.setze(false);
    g_besetzt.alleOeffnen();
    g_mittag.zurueck();
    g_friedlich.zurueck();
    g_weltwaffen.zurueck();
    g_explosionenAus.store(false);
    g_blutAus.store(false);
    g_handy.zurueck();
    g_aktionen.zurueck();
    const Ped ich = PLAYER::PLAYER_PED_ID();
    if (ich.valid()) g_polizei.zurueck(ich);
}

void skript() {
    g_skriptLaeuft.store(true);
    if (alteModGeladen()) {  // beide zugleich wuerden dieselben Stellen im Spiel zweimal umleiten
        logLine("GTA 6 family-friendly: GewaltfreiVI.asi ist noch geladen, diese Fassung bleibt aus. Bitte GewaltfreiVI.asi loeschen");
        while (!PLAYER::PLAYER_PED_ID().valid()) WAIT(1000);
        for (int i = 0; i < 6; i++) showNotification("Bitte GewaltfreiVI.asi löschen, sonst bleibt GTA 6 family-friendly aus"), WAIT(10000);
        for (;;) WAIT(60000);
    }
    iniLaden();
    g_stumm.start();
    g_missionen.laden();
    menueAnlegen();
    g_explosionen.start();
    g_blut.start();
    g_handy.start();
    g_weltwaffen.start();
    // Nicht mission_started und mission_ended abonnieren: siehe Missionsstand
    eventSubscribe(g_modul, "player_spawned", figurNeu, nullptr);
    nativeWatch(0xA57D0A7C46C570F5ull, missionsMerker);  // SET_MISSION_FLAG
    // Eingabe-Natives wie IS_CONTROL_PRESSED nicht beobachten: Die Skripte rufen sie so oft auf, dass es jedes Bild bremst
    logLine("GTA 6 family-friendly 1.0 beta geladen");

    // Die Suchen laufen reihum, je Bild nur eine: Alles in einem Bild gaebe mehrmals je Sekunde einen Ausschlag
    constexpr int kSchritte = 6;
    int schritt = kSchritte;
    uint64_t naechsteSuche = 0, naechsteAutos = 0;
    for (;; WAIT(0)) {
        const uint64_t jetzt = GetTickCount64();
        g_messung.beginn();
        const Ped ich = PLAYER::PLAYER_PED_ID();
        g_szenen.frame(jetzt, ich);
        g_messung.teil("Szenen und Missionsstand");
        if (!ich.valid()) continue;
        g_waffen.frame(ich, jetzt, g_szenen.laeuft());
        g_messung.teil("Inventar");
        if (schritt >= kSchritte && jetzt >= naechsteSuche) schritt = 0, naechsteSuche = jetzt + 300;
        static constexpr const char* kNamen[] = {"Suche: Figuren", "Suche: Kaempfe", "Suche: Fahrzeuge", "Suche: besetzte Fahrzeuge", "Suche: Schloesser", "Suche: Blut", "keine Suche"};
        const char* name = kNamen[schritt];
        switch (schritt < kSchritte ? schritt++ : -1) {
        case 0:
            if (an(O_FUSSGAENGER) || an(O_BLUT) || an(O_FAHRZEUGE) || an(O_FRIEDLICH) || an(O_WELTWAFFEN) || an(O_SCHUBSEN)) figurenSuchen(ich, 90.0f);
            else g_nahAnzahl = g_dichtAnzahl = 0;
            break;
        case 1: g_friedlich.suchen(ich, jetzt); break;
        case 2:
            if (jetzt < naechsteAutos || !(an(O_FAHRZEUGE) || an(O_AUFSCHLIESSEN) || an(O_EXPLOSIONEN))) break;
            // Am Steuer braucht die Liste nur der Explosionsschutz
            naechsteAutos = jetzt + (PED::IS_PED_IN_ANY_VEHICLE(ich, FALSE, FALSE, FALSE) ? 2000 : 600);
            autosSuchen(ich, 120.0f);
            break;
        case 3: g_besetzt.suchen(ich, jetzt); break;
        case 4:
            g_aufschliessen.suchen(ich, jetzt);
            g_explosionen.suchen(jetzt);
            break;
        case 5:
            g_blut.suchen(ich, jetzt);
            break;
        }
        g_messung.teil(name);
        g_blut.frame(jetzt);
        g_messung.teil("Blut wischen");
        g_weltwaffen.suchen(ich, jetzt);
        g_messung.teil("Weltwaffen");
        g_durchfahren.frame(ich, jetzt);
        g_besetzt.frame(ich, jetzt);
        g_polizei.frame(ich, jetzt);
        g_handy.frame(jetzt);
        g_friedlich.frame(ich, jetzt);
        g_aktionen.frame(jetzt);
        g_mittag.frame(ich, jetzt, g_szenen.laeuft());
        g_messung.teil("Durchfahren, Polizei, Handy, Mittag, Schubser");
        g_missionen.frame(ich, jetzt, g_szenen.laeuft());
        g_clubs.frame(ich, jetzt, g_szenen.laeuft());
        g_messung.ende(jetzt);
    }
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE modul, DWORD grund, LPVOID) {
    if (grund == DLL_PROCESS_ATTACH) {
        g_modul = modul;
        iniPfad();
        unloadHandlerRegister(modul, aufraeumen);
        keyboardHandlerRegister(taste);
        scriptRegister(modul, skript);
        if (HANDLE t = CreateThread(nullptr, 0, startThread, nullptr, 0, nullptr)) CloseHandle(t);
    } else if (grund == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(taste);
        scriptUnregister(modul);
    }
    return TRUE;
}
