// MATrainer.cpp - MA Trainer 7.0 (CLEO, M. Akmarullah) como plugin .so AML
// tactil para GTA SA Android 2.10 (arm64), 0.1.1-beta.
// v0.1.1: táctil corregido (el mapeo de AND_TouchEvent estaba al revés:
//   el log real de ARCX/VHudRadio es type=2 pulsar, 3 mover, 1/4 soltar;
//   v0.1.0 usaba 1=pulsar, 2=soltar, así que ImGui recibía bajar al soltar
//   y soltar al bajar: los botones a veces no respondían). Además el botón
//   MA y el panel ya no dependen de que el tick detecte a CJ (g_inGame):
//   se dibujan siempre que no esté cargando, y los toques se encolan
//   siempre. Letra y botones más grandes (escala mínima 1.5).
// Reescritura desde cero en C++ (NO es una conversion del .csa: el .csa es
// bytecode compilado sin fuente). Base de implementacion: el esqueleto ImGui + AML probado en 2.10
// (patron ImGui + AML + hooks probado en 2.10) y VHudRadio (pausa con
// CTimer::m_UserPause, boton flotante, eglSwapBuffers por GOT).
//
// Simbolos/offsets: SOLO los marcados como verificados en 2.10 en
// files/RE-SIMBOLOS-2.10.md (nm -D + DWARF de libGTASA.so 2.10). No se usan
// offsets de PC 1.0 (p. ej. salud NO es 0x540 en movil, es 0x6AC).
// Cada simbolo se resuelve por GetSym y se comprueba no nulo antes de usar;
// si falta, esa fila queda apagada y se registra en el log, sin crashear.
//
// Alcance v0.1 (nucleo): Personaje, Vehiculos, Armas, Busqueda,
// Teletransporte (ciudades + marcador pendiente), Tiempo, Clima.
// Fuera de v0.1: cambiar personaje (301 actores), ropa/tatuajes, 95
// interiores, neon, velocimetro, modificacion de coches.
// Credito: MA Trainer 7.0 es de M. Akmarullah — publicar requiere su permiso.
#include <mod/config.h>   // Config: la macro MYMODCFG la usa (sin esto: "unknown type name 'Config'")
#include <mod/amlmod.h>
#include <android/log.h>
#include <dlfcn.h>
#include <link.h>
#include <elf.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdarg>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <mutex>
#include <chrono>
#include <EGL/egl.h>
#include "imgui.h"
#include "imgui_impl_opengl3.h"

MYMODCFG(net.hunter09.matrainer, MATrainer Android, 0.1.1-beta, Hunter09)
NEEDGAME(com.rockstargames.gtasa)
#define MATRAINER_VERSION "0.1.1-beta"

// ---- log: MATrainerLog.txt junto al .ini (en MATrainer/) ----
static std::string g_logPath;
static std::string g_gameFilesDir;
static std::string g_pkgName = "com.rockstargames.gtasa";
static std::string g_maDir;  // .../files/MATrainer/
static void Log(const char* fmt, ...) {
    char buf[4096];
    va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof buf, fmt, ap); va_end(ap);
    __android_log_print(ANDROID_LOG_INFO, "MATrainer", "%s", buf);
    if (!g_logPath.empty()) { FILE* f = fopen(g_logPath.c_str(), "a"); if (f) { fprintf(f, "%s\n", buf); fclose(f); } }
}

// ---- config (MATrainer.ini en MATrainer/) ----
static bool g_enabled = true;
static void LoadCfg() {
    std::string ini = g_maDir + "/MATrainer.ini";
    FILE* f = fopen(ini.c_str(), "r");
    if (!f) {
        FILE* w = fopen(ini.c_str(), "w");
        if (w) { fprintf(w, "; MATrainer Android %s\n; 0 = apagar el mod\nEnabled=1\n", MATRAINER_VERSION); fclose(w); }
        Log("  ini creado por defecto: %s", ini.c_str());
        return;
    }
    char line[256];
    while (fgets(line, sizeof line, f)) {
        char* eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        const char* v = eq + 1;
        if (!strcmp(line, "Enabled")) g_enabled = atoi(v) != 0;
    }
    fclose(f);
    Log("  ini: Enabled=%d", (int)g_enabled);
}

// ---- tipos ----
struct CVector { float x, y, z; };

// ---- simbolos del juego (resueltos por GetSym, nunca llamados si faltan) ----
// Jugador / mundo
typedef void* (*FindPlayerPedFn)(int);
static FindPlayerPedFn FindPlayerPed_fn = nullptr;      // _Z13FindPlayerPedi ✅
typedef void* (*FindPlayerVehicleFn)(int, bool);
static FindPlayerVehicleFn FindPlayerVehicle_fn = nullptr; // _Z17FindPlayerVehicleib ✅
typedef CVector* (*FindPlayerCoorsFn)(int);
static FindPlayerCoorsFn FindPlayerCoors_fn = nullptr;  // _Z15FindPlayerCoorsi ✅
typedef void* (*FindPlayerWantedFn)(int);
static FindPlayerWantedFn FindPlayerWanted_fn = nullptr; // _Z16FindPlayerWantedi ✅
static void* g_players = nullptr;  // _ZN6CWorld7PlayersE ✅ (array CPlayerInfo, 472 B c/u)
// Armas
typedef void (*GiveWeaponFn)(void*, int, unsigned int, bool);
static GiveWeaponFn GiveWeapon_fn = nullptr;            // _ZN4CPed10GiveWeaponE11eWeaponTypejb ✅
typedef void (*ClearWeaponsFn)(void*);
static ClearWeaponsFn ClearWeapons_fn = nullptr;        // _ZN4CPed12ClearWeaponsEv ✅
typedef void (*SetWeaponSkillFn)(void*, int, signed char);
static SetWeaponSkillFn SetWeaponSkill_fn = nullptr;    // _ZN4CPed14SetWeaponSkillE11eWeaponTypea ✅
// Busqueda
typedef void (*WantedLevelFn)(void*, int);
static WantedLevelFn CWanted_SetWantedLevel_fn = nullptr; // _ZN7CWanted14SetWantedLevelEi ✅
static WantedLevelFn CWanted_SetMaxWanted_fn = nullptr;   // _ZN7CWanted21SetMaximumWantedLevelEi ✅
// Clima / reloj
typedef void (*ForceWeatherFn)(short);
static ForceWeatherFn ForceWeatherNow_fn = nullptr;     // _ZN8CWeather15ForceWeatherNowEs ✅
typedef void (*VoidFn)();
static VoidFn ReleaseWeather_fn = nullptr;              // _ZN8CWeather14ReleaseWeatherEv ✅
typedef void (*SetGameClockFn)(unsigned char, unsigned char, unsigned char);
static SetGameClockFn SetGameClock_fn = nullptr;        // _ZN6CClock12SetGameClockEhhh ✅
static uint32_t* g_msPerGameMinute = nullptr;           // _ZN6CClock29ms_nMillisecondsPerGameMinuteE ✅
// Vehiculos
typedef void (*RequestModelFn)(int, int);
static RequestModelFn RequestModel_fn = nullptr;        // _ZN10CStreaming12RequestModelEii ✅
typedef void (*LoadAllModelsFn)(bool);
static LoadAllModelsFn LoadAllRequestedModels_fn = nullptr; // _ZN10CStreaming22LoadAllRequestedModelsEb ✅
typedef void* (*CreateCarFn)(int, CVector, unsigned char);
static CreateCarFn CreateCarForScript_fn = nullptr;     // _ZN8CCarCtrl18CreateCarForScriptEi7CVectorh ✅
typedef void (*WorldAddFn)(void*);
static WorldAddFn CWorld_Add_fn = nullptr;              // _ZN6CWorld3AddEP7CEntity ✅
typedef void (*VehicleFixFn)(void*);
static VehicleFixFn CVehicle_Fix_fn = nullptr;          // _ZN8CVehicle3FixEv ✅ (W: comprobar puntero)
// Teletransporte / interior
typedef void (*TeleportFn)(void*, CVector, unsigned char);
static TeleportFn CPed_Teleport_fn = nullptr;           // _ZN4CPed8TeleportE7CVectorh ✅
// Pausa / carga
static bool* g_userPause = nullptr;                     // _ZN6CTimer11m_UserPauseE ✅
static unsigned char* g_loadingActive = nullptr;       // _ZN14CLoadingScreen9m_bActiveE ✅
static int32_t* g_currArea = nullptr;                   // _ZN5CGame8currAreaE ✅ (BSS, candidato interior)
// Hooks
typedef void (*ClockUpdateFn)();
static ClockUpdateFn CClock_Update_orig = nullptr;      // _ZN6CClock6UpdateEv ✅
typedef uintptr_t (*TouchFn)(int, int, int, int);
static TouchFn Touch_orig = nullptr;                    // _Z14AND_TouchEventiiii ✅
typedef EGLBoolean (*SwapFn)(EGLDisplay, EGLSurface);
static SwapFn Swap_orig = nullptr;

// ---- datos del nucleo (DATOS-NUCLEO.md; IDs estandar del juego, no del .csa) ----
struct WeaponDef { int id; const char* name; };
static const WeaponDef kWeapons[] = {
    {1, "Nudillo"}, {2, "Palo de golf"}, {3, "Palo de policia"}, {4, "Cuchillo"},
    {5, "Bate"}, {6, "Pala"}, {7, "Palo de billar"}, {8, "Katana"}, {9, "Motosierra"},
    {22, "Colt 45"}, {23, "Silenciada"}, {24, "Deagle"}, {25, "Escopeta"},
    {26, "Sawed-Off"}, {27, "Escopeta de combate"}, {28, "Uzi"}, {29, "MP5"},
    {32, "Tec-9"}, {30, "AK-47"}, {31, "M4"}, {33, "Rifle"}, {34, "Sniper"},
    {35, "Lanzacohetes"}, {36, "Lanzacohetes HS"}, {37, "Lanzallamas"}, {38, "Minigun"},
    {16, "Granada"}, {17, "Gas lacrimogeno"}, {18, "Molotov"}, {39, "Satchel"},
    {41, "Spray"}, {42, "Extintor"}, {43, "Camara"}, {10, "Dildo 1"}, {11, "Dildo 2"},
    {12, "Vibrador"}, {14, "Flores"}, {15, "Cana"}, {44, "Vision nocturna"},
    {45, "Infrarrojo"}, {46, "Paracaidas"}, {40, "Bomba (detonador)"},
};
static const int kWeaponCount = (int)(sizeof(kWeapons) / sizeof(kWeapons[0]));
// Packs 1-3 = sets de trucos del juego; pack 4 = propuesta DATOS §5.2 (especiales).
static const int kPack1[] = {1, 5, 22, 25, 28, 30, 33, 35, 18, 41};
static const int kPack2[] = {4, 24, 26, 32, 31, 34, 37, 16, 42};
static const int kPack3[] = {9, 23, 27, 29, 31, 34, 36, 39};
static const int kPack4[] = {10, 11, 12, 14, 15, 44, 45, 46, 43, 40, 38};

struct VehModel { int id; const char* name; };
struct VehCat { const char* name; const VehModel* models; int count; };
static const VehModel kMotos[] = {{581,"BF-400"},{509,"Bike"},{481,"BMX"},{462,"Faggio"},{521,"FCR-900"},{463,"Freeway"},{510,"Mountain Bike"},{522,"NRG-500"},{461,"PCJ-600"},{448,"Pizzaboy"},{468,"Sanchez"},{586,"Wayfarer"}};
static const VehModel k2Puertas[] = {{602,"Alpha"},{496,"Blista Compact"},{401,"Bravura"},{518,"Buccaneer"},{527,"Cadrona"},{589,"Club"},{419,"Esperanto"},{587,"Euros"},{533,"Feltzer"},{526,"Fortune"},{474,"Hermes"},{545,"Hustler"},{517,"Majestic"},{410,"Manana"},{600,"Picador"},{436,"Previon"},{439,"Stallion"},{549,"Tampa"},{491,"Virgo"}};
static const VehModel k4Puertas[] = {{445,"Admiral"},{466,"Glendale"},{604,"Glendale danado"},{507,"Elegant"},{585,"Emperor"},{492,"Greenwood"},{546,"Intruder"},{551,"Merit"},{516,"Nebula"},{467,"Oceanic"},{426,"Premier"},{547,"Primo"},{405,"Sentinel"},{580,"Stafford"},{409,"Stretch"},{550,"Sunrise"},{566,"Tahoma"},{540,"Vincent"},{421,"Washington"},{529,"Willard"}};
static const VehModel kCivil[] = {{485,"Baggage"},{431,"Bus"},{438,"Cabbie"},{437,"Coach"},{574,"Sweeper"},{420,"Taxi"},{525,"Tow Truck"},{408,"Trashmaster"},{552,"Utility Van"}};
static const VehModel kGobierno[] = {{416,"Ambulance"},{433,"Barracks"},{427,"Enforcer"},{490,"FBI Rancher"},{528,"FBI Truck"},{407,"Fire Truck"},{544,"Fire Truck LS"},{523,"HPV1000"},{470,"Patriot"},{596,"Police LS"},{598,"Police LV"},{599,"Police Ranger"},{597,"Police SF"},{432,"Rhino"},{601,"S.W.A.T."},{428,"Securicar"}};
static const VehModel kCamiones[] = {{499,"Benson"},{498,"Boxville"},{609,"Boxville (mision)"},{524,"Cement Truck"},{532,"Combine Harvester"},{578,"DFT-30"},{486,"Dozer"},{406,"Dumper"},{573,"Dune"},{455,"Flatbed"},{588,"Hotdog"},{403,"Linerunner"},{423,"Mr Whoopee"},{414,"Mule"},{443,"Packer"},{515,"Roadtrain"},{514,"Tanker"},{531,"Tractor"},{456,"Yankee"}};
static const VehModel kVans[] = {{459,"Berkley's RC Van"},{422,"Bobcat"},{482,"Burrito"},{605,"Sadler danado"},{530,"Forklift"},{418,"Moonbeam"},{572,"Mower"},{582,"News Van"},{413,"Pony"},{440,"Rumpo"},{543,"Sadler"},{583,"Tug"},{478,"Walton"},{554,"Yosemite"}};
static const VehModel kLowriders[] = {{536,"Blade"},{575,"Broadway"},{534,"Remington"},{567,"Savanna"},{535,"Slamvan"},{576,"Tornado"},{412,"Voodoo"}};
static const VehModel kMuscle[] = {{402,"Buffalo"},{542,"Clover"},{603,"Phoenix"},{475,"Sabre"}};
static const VehModel kCarreras[] = {{429,"Banshee"},{504,"Bloodring Banger"},{541,"Bullet"},{415,"Cheetah"},{480,"Comet"},{562,"Elegy"},{494,"Hotring Racer"},{502,"Hotring Racer A"},{503,"Hotring Racer B"},{411,"Infernus"},{559,"Jester"},{561,"Stratum"},{560,"Sultan"},{506,"Super GT"}};
static const VehModel kRecreacional[] = {{568,"Bandito"},{424,"BF Injection"},{457,"Caddy"},{483,"Camper"},{571,"Kart"},{444,"Monster"},{556,"Monster A"},{557,"Monster B"},{471,"Quad"},{495,"Sandking"},{539,"Vortex"}};
static const VehModel kTodoterreno[] = {{400,"Landstalker"},{424,"BF Injection"},{444,"Monster"},{489,"Rancher"},{505,"Rancher Lure"},{495,"Sandking"},{568,"Bandito"},{573,"Dune"},{579,"Huntley"}};
static const VehModel kAviones[] = {{592,"Andromada"},{577,"AT-400"},{511,"Beagle"},{512,"Cropduster"},{593,"Dodo"},{520,"Hydra"},{553,"Nevada"},{476,"Rustler"},{519,"Shamal"},{460,"Skimmer"},{513,"Stuntplane"}};
static const VehModel kBarcos[] = {{472,"Coastguard"},{473,"Dinghy"},{493,"Jetmax"},{595,"Launch"},{484,"Marquis"},{430,"Predator"},{453,"Reefer"},{452,"Speeder"},{446,"Squallo"},{454,"Tropic"}};
static const VehModel kHelis[] = {{548,"Cargobob"},{425,"Hunter"},{417,"Leviathan"},{487,"Maverick"},{488,"News Chopper"},{497,"Police Maverick"},{563,"Raindance"},{447,"Seasparrow"},{469,"Sparrow"}};
#define VEH_COUNT(a) ((int)(sizeof(a) / sizeof(a[0])))
static const VehCat kVehCats[] = {
    {"Motos", kMotos, VEH_COUNT(kMotos)},
    {"2 puertas", k2Puertas, VEH_COUNT(k2Puertas)},
    {"4 puertas", k4Puertas, VEH_COUNT(k4Puertas)},
    {"Servicio civil", kCivil, VEH_COUNT(kCivil)},
    {"Gobierno", kGobierno, VEH_COUNT(kGobierno)},
    {"Camiones pesados", kCamiones, VEH_COUNT(kCamiones)},
    {"Vans", kVans, VEH_COUNT(kVans)},
    {"Lowriders", kLowriders, VEH_COUNT(kLowriders)},
    {"Muscle cars", kMuscle, VEH_COUNT(kMuscle)},
    {"Carreras", kCarreras, VEH_COUNT(kCarreras)},
    {"Recreacional", kRecreacional, VEH_COUNT(kRecreacional)},
    {"Todoterreno", kTodoterreno, VEH_COUNT(kTodoterreno)},
    {"Aviones", kAviones, VEH_COUNT(kAviones)},
    {"Barcos", kBarcos, VEH_COUNT(kBarcos)},
    {"Helicopteros", kHelis, VEH_COUNT(kHelis)},
};
static const int kVehCatCount = (int)(sizeof(kVehCats) / sizeof(kVehCats[0]));

struct ClimateDef { int id; const char* name; };
static const ClimateDef kClimates[] = {
    {0, "Extrasoleado LA"}, {1, "Soleado LA"}, {2, "Extrasoleado Smog LA"},
    {3, "Soleado Smog LA"}, {4, "Nublado LA"}, {5, "Soleado SF"},
    {6, "Extrasoleado SF"}, {7, "Nublado SF"}, {8, "Lluvioso SF"}, {9, "Neblina SF"},
    {10, "Soleado Vegas"}, {11, "Extrasoleado Vegas"}, {12, "Nublado Vegas"},
    {13, "Extrasoleado Campo"}, {14, "Soleado Campo"}, {15, "Nublado Campo"},
    {16, "Lluvioso Campo"}, {17, "Extrasoleado Desierto"}, {18, "Soleado Desierto"},
    {19, "Tormenta de arena"}, {20, "Submarino"}, {21, "Extracolores 1"},
    {22, "Extracolores 2"},
};
static const int kClimateCount = (int)(sizeof(kClimates) / sizeof(kClimates[0]));

struct TeleDef { const char* name; float x, y, z; unsigned char area; };
static const TeleDef kTeles[] = {
    {"Los Santos (Grove St)", 2495.0f, -1678.0f, 13.0f, 0},
    {"San Fierro", -1808.69f, 942.0f, 25.0f, 0},
    {"Las Venturas", 2365.0f, 2060.0f, 10.8f, 0},
    {"Liberty City", -794.91f, 493.36f, 1376.20f, 1},
};
static const int kTeleCount = (int)(sizeof(kTeles) / sizeof(kTeles[0]));

// ---- estado ----
static bool g_inited = false, g_failed = false;
static bool g_inGame = false;        // hay ped del jugador y no esta cargando
static bool g_panelOpen = false;     // panel visible (juego pausado)
static bool g_panelWasOpen = false;  // para detectar el cierre y reanudar
static int  g_swapFrame = 0;
static int  g_touchCount = 0;
static ImFont* g_fontTitle = nullptr;
static ImFont* g_fontUI = nullptr;
static float g_scale = 1.0f;
static float g_lastW = 0, g_lastH = 0;   // superficie EGL del último cuadro (para el rect del botón MA)
static float g_panelX = 0, g_panelY = 0, g_panelW = 0, g_panelH = 0;  // rect del panel del último cuadro
static bool g_touchOwned = false;        // el toque actual es del botón MA o del panel (el juego no lo ve)
static int g_touchLogCount = 0;          // primeros toques registrados (prueba del mapeo)
struct TouchEv { int kind; float x, y; };  // kind: 0 = posicion, 1 = pulsar, 2 = soltar (patrón ARCX/VHudRadio)
static std::vector<TouchEv> g_evs;
static std::mutex g_inMtx;

// Toggles (se cambian SOLO en el hilo del juego, en el tick; la UI encola).
static bool g_godMode = false;       // refill salud+chaleco cada frame (NO flag debug)
static bool g_noTired = false;       // DoesNotGetTired
static bool g_neverWanted = false;   // nivel 0 + maximo 0
static bool g_freezeWanted = false;  // congelar nivel actual
static bool g_vehGod = false;        // salud del vehiculo al maximo cada frame
static bool g_stopTime = false;      // ms por minuto de juego = 0
static bool g_fastClock = false;     // ms por minuto de juego = 100
static int  g_frozenWanted = 0;      // nivel congelado por "Bloquear busqueda"
static bool g_inLC = false;          // CJ esta en Liberty City (area 1)
static int  g_moneyShown = 0;        // dinero leido en el tick (Score @0xF0, sin verificar)
static uint32_t g_msPerMinSaved = 0; // valor original de ms_nMillisecondsPerGameMinute
static bool g_msPerMinSavedOk = false;

// Capacidades (se calculan tras resolver simbolos; una fila apagada = simbolo FALTA).
static bool g_canPlayer = false, g_canMoney = false, g_canWeapons = false;
static bool g_canWanted = false, g_canSpawn = false, g_canRepair = false;
static bool g_canWeather = false, g_canClock = false, g_canTeleport = false;

// ---- cola de pendientes: la UI solo encola; el hilo del juego ejecuta ----
enum PKind {
    P_HEALTH, P_ARMOUR, P_MONEY_ADD, P_MONEY_SET,
    P_GIVE_WEAPON, P_WEAPON_PACK, P_CLEAR_WEAPONS, P_SKILL,
    P_SPAWN_VEHICLE, P_REPAIR_VEHICLE,
    P_WANTED_SET,
    P_TELEPORT, P_CLOCK_SET, P_WEATHER_SET, P_WEATHER_RELEASE,
    P_TOGGLE_GOD, P_TOGGLE_NOTIRED, P_TOGGLE_NEVERWANTED, P_TOGGLE_FREEZEWANTED,
    P_TOGGLE_VEHGOD, P_TOGGLE_STOPTIME, P_TOGGLE_FASTCLOCK,
};
struct Pending { PKind kind; int a; int b; float x, y, z; unsigned char area; };
static std::vector<Pending> g_pending;
static std::mutex g_pendMtx;
static void Enqueue(PKind kind, int a = 0, int b = 0, float x = 0, float y = 0, float z = 0, unsigned char area = 0) {
    std::lock_guard<std::mutex> lk(g_pendMtx);
    if (g_pending.size() < 32) g_pending.push_back({kind, a, b, x, y, z, area});
}

// ---- helpers (hilo del juego; todos con null-check) ----
static void* PlayerPed() {
    if (!FindPlayerPed_fn) return nullptr;
    return FindPlayerPed_fn(0);
}
static void* PlayerInfo() {  // CPlayerInfo de Players[0]; nullptr si no resuelto
    return g_players;
}
static int32_t ReadMoney() {
    void* pi = PlayerInfo();
    if (!pi) return 0;
    return *(int32_t*)((char*)pi + 0xF0);  // Score @0xF0 (RE: nombre movil, sin probar en vivo)
}
static void WriteMoney(int32_t v) {
    void* pi = PlayerInfo();
    if (!pi) return;
    *(int32_t*)((char*)pi + 0xF0) = v;  // Score
    *(int32_t*)((char*)pi + 0xF4) = v;  // DisplayScore (HUD)
}
static void* PlayerWanted() {
    if (!FindPlayerWanted_fn) return nullptr;
    return FindPlayerWanted_fn(0);
}
static void SetWantedMax(int lvl) {
    void* w = PlayerWanted();
    if (w && CWanted_SetMaxWanted_fn) CWanted_SetMaxWanted_fn(w, lvl);
}

// ---- ejecucion de un pendiente (hilo del juego) ----
static void ExecutePending(const Pending& p) {
    void* ped = PlayerPed();
    switch (p.kind) {
    case P_HEALTH: {
        if (!ped) { Log("  !! salud llena: sin jugador"); break; }
        float mx = *(float*)((char*)ped + 0x6B0);  // m_nMaxHealth ✅
        if (mx <= 0) mx = 100.0f;
        *(float*)((char*)ped + 0x6AC) = mx;         // m_nHealth ✅
        Log("  salud llena: %.0f", mx);
        break;
    }
    case P_ARMOUR: {
        if (!ped) { Log("  !! chaleco: sin jugador"); break; }
        *(float*)((char*)ped + 0x6B4) = 100.0f;     // m_nArmour ✅
        Log("  chaleco: 100");
        break;
    }
    case P_MONEY_ADD: {
        if (!g_players) { Log("  !! dinero: CWorld::Players sin resolver"); break; }
        int32_t before = ReadMoney();
        int64_t after = (int64_t)before + p.a;
        if (after < 0) after = 0;
        if (after > 999999999) after = 999999999;
        WriteMoney((int32_t)after);
        g_moneyShown = (int32_t)after;
        Log("  dinero: %d -> %d (Score @0xF0, sin verificar en vivo)", (int)before, (int)after);
        break;
    }
    case P_MONEY_SET: {
        if (!g_players) { Log("  !! dinero: CWorld::Players sin resolver"); break; }
        int32_t before = ReadMoney();
        WriteMoney(p.a);
        g_moneyShown = p.a;
        Log("  dinero: %d -> %d (Score @0xF0, sin verificar en vivo)", (int)before, (int)p.a);
        break;
    }
    case P_GIVE_WEAPON: {
        if (!ped) { Log("  !! dar arma: sin jugador"); break; }
        if (!GiveWeapon_fn) { Log("  !! dar arma %d: GiveWeapon sin resolver", p.a); break; }
        GiveWeapon_fn(ped, p.a, 9999, false);
        Log("  arma dada: id %d (municion 9999)", p.a);
        break;
    }
    case P_WEAPON_PACK: {
        if (!ped) { Log("  !! pack armas: sin jugador"); break; }
        if (!GiveWeapon_fn) { Log("  !! pack armas: GiveWeapon sin resolver"); break; }
        const int* ids = nullptr; int n = 0;
        if (p.a == 1) { ids = kPack1; n = (int)(sizeof(kPack1) / sizeof(kPack1[0])); }
        else if (p.a == 2) { ids = kPack2; n = (int)(sizeof(kPack2) / sizeof(kPack2[0])); }
        else if (p.a == 3) { ids = kPack3; n = (int)(sizeof(kPack3) / sizeof(kPack3[0])); }
        else { ids = kPack4; n = (int)(sizeof(kPack4) / sizeof(kPack4[0])); }
        for (int i = 0; i < n; i++) GiveWeapon_fn(ped, ids[i], 9999, false);
        Log("  pack armas %d: %d armas dadas", p.a, n);
        break;
    }
    case P_CLEAR_WEAPONS: {
        if (!ped) { Log("  !! quitar armas: sin jugador"); break; }
        if (!ClearWeapons_fn) { Log("  !! quitar armas: ClearWeapons sin resolver"); break; }
        ClearWeapons_fn(ped);
        Log("  armas quitadas");
        break;
    }
    case P_SKILL: {
        if (!ped) { Log("  !! habilidad: sin jugador"); break; }
        if (!SetWeaponSkill_fn) { Log("  !! habilidad: SetWeaponSkill sin resolver"); break; }
        for (int i = 0; i < kWeaponCount; i++)
            SetWeaponSkill_fn(ped, kWeapons[i].id, (signed char)p.a);
        Log("  habilidad de armas: nivel %d en %d armas", p.a, kWeaponCount);
        break;
    }
    case P_SPAWN_VEHICLE: {
        if (!ped) { Log("  !! generar vehiculo: sin jugador"); break; }
        if (!RequestModel_fn || !LoadAllRequestedModels_fn || !CreateCarForScript_fn || !CWorld_Add_fn || !FindPlayerCoors_fn) {
            Log("  !! generar vehiculo %d: falta un simbolo de spawn", p.a);
            break;
        }
        CVector* coors = FindPlayerCoors_fn(0);
        if (!coors) { Log("  !! generar vehiculo: sin posicion del jugador"); break; }
        float heading = *(float*)((char*)ped + 0x14);  // CPlaceable+0x08 transform, heading @+12
        float fx = sinf(heading), fy = cosf(heading);
        CVector pos = {coors->x + fx * 7.0f, coors->y + fy * 7.0f, coors->z + 1.0f};
        RequestModel_fn(p.a, 0);
        LoadAllRequestedModels_fn(true);  // bloqueante: espera a que cargue (ruta segura)
        void* veh = CreateCarForScript_fn(p.a, pos, 0);
        if (!veh) { Log("  !! generar vehiculo %d: CreateCarForScript devolvio NULL", p.a); break; }
        CWorld_Add_fn(veh);
        Log("  vehiculo generado: modelo %d en (%.1f, %.1f, %.1f)", p.a, pos.x, pos.y, pos.z);
        if (p.b == 1) {
            // "Entrar y reemplazar": NO hay warp directo en 2.10 (CPed::WarpPedIntoVehicle
            // no existe en libGTASA.so 2.10, verificado por nm). Se deja a CJ junto a la
            // puerta del conductor para que entre con el boton del juego.
            float lx = -cosf(heading), ly = sinf(heading);
            CVector door = {pos.x + lx * 2.5f, pos.y + ly * 2.5f, coors->z + 1.0f};
            if (CPed_Teleport_fn) {
                CPed_Teleport_fn(ped, door, 0);
                Log("  entrar: CJ junto a la puerta del conductor (warp directo no existe en 2.10)");
            }
        }
        break;
    }
    case P_REPAIR_VEHICLE: {
        if (!FindPlayerVehicle_fn) { Log("  !! reparar: FindPlayerVehicle sin resolver"); break; }
        void* veh = FindPlayerVehicle_fn(0, false);
        if (!veh) { Log("  reparar: CJ no va en vehiculo"); break; }
        if (!CVehicle_Fix_fn) { Log("  !! reparar: CVehicle::Fix sin resolver"); break; }
        CVehicle_Fix_fn(veh);
        *(float*)((char*)veh + 0x634) = 1000.0f;  // m_nHealth vehiculo ✅
        Log("  vehiculo reparado (Fix + salud 1000)");
        break;
    }
    case P_WANTED_SET: {
        void* w = PlayerWanted();
        if (!w) { Log("  !! busqueda: sin wanted"); break; }
        if (!CWanted_SetWantedLevel_fn) { Log("  !! busqueda: SetWantedLevel sin resolver"); break; }
        if (g_neverWanted) {  // fijar nivel choca con "nunca buscado": se apaga primero
            g_neverWanted = false;
            SetWantedMax(6);
            Log("  busqueda: 'nunca buscado' apagado para fijar nivel");
        }
        CWanted_SetWantedLevel_fn(w, p.a);
        Log("  busqueda: nivel %d", p.a);
        break;
    }
    case P_TELEPORT: {
        if (!ped) { Log("  !! teletransporte: sin jugador"); break; }
        if (!CPed_Teleport_fn) { Log("  !! teletransporte: CPed::Teleport sin resolver"); break; }
        CVector pos = {p.x, p.y, p.z + 1.0f};  // +1 en Z para no aparecer dentro del suelo
        if (p.area == 1) {
            // Liberty City es interior 1 (RE §7.3, candidatos sin probar en vivo):
            // m_areaCode @0x4B = 1 + CGame::currArea = 1 + Teleport(pos, 1).
            *(unsigned char*)((char*)ped + 0x4B) = 1;
            if (g_currArea) *g_currArea = 1;
            CPed_Teleport_fn(ped, pos, 1);
            g_inLC = true;
            Log("  teletransporte: Liberty City (%.2f, %.2f, %.2f) area=1 (m_areaCode+currArea, sin probar)", pos.x, pos.y, pos.z);
        } else {
            *(unsigned char*)((char*)ped + 0x4B) = 0;
            if (g_currArea) *g_currArea = 0;
            CPed_Teleport_fn(ped, pos, 0);
            g_inLC = false;
            Log("  teletransporte: (%.2f, %.2f, %.2f) area=0", pos.x, pos.y, pos.z);
        }
        break;
    }
    case P_CLOCK_SET: {
        if (!SetGameClock_fn) { Log("  !! hora: SetGameClock sin resolver"); break; }
        SetGameClock_fn((unsigned char)p.a, (unsigned char)p.b, 0);
        Log("  hora: %02d:%02d", p.a, p.b);
        break;
    }
    case P_WEATHER_SET: {
        if (!ForceWeatherNow_fn) { Log("  !! clima: ForceWeatherNow sin resolver"); break; }
        ForceWeatherNow_fn((short)p.a);
        Log("  clima: id %d", p.a);
        break;
    }
    case P_WEATHER_RELEASE: {
        if (!ReleaseWeather_fn) { Log("  !! clima local: ReleaseWeather sin resolver"); break; }
        ReleaseWeather_fn();
        Log("  clima: local (clima forzado liberado)");
        break;
    }
    case P_TOGGLE_GOD:
        g_godMode = !g_godMode;
        Log("  modo dios: %s (refill salud+chaleco cada frame; NO flag debug bDebugPlayerInvincible, sin verificar)",
            g_godMode ? "ON" : "OFF");
        break;
    case P_TOGGLE_NOTIRED:
        g_noTired = !g_noTired;
        Log("  correr sin cansarse: %s (DoesNotGetTired @0x188)", g_noTired ? "ON" : "OFF");
        break;
    case P_TOGGLE_NEVERWANTED: {
        g_neverWanted = !g_neverWanted;
        if (g_neverWanted) {
            SetWantedMax(0);
            void* w = PlayerWanted();
            if (w && CWanted_SetWantedLevel_fn) CWanted_SetWantedLevel_fn(w, 0);
            Log("  nunca buscado: ON (nivel 0 + maximo 0)");
        } else {
            SetWantedMax(6);
            Log("  nunca buscado: OFF (maximo restaurado a 6)");
        }
        break;
    }
    case P_TOGGLE_FREEZEWANTED: {
        g_freezeWanted = !g_freezeWanted;
        if (g_freezeWanted) {
            void* w = PlayerWanted();
            g_frozenWanted = w ? *(int32_t*)((char*)w + 0x00) : 0;  // m_nWantedLevel ✅
            Log("  bloquear busqueda: ON (nivel congelado en %d)", g_frozenWanted);
        } else {
            Log("  bloquear busqueda: OFF");
        }
        break;
    }
    case P_TOGGLE_VEHGOD:
        g_vehGod = !g_vehGod;
        Log("  modo dios vehiculo: %s (salud al maximo cada frame)", g_vehGod ? "ON" : "OFF");
        break;
    case P_TOGGLE_STOPTIME:
        g_stopTime = !g_stopTime;
        if (g_stopTime) g_fastClock = false;
        Log("  detener tiempo: %s (ms por minuto = 0, sin probar en vivo)", g_stopTime ? "ON" : "OFF");
        break;
    case P_TOGGLE_FASTCLOCK:
        g_fastClock = !g_fastClock;
        if (g_fastClock) g_stopTime = false;
        Log("  reloj rapido: %s (ms por minuto = 100, sin probar en vivo)", g_fastClock ? "ON" : "OFF");
        break;
    }
}

// ---- tick por cuadro (hilo del juego, hook de CClock::Update) ----
static void TickGame() {
    bool loading = g_loadingActive && *g_loadingActive;
    void* ped = loading ? nullptr : PlayerPed();
    g_inGame = (ped != nullptr);
    if (!g_inGame) return;

    // 1) pendientes (acciones de la UI).
    std::vector<Pending> todo;
    { std::lock_guard<std::mutex> lk(g_pendMtx); todo.swap(g_pending); }
    for (size_t i = 0; i < todo.size(); i++) ExecutePending(todo[i]);

    // 2) toggles por cuadro.
    if (g_godMode) {
        float mx = *(float*)((char*)ped + 0x6B0);
        if (mx <= 0) mx = 100.0f;
        *(float*)((char*)ped + 0x6AC) = mx;   // salud ✅
        *(float*)((char*)ped + 0x6B4) = 100.0f;  // chaleco ✅
        void* pi = PlayerInfo();
        if (pi) *(unsigned char*)((char*)pi + 0x18A) = 1;  // FireProof (RE §2.2)
    } else {
        void* pi = PlayerInfo();
        if (pi) *(unsigned char*)((char*)pi + 0x18A) = 0;
    }
    if (g_noTired) {
        void* pi = PlayerInfo();
        if (pi) *(unsigned char*)((char*)pi + 0x188) = 1;  // DoesNotGetTired ✅
    }
    if (g_neverWanted) {
        void* w = PlayerWanted();
        if (w && CWanted_SetWantedLevel_fn) CWanted_SetWantedLevel_fn(w, 0);
    }
    if (g_freezeWanted) {
        void* w = PlayerWanted();
        if (w) *(int32_t*)((char*)w + 0x00) = g_frozenWanted;  // m_nWantedLevel ✅
    }
    if (g_vehGod && FindPlayerVehicle_fn) {
        void* veh = FindPlayerVehicle_fn(0, false);
        if (veh) *(float*)((char*)veh + 0x634) = 1000.0f;  // salud vehiculo ✅
    }

    // 3) reloj (detener / rapido / normal).
    if (g_msPerGameMinute) {
        if (!g_msPerMinSavedOk) { g_msPerMinSaved = *g_msPerGameMinute; g_msPerMinSavedOk = true; }
        if (g_stopTime) *g_msPerGameMinute = 0;
        else if (g_fastClock) *g_msPerGameMinute = 100;
        else if (g_msPerMinSavedOk) *g_msPerGameMinute = g_msPerMinSaved;
    }

    // 4) dinero mostrado en el panel (lectura en el tick, no en el dibujo).
    g_moneyShown = ReadMoney();

    // 5) pausa mientras el panel esta abierto (patron VHudRadio).
    if (g_userPause) *g_userPause = g_panelOpen ? 1 : 0;
}

// ---- PatchGot: engancha eglSwapBuffers por la GOT (copiado de VHudRadio, probado) ----
static bool PatchGot(const char* libName, const char* sym, void* repl, void** orig) {
    struct Ctx { const char* lib; uintptr_t base; const ElfW(Phdr)* ph; int n; } c = {libName, 0, nullptr, 0};
    dl_iterate_phdr([](struct dl_phdr_info* i, size_t, void* d) -> int {
        Ctx* x = (Ctx*)d;
        if (i->dlpi_name && strstr(i->dlpi_name, x->lib)) { x->base = i->dlpi_addr; x->ph = i->dlpi_phdr; x->n = i->dlpi_phnum; return 1; }
        return 0; }, &c);
    if (!c.ph) return false;
    const ElfW(Dyn)* dyn = nullptr;
    for (int i = 0; i < c.n; i++) if (c.ph[i].p_type == PT_DYNAMIC) dyn = (const ElfW(Dyn)*)(c.base + c.ph[i].p_vaddr);
    if (!dyn) return false;
    auto fix = [&](uintptr_t p) { return p < c.base ? p + c.base : p; };
    const ElfW(Sym)* symtab = nullptr; const char* strtab = nullptr;
    const ElfW(Rela)* jmprel = nullptr; size_t jmpsz = 0; const ElfW(Rela)* rela = nullptr; size_t relasz = 0;
    for (; dyn->d_tag != DT_NULL; dyn++) switch (dyn->d_tag) {
        case DT_SYMTAB: symtab = (const ElfW(Sym)*)fix(dyn->d_un.d_ptr); break;
        case DT_STRTAB: strtab = (const char*)fix(dyn->d_un.d_ptr); break;
        case DT_JMPREL: jmprel = (const ElfW(Rela)*)fix(dyn->d_un.d_ptr); break;
        case DT_PLTRELSZ: jmpsz = dyn->d_un.d_val; break;
        case DT_RELA: rela = (const ElfW(Rela)*)fix(dyn->d_un.d_ptr); break;
        case DT_RELASZ: relasz = dyn->d_un.d_val; break;
        default: break; }
    if (!symtab || !strtab) return false;
    auto scan = [&](const ElfW(Rela)* r, size_t bytes) -> bool {
        if (!r) return false;
        for (size_t k = 0; k < bytes / sizeof(ElfW(Rela)); k++) {
            unsigned type = ELF64_R_TYPE(r[k].r_info); unsigned si = ELF64_R_SYM(r[k].r_info);
            if ((type != 1026 && type != 1025) || si == 0) continue;
            if (strcmp(strtab + symtab[si].st_name, sym) != 0) continue;
            void** slot = (void**)(c.base + r[k].r_offset);
            long pg = sysconf(_SC_PAGESIZE); uintptr_t page = (uintptr_t)slot & ~((uintptr_t)pg - 1);
            if (mprotect((void*)page, (size_t)pg, PROT_READ | PROT_WRITE) != 0) return false;
            *orig = *slot; *slot = repl; return true; }
        return false; };
    return scan(jmprel, jmpsz) || scan(rela, relasz);
}

// ---- hooks ----
static void CClock_Update_hook() {
    if (CClock_Update_orig) CClock_Update_orig();
    TickGame();  // hilo del juego: pendientes + toggles + pausa
}
static uintptr_t Touch_hook(int type, int idx, int x, int y) {
    // AND_TouchEvent, mapeo REAL (log de ARCX y VHudRadio, probado en el
    // teléfono de Daniel): type 2 = pulsar, 3 = mover, 1/4 = soltar.
    // v0.1.0 lo tenía al revés (1=pulsar, 2=soltar) y por eso el táctil
    // fallaba a veces: ImGui recibía el bajar al soltar y viceversa.
    if (g_touchLogCount < 30) { g_touchLogCount++; Log("  toque type=%d idx=%d x=%d y=%d", type, idx, x, y); }
    bool down = (type == 2), up = (type == 1 || type == 4);
    if (idx == 0 && g_enabled) {
        float s = g_scale;
        // Rect del botón MA del último cuadro (104*s, arriba a la derecha).
        bool inBtn = g_lastW > 0 && (float)x >= g_lastW - 116.0f * s && (float)x <= g_lastW - 12.0f * s &&
                     (float)y >= 96.0f * s && (float)y <= 200.0f * s;
        bool inPanel = g_panelOpen && g_panelW > 0 &&
                       (float)x >= g_panelX && (float)x <= g_panelX + g_panelW &&
                       (float)y >= g_panelY && (float)y <= g_panelY + g_panelH;
        if (down) g_touchOwned = inBtn || inPanel;
        if (g_touchOwned) {
            std::lock_guard<std::mutex> lk(g_inMtx);
            if (g_evs.size() < 128) {
                if (down) { g_evs.push_back({0, (float)x, (float)y}); g_evs.push_back({1, 0, 0}); }
                else if (up) { g_evs.push_back({0, (float)x, (float)y}); g_evs.push_back({2, 0, 0}); }
                else g_evs.push_back({0, (float)x, (float)y});
            }
            if (up) g_touchOwned = false;
            return 0;  // consumido por el botón/panel: el juego no lo ve
        }
        if (up) g_touchOwned = false;
    }
    // Panel abierto: los toques que no son del panel tampoco llegan al
    // juego (sus botones no se pueden pulsar por debajo del panel). PERO
    // las liberaciones (type 1/4) SI pasan: el toque que abrió el panel
    // llegó al juego como pulsación y su liberación debe llegar también.
    if (g_panelOpen && !up) return 0;
    return Touch_orig ? Touch_orig(type, idx, x, y) : 0;
}

// ---- UI: boton flotante "MA" + panel ----
static void DrawFloatingButton(float W, float H) {
    // v0.1.1: ya no depende de g_inGame (el tick puede no correr en pausa
    // o al cargar y el botón desaparecía). Solo se oculta cargando.
    if (!g_enabled || (g_loadingActive && *g_loadingActive)) return;
    // Esquina superior derecha, bajo la franja del HUD (dinero/reloj) para no
    // tapar el minimapa (arriba a la izquierda) ni los botones del juego.
    // v0.1.1: botón más grande (104*s) para que se pueda tocar bien.
    float s = g_scale;
    ImGui::SetNextWindowPos(ImVec2(W - 116.0f * s, 96.0f * s));
    ImGui::SetNextWindowSize(ImVec2(104.0f * s, 104.0f * s));
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                             ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
                             ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground;
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 100.0f / 255.0f, 200.0f / 255.0f, 0.85f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.0f, 120.0f / 255.0f, 230.0f / 255.0f, 0.95f));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 1, 1, 1));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 52.0f * s);
    ImGui::Begin("MAFloat", nullptr, flags);
    if (g_fontUI) ImGui::PushFont(g_fontUI);
    if (ImGui::Button(g_panelOpen ? "MA x" : "MA", ImVec2(104.0f * s, 104.0f * s))) {
        g_panelOpen = !g_panelOpen;
        Log("  boton MA: panel %s", g_panelOpen ? "abierto (juego en pausa)" : "cerrado (juego reanudado)");
        if (!g_panelOpen && g_userPause) *g_userPause = 0;  // reanudar ya, sin esperar al tick
    }
    if (g_fontUI) ImGui::PopFont();
    ImGui::End();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(3);
}

static void ToggleRow(const char* label, bool state, bool can, PKind toggleKind) {
    if (!can) { ImGui::TextDisabled("%s (sin simbolo)", label); return; }
    bool tmp = state;
    if (ImGui::Checkbox(label, &tmp) && tmp != state) Enqueue(toggleKind);
}

static void DrawPanel(float W, float H) {
    // v0.1.1: ya no depende de g_inGame (mismo motivo que el botón MA).
    if (!g_enabled || !g_panelOpen || (g_loadingActive && *g_loadingActive)) return;
    float s = g_scale;
    // v0.1.1: panel más ancho y más alto, con scroll si el contenido no cabe.
    float panelW = fminf(760.0f * s, W * 0.86f);
    float panelH = H * 0.92f;
    g_panelX = W * 0.04f; g_panelY = H * 0.04f; g_panelW = panelW; g_panelH = panelH;
    ImGui::SetNextWindowPos(ImVec2(g_panelX, g_panelY));
    ImGui::SetNextWindowSize(ImVec2(panelW, panelH));
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize |
                             ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings;
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.02f, 0.05f, 0.10f, 0.94f));
    ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.0f, 100.0f / 255.0f, 200.0f / 255.0f, 0.55f));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.0f, 120.0f / 255.0f, 230.0f / 255.0f, 0.75f));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0.0f, 120.0f / 255.0f, 230.0f / 255.0f, 0.9f));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.95f, 0.95f, 0.95f, 1.0f));
    ImGui::Begin("MA Trainer - v0.1.1-beta", nullptr, flags);
    if (ImGui::Button("Cerrar [X]", ImVec2(-1, 56.0f * s))) {
        g_panelOpen = false;
        if (g_userPause) *g_userPause = 0;
        Log("  panel cerrado (juego reanudado)");
    }
    ImGui::SameLine();
    ImGui::Text("MA Trainer 7.0 - v0.1.1-beta");
    ImGui::Separator();

    // ---- Personaje ----
    if (ImGui::CollapsingHeader("Personaje", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Text("Dinero: $%d", g_moneyShown);
        if (ImGui::Button("Salud llena")) Enqueue(P_HEALTH);
        ImGui::SameLine();
        if (ImGui::Button("Chaleco 100")) Enqueue(P_ARMOUR);
        ToggleRow("Modo dios (refill)", g_godMode, g_canPlayer, P_TOGGLE_GOD);
        ToggleRow("Correr sin cansarse", g_noTired, g_canMoney, P_TOGGLE_NOTIRED);
        if (ImGui::Button("+$100000")) Enqueue(P_MONEY_ADD, 100000);
        ImGui::SameLine();
        if (ImGui::Button("-$100000")) Enqueue(P_MONEY_ADD, -100000);
        ImGui::SameLine();
        if (ImGui::Button("Min $0")) Enqueue(P_MONEY_SET, 0);
        ImGui::SameLine();
        if (ImGui::Button("Max $999999999")) Enqueue(P_MONEY_SET, 999999999);
        if (!g_canMoney) ImGui::TextDisabled("Dinero: CWorld::Players sin resolver");
        ImGui::TextDisabled("Super salto (pendiente: sin multiplicador verificado)");
        ImGui::TextDisabled("Super golpe (pendiente: sin multiplicador verificado)");
        ImGui::TextDisabled("Nunca hambriento (pendiente: stat de hambre sin verificar)");
    }

    // ---- Vehiculos ----
    if (ImGui::CollapsingHeader("Vehiculos")) {
        static int spawnCat = 0;
        static int spawnMode = 0;  // 0 = delante, 1 = entrar y reemplazar
        ImGui::RadioButton("Generar delante", &spawnMode, 0);
        ImGui::SameLine();
        ImGui::RadioButton("Entrar y reemplazar", &spawnMode, 1);
        ImGui::TextDisabled("Entrar: CJ queda junto a la puerta (warp directo no existe en 2.10)");
        // Combo de categoria (nombres separados por \0 para ImGui::Combo).
        static char catBuf[512];
        static bool catBufBuilt = false;
        if (!catBufBuilt) {
            char* p = catBuf;
            for (int i = 0; i < kVehCatCount; i++) { size_t n = strlen(kVehCats[i].name); memcpy(p, kVehCats[i].name, n); p += n; *p++ = '\0'; }
            *p = '\0';
            catBufBuilt = true;
        }
        ImGui::Combo("Categoria", &spawnCat, catBuf);
        if (ImGui::BeginChild("VehList", ImVec2(0, 220.0f * s), true)) {
            const VehCat& cat = kVehCats[spawnCat];
            for (int i = 0; i < cat.count; i++) {
                char label[96];
                snprintf(label, sizeof label, "%s (%d)", cat.models[i].name, cat.models[i].id);
                if (ImGui::Button(label, ImVec2(-1, 0)))
                    Enqueue(P_SPAWN_VEHICLE, cat.models[i].id, spawnMode);
            }
        }
        ImGui::EndChild();
        if (ImGui::Button("Reparar vehiculo actual")) Enqueue(P_REPAIR_VEHICLE);
        ToggleRow("Modo dios vehiculo", g_vehGod, g_canRepair, P_TOGGLE_VEHGOD);
        ImGui::TextDisabled("Nunca quemarse (pendiente: sin simbolo directo)");
        ImGui::TextDisabled("Pesado (pendiente: sin multiplicador verificado)");
        if (!g_canSpawn) ImGui::TextDisabled("Generar: falta un simbolo de spawn");
    }

    // ---- Armas ----
    if (ImGui::CollapsingHeader("Armas")) {
        if (ImGui::Button("Pack 1")) Enqueue(P_WEAPON_PACK, 1);
        ImGui::SameLine();
        if (ImGui::Button("Pack 2")) Enqueue(P_WEAPON_PACK, 2);
        ImGui::SameLine();
        if (ImGui::Button("Pack 3")) Enqueue(P_WEAPON_PACK, 3);
        ImGui::SameLine();
        if (ImGui::Button("Pack 4")) Enqueue(P_WEAPON_PACK, 4);
        ImGui::SameLine();
        if (ImGui::Button("Quitar todas")) Enqueue(P_CLEAR_WEAPONS);
        if (ImGui::Button("Habilidad pobre")) Enqueue(P_SKILL, 0);
        ImGui::SameLine();
        if (ImGui::Button("Habilidad gangster")) Enqueue(P_SKILL, 1);
        ImGui::SameLine();
        if (ImGui::Button("Habilidad sicario")) Enqueue(P_SKILL, 2);
        ImGui::TextDisabled("Sin recarga (pendiente: sin simbolo directo)");
        if (ImGui::BeginChild("WeaponList", ImVec2(0, 260.0f * s), true)) {
            for (int i = 0; i < kWeaponCount; i++) {
                char label[96];
                snprintf(label, sizeof label, "Dar %s (%d)", kWeapons[i].name, kWeapons[i].id);
                if (ImGui::Button(label, ImVec2(-1, 0)))
                    Enqueue(P_GIVE_WEAPON, kWeapons[i].id);
            }
        }
        ImGui::EndChild();
        if (!g_canWeapons) ImGui::TextDisabled("Armas: GiveWeapon sin resolver");
    }

    // ---- Busqueda ----
    if (ImGui::CollapsingHeader("Busqueda")) {
        ToggleRow("Nunca buscado", g_neverWanted, g_canWanted, P_TOGGLE_NEVERWANTED);
        ToggleRow("Bloquear busqueda (congelar nivel actual)", g_freezeWanted, g_canWanted, P_TOGGLE_FREEZEWANTED);
        for (int lvl = 0; lvl <= 6; lvl++) {
            char label[16];
            snprintf(label, sizeof label, "Nivel %d", lvl);
            if (ImGui::Button(label, ImVec2(72.0f * s, 0))) Enqueue(P_WANTED_SET, lvl);
            if (lvl < 6) ImGui::SameLine();
        }
        if (!g_canWanted) ImGui::TextDisabled("Busqueda: simbolos de wanted sin resolver");
    }

    // ---- Teletransporte ----
    if (ImGui::CollapsingHeader("Teletransporte")) {
        for (int i = 0; i < kTeleCount; i++) {
            if (ImGui::Button(kTeles[i].name, ImVec2(-1, 0)))
                Enqueue(P_TELEPORT, 0, 0, kTeles[i].x, kTeles[i].y, kTeles[i].z, kTeles[i].area);
        }
        if (g_inLC) {
            if (ImGui::Button("Volver a Los Santos (Grove St)", ImVec2(-1, 0)))
                Enqueue(P_TELEPORT, 0, 0, kTeles[0].x, kTeles[0].y, kTeles[0].z, 0);
        }
        ImGui::TextDisabled("Al marcador (pendiente: simbolo del marcador sin confirmar)");
        if (!g_canTeleport) ImGui::TextDisabled("Teletransporte: CPed::Teleport sin resolver");
    }

    // ---- Tiempo ----
    if (ImGui::CollapsingHeader("Tiempo")) {
        if (ImGui::Button("06:00")) Enqueue(P_CLOCK_SET, 6, 0);
        ImGui::SameLine();
        if (ImGui::Button("12:00")) Enqueue(P_CLOCK_SET, 12, 0);
        ImGui::SameLine();
        if (ImGui::Button("18:00")) Enqueue(P_CLOCK_SET, 18, 0);
        ImGui::SameLine();
        if (ImGui::Button("23:00")) Enqueue(P_CLOCK_SET, 23, 0);
        static int hour = 12, minute = 0;
        ImGui::SliderInt("Hora", &hour, 0, 23);
        ImGui::SliderInt("Minuto", &minute, 0, 59);
        if (ImGui::Button("Aplicar hora")) Enqueue(P_CLOCK_SET, hour, minute);
        ToggleRow("Detener tiempo", g_stopTime, g_canClock, P_TOGGLE_STOPTIME);
        ToggleRow("Reloj rapido", g_fastClock, g_canClock, P_TOGGLE_FASTCLOCK);
        if (!g_canClock) ImGui::TextDisabled("Tiempo: simbolos de reloj sin resolver");
    }

    // ---- Clima ----
    if (ImGui::CollapsingHeader("Clima")) {
        for (int i = 0; i < kClimateCount; i++) {
            if (ImGui::Button(kClimates[i].name, ImVec2(190.0f * s, 0)))
                Enqueue(P_WEATHER_SET, kClimates[i].id);
            if ((i % 2) == 0) ImGui::SameLine();
        }
        if (ImGui::Button("Local (quitar clima forzado)", ImVec2(-1, 0)))
            Enqueue(P_WEATHER_RELEASE);
        if (!g_canWeather) ImGui::TextDisabled("Clima: ForceWeatherNow sin resolver");
    }

    ImGui::Separator();
    ImGui::TextDisabled("MA Trainer 7.0 de M. Akmarullah - v0.1.1-beta por Hunter09");
    ImGui::TextDisabled("Log: MATrainer/MATrainerLog.txt");
    ImGui::End();
    ImGui::PopStyleColor(5);
}

// ---- Swap hook: aqui vive ImGui (patron VHudRadio) ----
static EGLBoolean Swap_hook(EGLDisplay dpy, EGLSurface surf) {
    g_swapFrame++;
    EGLint w = 0, h = 0;
    eglQuerySurface(dpy, surf, EGL_WIDTH, &w);
    eglQuerySurface(dpy, surf, EGL_HEIGHT, &h);
    if (g_enabled && !g_failed && w > 0 && h > 0) {
        if (!g_inited) {
            // No iniciar mientras carga la partida (patron VHudRadio v2.48).
            if (g_loadingActive && *g_loadingActive) goto swap;
            // v0.1.1: escala mínima 1.5 (antes 1.0: la letra quedaba chiquita
            // en el teléfono) y tope 2.2.
            g_scale = fminf(fmaxf(fminf((float)w / 1280.0f, (float)h / 720.0f), 1.5f), 2.2f);
            ImGui::CreateContext();
            ImGuiIO& io = ImGui::GetIO();
            io.IniFilename = nullptr; io.LogFilename = nullptr;
            io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
            ImGui::StyleColorsDark();
            static const ImWchar kGlyphRanges[] = { 0x0020, 0x00FF, 0x0100, 0x017F, 0x0400, 0x04FF, 0 };
            io.Fonts->AddFontDefault();
            const char* titlePath = nullptr;
            for (const char* fp : {"/system/fonts/RobotoCondensed-Bold.ttf", "/system/fonts/Roboto-Bold.ttf", "/system/fonts/DroidSans-Bold.ttf"}) {
                g_fontTitle = io.Fonts->AddFontFromFileTTF(fp, 72.0f * g_scale, nullptr, kGlyphRanges);
                if (g_fontTitle) { titlePath = fp; Log("  fuente del titulo: %s (escala %.2f)", fp, g_scale); break; }
            }
            if (titlePath) g_fontUI = io.Fonts->AddFontFromFileTTF(titlePath, 36.0f * g_scale, nullptr, kGlyphRanges);
            if (!ImGui_ImplOpenGL3_Init(nullptr)) { Log("  !! ImGui_ImplOpenGL3_Init fallo"); g_failed = true; goto swap; }
            g_inited = true;
            Log("  ImGui listo (%.0fx%.0f)", (float)w, (float)h);
        }
        ImGuiIO& io = ImGui::GetIO();
        static auto last = std::chrono::steady_clock::now();
        auto now = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(now - last).count(); last = now;
        io.DeltaTime = dt > 0.0001f ? dt : 1.0f / 60.0f;
        io.DisplaySize = ImVec2((float)w, (float)h);
        g_lastW = (float)w; g_lastH = (float)h;
        // Eventos de toque -> ratón de ImGui (patrón ARCX/VHudRadio):
        // kind 0 = posición, 1 = pulsar, 2 = soltar (con su posición).
        // Al soltar, el ratón se limpia para que no quede un botón "pulsado".
        std::vector<TouchEv> evs; { std::lock_guard<std::mutex> lk(g_inMtx); evs.swap(g_evs); }
        for (size_t i = 0; i < evs.size(); i++) {
            if (evs[i].kind == 0) io.AddMousePosEvent(evs[i].x, evs[i].y);
            else if (evs[i].kind == 1) io.AddMouseButtonEvent(0, true);
            else if (evs[i].kind == 2) { io.AddMousePosEvent(evs[i].x, evs[i].y); io.AddMouseButtonEvent(0, false); io.AddMousePosEvent(-FLT_MAX, -FLT_MAX); }
        }
        ImGui_ImplOpenGL3_NewFrame();
        ImGui::NewFrame();
        DrawFloatingButton((float)w, (float)h);
        DrawPanel((float)w, (float)h);
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        // El panel se cerro desde la UI: reanudar ya (el tick podria no correr
        // mientras el juego esta en pausa).
        if (g_panelWasOpen && !g_panelOpen && g_userPause) *g_userPause = 0;
        g_panelWasOpen = g_panelOpen;
    }
swap:
    return Swap_orig ? Swap_orig(dpy, surf) : EGL_TRUE;
}

extern "C" void OnModLoad() {
    {
        FILE* cf = fopen("/proc/self/cmdline", "rb");
        if (cf) {
            char cmd[256] = {0};
            size_t n = fread(cmd, 1, sizeof(cmd) - 1, cf);
            fclose(cf);
            if (n > 0) {
                std::string c(cmd);
                if (c.rfind("com.rockstargames.gtasa", 0) == 0 && c.size() < 64) g_pkgName = c;
            }
        }
        Log("  paquete del juego: %s", g_pkgName.c_str());
    }
    std::string kFilesDirs[] = {
        "/storage/emulated/0/Android_unprotected/data/" + g_pkgName + "/files",
        "/storage/emulated/0/Android/data/" + g_pkgName + "/files",
        "/sdcard/Android/data/" + g_pkgName + "/files",
        "/storage/self/primary/Android/data/" + g_pkgName + "/files",
    };
    std::string files;
    for (size_t i = 0; i < sizeof(kFilesDirs) / sizeof(kFilesDirs[0]); i++) {
        struct stat st;
        if (stat(kFilesDirs[i].c_str(), &st) == 0) { files = kFilesDirs[i]; break; }
    }
    if (files.empty()) files = kFilesDirs[1];
    g_gameFilesDir = files;
    g_maDir = files + "/MATrainer";
    mkdir(g_maDir.c_str(), 0755);
    g_logPath = g_maDir + "/MATrainerLog.txt";
    { FILE* f = fopen(g_logPath.c_str(), "w"); if (f) { fprintf(f, "# MATrainerLog - MATrainer Android %s\n", MATRAINER_VERSION); fclose(f); } }
    LoadCfg();
    Log("== MATrainer Android %s cargado (v0.1: nucleo) ==", MATRAINER_VERSION);
    Log("  MA Trainer 7.0 original de M. Akmarullah; publicar requiere su permiso");
    Log("  modo dios = refill salud+chaleco cada frame (NO flag debug bDebugPlayerInvincible, sin verificar)");

    void* h = aml->GetLibHandle("libGTASA.so");
    #define SYM(var, name) do { *(void**)&var = (void*)aml->GetSym(h, name); Log("  %s %s", var ? "ok    " : "FALTA " , name); } while (0)
    SYM(FindPlayerPed_fn, "_Z13FindPlayerPedi");
    SYM(FindPlayerVehicle_fn, "_Z17FindPlayerVehicleib");
    SYM(FindPlayerCoors_fn, "_Z15FindPlayerCoorsi");
    SYM(FindPlayerWanted_fn, "_Z16FindPlayerWantedi");
    SYM(g_players, "_ZN6CWorld7PlayersE");
    SYM(GiveWeapon_fn, "_ZN4CPed10GiveWeaponE11eWeaponTypejb");
    SYM(ClearWeapons_fn, "_ZN4CPed12ClearWeaponsEv");
    SYM(SetWeaponSkill_fn, "_ZN4CPed14SetWeaponSkillE11eWeaponTypea");
    SYM(CWanted_SetWantedLevel_fn, "_ZN7CWanted14SetWantedLevelEi");
    SYM(CWanted_SetMaxWanted_fn, "_ZN7CWanted21SetMaximumWantedLevelEi");
    SYM(ForceWeatherNow_fn, "_ZN8CWeather15ForceWeatherNowEs");
    SYM(ReleaseWeather_fn, "_ZN8CWeather14ReleaseWeatherEv");
    SYM(SetGameClock_fn, "_ZN6CClock12SetGameClockEhhh");
    SYM(g_msPerGameMinute, "_ZN6CClock29ms_nMillisecondsPerGameMinuteE");
    SYM(RequestModel_fn, "_ZN10CStreaming12RequestModelEii");
    SYM(LoadAllRequestedModels_fn, "_ZN10CStreaming22LoadAllRequestedModelsEb");
    SYM(CreateCarForScript_fn, "_ZN8CCarCtrl18CreateCarForScriptEi7CVectorh");
    SYM(CWorld_Add_fn, "_ZN6CWorld3AddEP7CEntity");
    SYM(CVehicle_Fix_fn, "_ZN8CVehicle3FixEv");
    SYM(CPed_Teleport_fn, "_ZN4CPed8TeleportE7CVectorh");
    SYM(g_userPause, "_ZN6CTimer11m_UserPauseE");
    SYM(g_loadingActive, "_ZN14CLoadingScreen9m_bActiveE");
    SYM(g_currArea, "_ZN5CGame8currAreaE");
    #undef SYM

    // Capacidades: una fila apagada = su simbolo FALTA (nunca se llama sin el).
    g_canPlayer = FindPlayerPed_fn != nullptr;
    g_canMoney = g_players != nullptr;
    g_canWeapons = GiveWeapon_fn != nullptr;
    g_canWanted = FindPlayerWanted_fn != nullptr && CWanted_SetWantedLevel_fn != nullptr;
    g_canSpawn = RequestModel_fn && LoadAllRequestedModels_fn && CreateCarForScript_fn &&
                 CWorld_Add_fn && FindPlayerCoors_fn;
    g_canRepair = FindPlayerVehicle_fn != nullptr && CVehicle_Fix_fn != nullptr;
    g_canWeather = ForceWeatherNow_fn != nullptr;
    g_canClock = SetGameClock_fn != nullptr;
    g_canTeleport = CPed_Teleport_fn != nullptr;
    Log("  capacidades: jugador=%d dinero=%d armas=%d busqueda=%d spawn=%d reparar=%d clima=%d reloj=%d teletransporte=%d",
        (int)g_canPlayer, (int)g_canMoney, (int)g_canWeapons, (int)g_canWanted, (int)g_canSpawn,
        (int)g_canRepair, (int)g_canWeather, (int)g_canClock, (int)g_canTeleport);
    if (g_msPerGameMinute) {
        g_msPerMinSaved = *g_msPerGameMinute;
        g_msPerMinSavedOk = true;
        Log("  ms por minuto de juego original: %u", g_msPerMinSaved);
    }

    // Hook del tick (hilo del juego): CClock::Update corre cada cuadro en partida.
    void* clk = (void*)aml->GetSym(h, "_ZN6CClock6UpdateEv");
    Log("  %s CClock::Update (tick del trainer)", clk ? "ok" : "FALTA");
    if (clk) aml->Hook(clk, (void*)CClock_Update_hook, (void**)&CClock_Update_orig);
    else Log("  !! sin tick: ninguna accion del trainer se ejecutara");

    void* touch = (void*)aml->GetSym(h, "_Z14AND_TouchEventiiii");
    Log("  %s AND_TouchEvent", touch ? "ok" : "FALTA");
    if (touch) aml->Hook(touch, (void*)Touch_hook, (void**)&Touch_orig);

    bool got = PatchGot("libGTASA.so", "eglSwapBuffers", (void*)Swap_hook, (void**)&Swap_orig);
    Log("  eglSwapBuffers por GOT: %s", got ? "ok" : "no encontrado");
    if (!got) {
        void* fn = dlsym(RTLD_DEFAULT, "eglSwapBuffers");
        if (fn) { aml->Hook(fn, (void*)Swap_hook, (void**)&Swap_orig); Log("  eglSwapBuffers por hook directo"); }
        else Log("  !! no se pudo enganchar eglSwapBuffers: el panel no se dibujara");
    }
    Log("  MATrainer %s listo: boton MA en partida para abrir el panel", MATRAINER_VERSION);
}

ON_MOD_UNLOAD()
{
    Log("  MATrainer %s descargado (limpieza)", MATRAINER_VERSION);
    // Restaurar lo que el tick pudo haber dejado cambiado.
    if (g_userPause) *g_userPause = 0;
    if (g_msPerGameMinute && g_msPerMinSavedOk) *g_msPerGameMinute = g_msPerMinSaved;
    if (g_neverWanted) {
        void* w = PlayerWanted();
        if (w && CWanted_SetMaxWanted_fn) CWanted_SetMaxWanted_fn(w, 6);
    }
    g_panelOpen = false;
    g_godMode = g_noTired = g_neverWanted = g_freezeWanted = false;
    g_vehGod = g_stopTime = g_fastClock = false;
    if (g_inited) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui::DestroyContext();
        g_inited = false;
        Log("  ImGui cerrado");
    }
}
