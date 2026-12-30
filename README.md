# AtmegaTimer

A periodic interrupt, a PWM on every channel a timer leaves free, and a time readout, on the
16-bit Timer1 and the 8-bit Timer2 of the ATmega328P, as on the Arduino Uno and Nano, and on those
and the 16-bit Timer3 to Timer5 of the ATmega2560 of the Arduino Mega. It continues [TimerTwo](https://github.com/theAndreas/TimerTwo)
2.0.0, which had Timer2 alone.

AtmegaTimer is in development and not yet in the Library Manager;
[docs/roadmap.md](https://github.com/theAndreas/AtmegaTimer/blob/main/docs/roadmap.md) says what
comes in which order.

## The timers

| Timer | Mode | PWM on the Uno | PWM on the Mega | Longest period at 16 MHz | Takes from the core |
|---|---|---|---|---|---|
| `timer1` | phase and frequency correct PWM, ICR1 the top | pin 9 (A), pin 10 (B) | pin 11 (A), pin 12 (B) | 8388607 us, about 8.4 s | `Servo`, on the Mega from its 13th servo on; `analogWrite()` on pins 9 and 10 of the Uno, 11 and 12 of the Mega |
| `timer2` | phase correct PWM, OCR2A the top | pin 3 (B) | pin 9 (B) | 32767 us | `tone()`, `analogWrite()` on pins 3 and 11 of the Uno, 9 and 10 of the Mega |
| `timer3` | phase and frequency correct PWM, ICR3 the top | none | pin 5 (A), pin 2 (B), pin 3 (C) | 8388607 us, about 8.4 s | `Servo` from its 25th servo on; `analogWrite()` on pins 2, 3 and 5 |
| `timer4` | phase and frequency correct PWM, ICR4 the top | none | pin 6 (A), pin 7 (B), pin 8 (C) | 8388607 us, about 8.4 s | `Servo` from its 37th servo on; `analogWrite()` on pins 6, 7 and 8 |
| `timer5` | phase and frequency correct PWM, ICR5 the top | none | pin 46 (A), pin 45 (B), pin 44 (C) | 8388607 us, about 8.4 s | `Servo`, from its first servo on; `analogWrite()` on pins 44, 45 and 46 |

Each timer has an object in CTC as well, `timer1_ctc` to `timer5_ctc`, whose channels toggle
their pins rather than give a PWM, or call a function of their own at a point of the period,
as `timer1_ctc.EnableCompare<Channel::kB>(500, OnHalf)` does for a software PWM on any pin; a
sketch takes one of the two objects of a timer. Timer3 to
Timer5 are the ATmega2560's alone: on the Uno their headers declare nothing. `Servo` takes the
timers of the Mega in the order Timer5, Timer1, Timer3, Timer4, twelve servos each, so a sketch
with up to twelve servos leaves Timer1, Timer3 and Timer4 free.

On the Mega, Timer1 has a third channel, OC1C on pin 13, which AtmegaTimer leaves out, as PJRC's
TimerOne does: pin 13 is PB7, where the Output Compare Modulator joins OC1C with OC0A of Timer0,
the timer of `millis()` and of `analogWrite(13)`. The pin gives the two ANDed or ORed, as PORTB7
selects, not the PWM of Timer1 alone.

A sketch links only the timers it uses, with their interrupts: one on Timer2 leaves Timer1 to
`Servo`. Each channel has a duty of its own, from 0, always low, to 1023, always high, the same
on every timer. A new period keeps the share of each duty; on Timer1 and Timer3 to Timer5 it takes
effect at the next bottom of the counter, so that no pulse of a PWM breaks off.

## Installing

Clone it into the `libraries` folder of your sketchbook, under the name `AtmegaTimer`, and beside it
[Utl](https://github.com/theAndreas/Utl), whose `Status` and `Result` its calls return, at the
version this release is built against:

```bash
git clone --branch v0.14.1 https://github.com/theAndreas/Utl ~/Arduino/libraries/Utl
git clone https://github.com/theAndreas/AtmegaTimer ~/Arduino/libraries/AtmegaTimer
```

It is built and checked for `arduino:avr:uno` and `arduino:avr:mega`.

## Using it

```cpp
#include <AtmegaTimer.h>

void OnTick() {
  // every millisecond, in the interrupt: keep it short
}

void setup() {
  utl::Discard(atmega_timer::timer2.Begin(1000, OnTick));
  // Half of the period high: 512 of atmega_timer::kDutyMax, 1023.
  utl::Discard(
      atmega_timer::timer2.EnablePwm<atmega_timer::Channel::kB>(512));
  utl::Discard(atmega_timer::timer2.Start());
}

void loop() {}
```

A call that can refuse returns a `utl::Status`, which says why; `utl::Discard()` says that a sketch
does not care. `status.PrintTo(Serial)` prints the reason, as a number until the sketch has called
`atmega_timer::UseErrorMessages()`, and in words after it. A channel the timer does not have does
not compile: Timer2 has channel B alone, as OCR2A is its top.
[examples/Basics](examples/Basics/Basics.ino) is the sketch above,
[examples/Read](examples/Read/Read.ino) checks each call and reads the time, and
[examples/TwoChannels](examples/TwoChannels/TwoChannels.ino) drives both PWMs of Timer1 and changes
their period while they run. [examples/MegaTimers](examples/MegaTimers/MegaTimers.ino), for the
Mega alone, gives three PWMs on Timer3, a toggle on channel C of Timer4 and an interrupt on Timer5.
The reference is built from the Doxygen blocks of `src/`.

## From TimerTwo 2.0.0

| TimerTwo 2.0.0 | AtmegaTimer |
|---|---|
| `#include <TimerTwo.h>`, `timer_two::` | `#include <AtmegaTimer.h>`, `atmega_timer::` |
| `EnablePwm(duty)`, `SetPwmDuty(duty)`, `DisablePwm()` | `EnablePwm<Channel::kB>(duty)` and so on: the channel is named |
| A duty of 0 to 255 | A duty of 0 to 1023 |
| `timer_two::TimeType` | `atmega_timer::Timer2::TimeType`, each timer its own |

The rest stays: `Begin()`, `Start()`, `Stop()`, `Resume()`, `SetPeriod()`, `Read()`, the callback
and the errors. A `Status` is Utl's now: `utl::Status`, ok as `utl::Status::Ok()` rather than
`Error::kOk`, and `status.PrintTo(Serial)`, which ends no line, in place of `GetErrorText()`; a
value read comes as a `utl::Result`, whose `ValueOr(0)` gives what `GetValue()` gave and whose
`status()` is compared with an error. A callback attached while the timer is stopped is called
after `Resume()` now, as in TimerTwo's last release.

## Beside XmegaTimer

[XmegaTimer](https://github.com/theAndreas/XmegaTimer) is the same library for the TC4 and TC5 of
the ATxmega E5. Both have the same calls, by the same names, with the same errors in the same order
and by the same numbers, the `Status` and `Result` of Utl, `kDutyMax` of 1023, `TimeType`,
`GetState()` and `GetCallback()`: a sketch moves from one to the other by its namespace,
`atmega_timer` or `xmega_timer`, and its timer. What it changes besides, as the chips differ:

| | AtmegaTimer | XmegaTimer |
|---|---|---|
| The timers | `timer1` to `timer5`, and `timer1_ctc` and others in CTC | `tcc4`, `tcc5` |
| The channels of a PWM | A and B, B alone on Timer2, C on Timer3 to Timer5 of the ATmega2560 | A and B, C and D on `tcc4` |
| `TimeType` | its own on each timer, 16 bits on Timer2 from 8 MHz on | 32 bits on both timers |
| `Stop()`, `Resume()`, `Read()` before `Begin()` | refused with `kNotRunning`, `kNotStopped`, `kNotRunning` | refused with `kNotBegun` |
| `AttachInterrupt()` before `Begin()` | takes the callback | refused with `kNotBegun` |
| `Read()` of a stopped timer | refused with `kNotRunning` | the time since the last overflow |
| CTC, its toggle and compare points | `EnableToggle()`, `EnableCompare()`, `GetCount()` and their errors | none |

XmegaTimer refuses every call before `Begin()`, as the core's `tone()` and `analogWrite()` may
still have its timer then. In phase correct PWM, `Read()` here waits for a step of the counter to
see its direction, which a stopped counter does not take; XmegaTimer reads the direction the
counter keeps. The
function the interrupt calls, which is no sketch's to call, is `OnInterrupt()` here and
`HandleOverflow()` there.

## Developing

The dev container in [.devcontainer/](.devcontainer/README.md) carries every tool. `make` lists
every build and check, the same CI runs:

```bash
make setup    # the pinned Arduino core, once
make lint     # the checks of seconds; make fmt formats
make tests    # the tests on the host
make check    # all of it, warnings as errors, as CI
```

A table of the examples' flash and RAM in this README, between the lines `<!-- sizes -->` and
`<!-- /sizes -->`, is checked against the build: `make check` fails where it differs from what
`make examples` measures, and `make sizes FIX=1` writes the measured table in.

The checks, the CI and the dev container come from the
[template](https://github.com/theAndreas/embedded-cpp-template); `uv run copier update` brings
its newest version. What is the project's own for them lies in `tools/project.sh` and
`tools/project.mk`.

## Licence

GPL-3.0-or-later, see [LICENSE](LICENSE).
