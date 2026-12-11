// VehFlowPlus 1.5 (reescrita em C++): empurrar moto (BikePush) para GTA SA Android 64 bits (2.10), AML.
// Estagio 1: esqueleto + INI bilingue + log VehFlowPlus.log + empurrar moto com animacoes e IK das maos.
// Base: BikePush 0.10 (fonte do autor, ARM32) portado para ARM64 + comportamento do VehFlow+ 0.64 (engenharia reversa).
#include <mod/amlmod.h>
#include <mod/logger.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <cmath>
#include <ctime>
#include <string>
#include <map>
#include <android/log.h>
#include <sys/stat.h>

MYMOD(net.vehflowplus, VehFlowPlus, 1.5, BikePush project)

extern const unsigned char bikepush_ifp[];
extern const unsigned int bikepush_ifp_len;

typedef unsigned int u32;
typedef unsigned char u8;
struct Vec { float x, y, z; };
static uintptr_t base = 0;

#define AT(p, off, T) (*(T*)((char*)(p) + (off)))

// ---------------------------------------------------------------- offsets libGTASA 2.10 arm64
// (todos verificados no DWARF / desmontagem; ver vfp/re)
enum : u32 {
    O_FINDPLAYERPED = 0x4efae0, O_FINDPLAYERVEH = 0x4efdec, O_ISALIVE = 0x59afc8, O_INCONTROL = 0x597a0c,
    O_FINDRANGE = 0x50d01c, O_GETVEHREF = 0x4f23bc, O_GETVEH = 0x4f23f4,
    O_MOVEFORCE = 0x4e0de0, O_ADDMOVING = 0x4e0bbc, O_GETPAD = 0x4db628, O_LEFTANALOG = 0x4dcc08,
    O_SETSTATIC = 0x33ad14, O_ROTZ = 0x537958, O_MATUPDATE = 0x53757c, O_UPDATEFRAME = 0x4cbaec,
    O_REMOVEADD = 0x4e08d0, O_LOS = 0x5075a4,
    O_STREAMOPEN = 0x280e44, O_STREAMCLOSE = 0x280d24, O_LOADIFP = 0x46776c, O_GETBLOCK = 0x4668f0,
    O_GETBLOCKIDX = 0x46695c, O_ADDBLOCKREF = 0x4688b4, O_GETANIM = 0x466a3c, O_BLENDANIM = 0x466d8c,
    O_GETASSOC = 0x46aaf4, O_SETBLENDTO = 0x4620d0, O_CLUMPREADY = 0x46a974, O_FIRSTASSOC = 0x46623c, O_NEXTASSOC = 0x46adac,
    O_GETHIER = 0x6f54cc, O_BONEIDX = 0x255be8, O_MATARRAY = 0x255b68, O_FRAMENAME = 0x45be78,
    O_FRAMELTM = 0x26fe10, O_RWMATUPD = 0x27e218,
    // hooks
    H_PROCESS = 0x4d62d4, H_PADX = 0x4dcd40, H_PADY = 0x4dcdd4, H_DUCK = 0x4decb4, H_EXITVEH = 0x4dd844, H_MOVEANIM = 0x5c1170,
    H_PEDCOL = 0x5996dc, H_PEDRENDER = 0x59d3b8, H_BIKEAI = 0x6856b4, H_BIKEPRE = 0x6860c8, H_BIKECOL = 0x686dac,
    // dados
    D_TIME_MS = 0xbdc558, D_TIME_STEP = 0xbdc580, D_PAUSE_USER = 0xbdc594, D_PAUSE_CODE = 0xbdc595,
    D_NUMANIMS = 0xba88a0, D_NUMBLOCKS = 0xba88a4, D_MODELINFO = 0xb666e0,
    // vtable CBike
    VT_CBIKE = 0x83be40,
};

// campos
enum : int {
    F_RWOBJ = 0x20, F_MODEL = 0x32, F_MAT = 0x18, F_SIMPOS = 0x08,
    F_MOVE = 0x68, F_TURN = 0x74, F_MASS = 0xB0,
    F_DRIVER = 0x5A0, F_PASSENGERS_END = 0x5E8,
    F_VEHFLAGS = 0x568, F_STEER = 0x600, F_GAS = 0x608, F_BRAKE = 0x60C, F_FORK = 0x994, F_LEAN = 0x7A8,
    F_PEDHEAD = 0x6C4, F_PEDHEADD = 0x6C8,
    F_ASSOC_DELTA = 0x34, F_ASSOC_SPEED = 0x3C, F_ASSOC_FLAGS = 0x46,
    F_MI_VEHSTRUCT = 0x90, F_VS_HANDREST = 0x78,
};

// ---------------------------------------------------------------- log + config
static FILE* g_log = nullptr;
static int g_logToFile = 1, g_enableLogs = 1;
static const char* kPkgs[] = {"com.rockstargames.gta64", "com.rockstargames.gtasa"};

static void Log(const char* fmt, ...)
{
    char buf[512];
    va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof(buf), fmt, ap); va_end(ap);
    __android_log_print(ANDROID_LOG_INFO, "VehFlowPlus", "%s", buf);
    if (g_log)
    {
        time_t t = time(nullptr); struct tm tmv; localtime_r(&t, &tmv);
        fprintf(g_log, "[%02d:%02d:%02d] %s\n", tmv.tm_hour, tmv.tm_min, tmv.tm_sec, buf);
        fflush(g_log);
    }
}
static void LogV(const char* fmt, ...)   // detalhado, so com EnableLogs=1
{
    if (!g_enableLogs) return;
    char buf[512];
    va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof(buf), fmt, ap); va_end(ap);
    Log("%s", buf);
}

static std::string g_ini;      // caminho achado do .ini
static std::string g_logPath;

static bool FileExists(const std::string& p) { struct stat st; return stat(p.c_str(), &st) == 0; }

static void FindPaths()
{
    std::string cands[12]; int n = 0;
    for (auto pkg : kPkgs)
    {
        cands[n++] = std::string("/storage/emulated/0/Android_unprotected/data/") + pkg + "/configs";
        cands[n++] = std::string("/storage/emulated/0/Android/data/") + pkg + "/configs";
    }
    if (aml && aml->GetConfigPath()) cands[n++] = aml->GetConfigPath();
    for (int i = 0; i < n; i++)
        if (FileExists(cands[i] + "/VehFlow+.ini")) { g_ini = cands[i] + "/VehFlow+.ini"; break; }
}

static void OpenLog()
{
    if (!g_logToFile) return;
    std::string c[8]; int n = 0;
    for (auto pkg : kPkgs)
    {
        c[n++] = std::string("/storage/emulated/0/Android_unprotected/data/") + pkg + "/configs/VehFlowPlus.log";
        c[n++] = std::string("/storage/emulated/0/Android/data/") + pkg + "/files/VehFlowPlus.log";
    }
    c[n++] = "/sdcard/VehFlowPlus.log";
    for (int i = 0; i < n && !g_log; i++)
    {
        g_log = fopen(c[i].c_str(), "w");
        if (g_log) g_logPath = c[i];
    }
}

static std::map<std::string, std::string> g_kv;
static std::string Lower(std::string s) { for (auto& c : s) c = (char)tolower((unsigned char)c); return s; }
static void ReadIni()
{
    if (g_ini.empty()) return;
    FILE* f = fopen(g_ini.c_str(), "r");
    if (!f) return;
    char line[512];
    while (fgets(line, sizeof(line), f))
    {
        char* p = line; while (*p == ' ' || *p == '\t') p++;
        if (!*p || *p == ';' || *p == '#' || *p == '[' || *p == '\n' || *p == '\r') continue;
        char* eq = strchr(p, '='); if (!eq) continue;
        *eq = 0; char* k = p; char* v = eq + 1;
        char* e = k + strlen(k); while (e > k && (e[-1] == ' ' || e[-1] == '\t')) *--e = 0;
        while (*v == ' ' || *v == '\t') v++;
        char* ve = v + strlen(v); while (ve > v && (ve[-1] == ' ' || ve[-1] == '\t' || ve[-1] == '\n' || ve[-1] == '\r')) *--ve = 0;
        for (char* q = v; *q; q++) if (*q == ',') *q = '.';  // aceita virgula decimal
        g_kv[Lower(k)] = v;
    }
    fclose(f);
}
static bool GetI(const char* key, int def) { auto it = g_kv.find(Lower(key)); return it == g_kv.end() ? def : atoi(it->second.c_str()); }
static int GetBool(const char* key, int def) { return GetI(key, def) != 0; }
static float GetF(const char* key, float def, float lo, float hi)
{
    auto it = g_kv.find(Lower(key)); float v = def;
    if (it != g_kv.end()) v = (float)atof(it->second.c_str());
    if (v < lo || v > hi) { float c = v < lo ? lo : hi; Log("WARNING: %s=%.3f fora do permitido (%.2f a %.2f); usando %.3f", key, v, lo, hi, c); v = c; }
    return v;
}

struct Cfg {
    int wakeEngine = 1; int releaseMs = 350; float startSpeed = 0.6f; float pedFwd = -0.15f; float barDir = 1.0f; int enabled = 1, customVeh = 1, quad = 1, ignoreWeight = 0, ignoreGravity = 1, handIK = 1, fixShoulders = 1, fixShadow = 1;
    float fwdMul = 1, revMul = 1, weightInf = 1.4f, uphill = 1, downhill = 1, steerSens = 1, deadzone = 0.2f;
} C;

static void LoadCfg()
{
    ReadIni();
    g_enableLogs = GetBool("EnableLogs", 1);
    g_logToFile = GetBool("LogToFile", 1);
    C.enabled = GetBool("Enabled", 1);
    C.customVeh = GetBool("EnableCustomVehicles", 1);
    C.quad = GetBool("EnableQuadbike", 1);
    C.ignoreWeight = GetBool("IgnoreBikeWeight", 0);
    C.wakeEngine = GetBool("WorkWithEngineOff", 1);
    C.ignoreGravity = GetBool("IgnoreGravity", 1);
    C.fwdMul = GetF("ForwardSpeedMultiplier", 1, 0.5f, 1.5f);
    C.revMul = GetF("ReverseSpeedMultiplier", 1, 0.5f, 1.5f);
    C.weightInf = GetF("WeightInfluence", 1.4f, 0, 2);
    C.uphill = GetF("UphillResistance", 1, 0, 2);
    C.downhill = GetF("DownhillAssistance", 1, 0, 2);
    C.steerSens = GetF("SteeringSensitivity", 1, 0.5f, 1.5f);
    C.handIK = GetBool("EnableHandIK", 1);
    C.fixShoulders = GetBool("FixShoulders", 1);
    C.fixShadow = GetBool("FixPedShadow", 1);
    C.deadzone = GetF("AnalogDeadzone", 0.2f, 0.05f, 0.45f);
    C.barDir = GetF("HandlebarDirection", 1.0f, -1.0f, 1.0f) < 0 ? -1.0f : 1.0f;
    C.pedFwd = GetF("PedForwardFromSeat", -0.15f, -0.5f, 0.8f);
    C.startSpeed = GetF("StartAnimationSpeed", 0.6f, 0.3f, 1.5f);
    C.releaseMs = (int)GetF("ReleaseAnimationMs", 350, 0, 1500);
}

// ---------------------------------------------------------------- funcoes do jogo
static void* (*FindPlayerPed)(int);
static void* (*FindPlayerVehicle)(int, bool);
static bool (*PedAlive)(void*);
static bool (*PedInControl)(void*);
static void (*FindRange)(const Vec*, float, bool, short*, short, void**, bool, bool, bool, bool, bool);
static int (*GetVehRef)(void*);
static void* (*GetVeh)(int);
static void (*MoveForce)(void*, Vec);
static void (*AddMoving)(void*);
static void* (*GetPad)(int);
static void (*LeftAnalog)(void*, float*);
static void (*SetStatic)(void*, bool);
static void (*RotZ)(void*, float);
static void (*MatUpdate)(void*);
static void (*UpdateFrame)(void*);
static void (*RemoveAdd)(void*);
static bool (*LineClear)(const Vec*, const Vec*, bool, bool, bool, bool, bool, bool, bool);
static void* (*StreamOpen)(int, int, const void*);
static int (*StreamClose)(void*, void*);
static void (*LoadIFP)(void*, bool, const char (*)[32]);
static void* (*GetBlock)(const char*);
static int (*GetBlockIdx)(const char*);
static void (*AddBlockRef)(int);
static void* (*GetAnim)(const char*, const void*);
static void* (*BlendAnim)(void*, void*, int, float);
static void* (*GetAssoc)(void*, const char*);
static void* (*FirstAssoc)(void*);
static void* (*NextAssoc)(void*);
static void (*SetBlendTo)(void*, float, float);
static bool (*ClumpReady)(void*);
static void* (*GetHier)(void*);
static int (*BoneIdx)(void*, int);
static float* (*MatArray)(void*);
static void* (*FrameByName)(void*, const char*);
static float* (*FrameLTM)(void*);
static void (*RwMatUpdate)(float*);
static void** g_modelInfo;

#define BIND(v, off) (*(void**)&(v) = (void*)(base + (off)))

static float clamp(float a, float lo, float hi) { return a < lo ? lo : a > hi ? hi : a; }
static float absf(float x) { return x < 0 ? -x : x; }
static float root(float x) { return sqrtf(x); }
static float sq(float x) { return x * x; }
#include "grip_ik.h"

static float g_ss() { return C.startSpeed / 0.6f; }
static float g_stepTicks() { return 40.0f / g_ss(); }
static float g_reachTicks() { return g_stepTicks() + 55.0f / g_ss(); }
static float g_gate() { return fminf(g_reachTicks() + 30.0f / g_ss(), 130.0f); }
static u32 Now() { return *(u32*)(base + D_TIME_MS); }
static float* Matrix(void* e) { return AT(e, F_MAT, float*); }
static Vec Position(void* e) { float* m = Matrix(e); return m ? Vec{m[12], m[13], m[14]} : AT(e, F_SIMPOS, Vec); }
static Vec Velocity(void* e) { return AT(e, F_MOVE, Vec); }
static void* Clump(void* p) { return p ? AT(p, F_RWOBJ, void*) : nullptr; }

// ---------------------------------------------------------------- estado
static const char* kClip[17] = {"push_start", "push_idle", "push_walk", "push_back", "push_left", "push_right", "push_end", "push_reach", "push_leave", "push_lin_l", "push_lin_r", "push_lout_l", "push_lout_r", "push_step_in", "push_exit_step", "push_walkin", "push_walkout"};
static void* g_clips[17];
static bool IsEndClip(int i) { return i == 6 || i == 8 || i == 14; }
static int g_transClip = -1; static u32 g_transUntil; static u32 g_endMid, g_endMid2; static void* g_cleanPed; static u32 g_cleanUntil;
static bool g_anchorOk; static Vec g_anchor;
static float g_tPitch, g_tRoll, g_tTwist;   // inclinacao do tronco (rad)
static bool g_ready, g_animReady, g_animTried;
static int g_active = -1;
static void* g_ped; static void* g_bike;
static bool g_neutral = true, g_moving;
static float g_throttle, g_steer, g_ramp, g_pitch, g_visSteer, g_target, g_ticks;
static float g_holdSide = -0.47f, g_holdFwd = 0.36f;
static float g_lastLinkX, g_lastLinkY; static bool g_linked;
static int g_tc[22] = {-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2};
static int g_curClip = -1; static u32 g_clipSince; static int g_turnState;
static short g_rawX, g_rawY;
static u32 g_lastToggle, g_nextDiag; static bool g_hadToggle;
static void* g_endPed; static u32 g_endUntil;
static bool g_engOrig; static bool g_lockOn; static float g_lockX, g_lockY;
static bool g_endInput; static u32 g_endAt;   // jogador mexeu o analogico durante a saida
static int g_relRef = -1; static void *g_relBike, *g_relPed; static u32 g_relUntil, g_relHold; static float g_relX, g_relY;   // apos soltar: moto fica parada onde esta
static bool Settling(void* a, void* b) { return g_relUntil && ((a == g_relPed && b == g_relBike) || (a == g_relBike && b == g_relPed)); }
static bool g_firstProcess;
static u32 g_aiCount, g_brakeCount, g_pairSkipped;
static u32 g_gripLog; static void* g_lastGripBike;

static bool IsBikeVtable(void* v) { return v && (*(uintptr_t*)v - base) == VT_CBIKE; }
static bool ValidBike(void* v)
{
    if (!IsBikeVtable(v)) return false;
    for (int o = F_DRIVER; o < F_PASSENGERS_END; o += 8) if (AT(v, o, void*)) return false;
    float* m = Matrix(v);
    return m && m[10] > 0.65f;
}
static bool ValidPlayer(void* p) { return p && PedAlive(p) && PedInControl(p) && !FindPlayerVehicle(-1, false) && Matrix(p); }

// ---------------------------------------------------------------- animacoes
static bool EnsureAnimations()
{
    void* b = GetBlock("bikepush");
    if (g_animReady && b && AT(b, 0x10, u8)) return true;
    g_animReady = false;
    if (g_animTried && !b) return false;
    if (!b || !AT(b, 0x10, u8))
    {
        if (g_animTried) return false;
        g_animTried = true;
        int n = *(int*)(base + D_NUMANIMS), blocks = *(int*)(base + D_NUMBLOCKS);
        if (n <= 0 || n > 2493 || blocks <= 0 || blocks >= 180) { g_animTried = false; return false; }   // pools ainda nao iniciados: tenta de novo depois
        struct { const void* start; u32 length; } mem = {bikepush_ifp, bikepush_ifp_len};
        void* s = StreamOpen(3, 1, &mem);
        if (!s) { Log("ERROR IFP: stream de memoria falhou"); return false; }
        LoadIFP(s, true, nullptr); StreamClose(s, nullptr);
        b = GetBlock("bikepush");
    }
    if (!b || !AT(b, 0x10, u8)) { Log("ERROR IFP: bloco nao carregou"); return false; }
    int first = AT(b, 0x14, int), count = AT(b, 0x18, int);
    if (first < 0 || count != 17 || first + count > 2500) { Log("ERROR IFP: bloco invalido (%d,%d)", first, count); return false; }
    for (int i = 0; i < 17; i++) if (!(g_clips[i] = GetAnim(kClip[i], b))) { Log("ERROR IFP: falta o clipe %s", kClip[i]); return false; }
    int idx = GetBlockIdx("bikepush"); if (idx < 0 || idx >= 180) return false;
    AddBlockRef(idx); g_animReady = true; Log("IFP carregado: 17 clipes, bloco=%d", idx); return true;
}
static int FadeClips(void* p, bool includeEnd)
{
    void* c = Clump(p); if (!g_animReady || !c || !ClumpReady(c)) return 0;
    int n = 0, k = 0;
    for (void* a = FirstAssoc(c); a && k < 64; a = NextAssoc(a), k++)
    {   // todas as copias dos nossos clipes (podem existir duplicadas)
        void* h = AT(a, 0x28, void*);
        for (int i = 0; i < 17; i++)
            if (h == g_clips[i] && (includeEnd || !IsEndClip(i))) { AT(a, F_ASSOC_FLAGS, unsigned short) |= 4; SetBlendTo(a, 0.0f, 8.0f); n++; break; }
    }
    return n;
}
static void* FindByHier(void* c, void* h)
{
    int k = 0;
    for (void* a = FirstAssoc(c); a && k < 64; a = NextAssoc(a), k++)
        if (AT(a, 0x28, void*) == h && AT(a, F_ASSOC_DELTA, float) >= -0.01f) return a;
    return nullptr;
}
static void Pose(void* p, int clip, float speed)
{
    void* c = Clump(p); if (!g_animReady || !c || !ClumpReady(c)) return;
    void* a = FindByHier(c, g_clips[clip]);
    if (clip != g_curClip || !a)
    {
        bool once = (clip == 0 || clip == 7 || clip >= 9);
        a = BlendAnim(c, g_clips[clip], once ? 1 : 3, 8.0f);
        if (!a) { Log("ERROR nao consegui misturar %s", kClip[clip]); return; }
        if (g_curClip != clip) LogV("animacao %s", kClip[clip]);
        g_curClip = clip;
    }
    AT(a, F_ASSOC_SPEED, float) = speed;
}
static int g_origStatus = -1; static bool g_enterCancel = false;
static void Release(const char* reason)
{
    if (g_active != -1)
    {
        Log("released: %s", reason);
        if (g_bike && g_ped) { float* bm = Matrix(g_bike); g_relRef = g_active; g_relBike = g_bike; g_relPed = g_ped; g_relX = bm[12]; g_relY = bm[13]; g_enterCancel = !strcmp(reason, "enter vehicle"); g_relHold = Now() + (g_enterCancel ? 1500u : 500u); g_relUntil = Now() + 60000u; if (!g_enterCancel) AT(g_bike, 0x800, u8) |= 0x10; if (false && g_origStatus == 2 && strcmp(reason, "enter vehicle") && !AT(g_bike, 0x5a0, void*)) { u8& sb = AT(g_bike, 0x5a, u8); if ((sb >> 3) == 4) { sb = (u8)((sb & 7) | (2 << 3)); LogV("status da moto restaurado 4 -> 2"); Vec* mv = &AT(g_bike, F_MOVE, Vec); mv->x = mv->y = mv->z = 0; Vec* tn = &AT(g_bike, F_TURN, Vec); tn->x = tn->y = tn->z = 0; } } }
        void* p = FindPlayerPed(-1);
        if (p && p == g_ped)
        {
            FadeClips(p, false);
            if (!strcmp(reason, "input") && g_animReady && Clump(p) && ClumpReady(Clump(p)))
            {
                float sc = C.releaseMs > 0 ? C.releaseMs / 350.0f : 0.0f;
                if (sc > 0) { BlendAnim(Clump(p), g_clips[8], 1, 8.0f); g_endMid = Now() + (u32)(500 * sc); g_endMid2 = Now() + (u32)(1000 * sc); g_endInput = false; g_endAt = Now(); }   // push_leave -> push_end -> push_exit_step
                LogV("animacao push_leave");
                g_endPed = p; g_endUntil = Now() + (u32)(sc > 0 ? 1700 * sc : 1);
            }
        }
    }
    g_active = -1; g_ped = nullptr; g_bike = nullptr; g_neutral = true; g_moving = false; g_anchorOk = false; g_transClip = -1; g_transUntil = 0; g_tPitch = g_tRoll = g_tTwist = 0;
    g_visSteer = 0; g_target = 0; g_curClip = -1; g_throttle = g_steer = g_ramp = g_pitch = 0; g_linked = false; g_rawX = g_rawY = 0;
}
static bool IsHeld(void* v) { return g_ready && g_active >= 0 && v && v == g_bike && GetVeh(g_active) == v && ValidBike(v); }

// ---------------------------------------------------------------- fisica (VehFlow+ 0.64)
static void DriveCommand(float x, float y, float dt, float along, float* yaw)
{
    if (y == 0) { g_throttle = 0; g_steer = x; *yaw = 0; return; }   // parado: so o guidao acompanha o analogico
    if (g_throttle * y < 0) g_throttle = 0;
    g_throttle += clamp(y - g_throttle, -0.075f * dt, 0.075f * dt);
    g_steer += clamp(x - g_steer, -0.16f * dt, 0.16f * dt);
    if (x == 0) g_steer = 0;
    *yaw = clamp(-g_steer * along * dt * 0.45f, -0.02f, 0.02f);   // curva proporcional a velocidade real (raio ~3 m)
}
struct Effort { float accel, maxFwd, maxRev, cap; };
static Effort PushEffort(float mass, float pitch, float throttle)
{
    float m = clamp(powf(500.0f / mass, 1.5f), 0.35f, 1.5f);
    if (C.weightInf != 1.0f) m = clamp((m - 1) * C.weightInf + 1, 0.25f, 1.7f);
    if (C.ignoreWeight) m = 1.0f;
    float g = (C.ignoreGravity || throttle < 0) ? 0.0f : clamp(throttle < 0 ? -pitch : pitch, -0.6f, 0.6f);
    float inv = 1.0f / m;
    float U = clamp(C.uphill * g * inv, 0, 1.5f), D = clamp(C.downhill * -g * inv, 0, 1.5f);
    float fF = 1 + 0.5f * D / (D + 0.12f), fR = 1 + 0.42f * D / (D + 0.08f);
    fF /= 1 + 1.1f * U + 1.2f * U * U; fR /= 1 + 1.25f * U + 1.4f * U * U;
    float fwdSlope = fF < 0.1f ? 0.1f : fminf(fF, 1.5f);
    float revSlope = fR < 0.12f ? 0.12f : fminf(fR, 1.42f);
    float sp = clamp((m * 0.6f + 0.4f) * revSlope, 0, 1.69f);
    float boost = U > 0 ? clamp(1 + 0.8f * U, 1, 1.45f) : clamp(1 + 1.5f * D, 1, 1.25f);
    Effort e;
    e.accel = 0.115f * m * fwdSlope;
    e.maxFwd = 0.026f * sp * C.fwdMul;
    e.maxRev = 0.026f * 0.5f * sp * C.revMul;   // re: metade da frente, sem limite de inclinacao
    e.cap = 0.02f * m * boost;
    return e;
}
static float Heading(float x, float y)
{
    float ax = absf(x), ay = absf(y); if (ax + ay < 0.001f) return 0;
    float t = ax < ay ? ax / ay : ay / ax;
    float a = t * (0.78539816f + 0.273f * (1.0f - t));
    if (ax > ay) a = 1.5707963f - a;
    if (y < 0) a = 3.14159265f - a;
    return x < 0 ? -a : a;
}

// ---------------------------------------------------------------- hooks
DECL_HOOK(int, PedCollision, void* ped, void* other, void* pts)
{
    if (g_ready && g_active >= 0 && ped == g_ped && other == g_bike && GetVeh(g_active) == other) { g_pairSkipped++; return 0; }
    if (Settling(ped, other)) return 0;
    return PedCollision(ped, other, pts);
}
DECL_HOOK(int, BikeCollision, void* bike, void* other, void* pts)
{
    if (g_ready && g_active >= 0 && bike == g_bike && other == g_ped && GetVeh(g_active) == bike) { g_pairSkipped++; return 0; }
    if (Settling(bike, other)) return 0;
    return BikeCollision(bike, other, pts);
}
DECL_HOOK(bool, BikeAI, void* v, unsigned* flags)
{
    bool r = BikeAI(v, flags);
    if (IsHeld(v))
    {
        g_aiCount++;
        float* gas = &AT(v, F_GAS, float); float* brake = &AT(v, F_BRAKE, float);
        u8* vf = &AT(v, F_VEHFLAGS, u8);
        if (g_moving)
        {
            if (*brake > 0 || (*vf & 0x20)) g_brakeCount++;
            *gas = 0; *brake = 0; *vf &= ~0x20; AT(v, 0x800, u8) &= ~0x10;
        }
        AT(v, F_STEER, float) = 0;
    }
    return r;
}
DECL_HOOKv(BikePreRender, void* v)
{
    if (!IsHeld(v)) { BikePreRender(v); return; }
    float* a = &AT(v, F_STEER, float); float* b = &AT(v, 0x834, float);   // roda dianteira / angulo do guidao (RideAnimData.m_fBarSteerAngle)
    float oa = *a, ob = *b;
    *a = g_visSteer; *b = g_visSteer * C.barDir;
    BikePreRender(v);
    *a = oa; *b = ob;
}
DECL_HOOK(short, PadX, void* pad)
{
    short v = PadX(pad);
    if (g_endUntil && pad == GetPad(0) && absf(v) > 40) g_endInput = true;
    if (g_ready && g_active >= 0 && pad == GetPad(0)) { if (absf(v) > absf(g_rawX)) g_rawX = v; return 0; }
    return v;
}
DECL_HOOK(short, PadY, void* pad)
{
    short v = PadY(pad);
    if (g_endUntil && pad == GetPad(0) && absf(v) > 40) g_endInput = true;
    if (g_ready && g_active >= 0 && pad == GetPad(0)) { if (absf(v) > absf(g_rawY)) g_rawY = v; return 0; }
    return v;
}
DECL_HOOKv(MoveAnim, void* p)
{
    if (g_ready && g_animReady && ((g_active >= 0 && p == g_ped) || (g_endUntil && p == g_endPed))) return;
    MoveAnim(p);
}

static int g_gripWhy; static void* g_gripBike; static Vec g_gripLocal; static int g_gripMode;
static void *g_fHB, *g_fGR, *g_fGL;
static int g_boneCache[64];
// offsets de manopla (relativos ao guidao) medidos nos dff originais: bargrip - handlebars
struct GripEntry { int model; Vec off; };
static const GripEntry kGrips[] = {
    {468, {0.329f, -0.124f, 0.243f}}, {521, {0.329f, -0.139f, 0.414f}}, {522, {0.326f, -0.139f, 0.414f}},
    {523, {0.333f, -0.141f, 0.415f}}, {461, {0.330f, -0.140f, 0.414f}}, {586, {0.416f, -0.386f, 0.181f}},
};
static bool GetGrips(void* bike, Vec* right, Vec* left, Vec* fwd)
{
    g_gripWhy = 0;
    void* c = Clump(bike); if (!c) { g_gripWhy = 1; return false; }
    if (g_gripBike != bike)
    {
        g_gripBike = bike;
        g_fHB = FrameByName(c, "handlebars"); if (!g_fHB) g_fHB = FrameByName(c, "forks_front");
        g_fGR = FrameByName(c, "bikepush_grip_r"); g_fGL = FrameByName(c, "bikepush_grip_l");
        int model = AT(bike, F_MODEL, short);
        g_gripLocal = Vec{0.329f, -0.139f, 0.414f}; g_gripMode = 3;
        for (auto& e : kGrips) if (e.model == model) { g_gripLocal = e.off; g_gripMode = 2; }
        LogV("grip: model=%d modo=%d (1=bikepush_grip_r/l 2=tabela dff 3=padrao) local=%.3f,%.3f,%.3f hb=%d", model, (g_fGR && g_fGL) ? 1 : g_gripMode, (double)g_gripLocal.x, (double)g_gripLocal.y, (double)g_gripLocal.z, g_fHB ? 1 : 0);
    }
    if (!g_fHB) { g_gripWhy = 2; return false; }
    float* m = FrameLTM(g_fHB); if (!m) { g_gripWhy = 3; return false; }
    Vec bp = Position(bike), p = col3(m, 12);
    if (!finite3(p) || vlen(vsub(p, bp)) > 2.0f) { g_gripWhy = 4; return false; }
    *fwd = vunit(col3(m, 4));
    if (g_fGR && g_fGL)
    {
        float* mr = FrameLTM(g_fGR); float* ml = FrameLTM(g_fGL);
        if (!mr || !ml) { g_gripWhy = 3; return false; }
        *right = col3(mr, 12); *left = col3(ml, 12);
    }
    else
    {
        Vec off = g_gripLocal;
        *right = transform(m, off); off.x = -off.x; *left = transform(m, off);
    }
    if (!(finite3(*right) && finite3(*left) && vlen(vsub(*right, bp)) < 2.0f && vlen(vsub(*left, bp)) < 2.0f && vlen(*fwd) > 0.5f)) { g_gripWhy = 5; return false; }
    return true;
}
static bool g_hbValid;
static int TC(void* h, int slot, int tag) { int& c = g_tc[slot]; if (c == -2) c = BoneIdx(h, tag); return c; }
static bool HandlebarY(void* bike, float* y)   // posicao Y do assento do ped (SEAT_FRONT do dff)
{
    int model = AT(bike, F_MODEL, short);
    if (model < 0 || model >= 20000 || !g_modelInfo || !g_modelInfo[model]) return false;
    void* vs = AT(g_modelInfo[model], F_MI_VEHSTRUCT, void*); if (!vs) return false;
    float v = AT(vs, 0x30 + 4, float);
    if (!(v > -1.2f && v < 0.9f)) return false;
    *y = v; return true;
}
struct BoneSave { float* ptr; u32 saved[16]; };
static void SaveBone(BoneSave* b, float* m) { b->ptr = m; memcpy(b->saved, m, 64); }
static void RestoreBone(BoneSave* b) { memcpy(b->ptr, b->saved, 64); }

static bool CorrectArm(void* h, float* mats, int n, int tag, Vec target, Vec fwd, Vec pole, Vec pedPos, BoneSave* save, float blend, float* error)
{
    float* bones[5];
    for (int i = 0; i < 5; i++) { int& ci = g_boneCache[tag + i]; if (ci == -2) ci = BoneIdx(h, tag + i); int idx = ci; if (idx < 0 || idx >= n) return false; bones[i] = mats + 16 * idx; }
    Vec shoulder = col3(bones[0], 12), elbow = col3(bones[1], 12), wrist = col3(bones[2], 12), finger = col3(bones[3], 12);
    if (!finite3(shoulder) || !finite3(elbow) || !finite3(wrist) || !finite3(finger) || vlen(vsub(shoulder, pedPos)) > 2.0f) return false;
    Vec oldPalm = vsub(finger, wrist); float palmLength = vlen(oldPalm);
    if (!(palmLength > 0.015f && palmLength < 0.20f)) return false;
    Vec handDir = vunit(vadd(fwd, Vec{0, 0, -0.18f}));
    Vec wristTarget = vsub(target, vmul(handDir, palmLength));
    wristTarget = vadd(wrist, vmul(vsub(wristTarget, wrist), blend));
    Vec ne, nw; if (!solveArm(shoulder, elbow, wrist, wristTarget, pole, &ne, &nw)) return false;
    Rot upper = rotationBetween(vsub(elbow, shoulder), vsub(ne, shoulder));
    Rot fore = rotationBetween(vsub(wrist, elbow), vsub(nw, ne));
    Vec palmDir = vunit(vadd(vmul(vunit(oldPalm), 1 - blend), vmul(handDir, blend)));
    Rot hand = rotationBetween(oldPalm, palmDir);
    for (int i = 0; i < 5; i++) SaveBone(save + i, bones[i]);
    transformBone(bones[0], upper, shoulder, shoulder); transformBone(bones[1], fore, elbow, ne);
    for (int i = 2; i < 5; i++) transformBone(bones[i], hand, wrist, nw);
    for (int i = 0; i < 5; i++) RwMatUpdate(bones[i]);
    *error = vlen(vsub(col3(bones[3], 12), target)); return true;
}
DECL_HOOKv(PedRender, void* p)
{
    BoneSave backup[40]; int count = 0;
    if (g_ready && C.handIK && g_active >= 0 && p == g_ped && Matrix(p) && IsHeld(g_bike) && g_animReady)
    {
        void* c = Clump(p); void* h = c ? GetHier(c) : nullptr;
        if (h)
        {
            int n = AT(h, 4, int); float* mats = MatArray(h); Vec r, l, f;
            bool gok = n >= 20 && n <= 128 && mats && GetGrips(g_bike, &r, &l, &f);
            if (!gok) { u32 nw = Now(); if ((int)(nw - g_gripLog) >= 0) { LogV("grip IK indisponivel: motivo=%d (1=clump 2=sem frame handlebars 3=ltm 4=longe 5=grips invalidos) bones=%d", g_gripWhy, n); g_gripLog = nw + 2000u; } }
            if (gok)
            {
                Vec pp = Position(p); float* pm = Matrix(p); float er = -1, el = -1;
                float blend = clamp(g_ticks / 24.0f, 0, 1);
                {   // tronco: gira todos os ossos acima da coluna em torno da base da coluna
                    static const int kUp[21] = {3, 4, 5, 6, 7, 8, 21, 22, 23, 24, 25, 26, 31, 32, 33, 34, 35, 36, 201, 301, 302};
                    int pi_ = TC(h, 0, 2);
                    if (pi_ >= 0 && pi_ < n)
                    {
                        Vec pivot = col3(mats + 16 * pi_, 12);
                        if (finite3(pivot) && vlen(vsub(pivot, pp)) < 2.0f)
                        {
                            Vec rt = vunit(col3(pm, 0)), fw = vunit(col3(pm, 4)), up = vunit(col3(pm, 8));
                            float a[3] = {-g_tPitch * blend, g_tRoll * blend, g_tTwist * blend};
                            Vec ax[3] = {rt, fw, up};
                            float* tb[21]; int tn = 0;
                            for (int ti = 0; ti < 21; ti++) { int bi = TC(h, ti + 1, kUp[ti]); if (bi >= 0 && bi < n && tn < 21) tb[tn++] = mats + 16 * bi; }
                            for (int i = 0; i < tn; i++) SaveBone(backup + count + i, tb[i]);
                            for (int r = 0; r < 3; r++)
                            {
                                Rot rot{ax[r], cosf(a[r]), sinf(a[r])};
                                for (int i = 0; i < tn; i++) transformBone(tb[i], rot, pivot, pivot);
                            }
                            for (int i = 0; i < tn; i++) RwMatUpdate(tb[i]);
                            count += tn;
                        }
                    }
                }
                Vec pr = vadd(vmul(col3(pm, 0), 0.30f), Vec{0, 0, -1});
                Vec pl = vadd(vmul(col3(pm, 0), -0.30f), Vec{0, 0, -1});
                if (CorrectArm(h, mats, n, 22, r, f, pr, pp, backup + count, blend, &er)) count += 5;
                if (CorrectArm(h, mats, n, 32, l, f, pl, pp, backup + count, blend, &el)) count += 5;
                u32 now = Now();
                if (g_lastGripBike != g_bike || !g_gripLog || (int)(now - g_gripLog) >= 0)
                {
                    LogV("grip IK model=%d bones=%d residual R=%.3fm L=%.3fm (negativo=indisponivel)", (int)AT(g_bike, F_MODEL, short), count, (double)er, (double)el);
                    g_lastGripBike = g_bike; g_gripLog = now + 2000u;
                }
            }
        }
    }
    PedRender(p);
    for (int i = count - 1; i >= 0; i--) RestoreBone(backup + i);
}

static bool Toggle(void* p)
{
    LogV("toggle: agachar recebido (ativo=%d)", g_active);
    if (g_active != -1) { Release("input"); return true; }
    if (!ValidPlayer(p))
    {
        LogV("toggle: jogador invalido alive=%d control=%d emVeiculo=%d matriz=%d", (int)PedAlive(p), (int)PedInControl(p), (int)(FindPlayerVehicle(-1, false) != nullptr), (int)(Matrix(p) != nullptr));
        return false;
    }
    Vec pp = Position(p); void* list[32]; short n = 0;
    FindRange(&pp, 2.1f, false, &n, 32, list, false, true, false, false, false);
    if (n < 0 || n > 32) return false;
    void* best = nullptr; float dist = 3.61f;
    for (int i = 0; i < n; i++)
    {
        void* v = list[i];
        if (!ValidBike(v))
        {
            if (IsBikeVtable(v)) { int occ = 0; for (int o = F_DRIVER; o < F_PASSENGERS_END; o += 8) if (AT(v, o, void*)) occ++; float* mm = Matrix(v); LogV("toggle: moto model=%d rejeitada: ocupantes=%d upZ=%.2f", (int)AT(v, F_MODEL, short), occ, mm ? (double)mm[10] : -9.0); }
            continue;
        }
        Vec bp = Position(v), vv = Velocity(v);
        float x = pp.x - bp.x, y = pp.y - bp.y; float* m = Matrix(v);
        float side = x * m[0] + y * m[1]; float d = x * x + y * y;
        if (absf(pp.z - bp.z) > 1.2f || d < 0.16f || d > dist || side > -0.25f || vv.x * vv.x + vv.y * vv.y > 0.0004f)
        {
            LogV("toggle: moto model=%d rejeitada: dz=%.2f dist2=%.2f lado=%.2f vel2=%.5f (lado precisa ser < -0.25)", (int)AT(v, F_MODEL, short), (double)absf(pp.z - bp.z), (double)d, (double)side, (double)(vv.x * vv.x + vv.y * vv.y));
            continue;
        }
        best = v; dist = d;
    }
    if (!best) { LogV("nenhuma moto parada elegivel ao lado do jogador"); return false; }
    g_active = GetVehRef(best); if (g_active < 0) { g_active = -1; return false; }
    g_relUntil = 0;
    g_ped = p; g_bike = best; g_neutral = true; g_moving = false; g_visSteer = 0; g_target = 0; g_curClip = -1; g_ticks = 0;
    g_throttle = g_steer = g_ramp = g_pitch = 0; g_linked = false; g_rawX = g_rawY = 0; g_nextDiag = 0; g_aiCount = g_brakeCount = g_pairSkipped = 0;
    g_endUntil = 0; g_endMid = 0; g_endMid2 = 0; g_cleanUntil = 0; g_anchorOk = false; g_transClip = -1; g_transUntil = 0; g_endPed = nullptr; g_gripBike = nullptr; for (int& bc : g_boneCache) bc = -2; for (int& bc : g_tc) bc = -2; g_hbValid = false; g_holdFwd = -0.05f;
    if (!EnsureAnimations()) { Release("animation initialization failed"); return false; }
    AddMoving(best);
    Log("engaged bike ref=%d model=%d", g_active, (int)AT(best, F_MODEL, short));
    g_engOrig = (AT(best, F_VEHFLAGS, u8) & 0x10) != 0; g_lockOn = false;
    g_origStatus = AT(best, 0x5a, u8) >> 3;
    if (C.wakeEngine && (AT(best, 0x5a, u8) >> 3) == 2) { u8& sb = AT(best, 0x5a, u8); sb = (u8)((sb & 7) | (4 << 3)); LogV("status da moto 2 -> 4 (engage)"); }
    LogV("estado da moto: motor=%d status=%d estatica=%d fisica=0x%x bikeflags=0x%02x", (int)g_engOrig, (int)(AT(best, 0x5a, u8) >> 3), (int)((AT(best, 0x28, unsigned)>>2)&1), (unsigned)AT(best, 0x64, unsigned), (unsigned)AT(best, 0x800, u8));
    { float ms = AT(best, F_MASS, float); Effort ef = PushEffort(ms, 0, 1); LogV("peso: massa=%.0f accel=%.4f maxFrente=%.4f maxRe=%.4f forcaMax=%.4f", (double)ms, (double)ef.accel, (double)ef.maxFwd, (double)ef.maxRev, (double)ef.cap); }
    return true;
}
DECL_HOOK(bool, ExitVeh, void* pad, bool a, void* veh, bool b, void* vec)
{
    bool hit = ExitVeh(pad, a, veh, b, vec);
    if (!hit || !g_ready || pad != GetPad(0)) return hit;
    void* p = FindPlayerPed(-1);
    if (p && ((g_active >= 0 && p == g_ped) || (g_endUntil && p == g_endPed)))
    {
        if (g_active >= 0) Release("enter vehicle");
        FadeClips(p, true);
        g_endUntil = 0; g_endMid = g_endMid2 = 0; g_endPed = nullptr; g_endInput = false;
        g_cleanPed = p; g_cleanUntil = Now() + 800u;
        LogV("botao de entrar: animacao cancelada");
    }
    return hit;
}
DECL_HOOK(bool, Duck, void* pad, void* p)
{
    bool hit = Duck(pad, p);
    if (!hit || !g_ready || p != FindPlayerPed(-1)) return hit;
    u32 now = Now();
    if (g_hadToggle && now - g_lastToggle < 350u) return false;
    if (Toggle(p)) { g_hadToggle = true; g_lastToggle = now; return false; }
    return hit;
}

static void Update()
{
    if (g_endUntil && g_endInput && (int)(Now() - g_endAt) > 250) { g_endMid = g_endMid2 = 0; g_endUntil = Now(); LogV("saida cancelada: jogador mexeu o analogico"); }
    g_endInput = false;
    if (g_endMid && (int)(Now() - g_endMid) >= 0)
    {
        void* p = FindPlayerPed(-1);
        if (p && p == g_endPed && g_animReady && ClumpReady(Clump(p))) { BlendAnim(Clump(p), g_clips[6], 1, 8.0f); LogV("animacao push_end"); }
        g_endMid = 0;
    }
    if (g_endMid2 && (int)(Now() - g_endMid2) >= 0)
    {
        void* p = FindPlayerPed(-1);
        if (p && p == g_endPed && g_animReady && ClumpReady(Clump(p))) { BlendAnim(Clump(p), g_clips[14], 1, 8.0f); LogV("animacao push_exit_step"); }
        g_endMid2 = 0;
    }
    if (g_endUntil && (int)(Now() - g_endUntil) >= 0)
    {
        void* p = FindPlayerPed(-1);
        int n = 0; if (p && p == g_endPed) n = FadeClips(p, true);
        LogV("limpeza final: %d animacoes do mod em fade", n);
        g_cleanPed = g_endPed; g_cleanUntil = Now() + 800u;
        g_endUntil = 0; g_endPed = nullptr;
    }
    if (g_cleanUntil)
    {
        if ((int)(Now() - g_cleanUntil) >= 0) g_cleanUntil = 0;
        else { void* p = FindPlayerPed(-1); if (p && p == g_cleanPed && g_active < 0) FadeClips(p, true); }
    }
    if (g_relUntil)
    {
        void* rv = GetVeh(g_relRef);
        if ((int)(Now() - g_relUntil) >= 0 || g_active >= 0 || rv != g_relBike || !ValidBike(rv) || AT(rv, 0x5a0, void*)) { if (rv && rv == g_relBike && ValidBike(rv) && AT(rv, 0x5a0, void*)) AT(rv, 0x800, u8) &= ~0x10; g_relUntil = 0; g_enterCancel = false; }
        else
        {
            if (!g_enterCancel) AT(rv, 0x800, u8) |= 0x10;   // pe de apoio do jogo (bOnSideStand)
            {   // endireita a moto aos poucos (a inclinacao do empurrao conflita com o pe de apoio e faz tremer)
                float* rm = Matrix(rv); float e = 0.0f - rm[2];
                float dth = clamp(e * 0.15f, -0.004f, 0.004f), sn = dth, cs = 1 - dth * dth * 0.5f;
                if (absf(dth) > 0.00002f) { for (int j = 0; j < 3; j++) { float r = rm[j], u = rm[8 + j]; rm[j] = r * cs + u * sn; rm[8 + j] = u * cs - r * sn; } MatUpdate(rm); UpdateFrame(rv); }
            }
            if ((int)(Now() - g_relHold) < 0 || ((AT(rv, 0x5a, u8) >> 3) == 2))
            {
                Vec* rvel = &AT(rv, F_MOVE, Vec); rvel->x = 0; rvel->y = 0; rvel->z = 0; Vec* rtn = &AT(rv, F_TURN, Vec); rtn->x = 0; rtn->y = 0; rtn->z = 0;
            }
            void* rp = FindPlayerPed(-1);
            if (rp && ValidPlayer(rp)) { Vec a = Position(rp), b = Position(rv); float dx = a.x - b.x, dy = a.y - b.y; if (dx * dx + dy * dy > 1.44f) g_relUntil = 0; }
        }
    }
    if (!g_ready || g_active < 0) return;
    if (*(u8*)(base + D_PAUSE_USER) || *(u8*)(base + D_PAUSE_CODE)) return;
    void* p = FindPlayerPed(-1); void* v = GetVeh(g_active);
    if (!ValidPlayer(p) || !ValidBike(v)) { Release("invalid player or bike"); return; }
    if (p != g_ped || v != g_bike) { Release("player or bike changed"); return; }
    Vec pp = Position(p), bp = Position(v), bv = Velocity(v);
    float* m = Matrix(v); float* pm = Matrix(p);
    float dx = pp.x - bp.x, dy = pp.y - bp.y;
    if (dx * dx + dy * dy > 5.0f || absf(pp.z - bp.z) > 1.2f || bv.x * bv.x + bv.y * bv.y > 0.0144f) { Release("distance or speed"); return; }
    float dt = *(float*)(base + D_TIME_STEP); if (!(dt > 0.0f && dt < 4.0f)) return;
    float mass = AT(v, F_MASS, float); if (!(mass > 20.0f && mass < 2000.0f)) { Release("invalid mass"); return; }
    float st[2] = {0, 0}; void* pad = GetPad(0); if (pad) LeftAnalog(pad, st);
    if (!(st[0] >= -256 && st[0] <= 256)) st[0] = 0;
    if (!(st[1] >= -256 && st[1] <= 256)) st[1] = 0;
    float sx = st[0], sy = st[1];
    float x = clamp(sx / 128.0f, -1, 1), y = clamp(-sy / 128.0f, -1, 1);
    float dead = C.deadzone * (g_neutral ? 1.0f : 0.75f);
    if (absf(x) < dead) x = 0; else x = (x > 0 ? 1 : -1) * (absf(x) - dead) / (1.0f - dead);
    if (absf(y) < dead) y = 0; else y = (y > 0 ? 1 : -1) * (absf(y) - dead) / (1.0f - dead);
    if (absf(y) < 0.08f) y = 0;   // faixa estreita no eixo horizontal: so vira o guidao
    else { float mg = root(x * x + y * y); if (mg > 1) mg = 1; y = (y > 0 ? 1 : -1) * (0.45f + 0.55f * mg); }   // metade de cima = frente, de baixo = re; velocidade pela intensidade
    g_neutral = (y == 0);
    if (C.wakeEngine)
    {   // moto desligada/estacionada pode estar em status SIMPLE(2) (sem fisica): passa para ABANDONED(4)
        u8& sb = AT(v, 0x5a, u8); int st = sb >> 3;
        if (st == 2) { sb = (u8)((sb & 7) | (4 << 3)); LogV("status da moto %d -> 4 (fisica ativa)", st); }
    }
    static float s_idle; if (g_neutral) s_idle += dt; else s_idle = 0;
    { u8* bf = &AT(v, 0x800, u8); if (g_neutral && s_idle > 10.0f && absf(m[2]) < 0.015f) *bf |= 0x10; else *bf &= ~0x10; }   // pe de apoio so apos ~1.4 s parado (evita balancar a cada pausa)   // parada: pe de apoio do jogo (inclinacao padrao); empurrando: sem pe de apoio
    if (!g_neutral) g_anchorOk = false;
    else if (!g_anchorOk) { g_anchor = bp; g_anchorOk = true; }
    else
    {   // moto parada fica onde esta: desfaz qualquer empurrao/deslocamento
        float ax = bp.x - g_anchor.x, ay = bp.y - g_anchor.y, d2 = ax * ax + ay * ay;
        if (d2 > 0.0016f && d2 < 1.0f) { m[12] = g_anchor.x; m[13] = g_anchor.y; MatUpdate(m); UpdateFrame(v); bp.x = g_anchor.x; bp.y = g_anchor.y; dx = pp.x - bp.x; dy = pp.y - bp.y; }
    }
    float fx = m[4], fy = m[5], rx = m[0], ry = m[1];
    float len2 = fx * fx + fy * fy; if (len2 < 0.4f) { Release("bike tilted"); return; }
    x = clamp(x * C.steerSens, -1, 1);
    float along0 = (bv.x * fx + bv.y * fy) / root(len2);
    float yaw = 0; DriveCommand(x, y, dt, along0, &yaw);
    g_pitch += (clamp(m[6], -0.6f, 0.6f) - g_pitch) * clamp(dt * 0.14f, 0, 1);
    Effort e = PushEffort(mass, g_pitch, y);
    float ramp = 0;
    if (!g_neutral)
    {
        float r = g_ramp; if (y * r < 0) r = 0;
        float lim = dt * e.accel; ramp = r + clamp(y - r, -lim, lim);
    }
    g_ramp = ramp;
    float tgt = ramp * (ramp >= 0 ? e.maxFwd : e.maxRev); g_target = tgt;
    float want = -0.42f * g_steer;   // parado: g_steer segue o analogico lateral; andando: suavizado
    g_visSteer += clamp(want - g_visSteer, -0.065f * dt, 0.065f * dt);
    float inv = 1.0f / root(len2), nfx = fx * inv, nfy = fy * inv;
    if (!g_neutral && absf(g_steer) < 0.03f && absf(x) < 0.03f)
    {   // sem curva: trava a direcao para a moto ir reta
        if (!g_lockOn) { g_lockX = nfx; g_lockY = nfy; g_lockOn = true; }
        else { float cr = nfx * g_lockY - nfy * g_lockX, dt_ = nfx * g_lockX + nfy * g_lockY; yaw += clamp(atan2f(cr, dt_) * 0.3f, -0.01f, 0.01f); }
    }
    else g_lockOn = false;
    if (absf(yaw) > 0.00001f)
    {
        float sn = yaw * (1 - yaw * yaw / 6.0f);
        float cs = 1 - yaw * yaw * 0.5f + yaw * yaw * yaw * yaw / 24.0f;
        for (int j = 0; j <= 8; j += 4) { float a = m[j], b = m[j + 1]; m[j] = a * cs - b * sn; m[j + 1] = a * sn + b * cs; }
        AT(v, F_LEAN, u8) = 0;
        MatUpdate(m); UpdateFrame(v);
        fx = m[4]; fy = m[5]; rx = m[0]; ry = m[1];
        inv = 1 / root(sq(fx) + sq(fy)); nfx = fx * inv; nfy = fy * inv;
    }
    Vec* vel = &AT(v, F_MOVE, Vec);
    if (!g_neutral)
    {
        SetStatic(v, false); AddMoving(v);
        float vx = nfx * tgt, vy = nfy * tgt;
        float ex = (vx - bv.x) * 0.9f, ey = (vy - bv.y) * 0.9f;
        float fxF = dt * ex, fyF = dt * ey;
        float mag = root(fxF * fxF + fyF * fyF), cap = clamp(dt, 0, 1.5f) * e.cap;
        if (mag > cap && mag > 1e-9f) { fxF *= cap / mag; fyF *= cap / mag; }
        MoveForce(v, Vec{mass * fxF, mass * fyF, 0});
        float along = vel->x * nfx + vel->y * nfy;
        if (!(tgt * along > 0 && absf(along) >= 0.45f * absf(tgt)))
        {
            float f = (tgt < 0 ? 0.6f : 0.65f) * clamp(e.cap / 0.02f, 0.6f, 1.0f); vel->x = f * vx; vel->y = f * vy;
        }
    }
    else { vel->x = 0; vel->y = 0; }
    { // remove 75% do deslize lateral
        float lat = vel->x * nfy - vel->y * nfx;
        vel->x -= 0.92f * lat * nfy; vel->y += 0.92f * lat * nfx;
    }
    u32 now = Now(); int gear = (y > 0) - (y < 0);
    static int lastGear = 0;
    if (g_enableLogs && (!g_nextDiag || gear != lastGear || (int)(now - g_nextDiag) >= 0))
    {
        lastGear = gear;
        LogV("drive stick=%.1f,%.1f cmd=%.2f,%.2f throttle=%.2f target=%.4f vel=%.4f,%.4f dt=%.2f stand=%d pos=%.2f,%.2f", (double)st[0], (double)st[1], (double)x, (double)y, (double)g_throttle, (double)tgt, (double)vel->x, (double)vel->y, (double)dt, (int)((AT(v, 0x800, u8) >> 4) & 1), (double)Matrix(v)[12], (double)Matrix(v)[13]);
        LogV("balance upZ=%.3f rightZ=%.3f gap=%.3f,%.3f neutral=%d pairSkipped=%u ai=%u brakeCleared=%u visual=%.3f", (double)m[10], (double)m[2], (double)dx, (double)dy, (int)g_neutral, g_pairSkipped, g_aiCount, g_brakeCount, (double)g_visSteer);
        g_nextDiag = now + 1000u;
    }
    // inclinacao da moto (para o lado do CJ, como na vida real; entra na curva junto com o guidao) e estabilizador de rolagem
    if (g_ticks >= 8.0f)
    {
        float spf = clamp(absf(along0) / 0.02f, 0, 1);
        float tgtZ = g_neutral ? 0.0f : 0.075f - 0.12f * g_steer * spf;   // rightZ>0 = inclina para a esquerda (lado do CJ)
        tgtZ = clamp(tgtZ, -0.08f, 0.16f);
        float err = tgtZ - m[2];
        float dth = clamp(err * 0.10f * dt, -0.006f * dt, 0.006f * dt), sn = dth, cs = 1 - dth * dth * 0.5f;
        if (absf(dth) > 0.00002f)
        {
            for (int j = 0; j < 3; j++) { float r = m[j], u = m[8 + j]; m[j] = r * cs + u * sn; m[8 + j] = u * cs - r * sn; }
            MatUpdate(m); UpdateFrame(v);
        }
        Vec* av = &AT(v, F_TURN, Vec);
        float roll = av->x * m[4] + av->y * m[5];
        av->x -= m[4] * roll; av->y -= m[5] * roll;
    }
    {   // tronco do CJ: inclina para o guidao, acompanha a direcao e o esforco
        float eff = clamp(absf(g_ramp), 0, 1), wm = clamp(500.0f / mass, 0.5f, 1.5f);
        float tp = 0.05f + (g_ramp >= 0 ? 0.10f : 0.03f) * eff * clamp(1.6f - wm, 0.6f, 1.2f);
        float tr = 0.05f + 0.10f * g_steer * eff;
        float tw = -0.12f * g_steer;
        float k = clamp(0.08f * dt, 0, 1);
        g_tPitch += (tp - g_tPitch) * k; g_tRoll += (tr - g_tRoll) * k; g_tTwist += (tw - g_tTwist) * k;
    }
    AT(v, F_TURN, Vec).z = 0;
    // posiciona o CJ ao lado da moto, recuado em relacao ao guidao
    if (!g_hbValid) { float hy; if (HandlebarY(v, &hy)) { g_holdFwd = hy + C.pedFwd; g_hbValid = true; LogV("posicao do CJ: ped_frontseat y=%.3f -> avanco=%.3f lado=%.3f", (double)hy, (double)g_holdFwd, (double)g_holdSide); } }
    float tx = bp.x + rx * g_holdSide + fx * g_holdFwd, ty = bp.y + ry * g_holdSide + fy * g_holdFwd;
    float ex2 = tx - pp.x, ey2 = ty - pp.y;
    float limit = fminf(g_ticks * 0.005f, 0.1f), gain = clamp(0.35f * dt, 0, 0.8f);
    float nx = pp.x + clamp(ex2 * gain, -limit * dt, limit * dt), ny = pp.y + clamp(ey2 * gain, -limit * dt, limit * dt);
    Vec from{pp.x, pp.y, pp.z}, to{nx, ny, pp.z};
    if (sq(ex2) + sq(ey2) > 0.0225f && !LineClear(&from, &to, true, false, false, true, false, false, false)) { Release("ped path blocked"); return; }
    pm[12] = nx; pm[13] = ny;
    float ang = Heading(-fx, fy) + (g_holdSide > 0 ? 0.24f : -0.24f);
    if (ang < -3.14159265f) ang += 6.2831853f; else if (ang > 3.14159265f) ang -= 6.2831853f;
    AT(p, F_PEDHEAD, float) = ang; AT(p, F_PEDHEADD, float) = ang;
    RotZ(pm, ang); MatUpdate(pm); UpdateFrame(p);
    if (!g_linked || sq(nx - g_lastLinkX) + sq(ny - g_lastLinkY) > 0.0144f) { RemoveAdd(p); g_lastLinkX = nx; g_lastLinkY = ny; g_linked = true; }
    Vec* pv = &AT(p, F_MOVE, Vec); pv->x = g_neutral ? 0 : vel->x; pv->y = g_neutral ? 0 : vel->y;
    g_ticks += dt;
    // pose
    int clip = 1; float spd = 1.0f;
    float al = vel->x * nfx + vel->y * nfy;
    if (g_neutral && g_ticks < g_stepTicks()) { clip = 13; spd = g_ss(); }
    else if (g_neutral && g_ticks < g_reachTicks()) { clip = 7; spd = g_ss(); }
    else if (g_neutral && g_ticks < g_gate()) { clip = 0; spd = g_ss(); }
    else if (!g_neutral && al > 0.0025f && al < 0.012f && (absf(g_steer) > 0.5f || (g_turnState && absf(g_steer) > 0.28f))) { clip = g_steer < 0 ? 4 : 5; spd = 0.65f; g_turnState = 1; }
    else if (!g_neutral && absf(al) > 0.0025f) { clip = al > 0 ? 2 : 3; spd = clamp(absf(al) / (al > 0 ? 0.02f : 0.0125f), 0.15f, 1.3f); }
    if (clip < 4 || clip > 5) g_turnState = 0;
    // tempo minimo de 450 ms entre clipes de andar/virar (evita piscar)
    bool inTrans = g_transClip >= 0 && (int)(Now() - g_transUntil) < 0;
    if (!inTrans) g_transClip = -1;
    if (inTrans) { clip = g_transClip; spd = 0.85f; }
    else
    {
        if (clip != g_curClip && g_curClip >= 2 && g_curClip <= 5 && clip >= 2 && (int)(Now() - g_clipSince) < 450) clip = g_curClip;
        if (clip != g_curClip && g_curClip >= 1 && g_curClip <= 5)
        {   // transicoes: entrar/sair da inclinacao
            int tc = -1;
            if (g_curClip == 1 && clip == 2) tc = 15;
            else if ((g_curClip == 2 || g_curClip == 3) && clip == 1) tc = 16;
            else            if ((clip == 4 || clip == 5) && g_curClip != 4 && g_curClip != 5) tc = clip == 4 ? 9 : 10;
            else if ((g_curClip == 4 || g_curClip == 5) && clip != 4 && clip != 5) tc = g_curClip == 4 ? 11 : 12;
            else if ((g_curClip == 4 && clip == 5) || (g_curClip == 5 && clip == 4)) tc = g_curClip == 4 ? 11 : 12;
            if (tc >= 0) { g_transClip = tc; g_transUntil = Now() + 480u; clip = tc; spd = 0.85f; }
        }
    }
    if (clip != g_curClip) g_clipSince = Now();
    Pose(p, clip, spd);
}

DECL_HOOKv(GameProcess)
{
    if (!g_firstProcess) { g_firstProcess = true; Log("hook CGame::Process: primeira chamada OK"); }
    g_rawX = g_rawY = 0;
    void* sampled = nullptr;
    if (g_ready && g_active >= 0 && IsHeld(g_bike))
    {
        sampled = g_bike;
        void* pad = GetPad(0); float a[2] = {0, 0}; if (pad) LeftAnalog(pad, a);
        float thr = C.deadzone * (g_neutral ? 1.0f : 0.75f) * 128.0f;
        float av = absf(a[1]);
        g_moving = av >= thr && av <= 256;
        if (g_moving)
        {   // mesma regra do Update: analogico quase so lateral nao empurra a moto
            float dz = C.deadzone * (g_neutral ? 1.0f : 0.75f);
            float yy = (av / 128.0f - dz) / (1.0f - dz);
            if (yy < 0.08f) g_moving = false;
        }
        if (!g_moving) { Vec* v = &AT(g_bike, F_MOVE, Vec); v->x = 0; v->y = 0; }
    }
    else g_moving = false;
    GameProcess();
    (void)sampled;
    if (g_ready && !g_animTried && Now() > 6000u && FindPlayerPed(-1)) EnsureAnimations();   // pre-carrega o IFP longe do momento de empurrar
    Update();
}

// ---------------------------------------------------------------- inicializacao
extern "C" void OnAllModsLoaded()
{
    FindPaths(); LoadCfg(); OpenLog();
    Log("VehFlowPlus 1.5 (C++ ARM64) iniciando. ini=%s log=%s", g_ini.empty() ? "(nao achado, usando padroes)" : g_ini.c_str(), g_logPath.empty() ? "(sem arquivo)" : g_logPath.c_str());
    Log("config: enabled=%d handIK=%d ignoreWeight=%d ignoreGravity=%d deadzone=%.2f fwd=%.2f rev=%.2f logs=%d", C.enabled, C.handIK, C.ignoreWeight, C.ignoreGravity, (double)C.deadzone, (double)C.fwdMul, (double)C.revMul, g_enableLogs);
    if (!C.enabled) { Log("disabled by VehFlow+.ini"); return; }
    base = aml->GetLib("libGTASA.so");
    void* h = aml->GetLibHandle("libGTASA.so");
    if (!base || !h) { Log("ERROR: libGTASA nao encontrada"); return; }
    // confere a versao do jogo: o simbolo exportado tem que cair no offset esperado
    uintptr_t chk = (uintptr_t)aml->GetSym(h, "_Z13FindPlayerPedi");
    if (chk != base + O_FINDPLAYERPED) { Log("ERROR: versao do jogo diferente (FindPlayerPed em +0x%lx, esperado +0x%x); mod desligado", (unsigned long)(chk - base), (unsigned)O_FINDPLAYERPED); return; }
    BIND(FindPlayerPed, O_FINDPLAYERPED); BIND(FindPlayerVehicle, O_FINDPLAYERVEH); BIND(PedAlive, O_ISALIVE); BIND(PedInControl, O_INCONTROL);
    BIND(FindRange, O_FINDRANGE); BIND(GetVehRef, O_GETVEHREF); BIND(GetVeh, O_GETVEH); BIND(MoveForce, O_MOVEFORCE); BIND(AddMoving, O_ADDMOVING);
    BIND(GetPad, O_GETPAD); BIND(LeftAnalog, O_LEFTANALOG); BIND(SetStatic, O_SETSTATIC); BIND(RotZ, O_ROTZ); BIND(MatUpdate, O_MATUPDATE);
    BIND(UpdateFrame, O_UPDATEFRAME); BIND(RemoveAdd, O_REMOVEADD); BIND(LineClear, O_LOS);
    BIND(StreamOpen, O_STREAMOPEN); BIND(StreamClose, O_STREAMCLOSE); BIND(LoadIFP, O_LOADIFP); BIND(GetBlock, O_GETBLOCK); BIND(GetBlockIdx, O_GETBLOCKIDX);
    BIND(AddBlockRef, O_ADDBLOCKREF); BIND(GetAnim, O_GETANIM); BIND(BlendAnim, O_BLENDANIM); BIND(GetAssoc, O_GETASSOC); BIND(FirstAssoc, O_FIRSTASSOC); BIND(NextAssoc, O_NEXTASSOC); BIND(SetBlendTo, O_SETBLENDTO);
    BIND(ClumpReady, O_CLUMPREADY); BIND(GetHier, O_GETHIER); BIND(BoneIdx, O_BONEIDX); BIND(MatArray, O_MATARRAY); BIND(FrameByName, O_FRAMENAME);
    BIND(FrameLTM, O_FRAMELTM); BIND(RwMatUpdate, O_RWMATUPD);
    g_modelInfo = (void**)(base + D_MODELINFO);
    HOOK(GameProcess, (void*)(base + H_PROCESS));
    HOOK(Duck, (void*)(base + H_DUCK));
    HOOK(ExitVeh, (void*)(base + H_EXITVEH));
    HOOK(PadX, (void*)(base + H_PADX));
    HOOK(PadY, (void*)(base + H_PADY));
    HOOK(MoveAnim, (void*)(base + H_MOVEANIM));
    HOOK(PedCollision, (void*)(base + H_PEDCOL));
    HOOK(BikeCollision, (void*)(base + H_BIKECOL));
    HOOK(BikeAI, (void*)(base + H_BIKEAI));
    HOOK(BikePreRender, (void*)(base + H_BIKEPRE));
    if (C.handIK) { HOOK(PedRender, (void*)(base + H_PEDRENDER)); }
    g_ready = true;
    Log("ready v1.5 stage1: empurrar moto (agache perto da moto, lado esquerdo) | hooks instalados");
}
