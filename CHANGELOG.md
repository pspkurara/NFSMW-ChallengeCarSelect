# Changelog

## Unreleased

- The car select now opens even when the save's car stable is full (200 cars). The event car borrows the place of one
  hidden Challenge Series vehicle (police car, taxi and so on, which no car list shows) and gives it back afterwards.
  Before, the event just started with its own car.
- Picking an event opens the car select right away, without the "Race this event?" question. Set the new `SkipConfirm` to 0 to
  get the question back.
- The Challenge Series comes back on the event you selected last, not on the first one.
- Each list of the car select starts on the car you selected last in it, so My Cars no longer goes back to its first car.

## 1.0.0 - 2026-12-17

First release.

- Confirming a Challenge Series event opens the Custom Race car select, with the same camera as Custom Race.
- The event's own car is in an extra list, "Challenge Series", and is selected by default. It shows the name and logo of the
  same car in the Stock list.
- Up and down go through Challenge Series, Stock, Career, My Cars and Bonus. The event starts with the car you pick.
- Back from the car select returns to the Challenge Series.
