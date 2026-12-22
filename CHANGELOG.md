# Changes

What changed in each version of AtmegaTimer, and what a user of the library has to do to take it.
What the next version brings is in `changelog.d/`, an entry for each change, until its release
gathers them here: `make changelog`, with `VERSION=` for the first one.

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
