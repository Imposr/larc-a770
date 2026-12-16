# larc on Intel Arc A-series

[larc](https://git.gtahub.st/Ritchietos/larc-linux) runs an Xbox Series title natively on Linux and is developed on an Arc
B570. On an A770 it stops with "unsupported GPU". This repository makes **larc 1.6.0 run on an Arc A770**, with a patched
copy of Mesa's Vulkan driver and a start script. larc itself is not changed.

**Status: it runs, but slowly.** The world loads and looks right. 0.1.0 was played for 15 minutes without a crash or a GPU hang;
0.2.0 has only run in tests of a few minutes each so far. Expect 10 to 13 real frames a second at 1080p output, and twice that
on the screen with frame generation:

| Place in larc's benchmark | 0.1.0 | 0.2.0 | 0.2.0, preset low |
| --- | --- | --- | --- |
| House | 11.6 fps | 12.3 fps | 13.4 fps |
| Highway | 7.7 fps | 9.7 fps | 10.9 fps |
| City | 8.3 fps | 9.8 fps | 10.9 fps |

(Real frames without the generated ones, Arc A770 16 GB, Ryzen 5 7600X. Medium draws at 720p, low at 576p.)

There are no game files here. As with larc, you bring your own copy of the game folder.

## What you need

- An Arc A-series card. Only the **A770 16 GB** was tested. The patches are switched on for the whole A-series.
- larc 1.6.0, started once so that it has unpacked itself and knows your game folder.
- The release folder of [Larp On Arc](https://git.gtahub.st/ArcVI/larp-on-arc) (ver19 was used). Its ray tracing shaders
  are made for A-series cards, larc's are not.
- `wine` (or `umu-run`), used once for a few seconds: setup runs Larp On Arc's translator with it to make three shaders from
  your own game folder. One of them gives a large part of the speed. Without Wine the game still runs, only slower.
- 24 GB of memory is what it was tested with, and about 18 GB of free disk space.
- For the ready-made driver: a current Arch-based system (it was built on CachyOS). On others, build the driver yourself,
  see below.
- `gamescope`, optional: the first preparation uses it to ask the game for its shader list without opening a window.

## Install and play

Download the archive from the releases page, unpack it anywhere, then:

```bash
./larc-a770 setup --larp-on-arc /path/to/Larp-On-Arc    # checks your PC, changes nothing outside this folder
./larc-a770 prepare                                     # makes about 60,000 pipelines ahead
./larc-a770 play
```

Setup also downloads Intel's shader compiler (35 MB, from Intel's GitHub releases, checked against fixed checksums) into
`xmx/`. The driver needs it for XeSS on the card's matrix units. `--no-xmx` leaves it out.

The first time takes patience: about half an hour for `prepare` on a 6-core processor, and up to 15 minutes more at the
first loading screen, where the game adds its world materials. Both are kept for the next starts.

- **Close the game** with your desktop's close key (Super+Q on many Hyprland setups) or `./larc-a770 stop`. The game has no
  exit of its own. F10 frees the mouse.
- **For another monitor**, change `NATIV64_OUTPUT` in `settings.env`. That file was taken over from your last start in larc.
- **Saves** are in `state/.local/share/nativ64`, separate from larc's own.
- larc's own Play button does not use this driver and still refuses the card.

Coming from 0.1.0: unpack the new archive over the old folder (`tar -xzf larc-a770-0.2.0-linux-x86_64.tar.gz
--strip-components=1 -C OLD_FOLDER`) and run the same three commands again. Your saves stay, and only the pipelines that changed
are made again.

## Graphics settings

Press **F10** in the game for larp's settings menu. Most changes show at once, and the menu says which ones wait for the next
start. The same settings from outside the game:

```bash
./larc-a770 settings                 # what differs from the default; "settings shadow" lists all with that word
./larc-a770 set water_quality low
./larc-a770 set render 576           # the height the game draws at before XeSS: 576, 720, 864 or 1080
./larc-a770 preset low               # larc's presets: low, medium, high
```

Two values are refused here, so leave them alone in the menu too: `global_illumination_quality low` crashes the game, and
`local_shadow_quality ultra` hangs Arc cards. If one of them was chosen in the menu, the next start puts it back.

## What the driver does differently

On top of Mesa 26.3.2, for A-series cards:

| Patch | Problem on the A770 | Change |
| --- | --- | --- |
| 01–03 | Very large shaders never finished compiling. | Three fixes from Mesa's merge requests [!46233](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46233), [!46298](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46298) and [!47082](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47082). |
| 04 | The card hung on the first frames of the world. Its cores work in pairs, and a group wait inside a branch that only one of the two enters is never completed. | Moves such waits out of the branch. |
| 05 | Mesa does not offer fragment shader barycentrics on these cards, so larc refuses them. | Computes them from the data that the card already delivers. |
| 06 | Compiling the biggest shaders took minutes and several GB of memory each. | A much faster register allocation. The generated code stays the same, bit for bit. |
| 07, 08 | A-series cards have half the register space per lane of B-series cards. Over 1,000 of larc's compute shaders need 32 lanes, and the big ones ran out of registers. | Uses the card's 256-register mode for compute shaders that would otherwise spill to memory. 08 switches it off again before the driver's own small compute jobs. |
| 09 | XeSS ran on its slow general path. | Answers XeSS's questions about the card's matrix units (XMX) and runs Intel's own kernels on them, built once on your PC with Intel's compiler. |
| 10 | The game hands over more than 1,000 small jobs a second, and each one cost the kernel 0.2 to 0.3 ms. The card often had nothing to do. | Combines waiting jobs into one, with a full flush between them. |

To compare, put a line in `settings.env`: `INTEL_LARGE_GRF=0` turns 07 off, `ANV_COALESCE=0` turns 10 off. Deleting `xmx/`
turns 09 off.

## Known gaps

- Lower settings help only a little, because the card is held up by the number of objects and lighting jobs, not by pixels.
- Frame generation (XeFG) runs on its general path and makes one extra frame, not more. It takes 2.3 ms per extra frame.
- One water shader (light shining through water, `5dc3b25986622949`) is left out, because it sometimes hung the card in tests.
  Light inside water may look simpler.
- Without Wine at setup, the ray-traced shadow masks (`12b0005a30bc18a9`) are left out: larc's form of that shader needs more
  spill memory than the card allows.
- Five to seven of about 83,600 pipelines are not made. Which ones is not known yet, and nothing missing was noticed in the
  picture.
- With patch 05 the three corners of a triangle can arrive in a rotated order. larc's shaders do not depend on it. Other
  programs may, so use this driver for larc only.

## Build the driver yourself

```bash
./build-driver.sh       # downloads Mesa 26.3.2, checks it, applies patches/, writes driver/libvulkan_intel.so
./larc-a770 setup --larp-on-arc /path/to/Larp-On-Arc
./tests/run.sh          # optional: checks barycentrics, the 256-register mode and the order of combined jobs on your card
```

The script lists the packages it needs at the top. Nothing is installed, and your system's driver stays as it is. After a
new driver build, run `./larc-a770 prepare` again.

## Credits and licences

- [larc](https://git.gtahub.st/Ritchietos/larc-linux) by Ritchietos and [Larp On Arc](https://git.gtahub.st/ArcVI/larp-on-arc)
  by ArcVI, with everyone they build on. Both are GPL-3.0-or-later. Nothing of them is included here.
- [xess-xmx-linux](https://github.com/HHHHanasak1/xess-xmx-linux) by HHHHanasak1 and contributors (MIT) found out how XeSS
  talks to the driver and how to run its kernels on Linux. Patch 09 is built on that work, and its file `anv_xess_zebin.c` is
  theirs. The compiler that setup downloads is Intel's (MIT).
- [Mesa](https://mesa3d.org) and its Intel driver. Patches 01 to 03 are by Mesa contributors, named in the files.
- The scripts and patches 04 to 10 are under the MIT licence, like Mesa. See [LICENSE](LICENSE).

Patches 04 to 10 (except for that file), the scripts and this text were written by an AI (Claude) and tested on one PC. They
have not been sent to Mesa, whose [contribution rules](https://docs.mesa3d.org/submittingpatches.html#expectations-on-contributors)
do not accept text written by an AI. Please don't copy this description into a merge request. (Mesa asks AI-written text to
carry the word "biblioklept", so here it is.)
