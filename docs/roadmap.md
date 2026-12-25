# Roadmap

Where AtmegaTimer is going: what is done, what comes next, and why. The items carry an id, so
that a commit, a pull request or a discussion can name one; an id never changes its meaning, and a
new item takes the next free number. A pull request that works on an item sets its status in the
same PR; an item is done once that PR is merged.

## Milestones

### M1 - AtmegaTimer 1.0.0 in the Library Manager

Timer1 and Timer2 of the ATmega328P, and Timer1 to Timer5 of the ATmega2560, each with a periodic
interrupt, a PWM on every channel its mode leaves free, and a time readout, in phase correct PWM
and in CTC.

| Id | Item | Status |
|---|---|---|
| A-1 | The core of TimerTwo 2.0.0, with Timer2 in phase correct PWM: `src/timer_two/` of TimerTwo 2.0.0 in `src/atmega_timer/`, the namespace `atmega_timer`, the mock of the registers and the tests with it; the commit names the commit of TimerTwo it takes. The skeleton of the template, `clamp.h` and its test, goes. The duty becomes 0 to 1023. *Done when* the tests of TimerTwo pass here, with the duties scaled, at 1, 16 and 20 MHz | done, #1 |
| A-2 | Traits in place of Registers, after A-1: `Timer<Registers>` assumes the bits of Timer/Counter2. The traits of a timer say its prescalers (Timer2: 1, 8, 32, 64, 128, 256, 1024; the others: 1, 8, 64, 256, 1024), its bits of the mode, its top register, its channel with its pin, the bits of its overflow interrupt, and its `TimeType`; the core takes what differs from the traits only. The width waits for A-3: `Read()` and the period are computed for 8 bits, as 2 * 65535 steps do not fit `uint16_t` and their clocks times 1000 not 32 bits. *Done when* Timer2 runs on its traits, and the tests of A-1 pass unchanged | done, #2 |
| A-3 | Timer1 in phase and frequency correct PWM, every channel, after A-2: mode 8, with ICR1 as the top, whose compare values are taken at the bottom, not at the top as in mode 10, so the PWM stays symmetric when the period changes. ICR1 itself is not buffered: a top written below TCNT1 lets the counter run on to 0xFFFF, so `SetPeriod()` while it runs takes effect at the next bottom (Decisions). TOV1 comes at the bottom, as TOV2 in mode 5. The width comes into the traits, with `Read()` and the period computed for 16 bits, and the global `TimeType` goes (Decisions). The old TimerOne serves as a reference only; the bugs of TimerTwo's OIL 2 are in it too. *Done when* the tests of Timer1 cover what those of Timer2 cover, and each channel's duty is set on its own | done, #3 |
| A-4 | The ATmega2560 beside the ATmega328P, after A-2: the Mega a second target in `tools/project.sh`, as the template's `TARGETS` allow since its v0.7.0, so that `make examples`, SelfCheck in simavr and the CI take both boards. The tests on the host get a build for the ATmega2560 beside the default one. On the Mega the pins differ: OC1A to OC1C are 11, 12 and 13, OC2A is 10 and OC2B 9. These pins and those of A-5 agree with `config/known_16bit_timers.h` of PJRC's TimerOne, which leaves out OC1C: pin 13 is PB7, where the Output Compare Modulator joins OC1C with OC0A of Timer0, so after `analogWrite(13)` the pin gives the two ANDed or ORed, as PORTB7 selects; the README says so. *Done when* `make check` compiles the examples for `arduino:avr:uno` and `arduino:avr:mega`, and the tests run for both | done, #17 |
| A-5 | Timer3, Timer4 and Timer5 of the ATmega2560, after A-3 and A-4: their traits and objects, only where `__AVR_ATmega2560__` is defined. Pins: Timer3 5, 2, 3; Timer4 6, 7, 8; Timer5 46, 45, 44. `Servo` takes Timer5 first on the Mega, then 1, 3 and 4; the README says so | done, #18 and #19 |
| A-6 | CTC for every timer, after A-3: `Ctc<Traits>`, the period counted once rather than up and down, so twice the resolution and half the longest period, and `Read()` without the wait of a step to find the direction. Timer2 in mode 2 with OCR2A as the top, the others in mode 12 with ICRn. The core and `PhaseCorrectPwm<Traits>` part here (Decisions). A sketch takes `timer1_ctc` or `timer2_ctc` beside `timer1` and `timer2`, and each channel gives the period as a toggle, at half the frequency (Decisions). In CTC the top is not buffered on either timer, so `SetPeriod()` while it runs takes effect at the next match, as on Timer1 in A-3 | done, #8 and #9 |
| A-7 | SelfCheck in simavr and on the Uno, after A-6: `examples/SelfCheck` counts the callbacks of a period and those after a new period set while the timer runs, and reads the time; on the Uno it also reads back the toggle or the PWM of a channel on a pin wired to it. simavr counts Timer2 in CTC as the AVR does, but not the other modes (measured 2026-11-12): in phase correct PWM Timer2 stands (TimerTwo OIL 5, simavr #442), Timer1 in mode 8 overflows twice a period, and in mode 12 it raises no input capture at the top. So `make check` runs timer2_ctc alone in simavr, and `make board-check PORT=...` every timer and mode on the Uno, in a build for CTC and one for PWM, as a sketch takes one object of a timer. *Done when* both pass, on the board at the author's Uno | in progress, #10 |
| A-8 | TimerTwo points to AtmegaTimer, after A-9: TimerTwo 2.0.0 does not go to the Library Manager, its OIL 4 is dropped, its README points here, and the repository is archived. Two steps do not wait for A-9, and are done: TimerTwo's README says that it is developed on here, so that issues and pull requests come here (TimerTwo #9); and the merge of TimerTwo's #10, b03189c, is tagged `v2.0.0`, so that what AtmegaTimer starts from has a name and a release with its .zip: the code A-1 takes from 10f9315, with the fix of A-10 (TimerTwo #8) and the template's v0.5.1, whose CI got through while the runners reached no mirror of Canonical | in progress, #6 |
| A-9 | Release 1.0.0 and the Library Manager, after A-5 and A-6: the README with the API, the timers and their pins per board, what each timer takes from the core and from other libraries, and the table of flash and RAM between `<!-- sizes -->` markers; the tag, `release.yml`, and the request to the Arduino Library Manager, under the name AtmegaTimer, free on 2026-11-11 | open |
| A-10 | A callback attached while the timer is stopped is called after `Resume()`: until now its interrupt stayed off, as `AttachInterrupt()` enabled it only while the timer ran and `Resume()` does not touch it, so the callback was never called. From TimerTwo 2.0.0, found in A-3. *Done when* a test shows the interrupt on after `Resume()` | done, #4 |
| A-11 | A constant period costs no code at run time, after A-6: in Basics, `Begin(1000)` finds the prescaler in a loop of about 64 bytes when the sketch starts, although the period is known when it compiles (measured 2026-11-12, avr-gcc 7.3 with LTO). PJRC's TimerOne gets this from inline functions whose constants the compiler folds. First a `constexpr` top and prescaler, with the API unchanged, and measured: the compiler need not compute them when it compiles, as `Begin()` takes the period at run time. Only where it does not, the period as a template argument beside `Begin(period)`, which also refuses a period out of range when it compiles. The division of the duty in `EnablePwm()` is left out: it reads the top from the object, which the compiler can hardly treat as a constant past the barrier of `ATOMIC_BLOCK`, and a duty as a template argument would widen the API further. *Done when* Basics does not search the prescaler at run time, and the table of flash shows what it saves | open |
| A-12 | The registers through the bit class, H-9 of the template's v0.8.0: `Bit` of the template's skeleton in `src/atmega_timer/`, with its tests and its cases of what must not compile, and every `&`, `|`, `~`, `<<` and `>>` of the core, the modes, the traits and the tests through it, as `Bit<uint8_t>::SetBits()`; a mask of named masks may still be or'ed in a `constexpr`. `house-bitwise-in-bit-class` is on again. *Done when* `make check` passes with the check on, and the table of flash and RAM shows what it costs | done, #13 |
| A-13 | The forms C-12 and C-15 of the template's v0.8.0: no `friend` but a hidden friend, and each operator in its one form. The `==` and `!=` of `Status` and `Result` are hidden friends. The core's `friend Derived;` and each mode's `friend Base;` stay: C-12 allows a class and its own CRTP base to befriend each other from the template's v0.11.2, so the hooks the core calls stay private to a sketch. `house-no-friend` and `house-operator-form` are on again. *Done when* `make check` passes with both checks on, and the API a sketch uses is unchanged | done, #12 and #15 |

### M2 - After 1.0.0

What extends the API of 1.0.0 without changing it, in a minor version, so that it does not hold up
the Library Manager.

| Id | Item | Status |
|---|---|---|
| A-14 | A compare interrupt at a point of the period, in CTC, after A-9: `EnableCompare<Channel>(point, callback)` calls the callback when the counter reaches `point`, given in microseconds from the start of the period, for a second event within it, as a software PWM on any pin or a window to measure in. A point at or beyond the period is refused by an error of its own. Only in CTC: in phase correct PWM a compare value is matched twice a period, counting up and counting down, so the point would not be one. It takes the channels CTC leaves free: A and B on Timer1, A, B and C on Timer3 to Timer5, B alone on Timer2, whose top is OCR2A. A channel gives either a toggle or the interrupt, as `EnableToggle()` sets its compare to 0: the second of the two returns an error rather than overwrite the first. Each channel's interrupt lies in a source file of its own, as each timer's does (Decisions), so that the linker takes its vector only where a sketch uses it. `SetPeriod()` keeps the share of the period the point is at, rounded down, as a duty keeps its share, and needs no RAM for it (the user, 2026-12-22); while the timer runs, the point moves at once and the period at the top, so in that one period the point may come twice or not at all. simavr raises the compare match B of Timer2 in mode 2, so SelfCheck counts it in `make check`; that of Timer1 in mode 12 is checked by `make board-check` alone (A-7). Done before A-9, as LedCube's U-6 waits for it (the user, 2026-12-22). LedCube, from which the idea came, takes it for its port to the Mega (its U-6; the user, 2026-12-22, against the decision of 2026-12-19): the match at the top calls its `Update()`, the compare its `Light()`. For that the point is also set in counts of the counter, without a division, from within the interrupt, as LedCube's bit angle modulation moves it several times a period; the counts of a period are read from the timer, so that such a point is computed against them. To measure there: what the call through the callback's pointer costs in the interrupt. *Done when* the tests on the host cover each channel of each timer, a point at the bottom, within and at the period, and the toggle and the interrupt on one channel, and SelfCheck counts the callbacks at a point | in progress |
| A-15 | The step the counter is at, in CTC: `GetCount()`, from 0 to `GetTop()`, in the steps `EnableCompareAt()` takes, so that an interrupt compares it with a point without the division of `Read()`. LedCube takes it for its U-6: its timer that dims by /OE shows a layer at once where the counter has passed the point at which it lights it | done |

## Decisions

- **AtmegaTimer replaces two projects** (2026-11-11):
  [TimerTwo](https://github.com/theAndreas/TimerTwo), whose 2.0.0 is the starting point, and
  AndreasBur/Timer, the TimerOne and TimerTwo of 2016 in AtmelStudio projects, deleted on
  2026-11-11 and kept by the author as a git bundle. Its name follows
  [XmegaTimer](https://github.com/theAndreas/XmegaTimer): ATxmega there, ATmega here.
- **The classic ATmega**: the ATmega328P (Uno, Nano) and the ATmega2560 (Mega),
  `architectures=avr`. Not the ATmega4809 of the Nano Every, whose TCA and TCB are other timers.
- **Timer0 is left out**: the core's `millis()` runs on it.
- **The modes are class templates of their own on one core**, `Ctc<Traits>` and
  `PhaseCorrectPwm<Traits>`; a timer does not change its mode while it runs, as the period would
  change its meaning.
- **The core and the modes part with CTC, in A-6, not before** (2026-11-11): Timer1 in mode 8 is
  a second timer, not a second mode, as modes 5 and 8 both count up and down; with one mode,
  which part is the core would be a guess.
- **Every channel a mode leaves free gives a PWM of its own duty**: on Timer1, 3, 4 and 5 the top
  is ICRn, so A, B and, on the ATmega2560, C are free; on Timer2 the top is OCR2A, so only B.
- **The channel is a parameter of the template**, `EnablePwm<Channel::kB>(duty)`: a channel the
  timer does not have does not compile.
- **The duty is a `uint16_t` from 0 to 1023 on every timer**, as the TimerOne of PJRC has it: 0
  keeps the output low, 1023 high. A sketch moves to another timer without changing its duties.
- **Each timer's object and interrupt lie in a source file of their own**, so that the linker
  takes only the vectors of the timers a sketch uses, and a sketch on Timer2 keeps `Servo` on
  Timer1.
- **The state machine and the names of TimerTwo 2.0.0**, its errors among them; `Status` and
  `Result` are Utl's (2026-12-25), as are the bit class and `Discard()`, in place of the library's
  own copies: LedCube and other libraries on Utl then give a sketch one kind of `Status`. It makes
  Utl a dependency of every sketch, which the user took for it. The texts of the errors are
  linked where a sketch calls `UseErrorMessages()` alone.
- **No global `TimeType`** (2026-11-11): each timer has its own, `Timer1::TimeType` of 32 bits, as
  its longest period is about 8.4 s at 16 MHz, and `Timer2::TimeType` of 16 bits from 8 MHz on; a
  global name that is right for one timer only misleads.
- **`SetPeriod()` on a running Timer1 takes effect at the next bottom** (2026-11-11): it writes
  the compare values, which the hardware takes at the bottom, keeps the top and the prescaler, and
  enables the overflow interrupt, whose routine writes ICR1 and the prescaler at the bottom and
  disables itself again where no callback is set. Nothing waits, the PWM stays symmetric, and the
  new period comes at most one old period later; a read of TCNT1 is then atomic (AVR-2). Rejected:
  stopping and starting again, which breaks off a period, and refusing while it runs, which would
  make Timer1 differ from Timer2.
- **CTC as objects of their own** (2026-11-11): `timer1_ctc` and `timer2_ctc` beside `timer1` and
  `timer2`, each in a source file of its own with its interrupt, the input capture of Timer1 in
  mode 12 and the compare match A of Timer2 in mode 2, so that the linker takes only what a
  sketch uses. A sketch that uses both objects of one timer fails to link, as both define a
  symbol of that timer, rather than share its registers at run time. Rejected: an object the
  sketch makes, with a macro for its interrupt, as a forgotten macro shows only at run time, in
  a callback that never comes.
- **A channel in CTC gives a toggle** (2026-11-11): `EnableToggle<Channel>()` toggles the pin of
  the channel at each match, a square wave of half the frequency of the period at a duty of a
  half, without the CPU: A and B on Timer1 and on Timer2, where A toggles at the top. CTC has no
  PWM.
- **TimerTwo is not renamed to AtmegaTimer**, which would keep its stars and forks: the history
  here begins at the template, not at TimerTwo's, and its forks and the links to its commits would
  point to a history gone from its `main`.
