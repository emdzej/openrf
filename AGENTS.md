# AGENTS.md

Guidance for coding agents working in this repository. Humans: see
[README.md](README.md) and [openrf.emdzej.pl](https://openrf.emdzej.pl).

## What this is

OpenRF is a faithful, from-scratch reimplementation of **Return Fire** (Silent Software,
Windows 95 edition, 1996) in C11: a portable core plus a gasm platform backend. It is not an emulator or a wrapper: every subsystem is
ported function by function from the original executable (`RFIRE.BIN` on the CD — the real
game; `RFIRE.EXE` only picks a language DLL), in the same 16.16 fixed-point maths. The game ships as `openrf.wasm`, a guest for the
[gasm](https://github.com/emdzej/gasm) WebAssembly game runtime; gasm's runners and the bundle launchers
make it native on macOS, Linux and Windows, and the browser player runs it on the web. There is no other
game build: the native CMake build is the headless tests and tools.

**State:** the whole original game (1P and 2P) is ported. Releases: `openrf-<version>.wasm`, gasm bundles
for macOS, Linux (x86_64, arm64) and Windows, and the browser player at https://openrf.emdzej.pl/play/
(the native SDL macOS app was dropped after 0.3.0). Work lands on `main` (short-lived branches are fine; CI runs on `main` and PRs).

The Windows game is itself a port of the 3DO original: the renderer is a software emulation of
the 3DO cel engine drawing into an 8-bit DirectDraw surface. OpenRF keeps that structure.

**Fidelity is the product.** Reproduce the original's behaviour, including its quirks and bugs
(e.g. the lobbed tank shell that never lands, per-event sound frequencies that are never used,
the drone's pitch limit that never applies). If you find something that looks wrong, check the
disassembly; if the original does it, keep it and add a comment. Only fix deviations *of the
port* from the original.

## Hard rules

1. **Never commit original data or anything derived from it.** `cd/` (the extracted CD),
   `rfire_game.exe`, `re/` (decompilation dumps) and `out/` (decoded assets) are git-ignored —
   keep it that way. No `.bin/.iso/.cue`, no extracted sprites, sounds or movies.
2. **No data copied from the executable in the source tree.** Tables the game needs from
   `RFIRE.BIN` (3D models, vehicle descriptors, BNO table, explosion scripts, sound events, HUD
   and select-screen tables, strings) are **loaded at runtime** by `src/exe.c`, which checks the
   file (European build: 431,616 bytes, CRC-32 `64c49a1b`; US build: 432,128 bytes, CRC-32
   `5a8db5ad`, mapped into the European VA space by `src/exe_us_data.h`, addresses only).
   Generators in `tools/gen_*.py` emit only addresses,
   counts, types and loader code. Small algorithmic constants and instruction operands are fine;
   tables, geometry and strings are not.
3. **Cite the original.** Every ported function names its source: `/* Camera_Update 0x403a40 */`.
   Keep names consistent with the Ghidra project (rename there as you learn).
4. **Don't paste decompiler output** into source or docs. Write the port and the docs in your own
   words; describe layouts, formulas and addresses.
5. **Explain the game, not only port it.** Keep the reverse-engineering notes (`docs/architecture.md`,
   `game.md`, `render.md`) and the format pages (`car.md`, `rfm.md`, `stm.md`) accurate as each subsystem is
   ported or corrected. Keep `docs/guide/theory.md`, the theory of operation, up to date: how the game was
   designed and how it works, in prose, for someone who wants to build such a game. No decompiler text, no
   game data, no addresses in the main text.

## Layout

| Path | What |
|---|---|
| `src/` | Portable core: app state machine (`app.c`), platform contract (`platform.h`, `keys.h`), file layer + ISO 9660 reader (`vfs.c`), audio mixer (`audio.c`), asset loaders, `exe.c` (runtime PE tables), movies (`movie.c`, own Cinepak decoder `cinepak.c`), music director, sound mixer (`sfx.c`), input mapping (`input.c`), HUD, bunker select UI, levels (`play.c`, `play_rules.c`, `endgame.c`), high scores. Backend: `platform_gasm.c` (gasm guest: exports, imports, params). Host pieces for the tests: `vfs_host.c` (POSIX dirs / image files), `storage_file.c` |
| `src/render/` | Cel rasteriser (`cel.c`, `ccb.c`), camera + world renderer (`view.c`), models (`models_data.c`, generated loader) |
| `src/game/` | Simulation: objects, collision, shapes, vehicles, weapons, effects, AI (turret/drone/sub), rules (man/gate/flag/mine), fixed-point maths |
| `tests/` | Headless tests that run the real engine code against the original data |
| `tools/` | Python: format decoders (`car.py`, `rfm.py`, `stm.py`, `models.py`), reference renderer (`view.py`), `render_cmp.py`, table-descriptor generators, `rfexe.py` (PE reader), `screenshots.sh` (gasm-run headless), `ghidra/` scripts; gasm packaging (`fetch-gasm-sdk.sh`, `fetch-gasm-runner.sh`, `package-gasm.sh`, `smoke-gasm-bundle.sh`, launchers in `gasm-bundle/`), app icon (`icon.py`, `make-icns.sh`) |
| `docs/` | VitePress site → openrf.emdzej.pl. User guide (with the theory of operation, `guide/theory.md`), how-tos, and the reverse-engineering notes (`architecture.md`, `render.md`, `game.md`, `car.md`, `rfm.md`, `stm.md`). `CONTEXT.md` is an agent briefing, excluded from the site |
| `docs/public/play/` | Browser player (static app, served as-is at `/play/`): `play.js` (UI, loop, input, audio), `cd.js` (pick/check the CD, OPFS import), `vendor/` (gasm host + csfs, MIT; generated by `docs/scripts/vendor-web.sh` from the pinned npm packages, git-ignored). `openrf.wasm` is copied in by `docs/scripts/copy-wasm.sh` (git-ignored) |
| `design/` | Design notes, e.g. `gasm-host-requirements.md` (the host features OpenRF asked of gasm; implemented in gasm 0.3.0) |
| `.github/workflows/` | `ci.yml` (native tests on macOS + Linux, `openrf.wasm`, package + smoke the gasm bundles; pushes to `main`, PRs), `release.yml` (`openrf-<version>.wasm`, the four gasm bundles on tag), `pages.yml` (docs) |

## Game data

Everything at runtime comes from the user's CD. For development, extract it to `./cd`
(see `docs/howto/extract-cd.md`) — it must contain `ART/`, `SOUND/`, `TITLE/`, `WORLDS/` and
`RFIRE.BIN`. The game also runs straight from a disc image, raw `.bin` or `.iso` (gasm asset `cd`; a `.cue`
can't be followed). The user's image lives outside the repo, in
`~/Downloads/Return Fire (Europe) (En,Fr,De,Es,It)/` as `.cue` + `.bin`, MODE1/2352; export
`OPENRF_IMAGE=<path to the .bin>` for the commands below. Tests read `./cd` or `OPENRF_DATA=<dir|image>`.

**All data access goes through `src/vfs.h`** (`vfs_read_all`, `vfs_open` + `vfs_read_at` for
streaming, `vfs_exists`, `vfs_list`): no `fopen`/`opendir` in the core. Names are disc-relative and
case-insensitive (the disc is upper case, the game's code mixed case). Backends: a host directory or an
ISO 9660 image over a `VfsSource` ("read bytes at offset"; `vfs_host.c` backs it with a file, the gasm
build with `asset_read_at`). Keep `vfs_read_at` positional and stateless (safe from an audio thread, should a
threaded backend come back).

## Build and test

Native build = the tests and `render_test` (no platform library; macOS or Linux):

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j

for t in sim_test combat_test sfx_test ai_test rules_test twoplayer_test; do ./build/$t > /dev/null || echo "$t FAILED"; done
python3 tools/render_cmp.py        # C renderer vs tools/view.py: must be 0 mismatches in all scenes
```

The game = the gasm module (`build-gasm/openrf.wasm`; `tools/fetch-gasm-sdk.sh` puts wasi-sdk and gasm's C SDK in `.deps/`, or
use a gasm checkout: `$GASM/sdk/c/cmake/gasm-toolchain.cmake`, `-DWASI_SDK_PREFIX=$GASM/tools/wasi-sdk`):

```sh
tools/fetch-gasm-sdk.sh
cmake -S . -B build-gasm -DOPENRF_PLATFORM=gasm -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=.deps/gasm-c-sdk/cmake/gasm-toolchain.cmake -DWASI_SDK_PREFIX="$PWD/.deps/wasi-sdk"
cmake --build build-gasm -j
```

**Before claiming a change works:**
- All test binaries exit 0 and `render_cmp.py` reports 0 mismatches.
- For refactors, capture test output (and `out/sfx/test.wav`) before and after: it must be
  byte-identical, and so must the gasm hashes (gasm backend, below). Behaviour changes need a reason
  tied to the original.
- For anything visible, run the game headless and look at a frame (below).

## Portable core and platform contract

Only the backend (`platform_gasm.c`) and the tests' host pieces (`vfs_host.c`, `storage_file.c`) may use
platform APIs; CMake builds the rest as `openrf_core` with no platform headers. `src/platform.h` is the
contract a backend implements (video, input incl. `plat_pad` with gasm button bits, `plat_ticks_ms`, audio
lock, storage `plat_storage_*`, `plat_error`). Docs: `docs/internals/portable-core.md`.

- **App loop** (`app.h`): `app_init`, `app_frame` (poll, step, repeat until a step presents), `app_exit`.
  Intro, title, levels, end sequence, viewer are states; each step is one iteration of the old
  blocking loop and returns `STEP_FRAME` (presented), `STEP_AGAIN` (state changed, nothing presented)
  or `STEP_DONE`. Never add a blocking loop or call `plat_poll` yourself: add a state or sub-state.
  Keep the number/order of presents and `plat_ticks_ms` reads when you touch a step, or the gasm hashes
  and screenshots change.
- **Audio** (`audio.h`): one mixer, `audio_render(float *, frames)` at 44100 Hz stereo: music streamed
  via `vfs_read_at` (range / loop / seamless / volume for `music.c`), movie PCM (22050 Hz, linearly
  resampled), and `sfx_render` (unchanged; `sfx_test` output must stay byte-identical). gasm renders it on
  the frame; the `audio_lock()` contract stays for threaded hosts.
- **Input** (`input.c`): keyboard binds plus pads (pad 0 = player 1, pad 1 = player 2); front-end
  actions via `input_ui(UI_PLAY1 | UI_PLAY2 | UI_BACK | UI_SWAP)`. Key codes are `keys.h` (USB HID
  usages). Mapping documented in `docs/guide/controls.md`.
- **Storage**: high scores use `plat_storage_get/set("RFire_HS")`: `gasm:storage` on gasm; for the tests
  `storage_file.c` keeps the file in `~/Library/Application Support/Return Fire/` (`OPENRF_HS` overrides).

## Running the game unattended

gasm-run headless: deterministic, no window, no sound (frame N is at game time `16*(N-1)` ms; a frame for
"time T ms" is `N = ceil(T/16) + 1`, so 11000 ms is frame 689):

```sh
RUN="$(tools/fetch-gasm-runner.sh macos-universal)/gasm-run"
$RUN build-gasm/openrf.wasm --asset-dir cd --headless 689 --screenshot /tmp/x.png \
  --param skip_intro=1 --param play=1 --param demo=fire
```

| Param | Effect |
|---|---|
| `skip_intro`, `play`, `play2`, `level=<n\|path>`, `viewer` | The old command-line options |
| `demo=<mode>` | Scripted input: `1`, `fire`, `jeep`, `msv`, `heli`, `turret`, `drone`, `sub`, `rules`, `win`; with `play2`: `2p`, `2pheli`, `2pwin`, `2pspectate` |
| `sfx_log=1`, `cam_h=<n>`, `p1`/`p2` | Sound log, camera height, 2P names (`OPENRF_SFX_LOG`, `OPENRF_CAM_H`, `OPENRF_P1/P2` in the core) |

`OPENRF_DATA=<dir|image>` is the data root for the tests / `render_test`. `tools/screenshots.sh` regenerates
the docs screenshots this way (`./cd` or `OPENRF_DATA`, `GASM_RUN` to use another runner). Never open a
gasm-run window in unattended runs, and **never use macOS `screencapture`** (it captures the user's whole
desktop). For refactors, run `tools/screenshots.sh` before and after and `cmp` the PNGs (all reproducible,
movie frames included), with `cd` and with the disc image (`OPENRF_DATA=$OPENRF_IMAGE`).

## gasm backend

`src/platform_gasm.c` (the only file that includes `gasm.h`; ABI in `~/Projects/my/gasm/spec/ABI.md`):
Title `"Return Fire"` (`GASM_TITLE`, custom section `gasm.title`, gasm 0.6.0; older runners ignore it).
62.5 Hz (`set_frame_rate`), one `app_frame` per `gasm_frame`, then `audio_frames_for_frame(125, 2)` frames
of `audio_render` pushed with `audio_push`; `plat_ticks_ms` = 16 ms per present; gamepads from `input_pad(0..3)`, the keyboard raw (`input_mode(KEYS_RAW)` turns gasm's keymap off;
`key_state` mapped onto `keys.h`, `key_events` for the any-key edge, read at the first poll of a frame), so
input.c's original bindings apply; storage `gasm:storage` (`RFire_HS`); errors via `log` and
`gasm_init` returning 1; app quit = `app_exit` + `proc_exit(0)`. Data: asset `cd` (or `rom`) = disc image
(`vfs_mount_image` over `asset_read_at`), else the disc files as assets (`--asset-dir`, names tried as
spelled and upper-cased; `vfs_list` probes `RFMAPnnn.RFM`). Launch params replace argv/env: `skip_intro`,
`play`, `play2`, `level`, `viewer`, `demo`, `p1`, `p2`, `cam_h`, `sfx_log` (put into wasi-libc's `setenv`
for the core's `getenv`). Docs: `docs/guide/gasm.md`.

**Verification** (headless, deterministic):

```sh
RUN="$(tools/fetch-gasm-runner.sh macos-universal)/gasm-run"   # released runner; or a local gasm build
IMG="$OPENRF_IMAGE"
$RUN build-gasm/openrf.wasm --asset "cd=$IMG" --headless 689 --screenshot /tmp/g.png \
  --param skip_intro=1 --param play=1 --param demo=fire     # the tank-fire screenshot
node ~/Projects/my/gasm/runners/web/headless.mjs build-gasm/openrf.wasm --asset "cd=$IMG" --headless 689 \
  --param skip_intro=1 --param play=1 --param demo=fire     # same video_fnv32/audio_fnv32 lines
$RUN build-gasm/openrf.wasm --asset-dir cd --headless 689 ...  # folder mode: same hashes
```

Expected for that run (unchanged from gasm 0.5.0 to 0.6.0): `video_fnv32=d014dcfb audio_fnv32=f1520dc1 audio_frames=486158` (two players:
`--headless 900 --param skip_intro=1 --param play2=1 --param demo=2p` gives `video_fnv32=660f4ab4
audio_fnv32=31f91835 audio_frames=635040`). Needs a gasm 0.5.0+ runner and C SDK (raw keyboard;
older runners trap on the imports); `tools/fetch-gasm-sdk.sh` pins `GASM_VERSION` for the SDK and the runners, together with
`@emdzej/gasm-host` in `docs/package.json`. The Node runner preloads `--asset` files (about 750 MB RSS
with the `.bin`) but reads `--asset-dir` folders on demand (about 70 MB); native reads both on demand. For a gasm
change: the `screenshots.sh` PNGs before and after must be identical (or differ for a reason), and gasm-run
twice and the Node runner must print identical hashes. Movie frames are reproducible (the mixer runs on the
frame). `--input "FROM-TO:BTN+BTN,..."` scripts pad 1 (frames from 0), `KEY(F2+KeyW)` the keyboard (W3C names; `30-35:KEY(F2),300-700:KEY(KeyW+KeyH)` must hash like `30-35:START,300-700:UP+A`). Don't open a gasm-run
window in unattended runs (use `--headless`).

## Browser player

`docs/public/play/` (`/play/` on the site) runs `openrf.wasm` in gasm's Worker mode: the user picks the CD
folder (`showDirectoryPicker`, else `<input webkitdirectory>`) or an `.iso`/`.bin`; `cd.js` checks it
(`RFIRE.BIN` 431,616 bytes, `ART/ART.CAR`, `SOUND/SCORE.WAV`) and copies `RFIRE.BIN` + `ART SOUND TITLE
WORLDS` into OPFS `openrf-cd/` with csfs (marker `.openrf-import.json` written last), then the worker reads it
through gasm's lazy OPFS provider; "Play without importing" uses the File/Blob provider. Keys go to the game raw
(gasm's `BrowserInput`: one `{ pads, input }` `FrameStep` per frame to `GasmWorker.frames` (gasm 0.6.0 API);
no keymap), gamepads as pads; holding Esc stops. `openrf.wasm` is compiled once and the `WebAssembly.Module`
shared with each worker. Frames are drawn by gasm's `GlPresenter` (`gasm-present.js`, WebGL 2): filter
select + "integer" in the toolbar (`?filter=sharp|nearest|xbr|fsr|crt`, `?integer`, kept in localStorage);
canvas 2D without WebGL 2. Tests read frames through `__openrfFramePng()` (the frame at its own size). Storage namespace
`openrf` (IndexedDB). Query params: the launch params, `hashframes=N` (virtual time, no input, prints the
headless hash line into `globalThis.__openrfResult`), `autoplay`, `filter`, `integer`. **Never put game data in `docs/public/`.**
The gasm/csfs files in `vendor/` are generated from the npm packages pinned in `docs/package.json` (`docs/scripts/vendor-web.sh`); bump the pins, never edit the copies.

```sh
docs/scripts/copy-wasm.sh && (cd docs && pnpm build)
node tools/web-play-test.mjs        # headless Chrome: import ./cd into OPFS via the page, run, compare hashes
(cd docs/.vitepress/dist && python3 -m http.server 8080)   # then open http://localhost:8080/play/
```

`python3 -m http.server` listens with a backlog of 5, too few for the parallel module loads of gasm-host 0.6.0
(`lib/*.js`): a page can fail to start now and then (reload); `web-play-test.mjs` serves with a backlog of 128.
`web-play-test.mjs` hands `./cd` and the `.bin` to the page's file inputs (CDP `DOM.setFileInputFiles`), so it
exercises the real check/import/play code; it must print PASS for every case (OPFS import, later visit,
without importing, disc image; the fire and 2p demos equal to `gasm-run`) and saves canvas PNGs in
`/tmp/openrf-play/` (look at them). `pnpm dev` also serves `/play/`, at `http://localhost:5173/play/index.html`.

## Reverse engineering

- Ghidra project `returnfire`, program `rfire_game.exe` (a copy of `cd/RFIRE.BIN`), via
  [ghidra-cli](https://github.com/akiselev/ghidra-cli): `ghidra decompile 0xADDR --project
  returnfire --program rfire_game.exe`, plus `x-ref`, `disasm`, `memory`, `rename`.
- Grep the full dump: `ghidra script run tools/ghidra/DumpAllNamed.java --project returnfire
  --program rfire_game.exe -- "$PWD/re/all_named.c"`.
- `FixMul` (0x438300) is `__fastcall` — Ghidra hides its arguments unless the signature is set.
- Record findings in the matching `docs/*.md` with exact layouts and addresses.

## Traps (already solved: don't reintroduce)

- **Logical resolution is 320×240.** Hi-res (640×480) is the same cels rasterised at 2×
  (corners `>>15` instead of `>>16`, clip doubled). Don't lay anything out in 640×480 coordinates.
- **Palette +10.** Sprite pixels index the DirectDraw palette = the RFA/BMP palette shifted up by
  10 (slots 0–9 and 246–255 are Windows system colours). RFA status bars need `+10` when blitted.
- **Rendering mutates game state.** Turrets activate from the draw pass (`Model_TowerHook`),
  men are removed after 120 undrawn ticks, wreck timers count from the last drawn tick, and the
  idle-drone gate reads "enemy turrets in view last frame". Headless tests must render the view.
- **Input magnitudes.** The input word needs the magnitude bytes (`0xff` for left/right,
  `0xff00` for up/down) or vehicles move at 1/256 speed.
- **Variable timestep.** Frames advance by whole 16 ms ticks (0–12). Anything future-networked
  must stay deterministic: integer maths, the MSVC `rand()` port, no wall-clock reads in the sim.
- **Paths with spaces and parentheses.** Disc images are typically named like
  `Return Fire (Europe) (En,Fr,De,Es,It).bin`, and users keep checkouts in such folders too; CMake custom
  commands need `VERBATIM`, shell snippets (launchers!) need quoting.
- **One poll per step.** `plat_poll` runs before every state step, so edge-triggered input
  (`plat_any_key_pressed`) is consumed at each state change, as the old nested loops did. A backend must
  tolerate several polls per presented frame (gasm: input is latched at the first poll of a frame).
- **Audio thread.** The mixer may be pulled from another thread by a host (the old SDL backend did):
  change mixer state under `audio_lock()`, close/replace mixer resources under it, keep file reads
  positional (`vfs_read_at`), never a shared `FILE *`.

## Docs site

VitePress in `docs/` (pnpm, `cd docs && pnpm build`). Camouflage colour theme in
`docs/.vitepress/theme/camo.css` (sampled from the game's status bar). **No emojis**, no version
menu (the GitHub link is enough). Describe OpenRF as cross-platform through gasm: macOS, Linux and Windows
bundles, and the browser. The "Built for gasm" badge is gasm's official one, hotlinked from
`https://gasm.emdzej.pl/badge/built-for-gasm-{light,dark,flat}.svg` (usage rules:
https://gasm.emdzej.pl/dev/badge — don't recolor, stretch or crop). The site shows light/dark by theme
(`.gasm-badge-light/-dark` in `camo.css`), the play page the dark one, the README the flat one. Screenshots come from `tools/screenshots.sh`.

## gasm bundles

`tools/fetch-gasm-runner.sh <platform>` downloads the released `gasm-run` (version = `GASM_VERSION` from
`tools/fetch-gasm-sdk.sh --version`) plus gasm's MIT `LICENSE` into `.deps/gasm-runner-<platform>/` and prints
the directory. `tools/package-gasm.sh <version> <platform> <runner dir> <out>` (`OPENRF_WASM=` picks the module)
builds `openrf-gasm-<version>-<platform>.{zip,tar.gz}` + `.sha256` for `macos-universal` (`Return Fire
(gasm).app`, id `pl.emdzej.openrf.gasm`, ad hoc signed), `linux-x86_64`, `linux-arm64` (`openrf.sh`,
`.desktop`, png) and `windows-x86_64` (`OpenRF.cmd` + `openrf.ps1`). Launchers (`tools/gasm-bundle/`): folder →
`--asset-dir`, `.bin/.iso` → `--asset cd=`, `.cue` refused; saved `cd-location`; `--change-cd`, `--forget-cd`,
`--help`, `--dry-run`; extra args go to gasm-run; Option at launch re-asks (macOS); log
`~/Library/Logs/OpenRF/gasm.log` (macOS), `~/.local/state/openrf/gasm.log` (Linux, no terminal).

**Test hooks (never open a dialog in an unattended run):** `OPENRF_CD=<folder|image>` uses a CD without saving
it (and turns a missing CD into exit 2 instead of a dialog), `--dry-run` / `OPENRF_DRY_RUN=1` prints the
gasm-run command. Point `HOME` (and `XDG_*`) at a scratch dir so nothing real is written.
`tools/smoke-gasm-bundle.sh <archive>` checks a macOS or Linux bundle that way without data;
`OPENRF_SMOKE_CD=<cd dir|.bin>` adds the fire-demo hash check (run it with `./cd` and the `.bin`). Linux
bundles can be smoke-tested in Apple `container` (`debian:trixie-slim`, `apt-get install libasound2t64`,
`--arch amd64 --rosetta` for x86_64). The Windows launcher is only exercised by CI (`gasm-smoke-windows`).

## Releases

Plain semver tags, **no `v` prefix**: bump `project(OpenRF VERSION …)` in `CMakeLists.txt`,
then `git tag 0.4.0 && git push origin 0.4.0` (the release job creates the GitHub Release itself). The
workflow builds `openrf-<version>.wasm`; packages the gasm bundles
(`gasm-macos`, `gasm-package`) and smoke-tests each on its own OS (`gasm-macos`, `gasm-smoke-linux` on x86_64
and `ubuntu-24.04-arm`, `gasm-smoke-windows`); the `release` job needs all of them and attaches every zip /
tar.gz / wasm + `.sha256` with `.github/release-notes.md`. `workflow_dispatch` builds the same files as
artifacts only (version `0.0.0-snapshot.<sha>`).

## Roadmap context

- Platforms come from gasm: new runner features (filters, titles, ...) arrive with a pin bump. When bumping
  gasm, change `GASM_VERSION` in `tools/fetch-gasm-sdk.sh` and `@emdzej/gasm-host` in `docs/package.json`
  together, re-run `docs/scripts/vendor-web.sh`, check the gasm CHANGELOG for host API changes (0.6.0 changed
  `GasmWorker.frames` to `FrameStep`s), and verify the hashes above, `web-play-test.mjs` and the bundles.
- Online two-player: deterministic lockstep (exchange input words, periodic state hashes) over
  the [swsrs](https://github.com/emdzej/swsrs) relay (or gasm's `gasm:net` / `gasm-relay`). Keep the
  simulation deterministic.

## Commits

Imperative subject, body explaining why when non-obvious. Don't commit `cd/`, `re/`, `out/`, `build-gasm/`, `.deps/`,
`build/` or `__pycache__/`.
