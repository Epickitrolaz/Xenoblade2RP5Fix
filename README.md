# Xenoblade2RP5Fix — locked 30 FPS dynamic-speed build

Fork of [masagrator/Xenoblade2DynFPS](https://github.com/masagrator/Xenoblade2DynFPS) aimed at
Android Switch emulators (Eden / Citron / Sudachi / Yuzu) on Retroid Pocket 5 class devices.

Adjusted for the Western release of Xenoblade Chronicles 2, version **2.1.0**.

## What this fork changes

The upstream plugin ties the game's internal vSync to the nvn present interval. That makes the
game target 60 FPS and use its frame-time-driven game speed logic. Keeping the engine out of its
native double-buffered 30 FPS limiter is what fixes the 30 → 20 → 10 FPS drops that only go away
after pausing and unpausing.

This fork keeps that internal 60 Hz pacing (and all of the dynamic game speed / UI / foliage
adjustments), but caps presentation to **30 FPS inside the plugin**. The cap delays each present
to the next 30 FPS slot instead of setting the engine's vSync back to 2, so the emulator never
falls back into the unstable limiter. In practice this gives a locked ~30 FPS with the stability
improvement of the 60 FPS mode, without relying on the emulator's own frame limiter (which is
unreliable on Android).

The release is built with `-DCLEAN` (the recommended emulator configuration). The dynamic
resolution hook that replaces GPU frametime with CPU frametime is only valid above 30 FPS, so it is
not installed; the game's native 30 FPS dynamic resolution is used instead.

## Install (Android emulators)

The zip contains one mod folder:

```
XC2-30FPS-CLEAN/
└── exefs/
    ├── main.npdm
    └── subsdk9
```

1. Extract the zip somewhere on the device or PC.
2. In the emulator's game properties, open the **Add-ons / Mods** page and install a mod from
   folder, selecting the `XC2-30FPS-CLEAN` folder (the folder that directly contains `exefs`).
   - Or copy the folder manually into the per-game mod directory:
     `<emulator data>/load/0100E95004038000/XC2-30FPS-CLEAN/`
3. Make sure the mod is enabled for Xenoblade Chronicles 2 in the Add-ons tab.
4. Turn off any other FPS cap / speed limit in the emulator and keep emulation speed at 100%.
   This plugin provides the 30 FPS cap itself.

The game must be the Western version **2.1.0** (title ID `0100E95004038000`).

For **real Switch hardware** use the upstream project's release instead. This fork is specifically
tuned for emulator presentation timing.

## Building

Requires devkitPro with devkitA64 and libnx. The plugin uses the exlaunch framework bundled in this
repo.

```sh
make release
```

The release target builds the `CLEAN` variant and writes
`deploy/XC2-DynFPS-CLEAN-30FPS-2.1.0.zip` with the correct title ID layout.

Notes:
- Build with devkitA64 `20230622` (the toolchain used by upstream). Newer GCC releases reject this
  older codebase.
- The `main.npdm` in the repo root is used for the release; the npdm generated from the JSON has
  incomplete permissions.

## Upstream features

- Gameplay speed is adjusted to framerate on a frame-to-frame basis without any smoothing
- Cutscenes are automatically locked to 30 FPS
- UI speed is adjusted to framerate
- Foliage movement is adjusted to framerate
- Gameplay dynamic resolution GPU rendering frametime was replaced by CPU frametime with some
  tweaks to match better dynamic resolution expectations. Cutscenes still rely on GPU frametime
  because at 30 FPS it gives better results.

## Known issues (inherited from upstream)

- The game has big issues with fluid asset streaming, so it can affect stability of speed
  calculation at higher framerates (> 50 FPS). The 30 FPS lock also removes most of this.
- Billboard speeds like mist and fire are still tied to framerate; this is probably calculated on
  the shader side.

## Credits

Original plugin by [MasaGratoR](https://github.com/masagrator). This fork only changes the frame
pacing / packaging for emulator use.
