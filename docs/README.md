# Building MHX applications

Check your [development environment](#development-environment) and review
the [SDK license](#sdk-license).
Run `mhx dev new octave-down` to create the default C++20 project.
It [shifts notes on each serial and USB port](../README.md#start-an-app).
Press the button to cycle through −1, −2, +1 and 0 octaves.
Other MIDI messages pass through unchanged.
To choose a starter interactively, run `mhx dev new` or
`mhx dev new octave-down --interactive` to supply the name in advance.
Use `mhx dev templates` to see available starters. For a MIDI bridge, use
`mhx dev new bridge --template midi-interface`.
For an empty C11 project, use `mhx dev new blank --language c --template empty`.

To start from a working [example](../examples/README.md), run
`mhx dev examples`, then `mhx dev new limiter --example velocity-limit`.
The CLI picks C++ when available and C otherwise. The `new`, `templates`
and `examples` commands accept `--language cpp` or `--language c`. Use
`--sdk X.Y.Z-N` to select an exact installed SDK independently of the
enclosing project's pins and local source overrides. Preview creation
with `mhx dev new octave-down --dry-run` without writing any files to the project.

Run `mhx dev configure` in the project directory to generate the compilation
database for editors and see target names and output paths without compiling.
Use `mhx dev build --dry-run` to check the selected settings without running
CMake. Any targets it lists come from the last configuration.
Run `mhx dev build` to build and verify all targets. Use `--verbose` to
see compiler commands or `--quiet` to keep just diagnostics. To check a
built image separately, run `mhx app verify build/release/<target>.mhapp`.
When a project has several apps, use `mhx dev run --target NAME` to
select one. A `dev run --dry-run` preview still builds the local project
and checks the device. It leaves the installed app and its storage alone.
The Midihub App file (`.mhapp`) contains the sealed application image and its
debug symbols in ELF format. Use the same file for installation and debugging.
Editing or stripping it after linking will invalidate the file checksum.
Before sharing an app, [check its license and notices](#app-license-and-notices).

New projects pin both the SDK and runtime versions in `mhx.json`. Commit
this file alongside your C, C++ and CMake sources.
The generated `.gitignore` excludes local SDK settings in `.mhx/` and build
output in `build/`. Customize `AGENTS.md` with project-specific instructions
for coding assistants.
A normal build writes `build/release/compile_commands.json` for editors and clangd.

## Development environment

Install the [matching CLI](../README.md#start-an-app) and run `mhx dev setup`
before creating your first project. It installs the SDK,
the matching MHX runtime and five tools for your computer. When opening an
existing project, run setup inside it to install the versions pinned in
`mhx.json` without changing your default. You can then build offline.
Use `mhx dev setup --dry-run` to check tool versions and license requirements
before installation.

To [build from a clone](../CONTRIBUTING.md#build-from-a-checkout), run
`mhx dev setup --sdk-source DIR` with the path to the checkout. The SDK
sources and MHX Runtime are separate downloads, so setup can install just
the runtime and tools. To use a signed local mirror, add `--offline DIR`
to `mhx dev setup` and `mhx dev run`, including previews. Use the directory
containing `manifest.json` for `DIR`.

The runtime supplies the device headers, startup code, prebuilt library,
linker script and CMake package. [sdk.json](../sdk.json) declares the required
runtime API and minimum version. CMake uses LLVM and Ninja to build your
app and `mhx-app-tool` to generate its metadata and write both checksums.
GDB provides source-level debugging. Each runtime targets an app ABI and
specifies the minimum MHX OS version. Run `mhx dev env` to see that version.
You can build without a device. At deployment, `mhx` checks the Midihub
against the app's ABI and minimum OS version.

Use `mhx dev doctor` to check your environment offline. Run `mhx dev env`
to see the selected versions and paths. In `mhx dev env --json`, the
`result` object includes `sdk_path`, `runtime_path` and an `executables`
map with absolute paths. Use `mhx dev examples --json` or
`mhx dev templates --json` to find starter sources without creating projects.
Use `mhx dev build --json` for one complete result or `--jsonl` for live
build progress and diagnostics followed by a final result or error.

To try SDK changes in one app, run `mhx dev sdk edit` in the project
directory or supply a path to an existing checkout. See
[Contributing](../CONTRIBUTING.md#test-changes-in-an-app).

### Using local tools

If you already have the runtime, SDK sources and tools locally, you can
select them together. Set `MHX_DEV_ENV` to the absolute path of a JSON file
like this one. Replace each value with the path to its directory. Use tool
installation roots containing `bin/`. For `app_tool`, you can also use a
directory containing `mhx-app-tool` directly.

```json
{
    "runtime": "/opt/mhx/runtime",
    "sdk": "/home/me/mhx-sdk",
    "llvm": "/opt/mhx/mhx-llvm",
    "cmake": "/opt/mhx/cmake",
    "ninja": "/opt/mhx/ninja",
    "gdb": "/opt/mhx/gdb",
    "app_tool": "/opt/mhx/mhx-app-tool"
}
```

Unset `MHX_DEV_ENV` to use the tools installed by `mhx dev setup` again.

## Application callbacks

Include [`<mhx.hpp>`](../cpp/include/mhx.hpp) and keep an ordinary `main()`.
The [Octave Down starter](../templates/cpp/octave-down/main.cpp) uses
`mhx::run<OctaveDown>()` to construct the app in static storage, service
its callbacks and sleep when idle. Derive from `mhx::App` for basic
button support or `mhx::MidiApp` to get a `m_output` queue as well.

Use `mhx::serial_inputs()`, `mhx::serial_outputs()`, `mhx::usb_inputs()`
and `mhx::usb_outputs()` for the port counts available to this app.

[`mhx::App`](../cpp/include/mhx/app.hpp) lists every supported callback.
`MHX_OPTIONAL_CALLBACK` expands to `= delete` so the compiler can skip
handlers you leave out. Define only the methods you need in your app's
public section, without the marker or `override`. There is no base method
to call.

| Callback | When it runs |
|---|---|
| `on_start()` | Once before entering the loop. |
| `on_button_press()`, `on_button_release()` | On a debounced transition. Use `mhx::button_pressed()` to read the level. |
| `on_button_short_press()` | Immediately after each short release. |
| `on_button_long_press()` | Once when the button has been held for 500 ms by default. |
| `on_button_clicks(unsigned count)` | Once after a group of short presses, including single clicks. |
| `on_midi(event)` | For messages matching the event type you declare. |
| `on_midi_gap(uint32_t ports)` | Before new events following an input discontinuity, even if no complete event is ready yet. Each set bit identifies one input. |
| `on_stop()` | On a graceful stop, before the SDK tries to drain pending output. |
| `on_stop(mhx::MidiDispatcher &out)` | For apps with `m_output`, takes precedence over `on_stop()` and receives the shared queue. |

Use `mhx::log::info("Channel %d", event.channel() + 1)` for a channel message.
The other levels are `trace`, `debug`, `warn` and `error`. See
[time units](#time-units) for live and per-iteration clocks.

### Button gestures

Use `on_button_short_press()` for an action that should happen on every tap.
For distinct single, double and triple click actions, use `on_button_clicks(count)`
alone. Defining both callbacks gives you both notifications. For example, a
double click produces two short press callbacks followed by one count of 2.

A press lasting **500 ms or longer** triggers `on_button_long_press()` once,
even while the button is still down. Its release still calls `on_button_release()`
if defined. Only shorter presses count as clicks. A new press less than **300 ms**
after release joins the group. If that press becomes a hold, the app receives
the preceding click count first, then the long press.

The [button example](../examples/cpp/button-gestures/main.cpp) logs all three
gestures. To change the thresholds, put these settings in your app's public
section.

```cpp
static constexpr mhx::ButtonTiming BUTTON_TIMING{
	.m_long_press_us = mhx::time::ms(600),
	.m_click_gap_us = mhx::time::ms(250)
};
```

The hold duration must be positive. A zero gap disables grouping.
`run<T>()` sleeps until the next deadline or another event. Button timing uses
the driver's debounced timestamps, so a busy handler can delay notification
without changing a short press into a hold. A button already down at launch
has no recorded press time. The app can read its level, but the SDK waits for
a fresh press before recognizing a gesture. Lost edge history cancels pending
gestures.

### Choosing handlers

Use any type in this tree as the parameter of `on_midi`. The app calls
**one matching overload** per message. Start at the message type and
follow the tree up to the first handler you defined. If no handler
matches, the app ignores the event.

```text
MidiEvent
├── ChannelEvent
│   ├── KeyEvent
│   │   ├── NoteEvent
│   │   │   ├── NoteOnEvent
│   │   │   └── NoteOffEvent
│   │   └── PolyAftertouchEvent
│   ├── ControlChangeEvent
│   ├── ProgramChangeEvent
│   ├── ChannelPressureEvent
│   └── PitchBendEvent
└── SystemEvent
    ├── SysExEvent
    ├── SystemCommonEvent
    │   ├── TimeCodeEvent
    │   ├── SongPositionPointerEvent
    │   ├── SongSelectEvent
    │   └── TuneRequestEvent
    └── RealtimeEvent
        ├── ClockEvent
        ├── StartEvent
        ├── ContinueEvent
        ├── StopEvent
        ├── ActiveSensingEvent
        └── ResetEvent
```

For example, add these methods to a `mhx::MidiApp` to forward USB A to
serial A. The `ChannelEvent` handler moves channel messages to channel 6.
The `MidiEvent` fallback forwards everything else unchanged.

```cpp
void on_midi(mhx::ChannelEvent event)
{
	event.set_channel(mhx::Channel6);
	forward(event);
}

void on_midi(mhx::MidiEvent event)
{
	forward(event);
}

void forward(mhx::MidiEvent event)
{
	if (event.port() != mhx::UsbA)
		return;
	event.set_port(mhx::SerialA);
	m_output.send(event);
}
```

Declare your overloads together. Avoid `using mhx::App::on_midi` in your
app because the deleted overloads can hide your fallback handler for
specific events.

Use `mhx::NoteEvent` to handle both presses and releases. An incoming
zero-velocity Note On reaches the Note Off overload with its original bytes
intact. Use `mhx::KeyEvent` to handle polyphonic pressure as well. See
[MIDI events](#midi-events) for the fields available on each type.

### Tracking held notes

An [optional note tracker](../cpp/include/mhx/note_tracker.hpp) keeps mappings
stable as parameters change. Include `<mhx/note_tracker.hpp>` and declare
`mhx::NoteTracker<128> m_held;` in your app for up to 128 simultaneous
presses. Check `m_held.full()` before sending a new note. After the output
accepts it, pass the original and translated `NoteOnEvent` objects to
`m_held.press(input, translated)`. For a release or polyphonic pressure,
`m_held.find(input)` returns the oldest translated press matching the
original port, channel and key, or `nullptr`. Call `m_held.release(input)`
only after the release is accepted.

Try [transpose](../examples/cpp/transpose/main.cpp) with a MIDI monitor on USB A.
Hold middle C, press the button, then release the key. The release should
end note 60 and the next press should play note 72. The example attempts
to release all held notes on an input gap, tracker exhaustion or graceful stop.

### Sending MIDI

`mhx::MidiApp` provides 1,024 slots shared across physical outputs. To
choose a different capacity, derive from `mhx::BasicMidiApp<256>`, for
example. Each slot costs six bytes. The queue also has a fixed overhead.
The dispatcher submits events in order per destination and gives each
ready destination a turn. USB outputs share one endpoint. A full endpoint
can stall all USB cables while serial outputs continue draining.

| Operation | Behavior |
|---|---|
| `m_output.send(event)` | Enqueue a copy, waiting for room if necessary. |
| `m_output.try_send(event)` or `m_output.try_write(event)` | Return immediately. Keep the event if the result is `WouldBlock`. |
| `m_output.try_write(events, count)` | Enqueue the whole batch or none. The individual messages can reach the wire at different times. |
| `m_output.process()` | Try a bounded round of output without waiting. Return the number submitted to the OS or a negative error. |
| `m_output.wait_for_space(n)` | Service pending outputs and sleep until at least `n` slots are free, a stop arrives or an error occurs. |
| `m_output.discard()` | Clear the SDK queue. Events already passed to the OS are unaffected. |

Use a `MidiEvent[]` array for `try_write(events, count)`. Each slot can
hold a different message type. For a typed array such as `NoteOnEvent[]`,
send individual elements or copy them into a `MidiEvent[]` batch first.

`mhx::WriteResult::Accepted` means the queue owns a copy. The event may
still be waiting to reach the wire. On `WouldBlock`, retain and retry
the unchanged event or batch. A blocked send or wait can return `Stopped`.
Return from the current callback to let cleanup run. An invalid event,
unavailable destination or request exceeding capacity yields `Invalid`.
Handle `Error` as a driver or wait failure.

During a blocking send, pending outputs can drain and the OS can wake
the app when space opens. The next input or button callback waits until
the current callback returns. If the USB host stops reading, the wait
can last indefinitely. Choose immediate operations and retain retry state
when other work must continue.

### Reusable processors and custom loops

Include [`<mhx/midi_event.hpp>`](../cpp/include/mhx/midi_event.hpp) for message
types, accessors and checked conversions. Add
[`<mhx/midi_dispatch.hpp>`](../cpp/include/mhx/midi_dispatch.hpp) to call
`mhx::dispatch(event, processor)` and use the same
[handler selection](#choosing-handlers) on a `MidiEvent` from a queue or
custom loop. Any object with public `on_midi` methods can be a processor.
Dispatch passes a copy, skips invalid events and returns `void`.
The processor decides what to send. Neither header requires an `App`.

A processor can use the [`MidiWriter` concept](../cpp/include/mhx/midi_writer.hpp)
to write to a physical output queue or a temporary FIFO. This function
duplicates a message onto two destinations in one admission attempt.

```cpp
mhx::WriteResult duplicate(mhx::MidiEvent event, mhx::MidiWriter auto &out)
{
	mhx::MidiEvent pair[] = {event, event};
	pair[0].set_port(mhx::SerialA);
	pair[1].set_port(mhx::SerialB);
	return out.try_write(pair, 2);
}
```

Use [`mhx::MidiQueue<N>`](../cpp/include/mhx/midi_queue.hpp) from
`<mhx/midi_queue.hpp>` for intermediate events. It accepts a whole batch
or leaves the queue unchanged. Read the next event with `front()` and call
`pop()` after the next processor accepts it. Use `discard()` to empty the
queue. To choose among writers at runtime, wrap each with
`mhx::MidiWriterAdapter` and pass an `mhx::IMidiWriter &`. The writer must
outlive its adapter. The umbrella header `<mhx.hpp>` includes dispatch,
writers and `MidiQueue`.

For manual control, follow the [C++ bridge](../templates/cpp/midi-interface/main.cpp).
Use `mhx::MidiOutputQueue<N>` for storage and dispatch. Construct a fresh
`mhx::MidiWait` for each iteration, register only the inputs you can service
with `readable()`, and call `writable(output)` for pending output. The wait
checks prefetched input and listens for a graceful stop. Use `mhx::read_midi`
for nonblocking reads. Handle the gap mask before consuming the event,
even when the read returns zero. Keep a single reader per transport.
For manual button handling, call `wait.buttons()` before waiting. When
`wait.button_ready()` is true, call `mhx::read_button_edge(pressed)`
until it returns zero. A negative return signals a read error.
Each edge updates `mhx::button_pressed()`. Apps derived from `mhx::App`
already consume edges in `run<T>()`, even with no button callbacks.

For tap tempo or custom gestures, include [`<mhx/button.hpp>`](../cpp/include/mhx/button.hpp)
and read into a `mhx::ButtonEdge` instead of a `bool`. Use `m_time_us` for the
debounced timestamp and `m_pressed` for the level. An edge with `m_resync` set
restores the current level after lost history. Skip it when counting taps.

To recognize gestures in a custom loop, keep one `mhx::ButtonGestures gestures`
across iterations. While `gestures.pending()`, use
`wait.wait_until(gestures.deadline_us())` in place of `wait.wait()`. On each
ready iteration, handle the result of `gestures.process(edge)` for every
record, including resynchronization. Then handle the result of
`gestures.advance(mhx::time::loop_us())` even if there were no edges.
Each result reports `m_clicks`, `m_long_press` and `m_short_press`.

### Fixed-capacity containers

Choose a container by what should happen when it fills up.

| Type and header | Typical use | Behavior |
|---|---|---|
| [`mhx::Queue<T, N>`](../cpp/include/mhx/queue.hpp) | Pending work | `try_push(value)` returns `false` when full. Call `pop()` to remove the oldest item. |
| [`mhx::RingBuffer<T, N>`](../cpp/include/mhx/ring_buffer.hpp) | Recent samples | `push(value)` overwrites the oldest item when full. Index `0` is the oldest retained sample. |
| [`mhx::FixedVector<T, N>`](../cpp/include/mhx/fixed_vector.hpp) | Active notes or mappings | `try_push_back(value)` returns `false` when full. `erase(i)` preserves order. Use `data()` or a range-based loop over the contiguous values. |

All three store `N` slots inline, with `N > 0`. Use `size()` and `space()`
to check occupancy. Both `front()` and `back()` return `nullptr` when empty.
The container initializes every slot at construction and reuses it by copy
assignment. Removal and `clear()` leave the slot objects alive until the
container is destroyed.

## Editor documentation

In VS Code, install the [LLVM clangd extension](https://marketplace.visualstudio.com/items?itemName=llvm-vs-code-extensions.vscode-clangd).
Set `clangd.path` to the absolute path of `bin/clangd` (`bin/clangd.exe` on
Windows) in the installed `mhx-llvm` toolchain.

For an app built with the default configuration, add these settings to
`.clangd` in the app root. Adjust the build directory for other configurations.

```yaml
CompileFlags:
  CompilationDatabase: build/release
Documentation:
  CommentFormat: Doxygen
```

Run `mhx dev configure`, then hover over an SDK call such as `m_output.send()` to
see its parameters and return values.

## SDK license

The [MHX SDK License 1.0](../LICENSE.md) covers the SDK sources, examples,
templates and public MHX Runtime. You choose the license for your own code.
SDK code you adapt from an example or template stays under the SDK license.

You can share or sell your app in source or binary form without including
the SDK license, even when your app links statically to `libmhx-runtime.a`.
If you redistribute the SDK or runtime itself unchanged, keep its license
and copyright notices. [Third-party notices](#app-license-and-notices)
still apply. See [Contributing](../CONTRIBUTING.md) for SDK changes.

## CMake

Use one `mhx_add_app` call per flash application. Each target produces
`build/release/<target>.mhapp` and a linker map. Put the sources together after `SOURCES`.
You can also use regular CMake features like `target_compile_definitions`.
For a new app, generate a unique UUID and keep it across releases.

`find_package(MHX CONFIG REQUIRED)` loads the prebuilt `MHX::Runtime`
and the selected SDK. `mhx_add_app` links the app to `MHX::SDK`, which
selects the libraries for your project. Use `LANGUAGES C CXX` for C++20
or mixed projects to build both `MHX::SDK_CPP` and `MHX::SDK_C`.
C-only projects use `LANGUAGES C` and build only `MHX::SDK_C`. Keep C
enabled in both cases for the C library and generated app metadata.

```cmake
cmake_minimum_required(VERSION 3.22)
project(synth LANGUAGES C CXX)
find_package(MHX CONFIG REQUIRED)
mhx_add_app(synth
    NAME "Synth" VERSION "1.0"
    UUID "d881d02a-9821-401b-a698-1a222e0671d9"
    SOURCES main.cpp synth.cpp
    USB_MIDI_INPUTS 4 USB_MIDI_OUTPUTS 8
    STORAGE_BYTES 8192 STORAGE_MODE RECORDS STORAGE_VERSION 1)
```

| Argument | Meaning |
|---|---|
| `NAME`, `VERSION` | Required UTF-8 text. Up to 128 and 64 bytes respectively. |
| `UUID` | Nonzero 128-bit application identity, separate from name and version. |
| `MINIMUM_OS` | Minimum MHX OS version in `X.Y.Z` form. Defaults to the selected runtime's minimum, currently `0.1.0`. Raise it only when the app needs a newer OS. |
| `USB_MIDI_INPUTS`, `USB_MIDI_OUTPUTS` | Specify both counts from the app perspective, 0-16 each. Omit both for 4 inputs and 4 outputs. Two zeros disable USB MIDI and leave the console and vendor interfaces active. |
| `HEAP_STATS` | `ON` registers allocation counters for `mhx stats` before constructors run. Omit or set to `OFF` for zero instrumentation overhead. |
| `STORAGE_BYTES` | Reserved application flash, in multiples of 4096 bytes. Default 0. |
| `STORAGE_MODE` | `RAW` (default) or `RECORDS`. Records require a multiple of 8192 bytes. |
| `STORAGE_VERSION` | Positive 32-bit storage format number, default 1. Version 2 and later require a migration function or explicit clear on install. |
| `CLEAR_STORAGE_ON_INSTALL` | `ON` requests erasure and skips migration. Default `OFF`. |

Optional metadata fields are `AUTHOR`, `EMAIL`, `DESCRIPTION`, `LICENSE`,
`HOMEPAGE`, `SOURCE_URL` and `PATCHSTORAGE_URL`. Values must be nonblank,
without control characters. Together with field headers the metadata must
fit in 2048 bytes.

## App license and notices

The build embeds one set of Picolibc runtime notices in each `.mhapp` file.
Your app's license fields do not change the terms for SDK or third-party code.
To include your app license and notices for other libraries, add any of
these optional arguments inside `mhx_add_app(...)`.

```cmake
    LICENSE "MIT"
    LICENSE_FILE "LICENSE.txt"
    NOTICE_FILES "third party/filter.txt" "third party/oscillator.txt"
```

`LICENSE` is a short label (up to 128 UTF-8 bytes) in the app metadata.
`LICENSE_FILE` supplies the full text independently. `NOTICE_FILES` adds
one or more files in the order listed. Relative paths start in the source
directory where you call `mhx_add_app`. Prefix all-uppercase filenames with
`./` (for example `./NOTICE`) to distinguish them from CMake keywords.
Use nonempty UTF-8 text files without control characters other than
tabs and line breaks.
The license and combined extra notices each have a 4 MiB limit before
compression, including separators between notices.

Rebuild and inspect the local file offline. The full license and notices
stay compressed in the file, use no device flash or RAM and are absent
from backups.

```sh
mhx dev build
mhx app license build/release/synth.mhapp
mhx app notices build/release/synth.mhapp
```

`license` shows the full text if present, otherwise the short label.
`notices` shows the runtime notices followed by your additions. The runtime
also includes upstream license files under `licenses/app-runtime/`.

## C++ and application lifetime

Use `project(synth LANGUAGES C CXX)` for C++20.
The kit provides `<new>` and the C headers. Exceptions,
RTTI, thread-safe initialization guards and automatic destruction of static
objects are disabled. The runtime runs preinitializers and constructors before
`main` on normal launches. Migration runs separately, before initialization.
Local automatic objects still run their destructors when leaving scope.

* Ordinary and aligned `new` use the Picolibc heap. Placement new only
  constructs an object at the address you provide. Use `new (std::nothrow)`
  to handle an allocation failure locally. Ordinary new calls
  `mhx_allocation_failure(size_t)`, which reports the requested bytes to
  `mhx status` and exits immediately. An override must never return.
* The runtime allocation and deletion operators are weak. If using a custom
  heap, replace matching allocation and deletion forms together, including
  array, nothrow, sized and aligned forms used by your code. Heap counters
  measure calls to the wrapped C allocator. Custom heaps can bypass them.
* `mhx::run` calls `on_stop()` before attempting a bounded drain of the SDK
  queue. If you define `on_stop(mhx::MidiDispatcher &out)`, it takes
  precedence over the parameterless hook. Use `m_output.discard()` if you
  want to clear the SDK backlog before sending cleanup messages. In a
  custom loop, call `m_output.drain_on_stop()` on a graceful stop if desired.
* In long callbacks check `mhx::stop_requested()`. In C, poll
  `mhx_stop_requested()` or include `MHX_STOP_REQUESTED` in your wait mask,
  then return from `main` or call `exit`. Define `void mhx_on_exit(void)`
  from `<mhx-runtime/wait.h>` for explicit cleanup of global objects
  and active notes. This runs before the 32 available `atexit` callbacks,
  which run in reverse registration order.
* The OS preserves MIDI it has already accepted. To cancel that output, use
  `mhx_usb_midi_discard_tx` or `mhx_serial_midi_discard_tx`. Cleanup has
  50 ms from the request. Only new MIDI accepted by the OS renews the
  interval, up to one second total. Unsent SDK events are lost on exit.
  Faults, forced stops and `_exit` skip the handlers.

## APIs and examples

Start with [C++](../examples/cpp/) and `<mhx.hpp>`. Try
[`velocity-limit`](../examples/cpp/velocity-limit/main.cpp) for a typed
Note On handler, or [`cpp-midi-route`](../examples/cpp/midi-route/main.cpp)
to swap USB A and D when both are available as inputs and outputs. The
[example guide](../examples/README.md) links to the matching C implementations.

In the [examples directory](../examples/) of a writable SDK checkout,
`mhx dev configure` lists the targets. Select one with
`mhx dev build --target velocity-limit` or build them all with `mhx dev build`.
By default the examples use the SDK checkout containing them. A standalone
copy uses the selected development environment.

Read the app's USB port counts at compile time with `MHX_APP_USB_MIDI_INPUTS`
and `MHX_APP_USB_MIDI_OUTPUTS`. The serial equivalents are
`MHX_SERIAL_MIDI_INPUTS` and `MHX_SERIAL_MIDI_OUTPUTS` in
`<mhx-runtime/midi_ports.h>`. Use `mhx_get_device_info` from
`<mhx-runtime/diagnostics.h>` for all four active counts at runtime.
C++ provides `mhx::usb_inputs()` and
`mhx::usb_outputs()` for the active USB counts.

### C APIs and examples

The build targets Cortex-M4 Thumb with the soft-float ABI and Picolibc.
For C11, start with `int main(void)` and include the individual headers
below. The SDK provides `<mhx/...>` for MIDI event processing. The runtime
provides `<mhx-runtime/...>` for direct access to device services.
C++ users can include these headers alongside `<mhx.hpp>` when needed.

| Task | API and example |
|---|---|
| Print diagnostics | `<mhx-runtime/log.h>` supports levels and compile-time filtering. Try [logging](../examples/c/logging/main.c). |
| Wait for input | `<mhx-runtime/wait.h>` combines read interests and deadlines. Drain the ready inputs before sleeping. See [event-loop](../examples/c/event-loop/main.c). |
| Forward raw MIDI | `<mhx-runtime/usb_midi.h>` works with USB packets and `<mhx-runtime/serial_midi.h>` with serial bytes. See [midi-route](../examples/c/midi-route/main.c) and [serial-midi-thru](../examples/c/serial-midi-thru/main.c). |
| Read and route complete messages | [midi_reader.h](../c/include/mhx/midi_reader.h) and [midi_output.h](../c/include/mhx/midi_output.h) share one event type. See [event-loop](../examples/c/event-loop/main.c). |
| Schedule output | `<mhx-runtime/time.h>` uses wrapping 32-bit microsecond timestamps. See [scheduled-output](../examples/c/scheduled-output/main.c). |
| Inspect serial queues | `<mhx-runtime/serial_midi.h>` reports pending bytes and transmit space by jack letter. All four ports run at 31,250 baud. |
| Save settings | `<mhx-runtime/storage.h>` manages records. The two versions of [preset](../examples/c/preset/main.c) share one identity to demonstrate migration with `<mhx-runtime/migration.h>`. |

### MIDI events

Every C++ event occupies four bytes. Construct the message you want and
pass it directly to the output queue. For example, inside a `mhx::MidiApp`
you can send a Control Change with
`m_output.send(mhx::ControlChangeEvent(mhx::SerialA, mhx::Channel1, 74, 100))`.

Default construction creates an invalid event, so you can reserve space
for messages in an array and fill the slots later. For example, these two
assignments prepare a press and a release to send at different times.

```cpp
mhx::MidiEvent notes[2];
notes[0] = mhx::NoteOnEvent(mhx::SerialA, mhx::Channel1, mhx::MiddleC, 100);
notes[1] = mhx::NoteOffEvent(mhx::SerialA, 0, 60);
```

Channels and notes also accept integers. `Channel1` is 0 and `MiddleC`
is `C4` (60). C++ constructors and numeric field setters take signed
`int` values and clamp out-of-range values to the nearest limit.
The setters return `void`. For example, `event.set_note(event.note() - 12)`
moves note 7 down to 0.

| Field | Inclusive range |
|---|---|
| Channel | 0–15 |
| Note On velocity | 1–127 |
| Pitch bend and song position | 0–16383 |
| Other seven-bit fields, including note number and release velocity | 0–127 |

Constructing a `NoteOnEvent` with velocity zero or calling `set_velocity(0)`
on a press gives velocity 1. Use `NoteOffEvent` for a release. To encode
a release as a Note On with velocity zero, use
`mhx::NoteOffEvent::zero_velocity_note_on(port, channel, note)`.
Incoming messages with that encoding remain releases. Setting a nonzero
release velocity changes the status from `0x9n` to `0x8n` and preserves
the channel.

Ports and SysEx fragments still require valid input. An invalid port or
malformed SysEx fragment produces an invalid event. `set_port()` returns
`false` and invalidates the event if the port is out of range.

To apply your own limits, use `mhx::clamp(value, low, high)` from
[`<mhx/algorithm.hpp>`](../cpp/include/mhx/algorithm.hpp) or `<mhx.hpp>`.
The `constexpr` template includes both endpoints and requires `low <= high`.
For example, `mhx::clamp(transpose, -12, 12)` limits an integer transpose
amount to one octave in either direction. Specify `mhx::clamp<int>(event.velocity(), 20, 100)`
to combine a byte-sized getter with integer bounds.

Each type inherits its parent's accessors. Use `port()` and `set_port()`
on any event to read its source and select a destination. A `ChannelEvent`
adds `channel()` and `set_channel()`. A `KeyEvent` adds `note()` and
`set_note()`, and a `NoteEvent` adds `velocity()` and `set_velocity()`.
See [midi_event.hpp](../cpp/include/mhx/midi_event.hpp) for message-specific
fields such as `controller()` and `set_value()`.

For a generic `MidiEvent`, use `event.is<mhx::RealtimeEvent>()` to test
membership in a group or `event.is<mhx::ClockEvent>()` to test one message
type. The reserved bytes `0xF9` and `0xFD` match `RealtimeEvent` even though
`type()` returns `MidiType::Unknown`. Invalid events never match.

Use `try_as()` to get a typed copy. If the event does not match,
`try_as()` returns `false` and leaves the destination unchanged.

```cpp
mhx::ControlChangeEvent cc;
if (event.try_as(cc) && cc.controller() == 74)
{
	cc.set_value(cc.value() / 2);
	m_output.send(cc);
}
```

#### C messages and decoders

Use [midi_event.h](../c/include/mhx/midi_event.h) to build or inspect a
four-byte `mhx_midi_event_t`. It holds one complete message or a SysEx
fragment of up to three bytes. Use `mhx_midi_port()` and `mhx_midi_set_port()`
to read and change the logical port. Channel numbers run from 0 to 15.
`mhx_midi_classify()` reports a zero-velocity Note On as Note Off while
preserving the received bytes. C builders reject out-of-range fields.
Use `mhx_midi_valid()` to check the result.

For port IDs, counts and masks, include `<mhx-runtime/midi_ports.h>`.
For serial input records, USB packets and scheduling constants, include
`<mhx-runtime/midi_types.h>`. To query available output space, include
`<mhx-runtime/midi.h>` and call `mhx_midi_get_tx_space()`.

For an existing buffer of bytes or packets, use
[midi_codec.h](../c/include/mhx/midi_codec.h). Zero-initialize each decoder
once and retain it across calls. `mhx_serial_midi_decode()` consumes a tagged
serial byte and completes at most one event. `mhx_usb_midi_decode()` consumes
a USB packet and can complete up to three events. `mhx_usb_midi_encode()`
converts a USB-addressed event back to a packet.

For live inputs, use the buffered readers in
[midi_reader.h](../c/include/mhx/midi_reader.h). Keep one zero-initialized
reader per transport. Check `mhx_serial_midi_reader_pending()` and
`mhx_usb_midi_reader_pending()` before sleeping. A reader can still have
prefetched input after a call that returned zero. To detect input loss,
check the gap mask returned by the `_ex` variants on every nonnegative result.
Reset any app state that depends on uninterrupted input from those ports.

Pass a `mhx_midi_timing_t` to obtain the first and last byte timestamps for
each message or SysEx fragment. A running-status message starts at its first
data byte. A real-time byte can complete a separate event in the middle of
another message. For an in-memory example covering both cases, see
[midi-self-test](../examples/c/midi-self-test/main.c). It reports
`midi-self-test PASS` or the failing line number and waits for `mhx stop`.

### Serial running status

Each serial output starts with all flags off. Replace its settings with
`mhx_serial_midi_tx_set_flags` and read them with `mhx_serial_midi_tx_get_flags`.
Both functions are declared in `<mhx-runtime/serial_midi.h>`.

```c
uint32_t flags = MHX_SERIAL_MIDI_TX_RUNNING_STATUS |
                 MHX_SERIAL_MIDI_TX_REALTIME_PRIORITY;
int result = mhx_serial_midi_tx_set_flags(MHX_SERIAL_MIDI_PORT_A, flags);
```

| Flag | Effect |
|---|---|
| `MHX_SERIAL_MIDI_TX_RUNNING_STATUS` | Omit repeated channel status bytes at message boundaries in actual transmission order. |
| `MHX_SERIAL_MIDI_TX_NOTE_OFF_AS_ZERO` | Convert Note Off to Note On with zero velocity before compression. This loses release velocity. |
| `MHX_SERIAL_MIDI_TX_REALTIME_PRIORITY` | Give real-time events (0xF8–0xFF) priority when due. Explicit protection takes precedence. |
| `MHX_SERIAL_MIDI_TX_ACTIVE_SENSING` | Send 0xFE on enable and after each 150 ms of output inactivity. No return connection is needed. |

The first three settings apply when the OS accepts an immediate or scheduled
event. Changing them preserves queued events. Raw writes keep their bytes
and affect both running status and the idle timer. USB is independent.
Keep the full event on `-EAGAIN` and retry when output space is available.

Active Sensing continues during waits and debugger pauses. Disabling it or
stopping the app can cause a receiving instrument to silence its notes after
a timeout. The setter returns `-EAGAIN` if the initial byte cannot fit or
`-EINVAL` for unknown flags. Both errors preserve the previous settings.

The [running-status example](../examples/c/running-status/main.c) sends six
Control Changes on channel 1, controller 16, and two MIDI Clock bytes on
serial output A. Disconnect equipment that should not receive these
messages. Run `mhx dev run --target running-status` from `examples/`.
After `running-status READY`, press the button or send a lowercase `r`
on the console. An isolated output runs the demo automatically.
Each launch sends one sequence, reports `running-status SENT` after
the port drains, and waits for `mhx stop`.

The expected wire bytes in hexadecimal are

```text
B0 10 01 10 02 F8 10 03 10 04 F8 10 05 10 06
```

### Time units

In C++, a [`Timestamp`](../cpp/include/mhx/time.hpp) is a point on the clock.
A `TimeDelta` is a signed interval, such as `-5_ms`. Both occupy four bytes.
Include `<mhx.hpp>` or `<mhx/time.hpp>`. The time suffixes are available with
`using namespace mhx;`. To import only the suffixes, use `using namespace mhx::literals;`.

```cpp
using namespace mhx;

const Timestamp beat = time::now() + 20_ms;
const TimeDelta offset = -250_us;
const auto deadline = beat + offset;

MidiWait wait;
if (wait.wait_until(deadline) == WaitResult::Ready)
{
	const auto remaining = deadline - time::loop();
	if (remaining < 0_us)
		log::info("Late by %ld us", static_cast<long>((-remaining).us()));
}
```

`mhx::time::now()` reads the live clock. `mhx::time::loop()` returns the
snapshot from the most recent successful wait or poll. Test
`deadline.reached()` against the live clock or `deadline.reached(now)`
against a saved timestamp. Differences and deadline checks work across
wraparound for points at most `INT32_MAX` microseconds apart (about 35 min 47 s).

Use `_us`, `_ms`, `_s` and `_min` for microseconds, milliseconds, seconds and
minutes. Literal magnitudes above `INT32_MAX` microseconds fail at compile
time. Interval arithmetic clamps to the signed 32-bit range. Division by a
nonzero integer and conversions to whole milliseconds or seconds truncate
toward zero. For example, `1_s / 24` gives `41666_us`.

Use `mhx::Timestamp{edge.m_time_us}` or `mhx::TimeDelta{offset_us}` to
wrap raw microsecond counts. Call `.us()` to get the count back.
The `mhx::time` functions `now_us()`, `loop_us()`, `ms()` and `seconds()`
return unsigned microseconds.

Use `MHX_MS(5)` for 5 milliseconds and `MHX_SEC(1)` for one second.
These macros in `<mhx-runtime/time.h>` convert durations to
`uint32_t` microseconds. The result must fit in 32 bits. Integer constants
work in C and C++ initializers.

For an absolute deadline, add the duration to the current time, as in
`uint32_t deadline_at_us = mhx_time_now_us() + MHX_SEC(1);`.
Pass the duration alone to a timeout setting.

### Keeping USB MIDI input moving

All USB MIDI inputs share a 32-packet queue. **Every app starts with
indefinite backpressure.** When the next transfer cannot fit, the host
waits until the app makes room. This preserves incoming packets when a
MIDI bridge forwards a large SysEx to a slower serial output. A reader
that stops draining the queue can stall host writes on every input cable,
including while paused in a debugger. USB output, serial MIDI and the
console remain independent.

If your app can tolerate input loss, choose a timeout in microseconds.
For example, Hello sets a 5 ms limit because it never reads MIDI.
In C++, call `mhx::set_all_usb_inputs_backpressure_us(mhx::time::ms(5))`.
In C, include `<mhx-runtime/usb_midi.h>` and `<mhx-runtime/time.h>`.

```c
if (MHX_APP_USB_MIDI_INPUTS &&
    mhx_usb_midi_set_all_inputs_backpressure_us(MHX_MS(5)))
    return 1;
```

| Timeout | Behavior when a transfer cannot fit |
|---|---|
| `MHX_USB_MIDI_BACKPRESSURE_INDEFINITE` (`UINT32_MAX`) | Wait for space. This is the launch default. |
| `MHX_USB_MIDI_BACKPRESSURE_IMMEDIATE` (`0`) | Drop excess incoming packets immediately. |
| `1` through `UINT32_MAX - 1` | Allow that many microseconds for the reader to catch up. The OS checks expiry every millisecond. |

After expiry the OS keeps queued packets and drops only excess incoming
packets until there is room for a full 16-packet transfer. You can change
the timeout at runtime without flushing the queue. To read it back, pass
the address of a `uint32_t` to `mhx_usb_midi_get_all_inputs_backpressure_us`.
Both calls return zero on success and -1 on error.

Check `gap_ports` from `mhx_usb_midi_read_ex`, `mhx_usb_midi_read_wait_ex`
or `mhx_usb_midi_read_event_ex` before processing the result, including
when it is zero. Bit `1u << (MHX_USB_MIDI_PORT_A + cable)` marks a
discontinuity. Discard partial messages and recover any affected sounding
notes. Run `mhx stats` to see overflow counts by input.
