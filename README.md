# Hearts 3.1

A complete implementation of the card game **Hearts**, in the visual style of the
game that shipped with **Windows 3.1** — built with **C++20** and **Qt 6 Widgets**.

The rules engine and the computer players are pure, dependency-free C++20. The
table, cards and icon are drawn **programmatically** (no bitmap art assets), with
nearest-neighbour scaling to keep the crisp, pixelly look of the original.

![Hearts 3.1](packaging/hearts31.png)

## Features

- **Full Hearts rules**: pass three cards before play, follow suit, hearts are
  "locked" until broken, queen of spades = 13, each heart = 1, and *shooting the
  moon* (take all 26 points) scores 0 for you and 26 for everyone else.
- **Three computer opponents** with a point-avoiding strategy. The AI only ever
  sees its own hand plus public information (cards already played, whether hearts
  are broken, the trick number).
- **English and Swedish** UI, switchable at runtime without resetting the match.
- **Zoom** (1×, 1.5×, 2×, 2.5×, 3×) and **four card-back styles**, both persisted
  between runs.
- **Match statistics** (matches played, wins per seat) stored in `QSettings`.
- **Programmatic artwork**: every card face, the four card backs and the app icon
  are generated in code.

## Project layout

```
src/core/    Pure C++20 engine — no Qt. card.h, game.{h,cpp}, ai.{h,cpp}
src/ui/      Qt 6 Widgets application: cardpainter, gameboard, mainwindow, main
src/tools/   Build-time helpers (icongen renders the app icon)
tests/       Qt Test suite for the engine
packaging/   .desktop file (the icon is generated into the build tree)
```

The engine (`src/core`) is deliberately isolated from Qt so it can be unit-tested
and reasoned about on its own.

## Building

Requirements: a C++20 compiler, **CMake ≥ 3.16**, **Ninja** (or any generator),
and **Qt 6** (Core, Gui, Widgets). For the test suite you also need Qt Test; for
the Swedish catalog, the `lupdate`/`lrelease` tools (Qt Linguist).

```sh
cmake -G Ninja -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The executable is `build/src/ui/hearts31`.

### Build options

| Option                | Default | Description                                    |
|-----------------------|---------|------------------------------------------------|
| `HEARTS_UI`           | `ON`    | Build the Qt Widgets application               |
| `HEARTS_BUILD_TESTS`  | `ON`    | Build the engine test suite                    |
| `HEARTS_SANITIZERS`   | `OFF`   | Enable AddressSanitizer + UndefinedBehaviorSanitizer |

For example, a headless engine-only build with sanitizers:

```sh
cmake -G Ninja -B build-asan -DHEARTS_UI=OFF -DHEARTS_BUILD_TESTS=ON \
      -DHEARTS_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-asan
ctest --test-dir build-asan --output-on-failure
```

## Running the tests

```sh
cmake -G Ninja -B build -DHEARTS_UI=ON -DHEARTS_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

The suite covers deck integrity, dealing, the pass cycle, the two-of-clubs lead,
legal-move invariants across many full hands, trick winners, scoring, hand-point
totals, match end conditions, AI self-play, and reproducibility.

## Translations

The source language is English. The Swedish catalog lives in
`src/ui/translations/hearts_sv.ts`. CMake runs `lupdate`/`lrelease` automatically
and embeds the compiled catalog under `:/i18n/`. To add or update a language,
drop a `hearts_<lang>.ts` next to it and wire it into `qt_add_translations` in
`src/ui/CMakeLists.txt`.

## Installing

```sh
cmake --install build --prefix /usr/local
```

This installs the binary, the `.desktop` entry, the generated icon
(`hicolor/512x512/apps/hearts31.png`) and this README.

## Rules notes

- The match ends when a deal pushes a player's total to **100 or more**. The
  **lowest** total wins. **Ties for the lowest total share the win.**
  *(Microsoft Hearts breaks such ties differently; this implementation keeps them
  shared.)*
- The pass direction rotates each deal: left → right → across → none.

## Credits

Card faces, card backs and the icon are original programmatic artwork. Hearts is
a classic trick-taking game; this is an independent homage to its Windows 3.1
edition.