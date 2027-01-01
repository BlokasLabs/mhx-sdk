# MHX SDK

Build C++20 and C11 MIDI apps for Midihub devices. The SDK includes an
[application framework](docs/README.md#application-callbacks), [MIDI event helpers](docs/README.md#midi-events),
[examples](examples/) and starter templates. CMake builds the [C](c/src/)
and [C++](cpp/src/) libraries your app uses. The separate MHX Runtime
supplies the device APIs, startup code, prebuilt library and CMake package.

## Start an app

**MHX SDK 0.1.0-2** works with `mhx` and MHX Runtime 0.1.0-1.
Install the `mhx` command-line utility from Blokas and check that
`mhx version` works. You can build an app without a Midihub.

Run `mhx dev setup` to install the [development environment](docs/README.md#development-environment).
If you cloned this repository, use `mhx dev setup --sdk-source .` from its
root to [build with your checkout](CONTRIBUTING.md#build-from-a-checkout).
Check the installation with `mhx dev doctor`.

If you already use a published SDK, run `mhx dev update` to update the
default for new apps. Existing projects keep their version pins. Run
`mhx dev update --project` inside a project to update its pins. This
leaves your source files intact, including any code copied from a template.

To use a signed offline mirror, add `--offline DIR` to setup, update and
run commands. Replace `DIR` with the directory containing `manifest.json`.

In a directory where you keep your own projects, run

```sh
mhx dev new octave-down
mhx dev build octave-down
mhx app verify octave-down/build/release/octave-down.mhapp
```

The default [C++ starter](templates/cpp/octave-down/main.cpp) forwards MIDI
on the matching output and channel. Serial A goes to serial A, USB B
goes to USB B, and so on for every port with a matching output.

Connect a Midihub and run `mhx dev run octave-down --dry-run` to preview
the installation. Installing Octave Down can replace the current app and
may prompt you to switch or upgrade the firmware. After reviewing the preview, run
`mhx dev run octave-down` to install the app and follow its logs.
You should see `Octave shift is -1. Press the button to change it.`

Play note 60. It starts one octave down at 48. Press the Midihub button
between notes to hear 36, 72, 60 and then 48 again. Each press logs the
new octave shift. Press Ctrl+C to stop following the logs and leave the
app running. Edit the sequence in
`octave-down/main.cpp` to try different octave shifts.

```cpp
static constexpr int OCTAVES[] = {-1, -2, 1, 0};
```

The button affects new presses. A [note tracker](docs/README.md#tracking-held-notes)
keeps releases and polyphonic aftertouch at the pitch each note started on.
The starter tracks up to 128 held notes. It skips pitches outside 0–127
and ignores releases and polyphonic aftertouch without a matching press.
All other MIDI messages pass through unchanged, including control changes,
pitch bend, clock and SysEx.

Use `mhx dev new octave-down-c --language c` for the
[C starter](templates/c/octave-down/main.c). Run `mhx dev templates` to
see other starters or `mhx dev new` for a guided setup.

## Try an example

List the examples in the selected SDK and create your own copy of the
[C++ button example](examples/cpp/button-gestures/main.cpp).

```sh
mhx dev examples
mhx dev new my-buttons --example button-gestures
mhx dev build my-buttons
```

Use `mhx dev run my-buttons` to install the example and follow its logs.
Double-tap the button and look for `Clicks in group: 2`. Press Ctrl+C to
stop following the logs and leave the app running. For the C version,
add `--language c` to the creation command. The [example guide](examples/README.md)
pairs C++ and C implementations and shows how to build the full set.

See the [application guide](docs/README.md) for project settings and examples.
Run `mhx guide midi-testing` to test an app on the device with virtual MIDI ports.
To test edits to this SDK in an app, see [Contributing](CONTRIBUTING.md).
The [MHX SDK License](LICENSE.md) covers this repository and the public MHX Runtime.
