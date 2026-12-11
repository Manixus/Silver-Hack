// Silver Hack - menu pour GD 2.0 (Windows)
// Base et adresses : TechnicalHack de thelazycat2011 (licence MIT)
#include "includes.h"
#include "explorer.h"
#include <shellapi.h>
#pragma execution_character_set("utf-8")
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

static uintptr_t base;
static bool visible, explorer, noclip, speedOn, fpsOn, safeMode, cheated;
static float speed = 1.f, fps = 240.f;


// ---------- Langues : FR EN ES RU DE PT IT ----------
enum Key { k_player, k_global, k_creator, k_labels, k_settings, k_restart, k_wave, k_music, k_copy, k_edit, k_verify, k_objects, k_unlock, k_speed, k_safe, k_cheat, k_clean, k_clock, k_session, k_deaths, k_accuracy, k_status, k_text, k_corner, k_size, k_color, k_language, k_save, k_keys };
static const char* TR[][7] = {
    {"Joueur", "Player", "Jugador", "Игрок", "Spieler", "Jogador", "Giocatore"},
    {"Global", "Global", "Global", "Общее", "Global", "Global", "Globale"},
    {"Éditeur", "Editor", "Editor", "Редактор", "Editor", "Editor", "Editor"},
    {"Labels", "Labels", "Etiquetas", "Надписи", "Anzeigen", "Rótulos", "Etichette"},
    {"Réglages", "Settings", "Ajustes", "Настройки", "Optionen", "Opções", "Impostazioni"},
    {"Bouton restart", "Restart button", "Botón reiniciar", "Кнопка рестарта", "Neustart-Knopf", "Botão reiniciar", "Tasto riavvio"},
    {"Traînée wave solide", "Solid wave trail", "Estela wave sólida", "Сплошной след волны", "Feste Wave-Spur", "Rastro wave sólido", "Scia wave solida"},
    {"Synchro musique practice", "Practice music sync", "Música en práctica", "Музыка в практике", "Musik im Übungsmodus", "Música no treino", "Musica in pratica"},
    {"Copier tout niveau", "Copy any level", "Copiar cualquier nivel", "Копировать любой уровень", "Jedes Level kopieren", "Copiar qualquer nível", "Copia ogni livello"},
    {"Modifier tout niveau", "Edit any level", "Editar cualquier nivel", "Редактировать любой уровень", "Jedes Level bearbeiten", "Editar qualquer nível", "Modifica ogni livello"},
    {"Publier sans vérifier", "Verify hack", "Publicar sin verificar", "Без верификации", "Ohne Verifizierung", "Publicar sem verificar", "Senza verifica"},
    {"Objets illimités", "No object limit", "Objetos ilimitados", "Без лимита объектов", "Kein Objektlimit", "Objetos ilimitados", "Oggetti illimitati"},
    {"Tout débloquer", "Unlock all", "Desbloquear todo", "Открыть всё", "Alles freischalten", "Desbloquear tudo", "Sblocca tutto"},
    {"Vitesse", "Speed", "Velocidad", "Скорость", "Tempo", "Velocidade", "Velocità"},
    {"Mode sûr", "Safe mode", "Modo seguro", "Безопасный режим", "Sicherer Modus", "Modo seguro", "Modalità sicura"},
    {"Triche", "Cheating", "Trampa", "Читы", "Cheats", "Trapaça", "Trucchi"},
    {"Propre", "Clean", "Limpio", "Чисто", "Sauber", "Limpo", "Pulito"},
    {"Heure", "Clock", "Hora", "Часы", "Uhrzeit", "Hora", "Orologio"},
    {"Temps de session", "Session time", "Tiempo de sesión", "Время сессии", "Sitzungszeit", "Tempo de sessão", "Tempo sessione"},
    {"Morts noclip", "Noclip deaths", "Muertes noclip", "Смерти noclip", "Noclip-Tode", "Mortes noclip", "Morti noclip"},
    {"Précision noclip", "Noclip accuracy", "Precisión noclip", "Точность noclip", "Noclip-Genauigkeit", "Precisão noclip", "Precisione noclip"},
    {"État triche", "Cheat status", "Estado de trampa", "Статус читов", "Cheat-Status", "Status de trapaça", "Stato trucchi"},
    {"Texte perso", "Custom text", "Texto propio", "Свой текст", "Eigener Text", "Texto próprio", "Testo personale"},
    {"Position", "Position", "Posición", "Позиция", "Position", "Posição", "Posizione"},
    {"Taille", "Size", "Tamaño", "Размер", "Größe", "Tamanho", "Dimensione"},
    {"Couleur", "Color", "Color", "Цвет", "Farbe", "Cor", "Colore"},
    {"Langue", "Language", "Idioma", "Язык", "Sprache", "Idioma", "Lingua"},
    {"Sauvegarder", "Save", "Guardar", "Сохранить", "Speichern", "Salvar", "Salva"},
    {"F1 noclip, F2 speedhack, F3 labels", "F1 noclip, F2 speedhack, F3 labels", "F1 noclip, F2 speedhack, F3 etiquetas", "F1 noclip, F2 спидхак, F3 надписи", "F1 Noclip, F2 Speedhack, F3 Anzeigen", "F1 noclip, F2 speedhack, F3 rótulos", "F1 noclip, F2 speedhack, F3 etichette"},
};
static int language = 0;
static const char* T(Key k) { return TR[k][language]; }
// Texte traduit avec un identifiant ImGui stable
static std::string L(Key k) { return std::string(T(k)) + "###" + std::to_string((int)k); }

// ---------- Patchs memoire (offsets relatifs a l'exe) ----------
struct Part { uintptr_t off; std::vector<uint8_t> on, orig; };
struct Hack { std::string tab; std::string name; std::vector<Part> parts; bool enabled = false; bool custom = false; };

static std::vector<Hack> hacks = {
    {"player", "restart", {{0x15BC96, {0x39,0xC0}, {0x83,0xF8}}}},
    {"player", "wave", {{0x15F46B, {0x90,0x90}, {0x75,0x0C}}}},
    {"player", "music", {
        {0x17B765, {0x90,0x90}, {0x75,0x3E}},
        {0x17B797, {0x90,0x90}, {0x75,0x0C}},
        {0x17D0F5, {0x90,0x90,0x90,0x90,0x90,0x90}, {0x0F,0x85,0x53,0x02,0x00,0x00}},
        {0x17D953, {0x90,0x90}, {0x75,0x41}},
        {0x17D981, {0x90,0x90,0x90,0x90,0x90}, {0xE8,0x2A,0x3F,0xEA,0xFF}}}},
    {"player", "Jump hack", {{0x15FF7C, {0x90,0x90,0x90,0x90,0x90,0x90}, {0x0F,0x84,0xAD,0x01,0x00,0x00}}}},
    {"cosmetic", "No new best popup", {{0x17B84E, {0x90,0x90,0x90,0x90,0x90}, {0xE8,0x1D,0x1F,0xFF,0xFF}}}},
    {"cosmetic", "No death sound", {{0x17B7CA, {0x83,0xC4,0x18,0x90,0x90}, {0xE8,0x91,0x61,0xEA,0xFF}}}},
    {"creator", "copy", {{0x1083C0, {0xE9,0x01,0x01,0x00,0x00,0x90}, {0x0F,0x84,0x00,0x01,0x00,0x00}}}},
    {"creator", "edit", {{0x15BAAF, {0x90,0x90}, {0x75,0x62}}}},
    {"creator", "verify", {{0x0594E5, {0xEB}, {0x75}}}},
    {"creator", "objects", {
        {0x069910, {0xEB}, {0x74}}, {0x06B89A, {0xEB}, {0x7C}},
        {0x06BBFE, {0xEB}, {0x7C}}, {0x0EF1A7, {0xEB}, {0x75}}}},
};
static bool unlockAll;

// ---------- Labels ----------
static bool showLabels = true, lFps = true, lCps, lClock, lSession, lDeaths, lAcc, lStatus = true, lText;
static char customText[64] = "Silver Hack";
static int corner = 0;
static float labelSize = 18.f;
static float labelColor[3] = {1.f, 1.f, 1.f};
static int frames, deadFrames, deaths;
static bool diedNow, wasDead;
static DWORD lastPlay, startTick;
static std::vector<DWORD> clicks;

// ---------- Nouveaux hacks ----------
static bool noParticles, noTrail, stepper, stepNow, autoClick, clickDown, deathFlash, lockCursor, onTop;
static bool lTime, lFrames, autoSafe = true;
static float minAcc = 0.f, clickRate = 10.f, levelTime, scale = 1.f, alpha = 0.95f;
static float theme[3] = {0.45f, 0.50f, 0.58f}; // argent
static ImGuiTextFilter filter;
static bool completeNow;
static float labelOpacity = 0.8f;
static int page;
static bool lMaxCps, lTotal, lSpeed, clickDisplay, rainbow, highPriority, vsyncOff;
static int maxCps, totalClicks;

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
static bool cheating() {
    for (auto& h : hacks) if (h.enabled && h.tab == "player" && (h.custom || h.name == "Jump hack")) return true;
    return noclip || stepper || autoClick || (speedOn && speed != 1.f);
}

// ---------- Hooks ----------
bool(__thiscall* isIconUnlocked)(void*, int, int);
bool __fastcall isIconUnlockedH(void* s, void*, int id, int type) { return unlockAll || isIconUnlocked(s, id, type); }
bool(__thiscall* isColorUnlocked)(void*, int, int);
bool __fastcall isColorUnlockedH(void* s, void*, int id, int type) { return unlockAll || isColorUnlocked(s, id, type); }

void(__thiscall* destroyPlayer)(CCNode*, int*);
void __fastcall destroyPlayerH(CCNode* s, void*, int* p) {
    bool tooLow = minAcc > 0 && frames > 60 && 100.f * (frames - deadFrames) / frames < minAcc;
    if (noclip && !tooLow) diedNow = true;
    else destroyPlayer(s, p);
}

bool(__thiscall* playInit)(CCNode*, int*);
bool __fastcall playInitH(CCNode* s, void*, int* level) {
    cheated = cheating();
    frames = deadFrames = deaths = 0;
    wasDead = false;
    levelTime = 0;
    completeNow = false;
    return playInit(s, level);
}
void(__thiscall* playUpdate)(CCNode*, float);
void __fastcall playUpdateH(CCNode* s, void*, float dt) {
    if (cheating()) cheated = true; // reste vrai jusqu'au prochain niveau
    lastPlay = GetTickCount();
    if (stepper) {
        if (!stepNow) return;
        stepNow = false;
        dt = 1.f / 60.f;
    }
    levelTime += dt;
    diedNow = false;
    playUpdate(s, dt);
    frames++;
    if (diedNow) { deadFrames++; if (!wasDead) deaths++; }
    wasDead = diedNow;
    if (completeNow) {
        completeNow = false;
        cheated = true;
        // passe par le safe mode
        reinterpret_cast<void(__fastcall*)(CCNode*)>(base + 0x16C830)(s);
    }
}
void(__fastcall* levelComplete)(CCNode*);
void __fastcall levelCompleteH(CCNode* s) {
    // Safe mode : meme appel de sortie que le projet d'origine
    if (safeMode || (autoSafe && cheated)) reinterpret_cast<void(__fastcall*)(CCNode*)>(base + 0x17DE80)(s);
    else levelComplete(s);
}

// Hooks dans libcocos2d.dll (fonctions exportees)
void(__thiscall* particleDraw)(void*);
void __fastcall particleDrawH(void* s, void*) { if (!noParticles) particleDraw(s); }
void(__thiscall* trailDraw)(void*);
void __fastcall trailDrawH(void* s, void*) { if (!noTrail) trailDraw(s); }

// ---------- Masquer des elements (table virtuelle de chaque classe, methode visit) ----------
struct Hide { const char* name; uintptr_t vtable; bool on; void(__thiscall* orig)(void*); };
static Hide hides[] = {
    {"No circle effect", 0x1C2C18, false, nullptr},
    {"No flash effect", 0x1C32A8, false, nullptr},
    {"Hide wave trail", 0x1DF300, false, nullptr},
    {"Hide player", 0x203750, false, nullptr},
    {"Hide pause menu", 0x203240, false, nullptr},
    {"Hide achievement popups", 0x1C9EFC, false, nullptr},
    {"Hide ground", 0x1DB36C, false, nullptr},
    {"Hide loading circle", 0x1C63AC, false, nullptr},
    {"No menu animation", 0x1FC318, false, nullptr},
};
template <int N> void __fastcall visitH(void* s, void*) { if (!hides[N].on) hides[N].orig(s); }
template <int N> static void hookVisit() {
    uintptr_t slot = hides[N].vtable + 92 * 4;
    void* current = *reinterpret_cast<void**>(base + slot);
    if (reinterpret_cast<uintptr_t>(current) != base + 0x1A616A) return; // pas le bon exe
    hides[N].orig = reinterpret_cast<void(__thiscall*)(void*)>(current);
    void* hook = reinterpret_cast<void*>(&visitH<N>);
    std::vector<uint8_t> data(sizeof(hook));
    memcpy(data.data(), &hook, sizeof(hook));
    writeBytes(slot, data);
}

// ---------- Config ----------
struct Opt { const char* id; bool* v; };
static const std::vector<Opt> opts = {
    {"noclip", &noclip}, {"speedOn", &speedOn}, {"fpsOn", &fpsOn}, {"safe", &safeMode}, {"unlock", &unlockAll},
    {"labels", &showLabels}, {"lFps", &lFps}, {"lCps", &lCps}, {"lClock", &lClock}, {"lSession", &lSession},
    {"lDeaths", &lDeaths}, {"lAcc", &lAcc}, {"lStatus", &lStatus}, {"lText", &lText},
    {"noParticles", &noParticles}, {"noTrail", &noTrail}, {"flash", &deathFlash}, {"cursor", &lockCursor},
    {"onTop", &onTop}, {"lTime", &lTime}, {"lFrames", &lFrames}, {"autoSafe", &autoSafe},
    {"lMaxCps", &lMaxCps}, {"lTotal", &lTotal}, {"lSpeed", &lSpeed}, {"click", &clickDisplay},
    {"rainbow", &rainbow}, {"priority", &highPriority}, {"vsyncOff", &vsyncOff}};

static void saveConfig() {
    std::ofstream f("SilverHack.txt");
    for (auto& o : opts) f << o.id << ' ' << *o.v << '\n';
    f << "labelOpacity " << labelOpacity << "\n";
    f << "minAcc " << minAcc << "\nrate " << clickRate << "\nscale " << scale << "\nalpha " << alpha
      << "\ntheme " << theme[0] << ' ' << theme[1] << ' ' << theme[2] << "\n";
    f << "speed " << speed << "\nfps " << fps << "\nlang " << language << "\ncorner " << corner
      << "\nsize " << labelSize << "\ncolor " << labelColor[0] << ' ' << labelColor[1] << ' ' << labelColor[2]
      << "\ntext " << customText << '\n';
    for (auto& h : hides) f << "hide " << h.on << ' ' << h.name << '\n';
    for (auto& h : hacks) f << "hack " << h.enabled << ' ' << h.name << '\n';
}
static void loadConfig() {
    std::ifstream f("SilverHack.txt");
    std::string line;
    while (std::getline(f, line)) {
        std::istringstream in(line);
        std::string id;
        in >> id;
        for (auto& o : opts) if (id == o.id) in >> *o.v;
        if (id == "labelOpacity") in >> labelOpacity;
        if (id == "minAcc") in >> minAcc;
        if (id == "rate") in >> clickRate;
        if (id == "scale") in >> scale;
        if (id == "alpha") in >> alpha;
        if (id == "theme") in >> theme[0] >> theme[1] >> theme[2];
        if (id == "speed") in >> speed;
        if (id == "fps") in >> fps;
        if (id == "lang") in >> language;
        if (id == "corner") in >> corner;
        if (id == "size") in >> labelSize;
        if (id == "color") in >> labelColor[0] >> labelColor[1] >> labelColor[2];
        if (id == "text" && line.size() > 5) snprintf(customText, sizeof(customText), "%s", line.c_str() + 5);
        if (id == "hide") {
            bool on = false; std::string name;
            in >> on >> std::ws; std::getline(in, name);
            for (auto& h : hides) if (name == h.name) h.on = on;
        }
        if (id == "hack") {
            bool on = false; std::string name;
            in >> on >> std::ws; std::getline(in, name);
            if (on) for (auto& h : hacks) if (h.name == name) setHack(h, true);
        }
    }
    if (language < 0 || language > 6) language = 0;
    updateSpeed();
    updateFps();
}

// Hacks ajoutes sans recompiler, une ligne par hack :
// onglet(player/creator);Nom;offset hexa;octets d'origine;nouveaux octets
static std::vector<uint8_t> bytes(const std::string& text) {
    std::istringstream in(text);
    std::vector<uint8_t> out;
    unsigned v;
    while (in >> std::hex >> v) out.push_back((uint8_t)v);
    return out;
}
static void loadCustomHacks() {
    std::ifstream f("SilverHack_patches.txt");
    std::string line;
    while (std::getline(f, line)) {
        std::istringstream in(line);
        std::string tab, name, off, orig, on;
        if (!std::getline(in, tab, ';') || !std::getline(in, name, ';') || !std::getline(in, off, ';') ||
            !std::getline(in, orig, ';') || !std::getline(in, on)) continue;
        uintptr_t offset = strtoul(off.c_str(), nullptr, 16);
        auto a = bytes(on), b = bytes(orig);
        auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
        auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
        if (a.empty() || a.size() != b.size() || offset + a.size() > nt->OptionalHeader.SizeOfImage) continue;
        hacks.push_back({tab, name, {{offset, a, b}}, false, true});
    }
}

// ---------- Interface ----------
static bool focused() {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    return pid == GetCurrentProcessId();
}
static bool pressed(int vk) {
    static bool held[256];
    bool down = focused() && (GetAsyncKeyState(vk) & 0x8000);
    bool edge = down && !held[vk];
    held[vk] = down;
    return edge;
}
static void drawLabels() {
    DWORD now = GetTickCount();
    bool c1 = pressed(VK_LBUTTON), c2 = pressed(VK_SPACE), c3 = pressed(VK_UP);
    if (c1 || c2 || c3) { clicks.push_back(now); totalClicks++; }
    while (!clicks.empty() && now - clicks.front() > 1000) clicks.erase(clicks.begin());
    if (deathFlash && wasDead && now - lastPlay < 500)
        ImGui::GetForegroundDrawList()->AddRectFilled({0, 0}, ImGui::GetIO().DisplaySize, IM_COL32(255, 0, 0, 60));
    if ((int)clicks.size() > maxCps) maxCps = (int)clicks.size();
    if (clickDisplay) {
        bool down = (GetAsyncKeyState(VK_LBUTTON) | GetAsyncKeyState(VK_SPACE) | GetAsyncKeyState(VK_UP)) & 0x8000;
        ImVec2 size = ImGui::GetIO().DisplaySize;
        ImGui::GetForegroundDrawList()->AddCircleFilled({size.x - 40, size.y - 40}, 20,
            down ? IM_COL32(0, 255, 0, 220) : IM_COL32(120, 120, 120, 120));
    }
    std::vector<std::string> lines;
    char buf[128];
    if (lText) lines.push_back(customText);
    if (lFps) { snprintf(buf, sizeof(buf), "%.0f FPS", ImGui::GetIO().Framerate); lines.push_back(buf); }
    if (lCps) { snprintf(buf, sizeof(buf), "%d CPS", (int)clicks.size()); lines.push_back(buf); }
    if (lClock) {
        SYSTEMTIME t; GetLocalTime(&t);
        snprintf(buf, sizeof(buf), "%02d:%02d:%02d", t.wHour, t.wMinute, t.wSecond); lines.push_back(buf);
    }
    if (lSession) {
        DWORD sec = (now - startTick) / 1000;
        snprintf(buf, sizeof(buf), "%lu:%02lu:%02lu", sec / 3600, sec / 60 % 60, sec % 60); lines.push_back(buf);
    }
    if (lMaxCps) lines.push_back("Max CPS: " + std::to_string(maxCps));
    if (lTotal) lines.push_back("Clicks: " + std::to_string(totalClicks));
    if (lSpeed) { snprintf(buf, sizeof(buf), "Speed: %.2fx", speedOn ? speed : 1.f); lines.push_back(buf); }
    bool playing = now - lastPlay < 500;
    if (playing && lTime) { snprintf(buf, sizeof(buf), "Time: %.1f s", levelTime); lines.push_back(buf); }
    if (playing && lFrames) lines.push_back("Frame: " + std::to_string(frames));
    if (playing && lDeaths) lines.push_back(std::string("Deaths: ") + std::to_string(deaths));
    if (playing && lAcc && frames) {
        snprintf(buf, sizeof(buf), "%.2f%%", 100.f * (frames - deadFrames) / frames);
        lines.push_back(std::string("Accuracy: ") + buf);
    }
    if (lStatus) lines.push_back(cheated || cheating() ? "Cheating" : "Clean");

    if (!showLabels) lines.clear();

    // Vrais labels cocos2d, ajoutes a la scene en cours
    CCScene* scene = CCDirector::sharedDirector()->getRunningScene();
    if (!scene) return;
    CCSize win = CCDirector::sharedDirector()->getWinSize();
    float screenH = ImGui::GetIO().DisplaySize.y;
    if (screenH <= 0) return;
    float unit = win.height / screenH;
    float r = labelColor[0], g = labelColor[1], b = labelColor[2];
    if (rainbow) ImGui::ColorConvertHSVtoRGB((now % 4000) / 4000.f, 0.8f, 1.f, r, g, b);
    float y = corner >= 2 ? lines.size() * labelSize * unit + 4 : win.height - 4;
    for (int i = 0; i < 16; i++) {
        auto label = static_cast<CCLabelBMFont*>(scene->getChildByTag(987650 + i));
        if (i >= (int)lines.size()) { if (label) label->setVisible(false); continue; }
        if (!label) {
            label = CCLabelBMFont::create(" ", "bigFont.fnt");
            if (!label) return;
            scene->addChild(label, 99999, 987650 + i);
        }
        label->setVisible(true);
        label->setString(lines[i].c_str());
        label->setAnchorPoint(CCPoint(corner % 2 ? 1.f : 0.f, 1.f));
        label->setPosition(CCPoint(corner % 2 ? win.width - 4 : 4.f, y));
        float h = label->getContentSize().height;
        if (h > 0) label->setScale(labelSize * unit / h);
        label->setColor(ccc3((GLubyte)(r * 255), (GLubyte)(g * 255), (GLubyte)(b * 255)));
        label->setOpacity((GLubyte)(labelOpacity * 255));
        y -= labelSize * unit;
    }
}
// Case a cocher filtree par la barre de recherche
static bool box(const std::string& label, bool* v) {
    std::string visibleName = label.substr(0, label.find("###"));
    if (!filter.PassFilter(visibleName.c_str())) return false;
    // Interrupteur dessine a la main
    float h = ImGui::GetFrameHeight() * 0.85f, w = h * 1.8f;
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::PushID(label.c_str());
    bool changed = ImGui::InvisibleButton("sw", {w + 8 + ImGui::CalcTextSize(visibleName.c_str()).x, h});
    ImGui::PopID();
    if (changed) *v = !*v;
    auto draw = ImGui::GetWindowDrawList();
    ImU32 back = *v ? ImGui::ColorConvertFloat4ToU32({theme[0], theme[1] + 0.2f, theme[2] + 0.35f, 1})
                    : IM_COL32(60, 62, 70, 255);
    draw->AddRectFilled(p, {p.x + w, p.y + h}, back, h / 2);
    draw->AddCircleFilled({p.x + (*v ? w - h / 2 : h / 2), p.y + h / 2}, h / 2 - 2, IM_COL32(240, 242, 248, 255));
    draw->AddText({p.x + w + 8, p.y}, ImGui::GetColorU32(ImGuiCol_Text), visibleName.c_str());
    return changed;
}
static void patchList(const char* tab) {
    static const char* codes[] = {"restart", "wave", "music", "copy", "edit", "verify", "objects"};
    static const Key keys[] = {k_restart, k_wave, k_music, k_copy, k_edit, k_verify, k_objects};
    for (auto& h : hacks) {
        if (h.tab != tab) continue;
        bool on = h.enabled;
        std::string name = h.name;
        for (int k = 0; k < 7; k++) if (!h.custom && h.name == codes[k]) name = L(keys[k]);
        if (box(name, &on)) setHack(h, on);
    }
}
static void updateWindow() {
    static bool wasTop, wasLocked;
    HWND win = GetForegroundWindow();
    if (!focused()) return;
    if (onTop != wasTop) {
        SetWindowPos(win, onTop ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
        wasTop = onTop;
    }
    bool lock = lockCursor && !visible && GetTickCount() - lastPlay < 500;
    if (lock) {
        RECT r; GetClientRect(win, &r);
        POINT a = {r.left, r.top}, b = {r.right, r.bottom};
        ClientToScreen(win, &a); ClientToScreen(win, &b);
        RECT c = {a.x, a.y, b.x, b.y};
        ClipCursor(&c);
    } else if (wasLocked) ClipCursor(nullptr);
    wasLocked = lock;
}
static void updatePerformance() {
    static bool wasHigh, wasOff;
    if (highPriority != wasHigh) {
        SetPriorityClass(GetCurrentProcess(), highPriority ? HIGH_PRIORITY_CLASS : NORMAL_PRIORITY_CLASS);
        wasHigh = highPriority;
    }
    if (vsyncOff != wasOff) {
        typedef void* (WINAPI* GetGl)(const char*);
        typedef int(WINAPI* Swap)(int);
        auto get = reinterpret_cast<GetGl>(GetProcAddress(GetModuleHandleA("opengl32.dll"), "wglGetProcAddress"));
        if (get) if (auto swap = reinterpret_cast<Swap>(get("wglSwapIntervalEXT"))) swap(vsyncOff ? 0 : 1);
        wasOff = vsyncOff;
    }
}
static void updateClicker() {
    static DWORD last;
    DWORD now = GetTickCount();
    bool active = autoClick && !visible && focused() && now - lastPlay < 500;
    if (active && now - last >= (DWORD)(500.f / clickRate)) {
        clickDown = !clickDown;
        keybd_event(VK_SPACE, 0, clickDown ? 0 : KEYEVENTF_KEYUP, 0);
        last = now;
    } else if (!active && clickDown) {
        clickDown = false;
        keybd_event(VK_SPACE, 0, KEYEVENTF_KEYUP, 0);
    }
}
static void disableCheats() {
    noclip = speedOn = stepper = autoClick = false;
    for (auto& h : hacks) if (h.enabled && (h.custom || h.name == "Jump hack")) setHack(h, false);
    updateSpeed();
}

static void render() {
    if (fpsOn && fps >= 30 && CCDirector::sharedDirector()->getAnimationInterval() != 1.0 / fps) updateFps();
    if (pressed(VK_F1)) noclip = !noclip;
    if (pressed(VK_F2)) { speedOn = !speedOn; updateSpeed(); }
    if (pressed(VK_F3)) showLabels = !showLabels;
    if (pressed('C') && stepper) stepNow = true;
    updateClicker();
    updateWindow();
    updatePerformance();
    drawLabels();
    if (!visible) return;
    if (explorer) render_explorer_window(explorer);

    ImVec4 accent(theme[0], theme[1], theme[2], 1);
    ImVec4 soft(theme[0], theme[1], theme[2], 0.45f);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 12.f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6.f);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10, 9));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.07f, 0.08f, 0.10f, 1));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.11f, 0.12f, 0.15f, 1));
    ImGui::PushStyleColor(ImGuiCol_TitleBg, accent);
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive, accent);
    ImGui::PushStyleColor(ImGuiCol_Button, soft);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, accent);
    ImGui::PushStyleColor(ImGuiCol_Header, soft);
    ImGui::PushStyleColor(ImGuiCol_SliderGrab, accent);

    ImGui::SetNextWindowSize({700, 480}, ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Silver Hack###main2", nullptr, ImGuiWindowFlags_NoCollapse)) {
        ImGui::SetWindowFontScale(scale);
        const std::string pages[] = {L(k_player), L(k_global), L(k_creator), std::string("Cosmetic"), L(k_labels), std::string("Cheat safety"), L(k_settings)};
        ImGui::BeginChild("side", {165 * scale, 0}, true);
        ImGui::SetWindowFontScale(scale);
        for (int i = 0; i < 7; i++) {
            std::string name = pages[i].substr(0, pages[i].find("###")) + "###page" + std::to_string(i);
            if (ImGui::Selectable(name.c_str(), page == i, 0, {0, 28 * scale})) page = i;
        }
        ImGui::EndChild();
        ImGui::SameLine();
        ImGui::BeginChild("content", {0, 0}, true);
        ImGui::SetWindowFontScale(scale);
        filter.Draw("##search", 200 * scale);
        ImGui::Separator();
        if (page == 0) {
            if (ImGui::Button("Instant complete", {180, 0}) && GetTickCount() - lastPlay < 60000) completeNow = true;
            box("Noclip", &noclip);
            ImGui::SliderFloat("Min accuracy", &minAcc, 0.f, 100.f, "%.0f%%");
            box("Noclip death flash", &deathFlash);
            box("Frame stepper (C)", &stepper);
            box("Auto clicker", &autoClick);
            ImGui::SliderFloat("CPS", &clickRate, 1.f, 30.f, "%.0f");
            box(L(k_unlock), &unlockAll);
            patchList("player");
        }
        if (page == 1) {
            if (box("Speedhack", &speedOn)) updateSpeed();
            if (ImGui::SliderFloat(L(k_speed).c_str(), &speed, 0.1f, 3.f)) updateSpeed();
            if (box("FPS bypass", &fpsOn)) updateFps();
            if (ImGui::InputFloat("FPS", &fps)) updateFps();
            box("Lock cursor", &lockCursor);
            box("Always on top", &onTop);
            box("High priority", &highPriority);
            box("Disable V-Sync", &vsyncOff);
            if (ImGui::Button("Resources")) ShellExecuteA(nullptr, "open", "Resources", nullptr, nullptr, SW_SHOWNORMAL);
            ImGui::SameLine();
            if (ImGui::Button("AppData")) { char local[MAX_PATH]; ExpandEnvironmentStringsA("%LOCALAPPDATA%", local, MAX_PATH); ShellExecuteA(nullptr, "explore", local, nullptr, nullptr, SW_SHOWNORMAL); }
        }
        if (page == 2) {
            patchList("creator");
            if (ImGui::Button("Cocos Explorer")) explorer = !explorer;
        }
        if (page == 3) {
            box("No particles", &noParticles);
            box("No trail", &noTrail);
            patchList("cosmetic");
            for (auto& h : hides) box(h.name, &h.on);
        }
        if (page == 4) {
            box(L(k_labels), &showLabels);
            ImGui::Separator();
            box("FPS", &lFps);
            box("CPS", &lCps);
            box(L(k_clock), &lClock);
            box(L(k_session), &lSession);
            box("Level time", &lTime);
            box("Frame counter", &lFrames);
            box("Max CPS", &lMaxCps);
            box("Total clicks", &lTotal);
            box("Speed label", &lSpeed);
            box("Click indicator", &clickDisplay);
            box("Rainbow labels", &rainbow);
            box(L(k_deaths), &lDeaths);
            box(L(k_accuracy), &lAcc);
            box(L(k_status), &lStatus);
            box(L(k_text), &lText);
            ImGui::InputText("##text", customText, sizeof(customText));
            ImGui::SliderInt(L(k_corner).c_str(), &corner, 0, 3);
            ImGui::SliderFloat(L(k_size).c_str(), &labelSize, 10.f, 40.f);
            ImGui::ColorEdit3(L(k_color).c_str(), labelColor, ImGuiColorEditFlags_NoInputs);
            ImGui::SliderFloat("Label opacity", &labelOpacity, 0.1f, 1.f);
        }
        if (page == 5) {
            box(L(k_safe), &safeMode);
            box("Auto safe mode", &autoSafe);
            if (ImGui::Button("Disable cheats")) disableCheats();
            ImGui::TextUnformatted(T(cheated || cheating() ? k_cheat : k_clean));
        }
        if (page == 6) {
            const char* names[] = {"Français", "English", "Español", "Русский", "Deutsch", "Português", "Italiano"};
            ImGui::Combo(L(k_language).c_str(), &language, names, 7);
            ImGui::SliderFloat("UI scale", &scale, 0.8f, 1.6f);
            ImGui::SliderFloat("Opacity", &alpha, 0.4f, 1.f);
            ImGui::ColorEdit3("Theme", theme, ImGuiColorEditFlags_NoInputs);
            if (ImGui::Button(L(k_save).c_str())) saveConfig();
            ImGui::TextUnformatted(T(k_keys));
        }
        ImGui::EndChild();
    }
    ImGui::End();
    ImGui::PopStyleColor(8);
    ImGui::PopStyleVar(5);
}
// Police avec accents et cyrillique (sinon le russe affiche des ?)
static void initFont() {
    char path[MAX_PATH];
    GetWindowsDirectoryA(path, MAX_PATH);
    std::string font = std::string(path) + "\\Fonts\\segoeui.ttf";
    ImGuiIO& io = ImGui::GetIO();
    if (std::ifstream(font).good())
        io.Fonts->AddFontFromFileTTF(font.c_str(), 18.f, nullptr, io.Fonts->GetGlyphRangesCyrillic());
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
    startTick = GetTickCount();
    loadCustomHacks();
    ImGuiHook::setInitFunction(initFont);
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
    HMODULE cocos = GetModuleHandleA("libcocos2d.dll");
    if (auto p = GetProcAddress(cocos, "?draw@CCParticleSystemQuad@cocos2d@@UAEXXZ")) Hook(p, particleDrawH, particleDraw);
    if (auto t = GetProcAddress(cocos, "?draw@CCMotionStreak@cocos2d@@UAEXXZ")) Hook(t, trailDrawH, trailDraw);
    MH_EnableHook(MH_ALL_HOOKS);
    hookVisit<0>(); hookVisit<1>(); hookVisit<2>(); hookVisit<3>(); hookVisit<4>();
    hookVisit<5>(); hookVisit<6>(); hookVisit<7>(); hookVisit<8>();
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
