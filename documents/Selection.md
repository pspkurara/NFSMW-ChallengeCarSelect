# Challenge Series car selection

This is the behavior of the single-player ASI for the 32-bit PC version of Most Wanted 1.3.
It adds a choice to each supported event. It does not replace the car in the event data.

## What the player sees

1. Choose an available Challenge Series event. By default the game's confirmation dialog is
   skipped. With `SkipConfirm=0` it appears, and declining it does not open the car select.
   A locked event does nothing, as in the game.
2. The game opens the Custom Race car select (`Car_Select.fng`), with the Custom Race camera. The initial list is **Challenge Series**. Its only entry is
   the car configured for this event, including the event's preset.
3. Use the normal list controls to cycle in either direction through
   **Challenge Series -> Stock -> Career -> My Cars -> Bonus -> Debug -> Challenge Series**.
   Debug is left out with `ShowDebugCars=0`, or when the save has no cars in it.
   Other lists use the game's cars and lock rules. The extra list is only for this screen.
4. Accept to continue through the game's normal race-start controls, or go back to
   the Challenge Series. Returning from Showcase is not the same as cancelling the event.

The Challenge Series comes back on the event that was selected last. Each of the game's lists
starts on the car that was selected last in it, also when you only browsed and went back. A car
picked in Custom Race counts too. If the Custom Race car changed since the last visit, that car
is the last one of its list. Cars that are no longer in the garage are left out. This is kept
until the game is closed and is not saved. The event's own car is still the first selection.

The selected event, its objectives and how the game records the result stay the same.
Choosing a faster car can change the difficulty.

## Which car starts the race?

| Action | Car for this event | Custom Race selection for the current race type |
| --- | --- | --- |
| Accept the Challenge Series entry | The event's original preset | Restore the previous selection |
| Accept another available car | The chosen Custom Race car | Keep the new selection |
| Accept a car of the Debug list | That car, also after a restart of the race | Restore the previous selection after the race |
| Browse, then go back | No race starts | Restore the previous selection |

The choice of the original car is based on its record handle. For an alternative,
the game uses its normal Custom Race selection only when looking up the player car
for the matching event. Re-entering the Challenge Series clears the override.
The mod does not change the current Custom Race type. A previous Drag selection, for
example, can affect whether the game asks about transmission.

## Screen and car-record lifetime

- **Entry.** On a confirmed event with a player preset, prepare the selected race
  through the game's race database and remember the player's current Custom Race car.
  Resolve the preset in the front-end garage. Reuse an existing record if present.
  If the event has no player car, the preset cannot be
  found or a needed record cannot be created, keep the original game flow, with its dialog.
- **Display.** Use the Quick Race and mode-select flags while the car select is
  open so the game chooses the `quickrace_car_select` camera and layout. Preserve
  the other mode flags. Use the main menu's Challenge Series label and icon. The
  single-entry list must not replace the Stock list's remembered car.
- **Full garage.** The event car needs one of 200 car records and one of 75 customization
  records. Without a free one, lend a Debug record, and a customization that no car or only
  a bonus car uses. Never lend the previous Custom Race car, a career car or one of My Cars.
  The event car has its records only while its list is shown. Remove it and put the lent
  bytes back in the same place before another list is filled, so every list is complete.
- **Saving.** A profile written while the car select is open, or during a race with a Debug
  car, has the original records and the previous Custom Race car.
- **Name and logo.** A new temporary record uses the front-end key of a Stock
  record with the same vehicle key if available. Without a match, the original
  display key remains and the game can show "temp". The event preset is unchanged.
  Never rewrite an existing garage record for this purpose.
- **Exit.** Restore the prior front-end mode before starting the race or returning
  to `ChallengeSeries.fng`. The temporary record is marked for removal on exit.
  Cleanup runs after the car-select screen is destroyed or at player-car lookup
  during race loading. Only remove a record created by this visit, never a record
  supplied by the player or another mod. Do not leave a temporary preset in the
  saved garage.

## Compatibility and settings

Use a compatible ASI loader. The mod checks the target functions before activation.
Other mods can still interfere, especially if they change the same car-selection
or event logic. Keep Extra Options' **Freeze Car** off. No game executable or
event data needs to be edited on disk.

The ASI creates `NFSMWChallengeCarSelect.ini` beside itself when missing. Under
`[Main]`, `Enabled=1` enables selection and `Enabled=0` leaves the normal game flow.
`SkipConfirm=1` skips the confirmation dialog and `SkipConfirm=0` keeps it.
`ShowDebugCars=1` adds the Debug list and `ShowDebugCars=0` leaves it out.
`Log=0` is the default. With `Log=1`, the adjacent log records installation,
event entry, race commit, Back and temporary-record cleanup when they occur.

## Acceptance checks

Use an isolated profile. Note the current Custom Race car and the garage contents
before starting. An `installed` log entry confirms initialization only. A
`start event` entry records a selection, not the car that actually spawned.

| Check | Expected result |
| --- | --- |
| With `SkipConfirm=0`, open an event, then decline | Remain in Challenge Series without a temporary car |
| Pick an event | The car select opens without a dialog. Challenge Series shows 1/1, with the original car and the Custom Race camera |
| Accept the default | The original preset is on the starting line; the previous Custom Race choice survives |
| Cycle both ways and select an alternative | The chosen car starts the same event and becomes the Custom Race choice for that race type |
| Browse another list, then Back | Return to Challenge Series, not Track Options; the previous Custom Race car is restored |
| Enter and leave Showcase, then accept or cancel | Return to the picker; both exit paths still work |
| Revisit the same event and a different one | Each opens on its own preset, with no prior alternative forced |
| Leave the car select with Back, or finish a race | The Challenge Series is on the same event |
| Pick a My Cars vehicle, reopen the car select and go to My Cars through other lists | My Cars starts on that vehicle |
| Load a profile after the game saves | No temporary car remains; any pre-existing preset is still present |
| Open Custom Race independently | No Challenge Series list or forced car |
| Test a missing preset | Use the original event flow without replacing any existing car |
| Test a full garage (200 cars, 75 customizations) | The car select opens. On every other list, and afterwards, all car and customization records are as before |
| Race with a Debug car, restart, quit, then open Custom Race | The car stays for the restart. Custom Race starts on the car from before |
| Save on each list and during a race with a Debug car | The saves have the previous Custom Race car and all Debug cars |
| Restart with `Enabled=0` | The native Challenge Series flow runs without the added car select |
