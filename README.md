# dictation

System-wide voice dictation for Wayland/Hyprland: a hotkey records the microphone, TinyASR transcribes it locally, and `wtype` types the text into the focused window. Fully local — no cloud services.

## How it works

- **Toggle.** The first hotkey press starts recording (a persistent "Listening…" notification appears). A second press stops it. Recording also stops automatically after `DICTATE_SILENCE` seconds of continuous silence (default 60) or after `DICTATE_MAX` seconds in total (default 300).
- **Pipeline.** `parec` captures raw PCM → once per second `ffmpeg volumedetect` measures the level for the silence check → `tinyasr-cli` transcribes the speech → `wtype` types the result into the active window.
- The "Listening…" notification is closed by its exact ID (`dunstctl close`); the outcome is reported by a normal notification: `dictate ✓ <text>`, `dictate: empty`, `dictate: silence`, or `dictate: wtype failed`.

## Files

| File | Purpose |
| --- | --- |
| `dictate` | the script: toggle, recording worker, `--setup` installer |
| `tinyasr-cli.c` | minimal C driver for TinyASR; compiled in place by `--setup` (never copied) |
| `install.sh` | one-shot installer: temp clone → `--setup` → checkout removed |

## Requirements

- Arch Linux (or similar), Wayland session (tested on Hyprland)
- PipeWire: `parec`, `pactl`
- `wtype` (Wayland typing), `dunst` + `dunstctl`, `notify-send`
- `ffmpeg`
- For `--setup`: `git`, `cargo`, a C compiler (`cc`)

## Install

One-liner — clones the repo to a temporary directory, installs, and removes the checkout (nothing is left behind):

```sh
curl -fsSL https://raw.githubusercontent.com/BanHammerYKT/hypr-dictate/main/install.sh | bash
```

Or from a checkout; the driver source must sit next to the script or in the current directory:

```sh
./dictate --setup
```

Idempotent; each step is announced via notification:

1. Builds `tinyasr-cli` from `tinyasr-cli.c` → `~/.local/bin/tinyasr-cli`. The TinyASR repo (~2 GB — models live in the git tree) is cloned sparsely to a temporary directory (only `include/` and `src/`), built, and removed afterwards — nothing is left behind.
2. Copies the script itself → `~/.local/bin/dictate` (the hotkey target).
3. Downloads the models (~40 MB) → `~/.local/share/tinyasr/`: `en-ru-uk.tzf`, `silero_vad.onnx`.
4. Runs a smoke test on 0.5 s of silence.

The binary is rebuilt only when missing — delete `~/.local/bin/tinyasr-cli` and re-run `--setup` to force a rebuild after editing `tinyasr-cli.c` (the TinyASR source is re-cloned to a temp dir each time).

Removal: `dictate --uninstall` removes `~/.local/bin/dictate`, `~/.local/bin/tinyasr-cli`, the models directory (`~/.local/share/tinyasr/`), and any leftover `~/.local/src/tinyasr` checkout. An active recording is stopped first.

## Usage

Bind a hotkey (Hyprland, `~/.config/hypr/hyprland/keybinds.lua`):

```lua
hl.bind("SUPER + TAB", { cmd = "~/.local/bin/dictate" })
hl.bind("SUPER + D",   { cmd = "~/.local/bin/dictate" })
```

- Press once → speak → press again (or stay silent for 60 s) → the text is typed into the focused window.
- Without a mic, test the full path: `dictate --file recording.f32` (also accepts wav/raw PCM).

## Configuration (environment variables)

| Variable | Default | Meaning |
| --- | --- | --- |
| `DICTATE_LANG` | `ru` | recognition language |
| `DICTATE_MODEL` | `~/.local/share/tinyasr/en-ru-uk.tzf` | ASR model |
| `DICTATE_VAD` | `~/.local/share/tinyasr/silero_vad.onnx` | VAD model |
| `DICTATE_CLI` | `~/.local/bin/tinyasr-cli` | driver binary |
| `DICTATE_SRC` | system default source | capture source (PipeWire input name) |
| `DICTATE_SILENCE` | `60` | auto-stop after this many silent seconds |
| `DICTATE_MAX` | `300` | hard recording cap, seconds |
| `DICTATE_THRESH` | `-45` | silence threshold, dB |
| `DICTATE_THREADS` | `8` | ASR threads |

## Notes

- State lives in `$XDG_RUNTIME_DIR` (`dictate.state`, `dictate.stop`); a stale state file is cleaned up on the next start.
- From a plain shell (not launched by a hotkey), export `WAYLAND_DISPLAY` and `DBUS_SESSION_BUS_ADDRESS` so `wtype`/`notify-send` work; Hyprland passes them to hotkey children automatically.