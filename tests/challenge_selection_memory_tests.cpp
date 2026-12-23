#include "ChallengeSelectionMemory.h"
#include <array>
#include <cstdio>

using namespace ChallengeSelectionMemory;
int failures = 0, checks = 0;
void Check(bool ok, const char* label) {
    ++checks;
    if (!ok) {
        ++failures;
        std::fprintf(stderr, "FAIL: %s\n", label);
    }
}

Profile Stamp(char suffix, std::uintptr_t stable = 3) {
    Profile p{1, 2, stable};
    p.name[0] = suffix;
    return p;
}

int main() {
    const Profile a = Stamp('a'), sameAddressesDifferentName = Stamp('b'), otherStable = Stamp('a', 4);
    const MyCar first{0, 10, 11, 12, 0xff};
    const MyCar second{42, 13, 14, 15, 0xff};
    auto reused = second;
    reused.vehicle = 999;
    Memory memory;
    Check(!memory.Car(a), "no real My Car known on first visit");
    memory.RememberCar(a, first);
    Check(memory.Car(a) == first, "handle zero can be a valid native car");
    memory.RememberCar(a, std::nullopt);
    Check(memory.Car(a) == first, "stock/career/bonus, missing, and temporary selections passed as no owned car do not overwrite");
    memory.RememberCar(a, second, true);
    Check(memory.Car(a) == first, "opening a new picker cannot replace an explicitly chosen bookmark");
    memory.RememberCar(a, second);
    Check(memory.Car(a) == second, "confirming a different real My Car updates its bookmark");
    memory.RememberEvent(a, 203);
    memory.RememberEvent(a, 0);
    Check(memory.Event(a) == 203, "unsupported event does not erase known confirmed event");
    Check(PreferredCar(memory.Car(a), second, InvalidCar, true) == second.handle, "use exact valid unlocked member");
    Check(PreferredCar(memory.Car(a), reused, InvalidCar, true) == InvalidCar, "reused handle for another record not accepted");
    Check(PreferredCar(memory.Car(a), second, 1234, true) == 1234, "explicit native forced choice has precedence");
    Check(PreferredCar(memory.Car(a), second, InvalidCar, false) == InvalidCar, "missing/locked/duplicate visible car not forced");
    Check(PreferredCar(memory.Car(a), std::nullopt, InvalidCar, true) == InvalidCar, "vanished owned record not forced");

    const std::array<EventEntry,4> reordered{{{440,false},{110,false},{203,false},{251,false}}};
    auto visible = [&](int i) { return reordered.at(static_cast<size_t>(i)); };
    Check(EventPosition(memory.Event(a),0,4,visible) == 2, "same event follows a reorder rather than old index");
    Check(EventPosition(memory.Event(a),3,4,visible) == 3, "explicit native initial position preserved");
    Check(EventPosition(memory.Event(a),0,1,visible) == 0, "absent event stays at native position");
    Check(EventPosition(memory.Event(a),0,0,visible) == 0, "empty list stays native");
    Check(EventPosition(203,0,4,[&](int i) {return i == 2 ? EventEntry{203,true} : visible(i);}) == 0,
          "newly locked event stays native");
    Check(EventPosition(203,0,4,[&](int i) {return i == 1 ? EventEntry{203,false} : visible(i);}) == 0,
          "ambiguous event hash does not jump");
    Check(!memory.Car(sameAddressesDifferentName) && memory.Event(sameAddressesDifferentName) == 0,
          "changing profile at reused addresses invalidates bookmarks");
    memory.RememberCar(a, first);
    memory.RememberEvent(a, 203);
    Check(!memory.Car(otherStable) && memory.Event(otherStable) == 0, "stable change invalidates both bookmarks");
    memory.RememberCar(a, first);
    Check(!memory.Car({}) && !memory.Car(a), "unavailable owner drops stale state");

    MyCarsVisit picker;
    picker.Open();
    picker.Enter(31,true);
    Check(!picker.Take(31,true,true), "setup before binding does not arm recall");
    picker.Bind(31);
    Check(!picker.Take(31,true,true), "initial setup and native refresh did not enter My Cars");
    picker.Enter(31,true);
    Check(!picker.Take(32,true,true), "different screen cannot consume the recall");
    Check(!picker.Take(31,false,true), "another category did not take the recall");
    Check(!picker.Take(31,true,false), "player two preview cannot use player one recall");
    Check(picker.Take(31,true,true), "first explicit My Cars entry consumes recall");
    picker.Enter(31,true);
    Check(!picker.Take(31,true,true), "later entries keep current native cursor for this visit");
    picker.Close(31);
    picker.Open();
    picker.Bind(32);
    picker.Enter(32,true);
    Check(picker.Take(32,true,true), "new visit can recall latest confirmed My Car");
    picker.Bind(32);
    picker.Enter(32,true);
    Check(!picker.Take(32,true,true), "rebinding the same ordinary picker cannot repeatedly override its cursor");
    picker.Bind(33);
    picker.Enter(33,true);
    Check(picker.Take(33,true,true), "a new ordinary Quick Race picker can recall the bookmark");
    picker.Close();
    Check(!picker.Take(33,true,true), "closing clears pending scope");

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
