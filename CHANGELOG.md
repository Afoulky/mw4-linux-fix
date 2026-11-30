# Changelog

## 1.0.4 — 2026-11-30

- Works without a launcher, with Proton started directly (`proton run`): the
  patcher no longer fails with "required export missing". The prefix given to
  `env` in the command is found too, so the SteamID and HDR settings are applied.
- `bin/mw4-net.so` is now `bin/mw4-preload.so`.
- An unsupported `rex_sp.dll` build is reported with its SHA-256 next to the
  supported one, which the README lists too.
- No more crash while loading a checkpoint on PCs with some CPU cores turned off:
  Wine gets a dense numbering of the usable cores (finding from MW4-Proton).
- Far fewer black dots on lit surfaces: the D3D12 DLLs are now a recent
  vkd3d-proton (2026-11-13, newer than 3.1), whose shader translator also replaces
  the three community shader fixes.

## 1.0.3 — 2026-11-10

- HD textures now download without IPv6: `bin/mw4-net.so` lets the game's texture
  downloads go out over IPv4 (`MW4_NO_NET_FIX=1` turns it off).
- Less VRAM used: the D3D12 DLLs no longer place small heaps in mostly empty
  16 MiB pools (patch from MW4-Proton).

## 1.0.2 — 2026-10-31

With `prime-run`:

- gamescope runs on the NVIDIA GPU: no more graphical glitches.
- Less shader stutter: the shader cache is kept per NVIDIA driver version.

Always:

- Menu clicks land on the cursor.
- The game always fills the screen.

## 1.0.1 — 2026-10-29

- With `prime-run`, the game runs on the NVIDIA GPU, not the integrated one.

## 1.0 — 2026-10-28

First release.

- Starts the game from any launcher that runs Proton: Kryoto, Hydra, Faugus,
  Heroic, Steam and Lutris tested.
- Prepares the game files and patches the game at startup.
- Fixes low-resolution textures and turns HDR off.
- Runs the game in gamescope: switching windows no longer freezes it.
- Performance options: larger NVIDIA shader cache, NVAPI, GameMode, optional
  frame cap.
- Logs for bug reports in `~/.local/state/cod-mw4-linux/`.
