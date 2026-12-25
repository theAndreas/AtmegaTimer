minor

AtmegaTimer takes its `Status` and `Result` from [Utl](https://github.com/theAndreas/Utl), which a
sketch installs beside it from now on. A sketch that looks at what a call returns has to change.

- **Utl 0.14.0** is a new dependency, as `library.properties` pins it.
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
