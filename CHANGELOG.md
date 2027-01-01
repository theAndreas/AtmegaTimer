# Changes

What changed in each version of AtmegaTimer, and what a user of the library has to do to take it.
What the next version brings is in `changelog.d/`, an entry for each change, until its release
gathers them here: `make changelog`, with `VERSION=` for the first one.

## v0.5.0

AtmegaTimer takes Utl 0.15.0. Its own calls stay as they are.

- **Utl 0.15.0:** a sketch installs Utl at 0.15.0, as `library.properties` pins it.

## v0.4.0

AtmegaTimer takes its `Status` and `Result` from [Utl](https://github.com/theAndreas/Utl), which a
sketch installs beside it from now on. A sketch that looks at what a call returns has to change.

- **Utl 0.14.1** is a new dependency, as `library.properties` pins it.
- **`utl::Status` and `utl::Result`** in place of `atmega_timer::Status` and `atmega_timer::Result`.
  `IsOk()` stays, and so does `status == atmega_timer::Error::kRunning` of a Status. A Result is
  compared through its Status: `result.status() == atmega_timer::Error::kNotRunning`. `GetValue()`
  becomes `ValueOr(0)`. `GetError()` is gone from both: compare with the errors, one by one where a
  `switch` stood.
- **No `Error::kOk` any more**: a call that did what it was asked returns `utl::Status::Ok()`. The
  numbers of the errors move down by one.
- **The texts of the errors on request:** `GetErrorText()` is gone. `status.PrintTo(Serial)`, or
  `result.status().PrintTo(Serial)`, prints `atmega_timer: 5`, and
  `atmega_timer: period out of range` once the sketch has called `UseErrorMessages()`. It ends no
  line: a `Serial.println()` follows where one is wanted. A sketch that does not call
  `UseErrorMessages()` carries no texts.
- **`utl::Discard()`** in place of `atmega_timer::Discard()`, and `UTL_NODISCARD` in place of
  `ATMEGATIMER_NODISCARD`, both of `<utl/attributes.h>`. `atmega_timer/Bit.h`, `attributes.h` and
  `status.h` are gone; `utl::Bit` of `<utl/bit.h>` is the same class.

## v0.3.0

A timer in CTC tells the step its counter is at: `GetCount()`, from 0 to `GetTop()`, in the steps
`EnableCompareAt()` takes, so that an interrupt compares it with a point it set, without the
division `Read()` makes for microseconds.

## v0.2.0

A timer in CTC calls a function of its own at a point of the period, by the compare match
interrupt of a channel: a second event within the period, as a software PWM on any pin needs it.

- **A point in microseconds or in steps:** `EnableCompare<Channel>(point, callback)` takes the
  point in microseconds from the start of the period; `EnableCompareAt<Channel>(step, callback)`
  takes a step of the counter, from 0 to `GetTop()`, without a division, for an interrupt that
  moves the point within the period. `DisableCompare<Channel>()` turns it off.
- **Which channels:** A and B of Timer1, A to C of Timer3 to Timer5, and B of Timer2, whose
  channel A is the top; a channel either toggles or has a compare, and the second of the two is
  refused with the new error `kChannelTaken`. A point at or beyond the period is refused with
  the new error `kPointOutOfRange`.
- **A new period:** `SetPeriod()` keeps the share of the period the point is at, as a duty
  keeps its share.
- **Only what a sketch uses:** each channel's interrupt and callback lie in a source file of
  their own, so that a sketch without a compare links neither.
