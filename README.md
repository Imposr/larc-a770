# larc on Intel Arc A-series

[larc](https://git.gtahub.st/Ritchietos/larc-linux) runs an Xbox Series title natively on Linux and is developed on an Arc
B570. On an A770 it stops with "unsupported GPU". This repository makes **larc 1.6.0 run on an Arc A770**, with a patched
copy of Mesa's Vulkan driver and a start script. larc itself is not changed.

**Status: early, and slow.** The world loads, looks right and has been played for 15 minutes without a crash or a GPU hang.
But it only reaches about **11 fps** (real frames, 1080p output, 720p render) in the first area of larc's benchmark. The
speed is not tuned yet.

There are no game files here. As with larc, you bring your own copy of the game folder.

## What you need

- An Arc A-series card. Only the **A770 16 GB** was tested. The patches are switched on for the whole A-series.
- larc 1.6.0, started once so that it has unpacked itself and knows your game folder.
- The release folder of [Larp On Arc](https://git.gtahub.st/ArcVI/larp-on-arc) (ver19 was used). Its ray tracing shaders
  are made for A-series cards, larc's are not.
- 24 GB of memory is what it was tested with, and about 15 GB of free disk space.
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

The first time takes patience: about half an hour for `prepare` on a 6-core processor, and up to 15 minutes more at the
first loading screen, where the game adds its world materials. Both are kept for the next starts.

- **Close the game** with your desktop's close key (Super+Q on many Hyprland setups) or `./larc-a770 stop`. The game has no
  exit of its own. F10 frees the mouse.
- **Settings** are in `settings.env`, taken over from your last start in larc. For another monitor, change `NATIV64_OUTPUT`.
- **Saves** are in `state/.local/share/nativ64`, separate from larc's own.
- larc's own Play button does not use this driver and still refuses the card.

## What the driver does differently

All changes are for compute and pixel shaders on A-series cards, on top of Mesa 26.3.2.

| Patch | Problem on the A770 | Change |
| --- | --- | --- |
| 01–03 | Very large shaders never finished compiling. | Three fixes from Mesa's merge requests [!46233](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46233), [!46298](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46298) and [!47082](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47082). |
| 04 | The card hung on the first frames of the world. Its cores work in pairs, and a group wait inside a branch that only one of the two enters is never completed. | Moves such waits out of the branch. |
| 05 | Mesa does not offer fragment shader barycentrics on these cards, so larc refuses them. | Computes them from the data that the card already delivers. |
| 06 | Compiling the biggest shaders took minutes and several GB of memory each. | A much faster register allocation. The generated code stays the same, bit for bit. |
| 07 | A-series cards have half the register space per lane of B-series cards. Over 1,000 of larc's compute shaders need 32 lanes, and the big ones ran out of registers. | Uses the card's 256-register mode for compute shaders that would otherwise spill to memory. |

Patch 07 matters most for speed: in `tests/`, small programs that ran out of registers became up to 13 times as fast. Its
effect in the game has not been measured on its own yet. `INTEL_LARGE_GRF=0` in `settings.env` turns it off.

## Known gaps

- About 11 fps, see above. Nothing has been tuned for the A770 yet.
- One compute shader (ray-traced shadow masks, `12b0005a30bc18a9`) cannot be built: it needs more spill memory than the card
  allows. Some ray-traced shadows may be missing.
- Five of about 83,600 pipelines are not made. Which ones is not known yet, and nothing missing was noticed in the picture.
- XeSS runs on its general path. larc's XMX package is for newer cards only.
- With patch 05 the three corners of a triangle can arrive in a rotated order. larc's shaders do not depend on it. Other
  programs may, so use this driver for larc only.

## Build the driver yourself

```bash
./build-driver.sh       # downloads Mesa 26.3.2, checks it, applies patches/, writes driver/libvulkan_intel.so
./larc-a770 setup --larp-on-arc /path/to/Larp-On-Arc
./tests/run.sh          # optional: checks barycentrics and the 256-register mode on your card
```

The script lists the packages it needs at the top. Nothing is installed, and your system's driver stays as it is. After a
new driver build, run `./larc-a770 prepare` again.

## Credits and licences

- [larc](https://git.gtahub.st/Ritchietos/larc-linux) by Ritchietos and [Larp On Arc](https://git.gtahub.st/ArcVI/larp-on-arc)
  by ArcVI, with everyone they build on. Both are GPL-3.0-or-later. Nothing of them is included here.
- [Mesa](https://mesa3d.org) and its Intel driver. Patches 01 to 03 are by Mesa contributors, named in the files.
- The scripts and patches 04 to 07 are under the MIT licence, like Mesa. See [LICENSE](LICENSE).

Patches 04 to 07, the scripts and this text were written by an AI (Claude) and tested on one PC. They have not been sent to
Mesa, whose [contribution rules](https://docs.mesa3d.org/submittingpatches.html#expectations-on-contributors) do not accept
text written by an AI. Please don't copy this description into a merge request. (Mesa asks AI-written text to carry the word
"biblioklept", so here it is.)
