# MHX examples

Start with [C++](cpp/). The SDK runs the event loop, waits for input and
queues outgoing MIDI. You write the handlers for the events you care about.
For a first experiment without MIDI cables, try `button-gestures`.

## Experiment in your own project

From a directory where you keep your projects, list the examples and copy
one into a new project.

```sh
mhx dev examples
mhx dev new my-limiter --example velocity-limit
mhx dev build my-limiter
```

Edit the velocity ceiling in `my-limiter/main.cpp`. The project has its own
UUID and version pins. The CLI prefers C++ and uses C for C-only examples.
To choose a language, add `--language cpp` or `--language c` to either
`examples` or `new`. Both accept `--sdk X.Y.Z-N` for an exact SDK version.
Use `mhx dev examples --json` to find the absolute source directories
for each language. Treat the installed SDK as read-only.

Preview the installation with `mhx dev run my-limiter --dry-run`.
Run `mhx dev run my-limiter` to install the example and follow its logs.
The startup message shows the velocity limit. Send notes on USB A and
use `mhx midi monitor -p usb-a --events` in another terminal to compare
input and output velocities. Press Ctrl+C to stop following the logs
and leave the app running.

Run `mhx dev configure my-limiter` to see the project's targets and output
paths. A project created with `--example preset` builds two targets,
`<name>-v1` and `<name>-v2`, which share the new UUID for storage migration.

## Build from a checkout

[Set up your SDK checkout](../CONTRIBUTING.md#build-from-a-checkout) first.
From its `examples/` directory, list the build targets,
build one, then run it on a connected Midihub.

```sh
mhx dev configure
mhx dev build --target button-gestures
mhx dev run --target button-gestures
```

Running an app replaces the installed app on the selected device. The build
step works offline. Omit `--target` from `mhx dev build` to build every example.

Use `mhx logs` to see startup messages and changes such as button presses
or a completed preset save. For interactive examples, open `mhx console`
in another terminal to send commands and see replies.

## Compare C++ and C

Use the example ID with `mhx dev new --example`. The links show the target
names for `mhx dev build --target` in this checkout.

| Example ID | Try this | C++ | C |
|---|---|---|---|
| `button-gestures` | Tap twice, then hold the button. Watch the log for short presses, a click count and a long press. | [`button-gestures`](cpp/button-gestures/main.cpp) | [`c-button-gestures`](c/button-gestures/main.c) |
| `velocity-limit` | Send notes to USB A. The app echoes them on USB A and caps attack velocity at 96. | [`velocity-limit`](cpp/velocity-limit/main.cpp) | [`c-velocity-limit`](c/velocity-limit/main.c) |
| `midi-route` | Swap USB A and D when both are available. Other cables keep their letters. | [`cpp-midi-route`](cpp/midi-route/main.cpp) | [`midi-route`](c/midi-route/main.c) |
| `serial-midi-thru` | Forward serial MIDI to the output with the same letter. | [`cpp-serial-midi-thru`](cpp/serial-midi-thru/main.cpp) | [`serial-midi-thru`](c/serial-midi-thru/main.c) |

The two routing pairs demonstrate different levels of the MIDI API. C++
decodes messages and SysEx fragments, so you can change their fields before
sending them. The C USB router preserves packet padding and the C serial
thru forwards each byte, including the original running status encoding.

## More C++ examples

- [`transpose`](cpp/transpose/main.cpp) shifts notes by an octave on USB A.
  Toggle the setting while holding a note to see how the tracker pairs releases.
- [`cpp-self-test`](cpp/cpp-self-test/main.cpp) checks events, dispatch,
  gesture timing, containers and queues on the device without MIDI cables.

## More C examples

| Topic | Targets |
|---|---|
| Console and diagnostic logs | [`hello`](c/hello/main.c) echoes console lines. [`logging`](c/logging/main.c) exercises log levels and bursts. |
| LEDs and the event loop | [`led-demo`](c/led-demo/main.c) controls LEDs from the console. [`event-loop`](c/event-loop/main.c) combines MIDI, timers and device input. |
| MIDI timing and encoding | [`scheduled-output`](c/scheduled-output/main.c) sends MIDI Clock. [`running-status`](c/running-status/main.c) demonstrates serial compression. [`midi-self-test`](c/midi-self-test/main.c) checks the C codecs. |
| Persistent storage | [`preset-v1` and `preset-v2`](c/preset/main.c) share an identity to demonstrate migration. [`clear-on-install`](c/clear-on-install/main.c) resets a counter on installation. |
