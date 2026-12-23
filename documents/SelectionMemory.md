# Selection memory

The Challenge category continues to start with the event's own car. The
first intentional move to My Cars can recall the last real My Cars vehicle
confirmed in this profile. This works in Challenge and ordinary Quick Race
pickers; a later category traversal in the same picker keeps the native
cursor rather than forcing the cross-screen bookmark again. Selecting the event
default, another category, a locked entry or an invalid/non-owned record
does not replace the bookmark. This is a runtime bookmark, not a new save key.

Coming back to the Challenge Series restores the last confirmed event by
event hash, not a row number. A missing, locked or non-unique event leaves
the original cursor unchanged. An explicit non-default native cursor wins.

## Native paths

- The bookmark supplies a real, still matching and unlocked My Cars member
  to the normal SetupForPlayer force-selection input. It runs only once on
  the explicit category transition, after the native list has been built.
  The game does the usual single selection and model load.
- ChallengeSetup still builds and filters the native menu. The one original
  ArrayScroller initial-position input changes only for that screen and
  instance, so the native selection, scroll and header are updated together.
- The additional optional hooks require the verified PC 1.3 instruction
  witnesses. On a mismatch the original Challenge plugin remains in use.
- Profile scope requires the active native database, profile, stable and
  bounded profile name to match. Unknown or another owner clears bookmarks.
  If the optional hooks are inactive normal Challenge behavior remains.
- This does not change record allocation, save serialization, native race
  car handoff, or the vanilla fallback when no room exists for the default
  event car. It deliberately does not bring in the experimental record loan.

## Verify

Build Win32 Release and run CTest. Then test in game, in a separate
verification installation: confirm a My Cars vehicle; open another event;
verify the original Challenge car is still the default; move to My Cars and
verify the bookmark; check Back and race completion return to the last
event, including one on a different page. On profile switch or a missing,
locked or removed entry check the unmodified native fallback.
