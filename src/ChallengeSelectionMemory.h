#pragma once

#include <array>
#include <cstdint>
#include <optional>

namespace ChallengeSelectionMemory {

using Id = std::uint32_t;
constexpr Id InvalidCar = 0xffffffffu;

struct Profile {
    std::uintptr_t database = 0;
    std::uintptr_t user = 0;
    std::uintptr_t stable = 0;
    std::array<char, 32> name{};

    bool Valid() const { return database && user && stable && name.front() && !name.back(); }
    bool operator==(const Profile&) const = default;
};

struct MyCar {
    Id handle = InvalidCar;
    Id frontend = 0;
    Id vehicle = 0;
    std::uint8_t customization = 0xff;
    std::uint8_t career = 0xff;

    bool Valid() const { return handle != InvalidCar && vehicle != 0; }
    bool operator==(const MyCar&) const = default;
};

struct EventEntry {
    Id hash = 0;
    bool locked = true;
};

class Memory {
public:
    bool Observe(const Profile& observed) {
        if (!observed.Valid()) {
            profile_ = {};
            car_.reset();
            event_ = 0;
            return false;
        }
        if (profile_ != observed) {
            profile_ = observed;
            car_.reset();
            event_ = 0;
        }
        return true;
    }

    void RememberCar(const Profile& profile, std::optional<MyCar> owned, bool onlyIfEmpty = false) {
        if (!Observe(profile) || !owned || !owned->Valid() || (onlyIfEmpty && car_))
            return;
        car_ = *owned;
    }

    std::optional<MyCar> Car(const Profile& profile) {
        return Observe(profile) ? car_ : std::nullopt;
    }

    void RememberEvent(const Profile& profile, Id hash) {
        if (Observe(profile) && hash != 0 && hash != 0xffffffffu)
            event_ = hash;
    }

    Id Event(const Profile& profile) { return Observe(profile) ? event_ : 0; }

private:
    Profile profile_{};
    std::optional<MyCar> car_;
    Id event_ = 0;
};

template<class ReadEntry>
int EventPosition(Id remembered, int nativePosition, int count, ReadEntry read) {
    // An explicit nonzero native/other-mod positioning request wins.
    if (!remembered || nativePosition != 0 || count <= 0)
        return nativePosition;
    int selected = -1;
    for (int i = 0; i < count; ++i) {
        const EventEntry entry = read(i);
        if (entry.hash != remembered)
            continue;
        if (selected >= 0 || entry.locked)
            return nativePosition;
        selected = i;
    }
    return selected >= 0 ? selected : nativePosition;
}

class MyCarsVisit {
public:
    void Open() { screen_ = 0; pending_ = false; used_ = false; }
    void Bind(std::uintptr_t screen) {
        if (screen_ == screen) return;
        Open();
        screen_ = screen;
    }
    void Close(std::uintptr_t screen = 0) {
        if (screen == 0 || screen == screen_)
            Open();
    }
    void Enter(std::uintptr_t screen, bool changedToMyCars) {
        if (screen && screen == screen_)
            pending_ = changedToMyCars && !used_;
    }
    bool Take(std::uintptr_t screen, bool myCars, bool playerOne) {
        if (!pending_ || !screen || screen != screen_ || !myCars || !playerOne)
            return false;
        pending_ = false;
        used_ = true;
        return true;
    }

private:
    std::uintptr_t screen_ = 0;
    bool pending_ = false;
    bool used_ = false;
};

inline Id PreferredCar(const std::optional<MyCar>& remembered,
                       const std::optional<MyCar>& current,
                       Id nativeForce,
                       bool oneUnlockedMember) {
    if (nativeForce != InvalidCar || !remembered || !current || !oneUnlockedMember ||
        !remembered->Valid() || *remembered != *current)
        return nativeForce;
    return remembered->handle;
}

}  // namespace ChallengeSelectionMemory
