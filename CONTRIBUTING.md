# Contributing to the MHX SDK

You can fork the SDK to develop and test improvements for the official
SDK. Keep the SDK license and copyright notices in your fork.

## Build from a checkout

Install the [matching CLI](README.md#start-an-app). If you have a signed
release mirror, add `--offline DIR` to setup and run commands.
From the directory containing your trusted `mhx-sdk` clone, run

```sh
mhx dev setup --sdk-source ./mhx-sdk
mhx dev build mhx-sdk/examples
mhx dev new octave-down
mhx dev build octave-down
```

Setup reads [sdk.json](sdk.json) and installs the compatible MHX Runtime and
host tools. It skips the SDK download. The checkout can declare an unpublished
SDK version. CMake runs its build instructions on your computer.

Outside a pinned project, this selects the checkout for new apps. Each app
keeps its source path in the ignored `.mhx/local.json` and the exact SDK and
runtime pins in `mhx.json`. To reproduce local changes on another computer,
check out the same SDK revision and run `mhx dev setup --sdk-source DIR`
inside the app. A version pin alone cannot reproduce edits in a working tree.

Run `mhx dev update` to update the runtime and tools while keeping your
checkout. To choose a published SDK as the default, run
`mhx dev setup --select-version` outside a pinned project.
Existing projects keep their selections.

## Test changes in an app

Start with a working [development environment](docs/README.md#development-environment).
From your app directory, select a trusted SDK checkout. If your checkout
is beside the app and named `mhx-sdk`, run

```sh
mhx dev sdk edit ../mhx-sdk
mhx dev build
```

Alternatively, run `mhx dev sdk edit` to work in a sibling directory named
`<project>-mhx-sdk`. For a new or empty directory, the command copies the
SDK sources there. You can edit that copy without Git. Existing checkouts
are used in place. Choose trusted sources because CMake runs their build
instructions on your computer.

The project stores this choice in `.mhx/local.json`. Keep it out of version
control. To clear the override, run `mhx dev sdk edit --reset`. Your edited
sources stay on disk. If the pinned SDK is published but missing, run
`mhx dev setup` inside the project to install it.

Use `mhx dev env` to confirm the SDK path. Changes to headers and sources take
effect on the next project build.

## SDK source layout

The [C++ library](cpp/) and [C library](c/) each have an `include/` tree
for public headers and a `src/` tree for implementations and private headers.
The [C++ event type](cpp/include/mhx/midi_event.hpp) and
[C event type](c/include/mhx/midi_event.h) are available as
`<mhx/midi_event.hpp>` and `<mhx/midi_event.h>`. The runtime supplies
`<mhx-runtime/...>` separately.

CMake builds each enabled SDK library once per build directory. Keep the
libraries independent of per-app settings such as USB port counts. One
project can build several apps with different settings against the same
libraries.

## Add a template or example

Register the project in [projects.json](projects.json). Format 1 has ordered
`templates` and `examples` arrays and a `default_template` ID. Give each
entry a stable `id`, a short `name`, a `description` and a `sources` map.
Use lowercase letters, digits and internal hyphens for IDs. Examples also
have a `category`. Keep both languages in one entry, mapping each available
language (`cpp` or `c`) to an SDK-relative directory such as
`examples/cpp/velocity-limit` or `templates/c/octave-down`.

Give each language its own standalone project. Follow the
[velocity limiter](examples/cpp/velocity-limit/CMakeLists.txt) for CMake.
Keep the literal `set()` lines for `MHX_PROJECT_NAME`, `MHX_PROJECT_UUID`,
`MHX_PROJECT_USB_INPUTS`, `MHX_PROJECT_USB_OUTPUTS` and optional
`MHX_PROJECT_TITLE` on separate, unindented lines so `mhx dev new` can
customize them. Include each example in the [group build](examples/CMakeLists.txt).
Keep templates minimal and explain essential behavior in the example source.
Give each example a short startup message that tells the user what to try.
Log changes such as a new setting or a completed save. Keep routine MIDI
messages and timer ticks out of the app log.

List every public file in the `files` array of [sdk.json](sdk.json), including
`projects.json` and the shared [templates/.gitignore](templates/.gitignore).
`mhx dev sdk edit` copies the whole list plus the manifest itself.
`mhx dev new` copies the listed files under the selected source directory,
adds the shared `.gitignore` and writes `mhx.json` and `AGENTS.md`. When
using an SDK checkout, it also records the path in `.mhx/local.json`.
Keep local and generated files out of the list.

## Prepare a contribution

Build the [examples](examples/README.md#build-from-a-checkout) in your working copy. For
template changes, create a fresh app for each affected language. Each
template has a dedicated `main.cpp` for C++20 and `main.c` for C11.
Use `mhx dev new test-cpp` and `mhx dev new test-c --language c`
to check the two Octave Down starters. Run each with `mhx dev run` from its
project directory. Check that the log shows an initial shift of `-1` and
one new shift per button press (`-2`, `1`, `0`, then `-1` again).
Play note 60 on serial A and USB B.
Check that each matching output plays 48. Press the button while holding
the notes and release them. Both releases should still target 48. Play
again to get 36, then press the button between notes to get 72, 60 and 48.
Send a control change and a MIDI clock tick on both ports and check that
the matching outputs receive them unchanged.

For changes to C++ events, dispatch, queues, button gestures or note tracking, add a small
case to [cpp-self-test](examples/cpp/cpp-self-test/main.cpp). From `examples/`,
run `mhx dev run --target cpp-self-test` on a Midihub and look for
`cpp-self-test PASS`. For a live check, run `mhx dev run --target transpose`,
hold a note on USB A and press the button. Confirm that releasing the key
ends the original pitch and the next press uses the new setting.

To check [button gestures](docs/README.md#button-gestures), run
`mhx dev run --target button-gestures`. Double-tap with less than 250 ms
between taps. Check for two short presses and a final count of 2 in the app
log. Hold the button past 600 ms and check for one long press before release.

For changes to the MIDI event or decoder code, add a small test vector to
[midi-self-test](examples/c/midi-self-test/main.c). Run it from `examples/`
with `mhx dev run --target midi-self-test` and check for
`midi-self-test PASS` in the logs. The
[running status demo](docs/README.md#serial-running-status) sends MIDI
on output A when triggered.

Follow the [SDK code style](STYLE.md) and check formatting before submitting.

In your pull request, describe the change and how you tested it.
Please read [Section 4 of the MHX SDK License](LICENSE.md#4-sdk-redistribution-and-contributions)
before submitting. By contributing, you grant Blokas the rights described
there and confirm that you have the authority to do so.
