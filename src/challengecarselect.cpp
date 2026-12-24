// NFSMW Challenge Car Select
// Copyright (c) 2026 pspkurara. MIT License, see LICENSE.
//
// Lets you pick your own car for a Challenge Series event. After you confirm an event, the game opens the Custom Race
// car select (Car_Select.fng) instead of starting the race. The event's own car is in an extra list, "Challenge Series",
// and is selected by default. The other lists (Stock, Career, My Cars, Bonus) work as in Custom Race. The game's hidden
// Debug list, which holds the Challenge Series vehicles (police cars, taxi, garbage truck...), comes last.
//
// speed.exe 1.3 only. The addresses come from the NFSMW decompilation project (PC 1.3 symbols) and were checked
// against the disassembly.

#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <string>
#include "MinHook.h"

namespace {

// ---- game addresses (speed.exe 1.3) ----

// globals
constexpr uintptr_t kFEDatabase = 0x91CF90;      // cFrontendDatabase*
constexpr uintptr_t kFEng = 0x91CADC;            // cFEng::mInstance
constexpr uintptr_t kRaceDatabase = 0x91E004;    // GRaceDatabase::mObj
constexpr uintptr_t kChallengeRace = 0x9B9E7C;   // GRaceParameters* theChallengeRace
constexpr uintptr_t kForceCar = 0x905E2C;        // UIQRCarSelect::ForceCar

// functions
constexpr uintptr_t kChallengeNotify = 0x7AE680;      // UIQRChallengeSeries::NotificationMessage
constexpr uintptr_t kChallengeSetup = 0x7AE950;       // UIQRChallengeSeries::Setup
constexpr uintptr_t kArrayScrollerNotify = 0x5A58B0;  // ArrayScrollerMenu::NotificationMessage
constexpr uintptr_t kSetInitialPosition = 0x593560;   // ArrayScroller::SetInitialPosition(index)
constexpr uintptr_t kCarSelectNotify = 0x7C1770;      // UIQRCarSelect::NotificationMessage
constexpr uintptr_t kCarSelectSetup = 0x7C2780;       // UIQRCarSelect::Setup
constexpr uintptr_t kRefreshCarList = 0x7BF7B0;       // UIQRCarSelect::RefreshCarList
constexpr uintptr_t kScrollLists = 0x7BF970;          // UIQRCarSelect::ScrollLists(dir)
constexpr uintptr_t kRefreshHeader = 0x7ADA50;        // UIQRCarSelect::RefreshHeader
constexpr uintptr_t kSetupForPlayer = 0x7B4E20;       // UIQRCarSelect::SetupForPlayer(player)
constexpr uintptr_t kCommitStartRace = 0x7A3AF0;      // UIQRCarSelect::CommitChangeStartRace(allowError)
constexpr uintptr_t kCarSelectDtor = 0x7BAA30;        // UIQRCarSelect::~UIQRCarSelect
constexpr uintptr_t kGetPlayerCarType = 0x5FC5C0;     // GRaceParameters::GetPlayerCarType
constexpr uintptr_t kGetEventHash = 0x5FAB40;         // GRaceParameters::GetEventHash
constexpr uintptr_t kAllocCustomRace = 0x603440;      // GRaceDatabase::AllocCustomRace(race)
constexpr uintptr_t kSetStartupRace = 0x600AB0;       // GRaceDatabase::SetStartupRace(race, context)
constexpr uintptr_t kFreeCustomRace = 0x5E39E0;       // GRaceDatabase::FreeCustomRace(race)
constexpr uintptr_t kGetQuickRaceSettings = 0x56DBE0; // cFrontendDatabase::GetQuickRaceSettings(type)
constexpr uintptr_t kGetPlayerCarStable = 0x4061B0;   // cFrontendDatabase::GetPlayerCarStable(player)
constexpr uintptr_t kSetJoystickPort = 0x56DBA0;      // cFrontendDatabase::SetPlayersJoystickPort(player, port)
constexpr uintptr_t kMapJoyParam = 0x572FF0;          // FEngMapJoyParamToJoyport(param)
constexpr uintptr_t kGetCarRecord = 0x56ECC0;         // FEPlayerCarDB::GetCarRecordByHandle(handle)
constexpr uintptr_t kCreatePresetCar = 0x590A20;      // FEPlayerCarDB::CreateNewPresetCar(name)
constexpr uintptr_t kDeleteCar = 0x581370;            // FEPlayerCarDB::DeleteCar(handle, filter, wasSold)
constexpr uintptr_t kGetNumCars = 0x5812C0;           // FEPlayerCarDB::GetNumCars(filter)
constexpr uintptr_t kSaveProfile = 0x590150;          // cFrontendDatabase::SaveUserProfileToBuffer(buffer, size)
constexpr uintptr_t kFindPresetCar = 0x748130;        // FindFEPresetCar(hash)
constexpr uintptr_t kFEHashUpper = 0x5AF1C0;          // FEHashUpper(string)
constexpr uintptr_t kUpgradesFlush = 0x66B910;        // Physics::Upgrades::Flush
constexpr uintptr_t kQueuePackageSwitch = 0x525940;   // cFEng::QueuePackageSwitch(name, arg, mask, bool)
constexpr uintptr_t kSetLanguageHash = 0x525220;      // FEngSetLanguageHash(package, object, hash)
constexpr uintptr_t kSetTextureHash = 0x527EE0;       // FEngSetTextureHash(package, object, hash)
constexpr uintptr_t kFEManagerGet = 0x516E10;         // FEManager::Get
constexpr uintptr_t kGameMalloc = 0x652AD0;           // the game's malloc
constexpr uintptr_t kGameFree = 0x652B00;             // the game's free

// UIQRChallengeSeries members
constexpr uintptr_t kScroller = 0x2C;      // ArrayScroller (a base class): the event list
// ArrayScroller members
constexpr uintptr_t kScrollerData = 0x10;     // bList of ArrayDatum: head, tail
constexpr uintptr_t kScrollerCurrent = 0x18;  // ArrayDatum*
constexpr size_t kScrollerRefreshHeader = 2;  // virtual function index
// ChallengeDatum members
constexpr uintptr_t kDatumNode = 0x4;      // list node: next, prev
constexpr uintptr_t kDatumRace = 0x18;     // GRaceParameters*

// UIQRCarSelect members
constexpr uintptr_t kPackageName = 0x10;   // const char* (MenuScreen)
constexpr uintptr_t kCarList = 0x2C;       // bTList<SelectableCar>: head, tail
constexpr uintptr_t kSelectedCar = 0x34;   // SelectableCar*
constexpr uintptr_t kListHandles = 0x50;   // uint32[6], the last car of each list, see kLists
constexpr uintptr_t kShowcase = 0x1A5;     // bool
constexpr uintptr_t kPlayerNum = 0x1A8;    // int
constexpr uintptr_t kFilter = 0x1AC;       // uint32: region bits << 16 | list bit
constexpr uintptr_t kPrevButton = 0x1B0;   // uint32 message

// SelectableCar, a list node (uint32 each): next, prev, car handle, locked
constexpr int kNodeNext = 0, kNodePrev = 1, kNodeHandle = 2, kNodeLocked = 3;
constexpr size_t kNodeSize = 0x10;

// FEDatabase members
constexpr uintptr_t kGameMode = 0x12C;     // eFE_GAME_MODE bits
constexpr uint32_t kModeChallenge = 2, kModeQuickRace = 4, kModeSelect = 0x400;

// FEPlayerCarDB: starts with its car records
constexpr int kCarRecords = 200;
constexpr size_t kCarRecordSize = 0x14;
constexpr uintptr_t kRecHandle = 0x0, kRecFEKey = 0x4, kRecVehicle = 0x8, kRecFilter = 0xC;

// car lists (the filter bits of a car record)
constexpr uint32_t kListStock = 0x01, kListCareer = 0x02, kListMyCars = 0x04, kListBonus = 0x08, kListPreset = 0x10,
                   kListDebug = 0x20;
constexpr uint32_t kListChallenge = 0x80;  // not used by the game
constexpr uint32_t kListsNormal = kListStock | kListCareer | kListMyCars | kListBonus | kListPreset;
constexpr uint32_t kAllRegions = 0xF0000;
constexpr uint32_t kCareerStartHandle = 0x12345678;  // the career start car (FEPlayerCarDB::Default)
constexpr uintptr_t kRecCustomization = 0x10, kRecCareer = 0x11;
// and its customization records: the parts of the My Cars, Career, Bonus and preset cars, by index in kRecCustomization
constexpr uintptr_t kCustomizations = 0xFA0;
constexpr int kCustomizationRecords = 75;
constexpr size_t kCustomizationSize = 0x198;
constexpr uintptr_t kCustomizationHandle = 0x194;  // uint8, 0xFF = free

// The game's lists in the order up and down go through them, after the Challenge Series list. handle is the place of the
// list in the screen's kListHandles.
struct GameList { uint32_t filter; int handle; };
constexpr GameList kLists[] = {{kListStock, 0}, {kListCareer, 1}, {kListMyCars, 2}, {kListBonus, 3}, {kListDebug, 5}};
constexpr int kGameLists = sizeof kLists / sizeof kLists[0];

constexpr uint32_t kInvalidHandle = 0xFFFFFFFF;

// messages and hashes
constexpr uint32_t kMsgButtonPressed = 0x0C407210;
constexpr uint32_t kMsgDialogYes = 0xD05FC3A3;
constexpr uint32_t kMsgExitComplete = 0xE1FDE1D1;
constexpr uint32_t kMsgPadBack = 0x911AB364;
constexpr uint32_t kObjListName = 0xAA9834BC;          // car select: list title text
constexpr uint32_t kObjListIcon = 0xE3B271B8;          // car select: list icon
constexpr uint32_t kTextChallengeSeries = 0xCC8CB746;  // "Challenge Series" (main menu)
constexpr uint32_t kIconChallengeSeries = 0x9A962438;  // the main menu's Challenge Series icon

// ---- game calls ----

template <class T> T& At(uintptr_t p) { return *reinterpret_cast<T*>(p); }
template <class T> T& At(void* p, uintptr_t off) { return *reinterpret_cast<T*>(reinterpret_cast<uintptr_t>(p) + off); }

void* FEDatabase() { return At<void*>(kFEDatabase); }
void* FEng() { return At<void*>(kFEng); }
void* RaceDatabase() { return At<void*>(kRaceDatabase); }

// The player's Custom Race car of the current race type (QuickRaceSettings holds one car handle per player at +0x10).
uint32_t* QuickRaceSlot(int player) {
    auto fn = reinterpret_cast<uint8_t*(__thiscall*)(void*, int)>(kGetQuickRaceSettings);
    return reinterpret_cast<uint32_t*>(fn(FEDatabase(), 11) + 0x10) + player;  // 11 = the current race type
}

void* Stable(int player) { return reinterpret_cast<void*(__thiscall*)(void*, int)>(kGetPlayerCarStable)(FEDatabase(), player); }
void* CarRecord(void* stable, uint32_t handle) { return reinterpret_cast<void*(__thiscall*)(void*, uint32_t)>(kGetCarRecord)(stable, handle); }
uint32_t EventHash(void* race) { return reinterpret_cast<uint32_t(__thiscall*)(void*)>(kGetEventHash)(race); }
void QueueSwitch(const char* name) { reinterpret_cast<void(__thiscall*)(void*, const char*, int, uint32_t, bool)>(kQueuePackageSwitch)(FEng(), name, 0, 0, false); }
void RefreshCarList(void* screen) { reinterpret_cast<void(__thiscall*)(void*)>(kRefreshCarList)(screen); }
void RefreshHeader(void* screen) { reinterpret_cast<void(__thiscall*)(void*)>(kRefreshHeader)(screen); }

// ---- settings and log ----

std::wstring g_dir;  // the folder of the ASI, with a trailing slash
bool g_enabled = true;
bool g_skipConfirm = true;
bool g_debugCars = true;
bool g_log = false;

// NFSMWChallengeCarSelect.ini of the source tree, written when the INI is missing
const char kDefaultIni[] =
#include "default_ini.inc"
    ;

void Log(const char* fmt, ...) {
    if (!g_log) return;
    FILE* f = nullptr;
    if (_wfopen_s(&f, (g_dir + L"NFSMWChallengeCarSelect.log").c_str(), L"a") || !f) return;
    SYSTEMTIME t;
    GetLocalTime(&t);
    fprintf(f, "%02d:%02d:%02d.%03d ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    va_list a;
    va_start(a, fmt);
    vfprintf(f, fmt, a);
    va_end(a);
    fputc('\n', f);
    fclose(f);
}

int ReadInt(const std::wstring& ini, const wchar_t* key, int def) {
    wchar_t buf[64];
    GetPrivateProfileStringW(L"Main", key, L"", buf, 64, ini.c_str());
    if (!buf[0]) return def;
    return _wtoi(buf);  // stops at the "//" comment
}

void LoadSettings() {
    std::wstring ini = g_dir + L"NFSMWChallengeCarSelect.ini";
    if (GetFileAttributesW(ini.c_str()) == INVALID_FILE_ATTRIBUTES) {
        FILE* f = nullptr;
        if (!_wfopen_s(&f, ini.c_str(), L"wb") && f) {
            fwrite(kDefaultIni, 1, sizeof kDefaultIni - 1, f);
            fclose(f);
        }
    }
    g_enabled = ReadInt(ini, L"Enabled", 1) != 0;
    g_skipConfirm = ReadInt(ini, L"SkipConfirm", 1) != 0;
    g_debugCars = ReadInt(ini, L"ShowDebugCars", 1) != 0;
    g_log = ReadInt(ini, L"Log", 0) != 0;
}

// ---- state ----

struct {
    bool active = false;          // the car select was opened for a challenge and is still open
    uint32_t handle = 0;          // car record handle of the challenge car (the hash of its preset name)
    char preset[64] = {};         // its preset name
    bool ownRecord = false;       // the car stable has a record this mod made, so it has to remove it again
    uint32_t savedCar = 0;        // the Custom Race car from before the car select
    uint32_t eventHash = 0;       // the challenge event
    bool removePending = false;   // remove the record once the car select screen is gone
    bool useOwnCar = false;       // the next race of overrideEvent takes the selected car
    uint32_t overrideEvent = 0;   // the event that useOwnCar is for
    bool modeSwitched = false;    // the front end is in Custom Race mode while the car select is open
    uint32_t savedMode = 0;       // the game mode from before the switch
    void* screen = nullptr;       // the car select screen opened for a challenge, until it is destroyed
} s;

// The last selections. The game forgets them with the screen, so they are kept here until the game is closed.
struct {
    uint32_t event = 0;           // the last selected event of the Challenge Series
    uint32_t cars[kGameLists] = {kInvalidHandle, kInvalidHandle, kInvalidHandle, kInvalidHandle, kInvalidHandle};  // see kLists
    uint32_t customRaceCar = kInvalidHandle;  // the Custom Race car when the car select was last opened
} g_last;

bool IsCarInList(uint32_t handle, uint32_t list) {
    if (handle == kInvalidHandle) return false;
    void* rec = CarRecord(Stable(0), handle);
    return rec && (At<uint32_t>(rec, kRecFilter) & list);
}

// A Debug car that races a challenge. The race and the pause menu read it from the Custom Race car, but it must not stay
// there: the game saves that car, and from the Debug list its own Custom Race car select runs into lists that don't exist.
struct {
    uint32_t* slot = nullptr;     // the Custom Race car of the race type, null when no Debug car is in it
    uint32_t car = 0;
    uint32_t before = 0;          // the car to put back
} g_debugRace;

// Whether the car is still there. Another profile may have been loaded since, with other cars under the same handles.
bool IsDebugRaceCar() {
    return g_debugRace.slot && *g_debugRace.slot == g_debugRace.car && IsCarInList(g_debugRace.car, kListDebug) &&
           CarRecord(Stable(0), g_debugRace.before);
}

void EndDebugRace() {
    if (!g_debugRace.slot) return;
    if (IsDebugRaceCar()) {
        *g_debugRace.slot = g_debugRace.before;
        Log("custom race car restored to %08X after the race with debug car %08X", g_debugRace.before, g_debugRace.car);
    }
    g_debugRace.slot = nullptr;
}

// The challenge car needs a car record and a customization record. A stable with 200 cars or 75 customizations has no
// room for them. Then a record that only the Debug list shows, and the parts of a car that no list shows at that moment,
// are lent for it. The challenge car has its records only while the Challenge Series list is on the screen, so every
// other list is complete when it is shown. The lent bytes are kept here and go back to the same place.
struct {
    bool lent = false;
    int index = -1;
    uint8_t bytes[kCarRecordSize] = {};
} g_lent;

struct {
    bool lent = false;
    int index = -1;
    uint8_t bytes[kCustomizationSize] = {};
} g_lentParts;

uint8_t* RecordAt(void* stable, int i) { return static_cast<uint8_t*>(stable) + i * kCarRecordSize; }

uint8_t* PartsAt(void* stable, int i) { return static_cast<uint8_t*>(stable) + kCustomizations + i * kCustomizationSize; }

bool LendHiddenRecord(void* stable) {
    for (int i = 0; i < kCarRecords; ++i)
        if (At<uint32_t>(RecordAt(stable, i), kRecHandle) == kInvalidHandle) return false;  // not needed
    for (int i = kCarRecords - 1; i >= 0; --i) {
        uint8_t* rec = RecordAt(stable, i);
        const uint32_t handle = At<uint32_t>(rec, kRecHandle);
        if (handle == kInvalidHandle || handle == kCareerStartHandle || handle == s.savedCar) continue;
        if (At<uint32_t>(rec, kRecFilter) & kListsNormal) continue;
        if (rec[kRecCustomization] != 0xFF || rec[kRecCareer] != 0xFF) continue;
        std::memcpy(g_lent.bytes, rec, kCarRecordSize);
        g_lent.index = i;
        g_lent.lent = true;
        At<uint32_t>(rec, kRecHandle) = kInvalidHandle;
        Log("car stable is full, lending hidden record %d (handle %08X, vehicle %08X)", i, handle, At<uint32_t>(rec, kRecVehicle));
        return true;
    }
    return false;
}

void ReturnHiddenRecord() {
    if (!g_lent.lent) return;
    g_lent.lent = false;
    void* stable = Stable(0);
    uint8_t* rec = RecordAt(stable, g_lent.index);
    if (At<uint32_t>(rec, kRecHandle) != kInvalidHandle) {
        // Should not happen: the challenge car took this place and is gone again. Find another free place.
        rec = nullptr;
        for (int i = 0; i < kCarRecords && !rec; ++i)
            if (At<uint32_t>(RecordAt(stable, i), kRecHandle) == kInvalidHandle) rec = RecordAt(stable, i);
    }
    if (!rec) {
        Log("no place to put back hidden record %08X", *reinterpret_cast<uint32_t*>(g_lent.bytes));
        return;
    }
    std::memcpy(rec, g_lent.bytes, kCarRecordSize);
    Log("put back hidden record %08X", *reinterpret_cast<uint32_t*>(g_lent.bytes));
}

bool LendParts(void* stable) {
    enum : uint8_t { kUnused, kBonus, kKeep } use[kCustomizationRecords] = {};
    for (int i = 0; i < kCustomizationRecords; ++i)
        if (PartsAt(stable, i)[kCustomizationHandle] == 0xFF) return false;  // not needed
    for (int i = 0; i < kCarRecords; ++i) {
        uint8_t* rec = RecordAt(stable, i);
        const uint32_t handle = At<uint32_t>(rec, kRecHandle);
        if (handle == kInvalidHandle || rec[kRecCustomization] >= kCustomizationRecords) continue;
        const bool bonus = (At<uint32_t>(rec, kRecFilter) & 0xFFFF) == kListBonus && handle != s.savedCar;
        use[rec[kRecCustomization]] = bonus ? kBonus : kKeep;
    }
    for (uint8_t wanted : {kUnused, kBonus}) {
        for (int i = kCustomizationRecords - 1; i >= 0; --i) {
            if (use[i] != wanted) continue;
            std::memcpy(g_lentParts.bytes, PartsAt(stable, i), kCustomizationSize);
            g_lentParts.index = i;
            g_lentParts.lent = true;
            PartsAt(stable, i)[kCustomizationHandle] = 0xFF;
            Log("customizations are full, lending %d (%s)", i, wanted == kUnused ? "no car uses it" : "of a bonus car");
            return true;
        }
    }
    return false;
}

// The challenge car is gone, and its customization was the only free one, so the place is free again.
void ReturnParts() {
    if (!g_lentParts.lent) return;
    g_lentParts.lent = false;
    std::memcpy(PartsAt(Stable(0), g_lentParts.index), g_lentParts.bytes, kCustomizationSize);
    Log("put back customization %d", g_lentParts.index);
}

// All Challenge Series presets share a placeholder front end key, so their record would show "temp" as its name and
// logo. Take the key of the Stock record of the same vehicle instead, which is what the car shows in the Stock list.
void UseStockFrontEndKey(void* stable, void* rec) {
    uint32_t& feKey = At<uint32_t>(rec, kRecFEKey);
    const uint32_t vehicle = At<uint32_t>(rec, kRecVehicle);
    for (int i = 0; i < kCarRecords; ++i) {
        uint8_t* other = RecordAt(stable, i);
        if (other == rec || At<uint32_t>(other, kRecHandle) == kInvalidHandle) continue;
        if (At<uint32_t>(other, kRecVehicle) == vehicle && (At<uint32_t>(other, kRecFilter) & kListStock)) {
            Log("front end key %08X -> %08X (stock record)", feKey, At<uint32_t>(other, kRecFEKey));
            feKey = At<uint32_t>(other, kRecFEKey);
            return;
        }
    }
    Log("no stock record for vehicle %08X, keeping front end key %08X", vehicle, feKey);
}

// The car select lists records of the player's car stable, so the challenge car needs one. Uses the record that is there
// already, or makes one. Returns false when there is no room.
bool PlaceEventCar() {
    void* stable = Stable(0);
    if (CarRecord(stable, s.handle)) return true;
    auto create = [&]() {
        void* r = reinterpret_cast<void*(__thiscall*)(void*, const char*)>(kCreatePresetCar)(stable, s.preset);
        reinterpret_cast<void(__cdecl*)()>(kUpgradesFlush)();
        return r;
    };
    void* rec = create();
    if (!rec) {
        const bool lentRecord = LendHiddenRecord(stable), lentParts = LendParts(stable);
        if (lentRecord || lentParts) rec = create();
        if (!rec) {
            ReturnParts();
            ReturnHiddenRecord();
            return false;
        }
    }
    s.ownRecord = true;
    UseStockFrontEndKey(stable, rec);
    return true;
}

// Removes the challenge car record this mod made. Nothing may use it any more.
void RemoveEventCar() {
    if (!s.ownRecord) return;
    s.ownRecord = false;
    bool ok = reinterpret_cast<bool(__thiscall*)(void*, uint32_t, uint32_t, bool)>(kDeleteCar)(Stable(0), s.handle, kListPreset, false);
    Log("removed the challenge car record %08X: %d", s.handle, ok);
    ReturnParts();
    ReturnHiddenRecord();
}

void RemoveLeftEventCar() {
    if (!s.removePending) return;
    s.removePending = false;
    RemoveEventCar();
}

uint32_t List(void* screen) { return At<uint32_t>(screen, kFilter) & 0xFFFF; }
void SetList(void* screen, uint32_t list) { At<uint32_t>(screen, kFilter) = (At<uint32_t>(screen, kFilter) & 0xFFFF0000) | list; }

// The last car of one of the game's lists, as the screen knows it.
uint32_t& ListCar(void* screen, int i) { return (&At<uint32_t>(screen, kListHandles))[kLists[i].handle]; }

// The Debug list can be switched off, and some edited saves have no cars in it.
bool IsListShown(uint32_t list) {
    if (list != kListDebug) return true;
    return g_debugCars && reinterpret_cast<int(__thiscall*)(void*, uint32_t)>(kGetNumCars)(Stable(0), kAllRegions | kListDebug) > 0;
}

// Makes a car the last one of its list.
void RememberCar(uint32_t handle) {
    for (int i = 0; i < kGameLists; ++i) {
        if (!IsCarInList(handle, kLists[i].filter)) continue;
        g_last.cars[i] = handle;
        return;
    }
}

// Gives a new car select screen the last car of each list. Cars that were sold or deleted since are left out.
void RestoreListCars(void* screen) {
    for (int i = 0; i < kGameLists; ++i)
        if (IsCarInList(g_last.cars[i], kLists[i].filter)) ListCar(screen, i) = g_last.cars[i];
}

void SaveListCars(void* screen) {
    for (int i = 0; i < kGameLists; ++i)
        if (IsCarInList(ListCar(screen, i), kLists[i].filter)) g_last.cars[i] = ListCar(screen, i);
}

uint32_t& GameMode() { return At<uint32_t>(FEDatabase(), kGameMode); }

// The garage camera of a screen depends on the game mode. Custom Race runs the car select in quick race mode with the
// mode select bit set, which gives the "quickrace_car_select" camera. Use the same mode while the car select is open,
// and put the Challenge Series mode back before the race starts or the Challenge Series opens again.
void SwitchToQuickRaceMode() {
    if (s.modeSwitched) return;
    s.savedMode = GameMode();
    GameMode() = (s.savedMode & ~kModeChallenge) | kModeQuickRace | kModeSelect;
    s.modeSwitched = true;
}

void RestoreMode() {
    if (!s.modeSwitched) return;
    GameMode() = s.savedMode;
    s.modeSwitched = false;
}

void LeaveCarSelect() {
    RestoreMode();
    s.active = false;
    s.removePending = s.ownRecord;
}

// ---- hooks ----

using NotifyFn = void(__fastcall*)(void*, void*, uint32_t, void*, uint32_t, uint32_t);
using ThisFn = void(__fastcall*)(void*, void*);
using IntFn = void(__fastcall*)(void*, void*, int);
using CarTypeFn = const char*(__fastcall*)(void*, void*);
using SaveFn = void(__fastcall*)(void*, void*, void*, int);

NotifyFn oChallengeNotify, oCarSelectNotify;
ThisFn oChallengeSetup, oCarSelectSetup, oRefreshCarList, oRefreshHeader, oCarSelectDtor;
IntFn oScrollLists, oCommitStartRace;
CarTypeFn oGetPlayerCarType;
SaveFn oSaveProfile;

// An event was picked, or "Race this event?" was answered with yes. Open the car select instead of starting the race.
// Returns false when the game should go on as usual.
bool OpenCarSelect(void* screen, uint32_t msg, void* obj, uint32_t p1, uint32_t p2) {
    void* race = At<void*>(kChallengeRace);
    const char* preset = oGetPlayerCarType(race, nullptr);
    if (!preset || !*preset) {
        Log("event has no player car, keeping the game's flow");
        return false;
    }
    uint32_t handle = reinterpret_cast<uint32_t(__cdecl*)(const char*)>(kFEHashUpper)(preset);
    if (!reinterpret_cast<void*(__cdecl*)(uint32_t)>(kFindPresetCar)(handle)) {
        Log("preset %s not found, keeping the game's flow", preset);
        return false;
    }
    if (strlen(preset) >= sizeof s.preset) return false;
    RemoveLeftEventCar();  // from an earlier visit (should not happen)

    uint32_t* slot = QuickRaceSlot(0);
    s.savedCar = *slot;
    s.handle = handle;
    strcpy_s(s.preset, preset);
    if (!PlaceEventCar()) {
        Log("no free car record for %s, keeping the game's flow", preset);
        return false;
    }

    // From here on this is what the game does before it starts the race.
    reinterpret_cast<void(__thiscall*)(void*, uint32_t, void*, uint32_t, uint32_t)>(kArrayScrollerNotify)(screen, msg, obj, p1, p2);
    int port = reinterpret_cast<int(__cdecl*)(int)>(kMapJoyParam)(static_cast<int>(p1));
    reinterpret_cast<void(__thiscall*)(void*, int, char)>(kSetJoystickPort)(FEDatabase(), 0, static_cast<char>(port));
    void* custom = reinterpret_cast<void*(__thiscall*)(void*, void*)>(kAllocCustomRace)(RaceDatabase(), race);
    reinterpret_cast<void(__thiscall*)(void*, void*, int)>(kSetStartupRace)(RaceDatabase(), custom, 0);  // 0 = quick race
    reinterpret_cast<void(__thiscall*)(void*, void*)>(kFreeCustomRace)(RaceDatabase(), custom);

    s.active = true;
    s.eventHash = EventHash(race);
    s.useOwnCar = false;
    if (s.savedCar != g_last.customRaceCar) {  // changed since the last visit, so it is the latest choice of its list
        RememberCar(s.savedCar);
        g_last.customRaceCar = s.savedCar;
    }
    *slot = handle;  // the car select starts on the challenge car
    At<uint32_t>(kForceCar) = kInvalidHandle;
    Log("event %08X, car %s (%08X, own record %d), custom race car was %08X", s.eventHash, preset, handle, s.ownRecord, s.savedCar);
    QueueSwitch("Car_Select.fng");
    return true;
}

uint32_t DatumEvent(void* datum) {
    void* race = datum ? At<void*>(datum, kDatumRace) : nullptr;
    return race ? EventHash(race) : 0;
}

// The game always starts on the first event. Go to the one that was selected last.
void SelectLastEvent(void* screen) {
    if (!g_last.event) return;
    void* scroller = static_cast<uint8_t*>(screen) + kScroller;
    auto* head = &At<uint32_t>(scroller, kScrollerData);
    int index = 0;
    for (auto* node = reinterpret_cast<uint32_t*>(*head); node != head; node = reinterpret_cast<uint32_t*>(*node), ++index) {
        if (DatumEvent(reinterpret_cast<uint8_t*>(node) - kDatumNode) != g_last.event) continue;
        if (index == 0) return;
        reinterpret_cast<void(__thiscall*)(void*, int)>(kSetInitialPosition)(scroller, index);
        auto refresh = At<void(__thiscall**)(void*)>(scroller, 0)[kScrollerRefreshHeader];
        refresh(scroller);
        Log("back on event %d (%08X)", index + 1, g_last.event);
        return;
    }
}

void __fastcall ChallengeNotify(void* screen, void* edx, uint32_t msg, void* obj, uint32_t p1, uint32_t p2) {
    // Every frame sends a message, so this always has the event that is selected when the screen closes.
    if (uint32_t event = DatumEvent(At<void*>(screen, kScroller + kScrollerCurrent))) g_last.event = event;
    // The car select is about to open: ignore a second press.
    if (s.active && (msg == kMsgButtonPressed || msg == kMsgDialogYes || msg == kMsgPadBack)) return;
    if (msg == kMsgButtonPressed && g_skipConfirm) {
        // Go on without "Race this event?". The selected event sets theChallengeRace here, or clears it when it is
        // locked. The game handles that one, and events that keep the game's flow still get the question.
        reinterpret_cast<void(__thiscall*)(void*, uint32_t, void*, uint32_t, uint32_t)>(kArrayScrollerNotify)(screen, msg, obj, p1, p2);
        if (At<void*>(kChallengeRace) && OpenCarSelect(screen, kMsgDialogYes, obj, p1, p2)) return;
    }
    if (msg == kMsgDialogYes && At<void*>(kChallengeRace) && OpenCarSelect(screen, msg, obj, p1, p2)) return;
    oChallengeNotify(screen, edx, msg, obj, p1, p2);
}

void __fastcall ChallengeSetup(void* screen, void* edx) {
    s.useOwnCar = false;  // back in the Challenge Series: the last race is over
    if (s.active) {       // the car select was left some other way
        *QuickRaceSlot(0) = s.savedCar;
        LeaveCarSelect();
    }
    EndDebugRace();
    oChallengeSetup(screen, edx);
    SelectLastEvent(screen);
}

void __fastcall CarSelectSetup(void* screen, void* edx) {
    if (s.active && !s.modeSwitched && !(GameMode() & kModeChallenge)) {
        // Not opened from the Challenge Series (should not happen): behave like the game.
        *QuickRaceSlot(0) = s.savedCar;
        LeaveCarSelect();
    }
    if (s.active) SwitchToQuickRaceMode();
    else EndDebugRace();  // Custom Race starts on its own car
    const uint32_t forced = At<uint32_t>(kForceCar);  // the car to select, when the showcase was closed
    oCarSelectSetup(screen, edx);
    if (!s.active) return;
    s.screen = screen;
    RestoreListCars(screen);
    if (*QuickRaceSlot(At<int>(screen, kPlayerNum)) == s.handle) {
        SetList(screen, kListChallenge);
        RefreshCarList(screen);
        RefreshHeader(screen);
    } else if (forced == kCareerStartHandle) {
        // The game opens the list of the car, except for this one. It goes to Stock and selects another car.
        SetList(screen, kListDebug);
        At<uint32_t>(kForceCar) = forced;
        RefreshCarList(screen);
        RefreshHeader(screen);
    }
}

// The Challenge Series list holds only the event's car.
void __fastcall CarSelectRefreshCarList(void* screen, void* edx) {
    if (!s.active || List(screen) != kListChallenge) {
        oRefreshCarList(screen, edx);
        return;
    }
    // Same list handling as the game: the nodes come from the game's heap, and the list head is a sentinel node.
    auto* head = reinterpret_cast<uint32_t*>(reinterpret_cast<uintptr_t>(screen) + kCarList);
    while (reinterpret_cast<uint32_t*>(head[kNodeNext]) != head) {
        auto* node = reinterpret_cast<uint32_t*>(head[kNodeNext]);
        auto* next = reinterpret_cast<uint32_t*>(node[kNodeNext]);
        auto* prev = reinterpret_cast<uint32_t*>(node[kNodePrev]);
        prev[kNodeNext] = reinterpret_cast<uint32_t>(next);
        next[kNodePrev] = reinterpret_cast<uint32_t>(prev);
        reinterpret_cast<void(__cdecl*)(void*)>(kGameFree)(node);
    }
    auto* node = static_cast<uint32_t*>(reinterpret_cast<void*(__cdecl*)(size_t)>(kGameMalloc)(kNodeSize));
    if (node) {
        node[kNodeHandle] = s.handle;
        node[kNodeLocked] = 0;
        auto* tail = reinterpret_cast<uint32_t*>(head[kNodePrev]);
        tail[kNodeNext] = reinterpret_cast<uint32_t>(node);
        head[kNodePrev] = reinterpret_cast<uint32_t>(node);
        node[kNodePrev] = reinterpret_cast<uint32_t>(tail);
        node[kNodeNext] = reinterpret_cast<uint32_t>(head);
    }
    // SetupForPlayer stores the selected car as the last car of the list, and an unknown list counts as Stock.
    // Keep the one of Stock.
    uint32_t stock = At<uint32_t>(screen, kListHandles);
    reinterpret_cast<void(__thiscall*)(void*, int)>(kSetupForPlayer)(screen, At<int>(screen, kPlayerNum));
    At<uint32_t>(screen, kListHandles) = stock;
}

// Up and down go through the lists, with the Challenge Series list first.
void __fastcall CarSelectScrollLists(void* screen, void* edx, int dir) {
    if (!s.active) {
        oScrollLists(screen, edx, dir);
        return;
    }
    if (dir != 1 && dir != -1) return;
    constexpr int n = kGameLists + 1;
    int i = 0;  // 0 = the Challenge Series list, otherwise kLists[i - 1]
    for (int k = 0; k < kGameLists; ++k)
        if (kLists[k].filter == List(screen)) i = k + 1;
    uint32_t* slot = QuickRaceSlot(At<int>(screen, kPlayerNum));
    if (i == 0) {  // from here on nothing uses the challenge car
        *slot = s.savedCar;
        RemoveEventCar();
        for (int k = 0; k < kGameLists; ++k)  // the last car of a list may have been the lent one
            if (ListCar(screen, k) == kInvalidHandle && IsCarInList(g_last.cars[k], kLists[k].filter)) ListCar(screen, k) = g_last.cars[k];
    }
    do i = (i + dir + n) % n;
    while (i > 0 && !IsListShown(kLists[i - 1].filter));
    if (i == 0) {
        const uint32_t car = *slot;
        *slot = s.handle;
        if (!PlaceEventCar()) {  // should not happen: there was room for it when the screen opened
            Log("no free car record for %s, leaving out its list", s.preset);
            *slot = car;
            i = dir == 1 ? 1 : (IsListShown(kLists[kGameLists - 1].filter) ? kGameLists : kGameLists - 1);
        }
    }
    SetList(screen, i == 0 ? kListChallenge : kLists[i - 1].filter);
    // A list starts on its last car or on the Custom Race car, whichever comes first in it. Make both the last car. A
    // list without one starts on the earlier Custom Race car when it has that, and on its first car otherwise.
    if (i > 0 && ListCar(screen, i - 1) != kInvalidHandle) *slot = ListCar(screen, i - 1);
    RefreshCarList(screen);
    RefreshHeader(screen);
}

// The game has no title or icon for the extra list. Use the ones of the main menu's Challenge Series.
void __fastcall CarSelectRefreshHeader(void* screen, void* edx) {
    oRefreshHeader(screen, edx);
    if (!s.active || List(screen) != kListChallenge) return;
    const char* pkg = At<const char*>(screen, kPackageName);
    reinterpret_cast<void(__cdecl*)(const char*, uint32_t, uint32_t)>(kSetLanguageHash)(pkg, kObjListName, kTextChallengeSeries);
    reinterpret_cast<void(__cdecl*)(const char*, uint32_t, uint32_t)>(kSetTextureHash)(pkg, kObjListIcon, kIconChallengeSeries);
}

void __fastcall CarSelectNotify(void* screen, void* edx, uint32_t msg, void* obj, uint32_t p1, uint32_t p2) {
    if (s.active && msg == kMsgExitComplete && !At<bool>(screen, kShowcase) && At<uint32_t>(screen, kPrevButton) == kMsgPadBack) {
        // Back: the game would go to Track_Options.fng. Go back to the Challenge Series instead.
        At<uint32_t>(kForceCar) = kInvalidHandle;
        *QuickRaceSlot(At<int>(screen, kPlayerNum)) = s.savedCar;
        uint8_t* manager = reinterpret_cast<uint8_t*(__cdecl*)()>(kFEManagerGet)();
        if (manager) manager[1] = 0;  // AllowControllerError(false), as the game does here
        LeaveCarSelect();
        Log("back to the Challenge Series, custom race car restored to %08X", s.savedCar);
        QueueSwitch("ChallengeSeries.fng");
        return;
    }
    oCarSelectNotify(screen, edx, msg, obj, p1, p2);
}

void __fastcall CarSelectCommitStartRace(void* screen, void* edx, int allowError) {
    if (s.active) {
        auto* car = At<uint32_t*>(screen, kSelectedCar);
        uint32_t handle = car ? car[kNodeHandle] : kInvalidHandle;
        if (handle == s.handle) {
            // The event's own car: the game takes it from the event, as usual.
            *QuickRaceSlot(At<int>(screen, kPlayerNum)) = s.savedCar;
            s.useOwnCar = false;
        } else {
            // Another car: it is already the Custom Race car of the current race type, which is what the game uses
            // when the event names no car.
            s.useOwnCar = true;
            s.overrideEvent = s.eventHash;
            if (IsCarInList(handle, kListDebug)) g_debugRace = {QuickRaceSlot(At<int>(screen, kPlayerNum)), handle, s.savedCar};
        }
        Log("start event %08X with %08X (own car %d)", s.eventHash, handle, s.useOwnCar);
        LeaveCarSelect();
    } else if (At<int>(screen, kPlayerNum) == 0) {
        // A car picked in Custom Race is also the last one of its list.
        if (auto* car = At<uint32_t*>(screen, kSelectedCar)) RememberCar(car[kNodeHandle]);
    }
    oCommitStartRace(screen, edx, allowError);
}

void __fastcall CarSelectDtor(void* screen, void* edx) {
    if (screen == s.screen) {
        SaveListCars(screen);
        s.screen = nullptr;
        Log("last cars: stock %08X, career %08X, my cars %08X, bonus %08X, debug %08X", g_last.cars[0], g_last.cars[1],
            g_last.cars[2], g_last.cars[3], g_last.cars[4]);
    }
    oCarSelectDtor(screen, edx);
    RemoveLeftEventCar();  // nothing on the screen uses the record any more
}

// Only QuickGame::CreateCars calls this, while the race loads. The front end is gone by then, so the record can go
// before anything saves the profile. Returning no car makes the game take the Custom Race car.
const char* __fastcall GetPlayerCarType(void* race, void* edx) {
    RemoveLeftEventCar();
    if (s.useOwnCar && race && EventHash(race) == s.overrideEvent) return nullptr;
    return oGetPlayerCarType(race, edx);
}

// The game writes the profile. Nothing this mod put there for a while may get into it: the challenge car record and the
// Custom Race car it stands in for. (Stance Enhancer and Stable Extension hook UserProfile::SaveToBuffer, so don't.)
void __fastcall SaveProfile(void* database, void* edx, void* buffer, int size) {
    uint32_t* slot = s.active ? QuickRaceSlot(0) : g_debugRace.slot;
    const uint32_t before = s.active ? s.savedCar : g_debugRace.before;
    const uint32_t car = slot ? *slot : 0;
    const bool swap = s.active || IsDebugRaceCar();
    const bool placed = s.ownRecord;
    if (swap) *slot = before;
    if (placed) RemoveEventCar();
    oSaveProfile(database, edx, buffer, size);
    if (placed) PlaceEventCar();
    if (swap) *slot = car;
    if (swap || placed) Log("profile written with custom race car %08X instead of %08X", before, car);
}

// ---- setup ----

// The first bytes of every hooked function in speed.exe 1.3. Another mod may have hooked one of them already (then it
// starts with a jump). That is fine for MinHook, so a jump counts as a match too.
struct Prologue { uintptr_t at; const char* bytes; };
constexpr Prologue kPrologues[] = {
    {kChallengeNotify, "\x8B\x44\x24\x10\x53"},
    {kChallengeSetup, "\x83\xEC\x0C\x53\x55"},
    {kCarSelectNotify, "\x81\xEC\x24\x03\x00"},
    {kCarSelectSetup, "\x56\x8B\xF1\x8B\x0D"},
    {kRefreshCarList, "\x83\xEC\x0C\x53\x8B"},
    {kScrollLists, "\xA1\x90\xCF\x91\x00"},
    {kRefreshHeader, "\x6A\xFF\x64\xA1\x00"},
    {kCommitStartRace, "\xE8\x1B\x33\xD7\xFF"},
    {kCarSelectDtor, "\x6A\xFF\x68\x13\x36"},
    {kGetPlayerCarType, "\x56\x8B\xF1\x8B\x46"},
    {kSaveProfile, "\x8B\x49\x10\xE9\xB8"},
};

bool IsSupportedExe() {
    for (const auto& p : kPrologues) {
        auto* code = reinterpret_cast<const uint8_t*>(p.at);
        if (IsBadReadPtr(code, 5)) return false;
        if (memcmp(code, p.bytes, 5) != 0 && code[0] != 0xE9) {
            Log("unexpected code at %08X", static_cast<unsigned>(p.at));
            return false;
        }
    }
    return true;
}

template <class T> bool Hook(uintptr_t at, void* detour, T* original, const char* name) {
    if (MH_CreateHook(reinterpret_cast<void*>(at), detour, reinterpret_cast<void**>(original)) != MH_OK) {
        Log("hook failed: %s", name);
        return false;
    }
    return true;
}

void Install() {
    LoadSettings();
    Log("NFSMW Challenge Car Select, enabled %d, skip confirm %d, debug cars %d", g_enabled, g_skipConfirm, g_debugCars);
    if (!g_enabled) return;
    if (!IsSupportedExe()) {
        Log("not speed.exe 1.3, doing nothing");
        return;
    }
    if (MH_Initialize() != MH_OK) return;
    bool ok = Hook(kChallengeNotify, &ChallengeNotify, &oChallengeNotify, "UIQRChallengeSeries::NotificationMessage") &&
              Hook(kChallengeSetup, &ChallengeSetup, &oChallengeSetup, "UIQRChallengeSeries::Setup") &&
              Hook(kCarSelectNotify, &CarSelectNotify, &oCarSelectNotify, "UIQRCarSelect::NotificationMessage") &&
              Hook(kCarSelectSetup, &CarSelectSetup, &oCarSelectSetup, "UIQRCarSelect::Setup") &&
              Hook(kRefreshCarList, &CarSelectRefreshCarList, &oRefreshCarList, "UIQRCarSelect::RefreshCarList") &&
              Hook(kScrollLists, &CarSelectScrollLists, &oScrollLists, "UIQRCarSelect::ScrollLists") &&
              Hook(kRefreshHeader, &CarSelectRefreshHeader, &oRefreshHeader, "UIQRCarSelect::RefreshHeader") &&
              Hook(kCommitStartRace, &CarSelectCommitStartRace, &oCommitStartRace, "UIQRCarSelect::CommitChangeStartRace") &&
              Hook(kCarSelectDtor, &CarSelectDtor, &oCarSelectDtor, "UIQRCarSelect::~UIQRCarSelect") &&
              Hook(kGetPlayerCarType, &GetPlayerCarType, &oGetPlayerCarType, "GRaceParameters::GetPlayerCarType") &&
              Hook(kSaveProfile, &SaveProfile, &oSaveProfile, "cFrontendDatabase::SaveUserProfileToBuffer");
    if (!ok || MH_EnableHook(MH_ALL_HOOKS) != MH_OK) {
        MH_Uninitialize();
        Log("not installed");
        return;
    }
    Log("installed");
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        wchar_t path[MAX_PATH];
        GetModuleFileNameW(module, path, MAX_PATH);
        g_dir = path;
        g_dir.resize(g_dir.find_last_of(L"\\/") + 1);
        Install();
    }
    return TRUE;
}
