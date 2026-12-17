# NFSMW Challenge Car Select

![NFSMW Challenge Car Select: the car select on the Challenge Series list, with the event's Fiat Punto](documents/Header.png)

In the Challenge Series of NFS Most Wanted every event comes with its own car, and you can't change it. This mod lets you drive the
events with any car you can use in Custom Race.

When you confirm an event, the game no longer starts the race right away. It opens the same car select as Custom Race, with the same
camera. The event's own car is in an extra list called "Challenge Series", and it is selected when the screen opens, so if you just
press accept you race with the original car as before. Press up and down to go through the lists: Challenge Series, Stock, Career,
My Cars and Bonus. Pick a car and accept, and the event starts with that car. Back takes you to the Challenge Series again.

The car you pick in the other lists is remembered as your Custom Race car, the same as when you pick it in Custom Race. The event's
own car is not: if you race with it, your Custom Race car stays as it was.

It works on speed.exe 1.3 only (the 32-bit PC executable) and does not edit the game executable or save files directly.

See the [selection rules and acceptance checks](documents/Selection.md) for the event, garage and Back behavior.

## Requirement

- Need For Speed Most Wanted for Windows (speed.exe 1.3)
- Mod loader (ASI).

## Install

1. Put `NFSMWChallengeCarSelect.asi` and `NFSMWChallengeCarSelect.ini` into the `scripts` folder on Modded NFSMW.<br>(example: `C:\Program Files (x86)\Electronic Arts\Need For Speed Most Wanted\scripts` )
2. Run `speed.exe`.
3. Enjoy!

## Settings

Everything is in `NFSMWChallengeCarSelect.ini`. Keys of `[Main]`:

| Key | What it does |
|---|---|
| `Enabled` | 0 = the mod does nothing, and the Challenge Series works as in the game |
| `Log` | 1 = write `NFSMWChallengeCarSelect.log` next to the INI |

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

If you pick another car, the mod tells the game that this event has no fixed car, and the game then takes the Custom Race car, which
is the one you picked.

## Build

You need CMake 3.20 or newer and a C++20 compiler for 32-bit Windows (the Visual Studio Build Tools are enough). MinHook is in `vendor/`.

```
cmake -S . -B build -A Win32
cmake --build build --config Release
```

The ASI is `build/Release/NFSMWChallengeCarSelect.asi`. The default INI is the `NFSMWChallengeCarSelect.ini` of this folder, built
into the ASI. If the INI is missing, the mod writes this one next to itself.

## Changelog

See `CHANGELOG.md`.

## Credits

MinHook by Tsuda Kageyu (2-clause BSD), see `THIRD_PARTY_NOTICES.md`. This is a fan-made mod. I have no connection with Electronic
Arts. Need for Speed and Most Wanted belong to Electronic Arts.

## License

MIT License, see `LICENSE`. Copyright (c) 2026 pspkurara.

## Links

- Download: https://github.com/pspkurara/NFSMW-ChallengeCarSelect/releases
