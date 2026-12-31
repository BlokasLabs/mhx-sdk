# MHX SDK code style

Use the SDK's `.editorconfig` and `.clang-format` for C and C++ headers,
implementations, starter templates and examples. Use clang-format 23.1.0 from
the `bin` directory of `mhx-llvm` or Arm Toolchain for Embedded 23.1.0.

## Conventions

- Indent with tabs displayed at four columns. Use one additional tab for
  continuations and spaces for alignment. Aim for 100 columns.
- Align `public:`, `protected:` and `private:` with the opening class brace.
  Indent members by one full tab.
- Keep short lists inline. When an initializer, parameter list or argument
  list wraps, keep the opening delimiter on the first line. Put each item
  on its own line and line up the closing delimiter with the opening line.
- Align enum `=` signs across comments, stopping at blank lines. Align the names of consecutive
  variables, including struct fields, class members and local variables.
  Use spaces for this padding. A blank line starts a new group. Leave ordinary
  assignments and function declarations unaligned.
- Put opening braces on their own lines for functions, control blocks and types.
  Write `extern "C" {` on one line and keep its declarations flush left.
- Leave one blank line after a namespace's opening brace and one before its
  closing brace. Include these lines between nested namespaces as well.
  clang-format preserves them there but may need you to insert them.
- Close each C linkage block with `} // extern "C"`. Leave one blank line before
  the final `#endif` and label it with the include guard, e.g. `#endif // MHX_LED_H`.
- Give each condition and loop body its own line. Preserve existing choices
  about braces around single statements.
- Prefix C++ data members with `m_`, static variables with `s_` and other globals
  with `g_`. Use `UPPERCASE_UNDERSCORE` for named constants, including static
  constants. Keep runtime locals and C struct fields in `snake_case`.
- In C++, use `namespace mhx`, `PascalCase` for types, concepts and enum
  values, and `snake_case` for functions and variables. Keep implementation
  helpers in `mhx::detail` or private source files. Keep `<mhx.hpp>` focused
  on common application features.
- Make each public `.hpp` independently includable. Include C SDK headers
  only in implementation files or private headers. Keep runtime calls in
  the implementation too. If a public declaration needs a shared type or
  constant, prefer a small definition header from `<mhx-runtime/...>`.
- In C, use `mhx_snake_case` for public functions, `mhx_name_t` for public
  typedefs and `MHX_UPPER_CASE` for public constants. Keep pointer stars by
  the name.
- Preserve include order, license notices and intentional comment layout.

```c
mhx_midi_event_t mhx_midi_note_on(
	unsigned port,
	unsigned channel,
	unsigned note,
	unsigned velocity
);
```

```c
mhx_button_edge_t edge = {0};
if (mhx_button_read_edge(&edge) > 0)
{
	if (edge.pressed)
		mhx_log_info("Button pressed");
}
```

## Format and check

With the toolchain's `bin` on PATH, run these commands from the SDK root
to format a file and check it without writing further changes.

```sh
clang-format --style=file -i cpp/include/mhx/app.hpp
clang-format --style=file --dry-run --Werror cpp/include/mhx/app.hpp
```

To check the SDK sources, headers, templates and examples in a POSIX shell, run

```sh
clang-format --style=file --dry-run --Werror \
    cpp/include/mhx.hpp cpp/include/mhx/*.hpp cpp/src/*.hpp cpp/src/*.cpp \
    c/include/mhx/*.h c/src/*.h c/src/*.c templates/cpp/*/main.cpp templates/c/*/main.c \
    examples/cpp/*/main.cpp examples/c/*/main.c
```

## API documentation

Use `///` above each public and internal API declaration. Start with a summary that
makes sense in an editor hover. Give related functions separate comments.
Use Markdown backticks for identifiers, literal values and error codes.
Add Doxygen tags when they explain a contract that the signature leaves open.

```c
/// Read the next debounced edge through the last successful wait or poll.
///
/// @param[out] edge Receives the edge when one is available.
/// @return `1` for an edge, `0` at the iteration boundary, or `-1` on error.
int mhx_button_read_edge(mhx_button_edge_t *edge);
```

Document units, blocking behavior, buffer sizes and error handling where
relevant. Use `@see` for related operations and `///<` for short field or enum
descriptions. Put longer walkthroughs in the developer guides.

For a helper defined only in a source file, add `///` above its definition when
callers need to know about ownership, timing, state transitions or failure
recovery. For functions declared in a header, keep the documentation there.
Use ordinary `//` or `/* ... */` comments for local implementation details.
