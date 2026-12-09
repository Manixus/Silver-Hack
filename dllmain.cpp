// Silver Hack - menu pour GD 2.0 (Windows)
// Base et adresses : TechnicalHack de thelazycat2011 (licence MIT)
#include "includes.h"
#include "explorer.h"
#include <fstream>
#include <string>
#include <vector>

static uintptr_t base;
static bool visible, explorer, noclip, speedOn, fpsOn, safeMode, cheated;
static float speed = 1.f, fps = 240.f;

// ---------- Patchs memoire (offsets relatifs a l'exe) ----------
struct Part { uintptr_t off; std::vector<uint8_t> on, orig; };
struct Hack { const char* tab; const char* name; std::vector<Part> parts; bool enabled = false; };

static std::vector<Hack> hacks = {
    {"Joueur", "Bouton restart", {{0x15BC96, {0x39,0xC0}, {0x83,0xF8}}}},
    {"Joueur", "Wave trail solide", {{0x15F46B, {0x90,0x90}, {0x75,0x0C}}}},
    {"Joueur", "Practice Music Sync", {
        {0x17B765, {0x90,0x90}, {0x75,0x3E}},
        {0x17B797, {0x90,0x90}, {0x75,0x0C}},
        {0x17D0F5, {0x90,0x90,0x90,0x90,0x90,0x90}, {0x0F,0x85,0x53,0x02,0x00,0x00}},
        {0x17D953, {0x90,0x90}, {0x75,0x41}},
        {0x17D981, {0x90,0x90,0x90,0x90,0x90}, {0xE8,0x2A,0x3F,0xEA,0xFF}}}},
    {"Createur", "Copy Hack", {{0x1083C0, {0xE9,0x01,0x01,0x00,0x00,0x90}, {0x0F,0x84,0x00,0x01,0x00,0x00}}}},
    {"Createur", "Edit Level", {{0x15BAAF, {0x90,0x90}, {0x75,0x62}}}},
    {"Createur", "Verify Hack", {{0x0594E5, {0xEB}, {0x75}}}},
    {"Createur", "Limite d'objets off", {
        {0x069910, {0xEB}, {0x74}}, {0x06B89A, {0xEB}, {0x7C}},
        {0x06BBFE, {0xEB}, {0x7C}}, {0x0EF1A7, {0xEB}, {0x75}}}},
};
static bool unlockAll;

static void writeBytes(uintptr_t off, const std::vector<uint8_t>& b) {
    void* p = reinterpret_cast<void*>(base + off);
    DWORD old;
    VirtualProtect(p, b.size(), PAGE_EXECUTE_READWRITE, &old);
    memcpy(p, b.data(), b.size());
    VirtualProtect(p, b.size(), old, &old);
}
static bool matches(uintptr_t off, const std::vector<uint8_t>& b) {
    return memcmp(reinterpret_cast<void*>(base + off), b.data(), b.size()) == 0;
}
// N'ecrit que si l'exe contient les octets attendus (evite les crashs)
static void setHack(Hack& h, bool on) {
    for (auto& p : h.parts)
        if (!matches(p.off, p.orig) && !matches(p.off, p.on)) { h.enabled = false; return; }
    for (auto& p : h.parts) writeBytes(p.off, on ? p.on : p.orig);
    h.enabled = on;
}

static void updateSpeed() { Speedhack::SetSpeed(speedOn && speed > 0 ? speed : 1.f); }
static void updateFps() {
    CCApplication::sharedApplication()->setAnimationInterval(1.0 / (fpsOn && fps >= 30 ? fps : 60.f));
}
static bool cheating() { return noclip || (speedOn && speed != 1.f); }

// ---------- Hooks ----------
bool(__thiscall* isIconUnlocked)(void*, int, int);
bool __fastcall isIconUnlockedH(void* s, void*, int id, int type) { return unlockAll || isIconUnlocked(s, id, type); }
bool(__thiscall* isColorUnlocked)(void*, int, int);
bool __fastcall isColorUnlockedH(void* s, void*, int id, int type) { return unlockAll || isColorUnlocked(s, id, type); }

void(__thiscall* destroyPlayer)(CCNode*, int*);
void __fastcall destroyPlayerH(CCNode* s, void*, int* p) { if (!noclip) destroyPlayer(s, p); }

bool(__thiscall* playInit)(CCNode*, int*);
bool __fastcall playInitH(CCNode* s, void*, int* level) {
    cheated = cheating();
    return playInit(s, level);
}
void(__thiscall* playUpdate)(CCNode*, float);
void __fastcall playUpdateH(CCNode* s, void*, float dt) {
    if (cheating()) cheated = true; // reste vrai jusqu'au prochain niveau
    playUpdate(s, dt);
}
void(__fastcall* levelComplete)(CCNode*);
void __fastcall levelCompleteH(CCNode* s) {
    // Safe mode : meme appel de sortie que le projet d'origine
    if (safeMode || cheated) reinterpret_cast<void(__fastcall*)(CCNode*)>(base + 0x17DE80)(s);
    else levelComplete(s);
}

// ---------- Config ----------
static void saveConfig() {
    std::ofstream f("SilverHack.txt");
    f << noclip << ' ' << speedOn << ' ' << speed << ' ' << fpsOn << ' ' << fps << ' '
      << safeMode << ' ' << unlockAll;
    for (auto& h : hacks) f << ' ' << h.enabled;
}
static void loadConfig() {
    std::ifstream f("SilverHack.txt");
    if (!f) return;
    f >> noclip >> speedOn >> speed >> fpsOn >> fps >> safeMode >> unlockAll;
    for (auto& h : hacks) { bool on = false; f >> on; if (on) setHack(h, true); }
    updateSpeed();
    updateFps();
}

// ---------- Interface ----------
static void patchList(const char* tab) {
    for (auto& h : hacks) {
        if (std::string(h.tab) != tab) continue;
        bool on = h.enabled;
        if (ImGui::Checkbox(h.name, &on)) setHack(h, on);
    }
}
static void render() {
    if (fpsOn && fps >= 30 && CCDirector::sharedDirector()->getAnimationInterval() != 1.0 / fps) updateFps();
    if (!visible) return;
    if (explorer) render_explorer_window(explorer);

    ImGui::SetNextWindowSize({360, 300}, ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Silver Hack") && ImGui::BeginTabBar("tabs")) {
        if (ImGui::BeginTabItem("Joueur")) {
            ImGui::Checkbox("Noclip", &noclip);
            if (ImGui::Checkbox("Tout debloquer", &unlockAll)) {}
            patchList("Joueur");
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Global")) {
            if (ImGui::Checkbox("Speedhack", &speedOn)) updateSpeed();
            if (ImGui::SliderFloat("Vitesse", &speed, 0.1f, 3.f)) updateSpeed();
            if (ImGui::Checkbox("FPS bypass", &fpsOn)) updateFps();
            if (ImGui::InputFloat("FPS", &fps)) updateFps();
            ImGui::Checkbox("Safe mode", &safeMode);
            ImGui::TextColored(cheated ? ImVec4(1,0,0,1) : ImVec4(0,1,0,1), cheated ? "Triche detectee" : "Clean");
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Createur")) {
            patchList("Createur");
            if (ImGui::Button("Cocos Explorer")) explorer = !explorer;
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    if (ImGui::Button("Sauvegarder")) saveConfig();
    ImGui::End();
}

static DWORD WINAPI start(void*) {
    base = reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr));
    // Mauvaise version de l'exe : on arrete tout
    if (!matches(0x15BAAF, {0x75,0x62}) || !matches(0x1083C0, {0x0F,0x84,0x00,0x01,0x00,0x00})) {
        MessageBoxA(nullptr, "Cet exe n'est pas la version 2.0 attendue.", "Silver Hack", MB_OK);
        return 0;
    }
    if (MH_Initialize() != MH_OK) return 0;
    Speedhack::Setup();
    ImGuiHook::setToggleCallback([]() { visible = !visible; });
    ImGuiHook::setRenderFunction(render);
    ImGuiHook::setupHooks([](auto addr, auto hook, auto orig) {
        MH_CreateHook(addr, hook, orig);
        MH_EnableHook(addr);
    });
    writeBytes(0x170FC2, {0x90,0x90,0x90,0x90,0x90}); // anticheat speedhack
    Hook(base + 0x9AFC0, isIconUnlockedH, isIconUnlocked);
    Hook(base + 0x9B2A0, isColorUnlockedH, isColorUnlocked);
    Hook(base + 0x17B560, destroyPlayerH, destroyPlayer);
    Hook(base + 0x16AB80, playInitH, playInit);
    Hook(base + 0x170F30, playUpdateH, playUpdate);
    Hook(base + 0x16C830, levelCompleteH, levelComplete);
    MH_EnableHook(MH_ALL_HOOKS);
    loadConfig();
    return 0;
}

BOOL APIENTRY DllMain(HMODULE h, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        if (auto t = CreateThread(nullptr, 0, start, nullptr, 0, nullptr)) CloseHandle(t);
    }
    return TRUE;
}
