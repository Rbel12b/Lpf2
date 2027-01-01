# Power Functions

`Lpf2::PowerFunctions` controls LEGO Power Functions IR receivers with an IR LED
on a GPIO (with a resistor, or a transistor for more range).

```cpp
#include "Lpf2/PowerFunctions.hpp"

Lpf2::PowerFunctions ir(12, 0); // GPIO 12, receiver switch on 1

ir.init();
ir.setSpeed(Lpf2::PowerFunctions::Output::RED, 50);
ir.setSpeed(Lpf2::PowerFunctions::Output::RED, Lpf2::PowerFunctions::BRAKE);
```

- `setSpeed(output, speed)`: -100 to 100, mapped to the 7 steps of the receiver.
  0 lets the motor coast. Stays until the next command.
- `setSpeeds(red, blue)`: both outputs at once. The receiver stops them when the
  command is not repeated for about a second.
- `increment(output)` / `decrement(output)`: one step faster / slower.

Every command is sent five times and blocks its task for about half a second.
The 38 kHz signal is made in software: do not send from a task that has to react
quickly. `examples/EmulatedTrainHub` shows how to send from `loop()` what
arrives in another task. To do something else between the five messages,
override `pause(ms)`; the MicroPython bindings let other threads run there.

## Credits

Based on [Arduino-PowerFunctions](https://github.com/jurriaan/Arduino-PowerFunctions)
by Jurriaan Pruis (from SuperCow's code) and its version in
[Legoino](https://github.com/corneliusmunz/legoino) by Cornelius Munz. Both are
under the MIT License; the notice is in the source files.
