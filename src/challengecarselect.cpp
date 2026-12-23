// NFSMW Challenge Car Select
// Copyright (c) 2026 pspkurara. MIT License, see LICENSE.
//
// Lets you pick your own car for a Challenge Series event. After you confirm an event, the game opens the Custom Race
// car select (Car_Select.fng) instead of starting the race. The event's own car is in an extra list, "Challenge Series",
// and is selected by default. The other lists (Stock, Career, My Cars, Bonus) work as in Custom Race.
//
// speed.exe 1.3 only. The addresses come from the NFSMW decompilation project (PC 1.3 symbols) and were checked
// against the disassembly.

#include <windows.h>
#include <intrin.h>
#include <cstdint>
#include <cstdio>
#include <cstdarg>
#include <string>
#include "MinHook.h"
#include "ChallengeSelectionMemory.h"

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
constexpr uintptr_t kCarSelectNotify = 0x7C1770;      // UIQRCarSelect::NotificationMessage
constexpr uintptr_t kCarSelectSetup = 0x7C2780;       // UIQRCarSelect::Setup
constexpr uintptr_t kRefreshCarList = 0x7BF7B0;       // UIQRCarSelect::RefreshCarList
constexpr uintptr_t kScrollLists = 0x7BF970;          // UIQRCarSelect::ScrollLists(dir)
constexpr uintptr_t kRefreshHeader = 0x7ADA50;        // UIQRCarSelect::RefreshHeader
constexpr uintptr_t kSetupForPlayer = 0x7B4E20;       // UIQRCarSelect::SetupForPlayer(player)
constexpr uintptr_t kArrayInitial = 0x593560;        // ArrayScroller::SetInitialPosition(index)
constexpr uintptr_t kArrayCount = 0x5106B0;          // ArrayScroller::GetNumDatum()
constexpr uintptr_t kArrayAt = 0x588250;             // ArrayScroller::GetDatumAt(index)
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
constexpr uintptr_t kFindPresetCar = 0x748130;        // FindFEPresetCar(hash)
constexpr uintptr_t kFEHashUpper = 0x5AF1C0;          // FEHashUpper(string)
constexpr uintptr_t kUpgradesFlush = 0x66B910;        // Physics::Upgrades::Flush
constexpr uintptr_t kQueuePackageSwitch = 0x525940;   // cFEng::QueuePackageSwitch(name, arg, mask, bool)
constexpr uintptr_t kSetLanguageHash = 0x525220;      // FEngSetLanguageHash(package, object, hash)
constexpr uintptr_t kSetTextureHash = 0x527EE0;       // FEngSetTextureHash(package, object, hash)
constexpr uintptr_t kFEManagerGet = 0x516E10;         // FEManager::Get
constexpr uintptr_t kGameMalloc = 0x652AD0;           // the game's malloc
constexpr uintptr_t kGameFree = 0x652B00;             // the game's free

// UIQRCarSelect members
constexpr uintptr_t kPackageName = 0x10;   // const char* (MenuScreen)
constexpr uintptr_t kCarList = 0x2C;       // bTList<SelectableCar>: head, tail
constexpr uintptr_t kSelectedCar = 0x34;   // SelectableCar*
constexpr uintptr_t kListHandles = 0x50;   // uint32[6], the last car of each list, [0] = Stock
constexpr uintptr_t kShowcase = 0x1A5;     // bool
constexpr uintptr_t kPlayerNum = 0x1A8;    // int
constexpr uintptr_t kFilter = 0x1AC;       // uint32: region bits << 16 | list bit
constexpr uintptr_t kPrevButton = 0x1B0;   // uint32 message

// SelectableCar, a list node (uint32 each): next, prev, car handle, locked
constexpr int kNodeNext = 0, kNodePrev = 1, kNodeHandle = 2, kNodeLocked = 3;
constexpr size_t kNodeSize = 0x10;

// FEDatabase members
constexpr uintptr_t kGameMode = 0x12C;     // eFE_GAME_MODE bits
// PC 1.3 UserProfile and the ChallengeSeries ArrayScroller subobject.
constexpr uintptr_t kProfileP1 = 0x10, kProfileNamed = 0x20, kProfileStable = 0x414;
constexpr uintptr_t kChallengeScroller = 0x2C, kChallengeDatumLocked = 0x16, kChallengeDatumRace = 0x18;
constexpr uint32_t kModeChallenge = 2, kModeQuickRace = 4, kModeSelect = 0x400;

// FEPlayerCarDB: starts with its car records
constexpr int kCarRecords = 200;
constexpr size_t kCarRecordSize = 0x14;
constexpr uintptr_t kRecHandle = 0x0, kRecFEKey = 0x4, kRecVehicle = 0x8, kRecFilter = 0xC;
constexpr uintptr_t kRecCustomization = 0x10, kRecCareer = 0x11;

// car lists (the filter bits of a car record)
constexpr uint32_t kListStock = 0x01, kListCareer = 0x02, kListMyCars = 0x04, kListBonus = 0x08, kListPreset = 0x10;
constexpr uint32_t kListChallenge = 0x80;  // not used by the game
constexpr uint32_t kListCycle[] = {kListChallenge, kListStock, kListCareer, kListMyCars, kListBonus};

constexpr uint32_t kInvalidHandle = 0xFFFFFFFF;

// messages and hashes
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
    g_log = ReadInt(ini, L"Log", 0) != 0;
}

// ---- selection memory (not a save-file field or a temporary car record) ----

namespace Memory = ChallengeSelectionMemory;
Memory::Memory g_selectionMemory;
bool g_selectionMemoryReady = false;
thread_local void* g_challengeScroller = nullptr;
thread_local void* g_nativeMyCarsSetup = nullptr;

struct ScopedScreen {
    void*& binding;
    void* previous;
    ScopedScreen(void*& bound, void* screen) : binding(bound), previous(bound) { binding = screen; }
    ~ScopedScreen() { binding = previous; }
};

Memory::Profile ActiveProfile() {
    Memory::Profile stamp{};
    auto* database = FEDatabase();
    if (!database) return stamp;
    auto* user = At<const char*>(database, kProfileP1);
    if (!user || !At<bool>(const_cast<char*>(user), kProfileNamed)) return stamp;
    auto* stable = Stable(0);
    if (!stable || reinterpret_cast<uintptr_t>(stable) != reinterpret_cast<uintptr_t>(user) + kProfileStable)
        return stamp;
    const size_t size = strnlen_s(user, stamp.name.size());
    if (size == 0 || size >= stamp.name.size()) return {};
    stamp.database = reinterpret_cast<uintptr_t>(database);
    stamp.user = reinterpret_cast<uintptr_t>(user);
    stamp.stable = reinterpret_cast<uintptr_t>(stable);
    for (size_t i = 0; i < size; ++i) stamp.name[i] = user[i];
    return stamp;
}

std::optional<Memory::MyCar> OwnedMyCar(const Memory::Profile& profile, uint32_t handle, uint32_t challengeAlias) {
    if (!profile.Valid() || handle == kInvalidHandle || handle == challengeAlias)
        return std::nullopt;
    auto* rec = CarRecord(reinterpret_cast<void*>(profile.stable), handle);
    if (!rec || At<uint32_t>(rec, kRecHandle) != handle || !(At<uint32_t>(rec, kRecFilter) & kListMyCars))
        return std::nullopt;
    return Memory::MyCar{handle, At<uint32_t>(rec, kRecFEKey), At<uint32_t>(rec, kRecVehicle),
                         At<uint8_t>(rec, kRecCustomization), At<uint8_t>(rec, kRecCareer)};
}

bool IsSingleUnlockedListCar(void* screen, uint32_t handle) {
    const auto* head = reinterpret_cast<const uint32_t*>(reinterpret_cast<uintptr_t>(screen) + kCarList);
    auto* previous = head;
    bool found = false;
    for (auto* node = reinterpret_cast<const uint32_t*>(head[kNodeNext]); node != head;
         node = reinterpret_cast<const uint32_t*>(node[kNodeNext])) {
        // Native RefreshCarList has already constructed this list for SetupForPlayer.
        if (!node || reinterpret_cast<const uint32_t*>(node[kNodePrev]) != previous) return false;
        if (node[kNodeHandle] == handle) {
            if (found || *reinterpret_cast<const uint8_t*>(&node[kNodeLocked]) != 0) return false;
            found = true;
        }
        previous = node;
    }
    return found && reinterpret_cast<const uint32_t*>(head[kNodePrev]) == previous;
}

// ---- state ----

struct {
    bool active = false;          // the car select was opened for a challenge and is still open
    uint32_t handle = 0;          // car record handle of the challenge car (the hash of its preset name)
    bool ownRecord = false;       // this mod made the record, so it has to remove it again
    uint32_t savedCar = 0;        // the Custom Race car from before the car select
    uint32_t eventHash = 0;       // the challenge event
    bool removePending = false;   // remove the record once the car select screen is gone
    bool useOwnCar = false;       // the next race of overrideEvent takes the selected car
    uint32_t overrideEvent = 0;   // the event that useOwnCar is for
    bool modeSwitched = false;    // the front end is in Custom Race mode while the car select is open
    uint32_t savedMode = 0;       // the game mode from before the switch
    Memory::MyCarsVisit myCarsVisit;
} s;

// Removes the challenge car record this mod made, once nothing uses it any more.
void RemoveOwnRecord() {
    if (!s.removePending) return;
    s.removePending = false;
    bool ok = reinterpret_cast<bool(__thiscall*)(void*, uint32_t, uint32_t, bool)>(kDeleteCar)(Stable(0), s.handle, kListPreset, false);
    Log("removed the challenge car record %08X: %d", s.handle, ok);
}

uint32_t List(void* screen) { return At<uint32_t>(screen, kFilter) & 0xFFFF; }
void SetList(void* screen, uint32_t list) { At<uint32_t>(screen, kFilter) = (At<uint32_t>(screen, kFilter) & 0xFFFF0000) | list; }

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
    s.myCarsVisit.Close();
}

// ---- hooks ----

using NotifyFn = void(__fastcall*)(void*, void*, uint32_t, void*, uint32_t, uint32_t);
using ThisFn = void(__fastcall*)(void*, void*);
using IntFn = void(__fastcall*)(void*, void*, int);
using CarTypeFn = const char*(__fastcall*)(void*, void*);

NotifyFn oChallengeNotify, oCarSelectNotify;
ThisFn oChallengeSetup, oCarSelectSetup, oRefreshCarList, oRefreshHeader, oCarSelectDtor;
IntFn oScrollLists, oCommitStartRace, oSetupForPlayer, oArrayInitial;
CarTypeFn oGetPlayerCarType;

// All Challenge Series presets share a placeholder front end key, so their record would show "temp" as its name and
// logo. Take the key of the Stock record of the same vehicle instead, which is what the car shows in the Stock list.
void UseStockFrontEndKey(void* stable, void* rec) {
    uint32_t& feKey = At<uint32_t>(rec, kRecFEKey);
    const uint32_t vehicle = At<uint32_t>(rec, kRecVehicle);
    auto* records = static_cast<uint8_t*>(stable);
    for (int i = 0; i < kCarRecords; ++i) {
        uint8_t* other = records + i * kCarRecordSize;
        if (other == rec || At<uint32_t>(other, kRecHandle) == kInvalidHandle) continue;
        if (At<uint32_t>(other, kRecVehicle) == vehicle && (At<uint32_t>(other, kRecFilter) & kListStock)) {
            Log("front end key %08X -> %08X (stock record)", feKey, At<uint32_t>(other, kRecFEKey));
            feKey = At<uint32_t>(other, kRecFEKey);
            return;
        }
    }
    Log("no stock record for vehicle %08X, keeping front end key %08X", vehicle, feKey);
}

// "Race this event?" was answered with yes. Open the car select instead of starting the race.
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
    RemoveOwnRecord();  // left over from an earlier visit (should not happen)

    // The car select lists records of the player's car stable, so the challenge car needs one.
    void* stable = Stable(0);
    bool own = false;
    if (!CarRecord(stable, handle)) {
        void* rec = reinterpret_cast<void*(__thiscall*)(void*, const char*)>(kCreatePresetCar)(stable, preset);
        reinterpret_cast<void(__cdecl*)()>(kUpgradesFlush)();
        if (!rec) {
            Log("no free car record for %s, keeping the game's flow", preset);
            return false;
        }
        own = true;
        UseStockFrontEndKey(stable, rec);
    }

    // From here on this is what the game does before it starts the race.
    reinterpret_cast<void(__thiscall*)(void*, uint32_t, void*, uint32_t, uint32_t)>(kArrayScrollerNotify)(screen, msg, obj, p1, p2);
    int port = reinterpret_cast<int(__cdecl*)(int)>(kMapJoyParam)(static_cast<int>(p1));
    reinterpret_cast<void(__thiscall*)(void*, int, char)>(kSetJoystickPort)(FEDatabase(), 0, static_cast<char>(port));
    void* custom = reinterpret_cast<void*(__thiscall*)(void*, void*)>(kAllocCustomRace)(RaceDatabase(), race);
    reinterpret_cast<void(__thiscall*)(void*, void*, int)>(kSetStartupRace)(RaceDatabase(), custom, 0);  // 0 = quick race
    reinterpret_cast<void(__thiscall*)(void*, void*)>(kFreeCustomRace)(RaceDatabase(), custom);

    s.active = true;
    s.myCarsVisit.Open();
    s.handle = handle;
    s.ownRecord = own;
    s.eventHash = EventHash(race);
    s.useOwnCar = false;
    uint32_t* slot = QuickRaceSlot(0);
    s.savedCar = *slot;
    if (g_selectionMemoryReady) {
        const auto profile = ActiveProfile();
        g_selectionMemory.RememberCar(profile, OwnedMyCar(profile, s.savedCar, handle), true);
    }
    *slot = handle;  // the car select starts on the challenge car
    At<uint32_t>(kForceCar) = kInvalidHandle;
    Log("event %08X, car %s (%08X, own record %d), custom race car was %08X", s.eventHash, preset, handle, own, s.savedCar);
    QueueSwitch("Car_Select.fng");
    return true;
}

void __fastcall ChallengeNotify(void* screen, void* edx, uint32_t msg, void* obj, uint32_t p1, uint32_t p2) {
    if (g_enabled && msg == kMsgDialogYes) {
        if (auto* race = At<void*>(kChallengeRace)) {
            if (g_selectionMemoryReady) g_selectionMemory.RememberEvent(ActiveProfile(), EventHash(race));
            if (OpenCarSelect(screen, msg, obj, p1, p2)) return;
        }
    }
    oChallengeNotify(screen, edx, msg, obj, p1, p2);
}

void __fastcall ChallengeSetup(void* screen, void* edx) {
    s.useOwnCar = false;  // back in the Challenge Series: the last race is over
    if (s.active) {       // the car select was left some other way
        *QuickRaceSlot(0) = s.savedCar;
        LeaveCarSelect();
    }
    // The original Setup populates and filters the list before asking its
    // ArrayScroller to initialize once. Replace that request, not its result.
    void* scroller = g_selectionMemoryReady
        ? reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(screen) + kChallengeScroller) : nullptr;
    ScopedScreen scope(g_challengeScroller, scroller);
    oChallengeSetup(screen, edx);
}

void __fastcall ArrayInitialPosition(void* scroller, void* edx, int requested) {
    // Only the verified Challenge Setup call, not unrelated re-entrant UI work.
    if (scroller && scroller == g_challengeScroller && requested == 0 &&
        reinterpret_cast<uintptr_t>(_ReturnAddress()) == 0x7AEA7C) {
        const uint32_t wanted = g_selectionMemory.Event(ActiveProfile());
        if (wanted != 0) {
            const int count = reinterpret_cast<int(__thiscall*)(void*)>(kArrayCount)(scroller);
            requested = Memory::EventPosition(wanted, requested, count, [scroller](int i) -> Memory::EventEntry {
                auto* item = reinterpret_cast<void*(__thiscall*)(void*, int)>(kArrayAt)(scroller, i);
                if (!item) return {};
                auto* race = At<void*>(item, kChallengeDatumRace);
                if (!race) return {};
                return {EventHash(race), At<bool>(item, kChallengeDatumLocked)};
            });
        }
    }
    oArrayInitial(scroller, edx, requested);
}

void __fastcall CarSelectSetupForPlayer(void* screen, void* edx, int player) {
    uint32_t forced = kInvalidHandle;
    const auto screenId = reinterpret_cast<uintptr_t>(screen);
    const bool isMyCars = List(screen) == kListMyCars;
    // Normal Quick Race reaches SetupForPlayer through the same native list
    // construction. A regular revisit must not prefer a stale general
    // Quick Race selection over the last actual My Cars choice either.
    if (g_selectionMemoryReady && !s.active && isMyCars && player == 0 && screen == g_nativeMyCarsSetup)
        s.myCarsVisit.Enter(screenId, true);
    if (g_selectionMemoryReady && s.myCarsVisit.Take(screenId, isMyCars, player == 0)) {
        const auto profile = ActiveProfile();
        const auto remembered = g_selectionMemory.Car(profile);
        const uint32_t existing = At<uint32_t>(kForceCar);
        if (remembered && existing == kInvalidHandle) {
            forced = Memory::PreferredCar(remembered, OwnedMyCar(profile, remembered->handle, s.active ? s.handle : kInvalidHandle),
                                          existing, IsSingleUnlockedListCar(screen, remembered->handle));
            if (forced != kInvalidHandle) At<uint32_t>(kForceCar) = forced;
        }
    }
    // One native selection/load, including the usual selected-car validation.
    oSetupForPlayer(screen, edx, player);
    if (forced != kInvalidHandle && At<uint32_t>(kForceCar) == forced)
        At<uint32_t>(kForceCar) = kInvalidHandle;
}

void __fastcall CarSelectSetup(void* screen, void* edx) {
    if (s.active && !s.modeSwitched && !(GameMode() & kModeChallenge)) {
        // Not opened from the Challenge Series (should not happen): behave like the game.
        *QuickRaceSlot(0) = s.savedCar;
        LeaveCarSelect();
    }
    if (s.active) {
        s.myCarsVisit.Bind(reinterpret_cast<uintptr_t>(screen));
        SwitchToQuickRaceMode();
    }
    const bool normalQuickRace = g_selectionMemoryReady && !s.active && FEDatabase() && (GameMode() & kModeQuickRace);
    if (normalQuickRace) s.myCarsVisit.Bind(reinterpret_cast<uintptr_t>(screen));
    {
        ScopedScreen scope(g_nativeMyCarsSetup, normalQuickRace ? screen : nullptr);
        oCarSelectSetup(screen, edx);
    }
    if (!s.active) return;
    if (*QuickRaceSlot(At<int>(screen, kPlayerNum)) == s.handle) {
        SetList(screen, kListChallenge);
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
        const bool nativeEntry = g_selectionMemoryReady && FEDatabase() && (GameMode() & kModeQuickRace) &&
            List(screen) != kListMyCars;
        if (nativeEntry) s.myCarsVisit.Bind(reinterpret_cast<uintptr_t>(screen));
        ScopedScreen scope(g_nativeMyCarsSetup, nativeEntry ? screen : nullptr);
        oScrollLists(screen, edx, dir);
        return;
    }
    constexpr int n = sizeof kListCycle / sizeof kListCycle[0];
    int i = 0;
    for (int k = 0; k < n; k++)
        if (kListCycle[k] == List(screen)) i = k;
    if (dir == 1) i = (i + 1) % n;
    else if (dir == -1) i = (i + n - 1) % n;
    const bool changedToMyCars = List(screen) != kListMyCars && kListCycle[i] == kListMyCars;
    SetList(screen, kListCycle[i]);
    if (g_selectionMemoryReady)
        s.myCarsVisit.Enter(reinterpret_cast<uintptr_t>(screen), changedToMyCars);
    // Leaving the challenge car: the other lists start on the earlier Custom Race car, if they have it.
    uint32_t* slot = QuickRaceSlot(At<int>(screen, kPlayerNum));
    if (kListCycle[i] != kListChallenge && *slot == s.handle) *slot = s.savedCar;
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
    if (g_selectionMemoryReady && List(screen) == kListMyCars && At<int>(screen, kPlayerNum) == 0 &&
        (GameMode() & kModeQuickRace)) {
        const auto* car = At<const uint32_t*>(screen, kSelectedCar);
        if (car && *reinterpret_cast<const uint8_t*>(&car[kNodeLocked]) == 0) {
            const auto profile = ActiveProfile();
            g_selectionMemory.RememberCar(profile, OwnedMyCar(profile, car[kNodeHandle], s.active ? s.handle : kInvalidHandle));
        }
    }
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
        }
        Log("start event %08X with %08X (own car %d)", s.eventHash, handle, s.useOwnCar);
        LeaveCarSelect();
    }
    oCommitStartRace(screen, edx, allowError);
}

void __fastcall CarSelectDtor(void* screen, void* edx) {
    s.myCarsVisit.Close(reinterpret_cast<uintptr_t>(screen));
    oCarSelectDtor(screen, edx);
    RemoveOwnRecord();  // nothing on the screen uses the record any more
}

// Only QuickGame::CreateCars calls this, while the race loads. The front end is gone by then, so the record can go
// before anything saves the profile. Returning no car makes the game take the Custom Race car.
const char* __fastcall GetPlayerCarType(void* race, void* edx) {
    RemoveOwnRecord();
    if (s.useOwnCar && race && EventHash(race) == s.overrideEvent) return nullptr;
    return oGetPlayerCarType(race, edx);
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

// Only the optional bookmark hooks require these exact additional PC ABI
// witnesses. Do not force an already replaced routine or remove baseline
// Challenge Car Select when a different mod owns one of these entry points.
bool SelectionMemoryAbi() {
    constexpr Prologue sites[] = {
        {kSetupForPlayer, "\x51\x53\x8B\x1D\x90"},
        {kArrayInitial, "\x53\x55\x8B\xE9\x56"},
        {kArrayCount, "\x6A\x00\x83\xC1\x10"},
        {kArrayAt, "\x56\x8D\x71\x10\x6A"},
        {0x7AEA77, "\xE8\xE4\x4A\xDE\xFF"}, // Challenge Setup's native initial-position call
        {0x7A40EB, "\x41\x16\x84\xC0\x75"}, // ChallengeDatum locked field witness
        {0x7A40F1, "\x8B\x41\x18\xA3\x7C"}, // ChallengeDatum race field witness
        {0x4061BF, "\x81\x10\x05\x14\x04"}, // PC profile/stable offsets
        {0x56DB10, "\x8A\x41\x20\xC3\xCC"}, // UserProfile::IsNamed
        {0x7AE958, "\x8D\x6F\x2C\x8B\xCD"}, // ArrayScroller offset in the challenge screen
    };
    for (auto& site : sites)
        for (int i = 0; i < 5; ++i)
            if (At<uint8_t>(site.at + i) != static_cast<uint8_t>(site.bytes[i])) return false;
    return true;
}

void Install() {
    LoadSettings();
    Log("NFSMW Challenge Car Select, enabled %d", g_enabled);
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
              Hook(kGetPlayerCarType, &GetPlayerCarType, &oGetPlayerCarType, "GRaceParameters::GetPlayerCarType");
    if (ok && SelectionMemoryAbi()) {
        if (Hook(kSetupForPlayer, &CarSelectSetupForPlayer, &oSetupForPlayer, "UIQRCarSelect::SetupForPlayer")) {
            if (Hook(kArrayInitial, &ArrayInitialPosition, &oArrayInitial, "ArrayScroller::SetInitialPosition"))
                g_selectionMemoryReady = true;
            else if (MH_RemoveHook(reinterpret_cast<void*>(kSetupForPlayer)) != MH_OK)
                ok = false;  // Do not enable an incomplete optional group.
        }
    }
    Log(g_selectionMemoryReady ? "selection memory ready" : "selection memory unavailable; baseline flow retained");
    if (!ok || MH_EnableHook(MH_ALL_HOOKS) != MH_OK) {
        g_selectionMemoryReady = false;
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
