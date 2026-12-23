# NFSMW Challenge Car Select: details

## Using it

Pick an event and the car select opens. The game's "Race this event?" question is skipped, because Back does the same as No there.
You can turn it on again with `SkipConfirm`.

The event's own car is selected when the car select opens, so if you just press accept you race with the original car as before.
Press up and down to go through the lists: Challenge Series, Stock, Career, My Cars and Bonus. Pick a car and accept, and the event
starts with that car. Back takes you to the Challenge Series again.

Each list starts on the car you selected last in it, and the Challenge Series comes back on the event you selected last. The mod
remembers this until you close the game. After that My Cars starts on your Custom Race car, if that is one of My Cars.

The car you pick in the other lists is remembered as your Custom Race car, the same as when you pick it in Custom Race. The event's
own car is not: if you race with it, your Custom Race car stays as it was.

## Settings

Everything is in `NFSMWChallengeCarSelect.ini`. Keys of `[Main]`:

| Key | What it does |
|---|---|
| `Enabled` | 0 = the mod does nothing, and the Challenge Series works as in the game |
| `SkipConfirm` | 1 = open the car select without asking "Race this event?" first, 0 = ask as in the game |
| `Log` | 1 = write `NFSMWChallengeCarSelect.log` next to the INI |

If the INI is missing, the mod writes the default one next to itself (`Enabled=1`, `SkipConfirm=1`, `Log=0`). If it can't write it, it still runs
with those values.

## Things to know

- The event's goal stays the same. With a faster car most events get easier, and a win counts like any other win.
- The car select only shows the cars Custom Race lets you use. Locked cars stay locked.
- The game keeps the Challenge Series cars out of your car list. For the car select the mod adds the event's car to the list while
  the screen is open and removes it before the race loads, so it is never saved. If a mod already put it in the list (for example
  the preset car options of Extra Options), the mod leaves it there.
- The Freeze Car hack of Extra Options also changes the Challenge Series car. Turn it off while you use this mod.
- Other mods that hook the same screens or game functions can conflict with this one.

## How it works

The mod hooks the Challenge Series screen (`UIQRChallengeSeries`) and the Custom Race car select (`UIQRCarSelect`). When the event is
confirmed it sets the event up as the next race, the way the game does, and opens `Car_Select.fng` instead of starting the race.

The garage camera for a screen comes from the game mode, so while the car select is open the mod switches the front end to the Custom
Race mode, and switches it back when you leave. That gives the same camera as Custom Race.

The extra list uses a filter value the game does not use. The Challenge Series cars in the game data have no name or logo of their
own (they show "temp"), so the mod gives the event's car the name and logo of the same car from the Stock list.

The game clears the last car of each list, and the selected event, whenever it opens the screen. The mod keeps its own copy and puts
it back. Cars you sold or deleted in the meantime are left out.

If you pick another car, the mod tells the game that this event has no fixed car, and the game then takes the Custom Race car, which
is the one you picked.

## Build

You need CMake 3.20 or newer and a C++20 compiler for 32-bit Windows (the Visual Studio Build Tools are enough). MinHook is in `vendor/`.

```
cmake -S . -B build -A Win32
cmake --build build --config Release
```

The ASI is `build/Release/NFSMWChallengeCarSelect.asi`. The default INI is the `NFSMWChallengeCarSelect.ini` of the repository,
built into the ASI.

The third-party licenses are in `THIRD_PARTY_NOTICES.md`.
