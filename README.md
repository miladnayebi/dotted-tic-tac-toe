# Dotted Tic Tac Toe

Tic tac toe in dot-matrix style: black round screen, a 5x6 dot-matrix font
based on the ESP-Mosaico boot splash, a fine-line grid, white
dotted X and orange dotted O. The confirmed design is
[`docs/design/dotted-tic-tac-toe-mockup.png`](docs/design/dotted-tic-tac-toe-mockup.png); simulator
frames are in [`docs/design/dotted-tic-tac-toe-sim.png`](docs/design/dotted-tic-tac-toe-sim.png).

**Platform:** a game for **ESP-Mosaico**, a round-screen device built on Espressif's
**ESP32-S31** chip, played on its touch screen.

**Build:** this project builds only inside the
[ESP-Mosaico Vibe workspace](https://github.com/esp-mosaico/esp-mosaico-vibe).
Clone it into the workspace's `projects/` folder as `dotted_tic_tac_toe`:

```sh
git clone https://github.com/miladnayebi/dotted-tic-tac-toe.git projects/dotted_tic_tac_toe
```

The commands below then run from the workspace root.

- The start screen chooses **1 player** (you are X, the device plays O) or
  **2 players** (X and O share the screen).
- Tap a cell to play; a mark draws in dot by dot. Who starts alternates each round.
- When a round ends, the winning three stay bright and the rest turn grey. Tap to
  play the next round; the score is kept until you leave.
- Hold the screen for 1 second during a game to return to the menu; a ring of
  orange dots fills while you hold.
- The device opponent always takes a win or blocks one, but now and then plays a
  random cell and can be beaten with a fork.

Replays in `tests/` cover a two player win, hold to menu and a one player round:

```sh
python mosaico.py game sim --project projects/dotted_tic_tac_toe --headless --frames 200 \
    --scenario projects/dotted_tic_tac_toe/tests/two_player_x_wins.json
```

From the workspace root:

```sh
python mosaico.py game sim --project projects/dotted_tic_tac_toe
python mosaico.py game sim --project projects/dotted_tic_tac_toe --headless --frames 120
python mosaico.py game build --project projects/dotted_tic_tac_toe
python mosaico.py iris system-update --project projects/dotted_tic_tac_toe
```

Run `python mosaico.py recover` before first installation on a blank or unverified
device. New applications, changed layouts or external resources use
`iris system-update`. The immutable Vibe Mode partitions and OTA routing are
already configured; the engine starts Iris and accepts the image after its first
frame. USB High-Speed remains owned by Iris. Physical input/display behavior
still requires device validation after Host checks.

To add an Iris UART link, run from the generated project directory with ESP-IDF
activated:

```sh
idf.py -B build-uart -D SDKCONFIG_DEFAULTS=sdkconfig.uart.defaults build
```

For USB Serial/JTAG, replace `uart` with `usj` in the build directory and overlay
filename. The game CMake helper loads its base defaults before the selected
overlay. These optional overlays retain the default transports. UART uses the
UART0 console pins at 115200 baud. Separate build directories keep each generated
`sdkconfig` independent; changing defaults does not override an existing config.

- `components/app_game`: pure C state and gameplay rules, no graphics dependency:
  menu, rounds, scores, taps and holds (`app_game.c`), win checks and the device
  opponent (`app_game_ai.c`). The shared screen layout lives in `app_game.h` so
  hit tests and drawing agree.
- `components/app_game_runtime`: Engine input/lifecycle adapter and JSON
  (`app_game_runtime.c`), the scene (`game_view.c`) and the dot font
  (`dot_draw.c`, 5x6 glyphs based on the ESP-Mosaico boot splash).
- `components/app_game_runtime/private/game_config.h`: identity, pixel dimensions
  and tick frequency; never included by another component.
- `main/game_entry.c`: selects the adapter for the unchanged Engine module ABI.
- `game.sim.json`: explicit list of the same sources used by the Host module.

Dependencies flow `main -> app_game_runtime -> app_game`, with the Engine as a
platform dependency of the runtime. The model never depends on its caller or on
rendering. Public headers live under each component's `include/`; internal state
and configuration stay private. Component READMEs document contracts and usage.

Keep new application components cohesive and prefixed `app_`; keep dependencies
acyclic and entry points limited to composition/startup. Exchange handles and
value snapshots, never extern business globals or private structures. Keep public
API comments within three lines; put detailed contracts in the component README
and document units/ranges beside fields. Add an
abstraction only when a concrete independent responsibility requires it.
Third-party code retains upstream names. Pins and workspace overrides live in
`main/idf_component.yml` and the root CMake configuration. Apply local patches in
a dedicated dependency checkout selected by `override_path`; never edit
`managed_components/` in place. The prefix hook checks naming;
code review and behavior tests establish architectural and API correctness.

Git, editor and hook entry files stay at the root; format rules, project policy
and hook setup instructions live in `tools/quality/`.

Host state exposes `phase`, `tick`, `pointer_x`, `pointer_y`, `pointer_down` and
`state_hash` for automation. Touch/pointer input records coordinates without
drawing a cursor. Pause/resume/reset are wired for Host controls and replay;
there are no gameplay keyboard bindings yet. Add each new input behavior to the
shared model and map it from the device and Host adapters.

Host needs a C compiler and Pillow, and uses the same C renderer as firmware.
Firmware needs the pinned workspace ESP-IDF and initialized BSP and utils.
The CLI downloads the pinned Engine tools and Registry runtime on demand, and
prepares missing Board Manager code before compiling; no manual `idf.py bmgr`
step is needed. Existing product Board configurations are checked and preserved.
Before using any other Raylib API, check the engine's supported public headers.
