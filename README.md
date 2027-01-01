# larc on Intel Arc A-series

[larc](https://git.gtahub.st/Ritchietos/larc-linux) runs an Xbox Series title natively on Linux and is developed on an Arc
B570. On an A770 it stops with "unsupported GPU". This repository makes **larc 1.7.9.3 run on an Arc A770**, with a patched
copy of Mesa's Vulkan driver and a start script. larc itself is not changed.

**Status: it runs, but slowly.** The world loads and looks right. 0.1.0 was played for 15 minutes without a crash or a GPU hang,
0.2.x for over an hour, and the driver changes of 1.0.0 for more than six hours. In those six hours the card crashed once and
took the desktop down with it: the kernel named a job of a chat program that was drawing on the same card. It did not happen
again with that program's hardware acceleration turned off, but the cause is not proven. Save your work before you play.

**1.0.0 is about 30% faster** than 0.4.1 on the game's opening after New Game: 26.5 instead of 20.4 real frames a second
(Series S, lower ray tracing settings, XeSS Ultra Performance to 1080p, frame generation off). In normal play with XeSS
Performance expect 17 to 20 real frames a second, and about twice that on the screen with frame generation. It also removes the
black patches on grass, ground and road.

**1.0.1 removes the long freezes while the world loads** on cards with more than 8 GB. The longest one went from 2.6 to 2.8
seconds down to about half a second in tests, and from 2.3 to 4.5 seconds down to 0.7 in play. The frame rate is the same. It
takes about 700 MB more video memory and 1.5 GB more system memory. 8 GB cards keep the old way.

Older versions on the same opening, at 720p drawn: larc 1.7.9.3 (0.4.0) made 17.0 real frames a second, 17.7 with the lower
ray tracing settings under "Graphics settings". In larc's benchmark with older versions:

| Place in larc's benchmark | 0.1.0 | 0.2.0 | 0.2.0, preset low |
| --- | --- | --- | --- |
| House | 11.6 fps | 12.3 fps | 13.4 fps |
| Highway | 7.7 fps | 9.7 fps | 10.9 fps |
| City | 8.3 fps | 9.8 fps | 10.9 fps |

(Real frames without the generated ones, Arc A770 16 GB, Ryzen 5 7600X. Medium draws at 720p, low at 576p.)

There are no game files here. As with larc, you bring your own copy of the game folder.

## What you need

- An Arc A-series card. Only the **A770 16 GB** was tested. The patches are switched on for the whole A-series.
  Cards with 8 GB (A750, A580) were only imitated, by making the A770 count just 8 GB: since 0.2.1 the game then keeps about
  2 GB in your system memory instead and runs about 7% slower than with 16 GB. Reports from real 8 GB cards are welcome.
- larc 1.7.9.3, started once so that it has unpacked itself and knows your game folder. (larc 1.7.3 works with 0.3.0,
  1.6.0 with 0.2.1.)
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

- **Before the game starts**, `play` asks for a few seconds whether to prepare shaders first: Enter plays at once, `p` makes
  only what is missing, `a` makes everything again from the start (for example if pictures look broken after an update).
  `play --now`, `play --prepare` and `play --prepare-all` choose without asking.
- **Close the game** with your desktop's close key (Super+Q on many Hyprland setups) or `./larc-a770 stop`. The game has no
  exit of its own. F10 frees the mouse.
- **For another monitor**, change `NATIV64_OUTPUT` in `settings.env`. That file was taken over from your last start in larc.
- **Saves** are in `state/.local/share/nativ64`, separate from larc's own.
- larc's own Play button does not use this driver and still refuses the card.

Coming from 1.0.0:

1. Unpack this archive over the old folder: `tar -xzf larc-a770-1.0.1-linux-x86_64.tar.gz --strip-components=1 -C OLD_FOLDER`
2. Run `./larc-a770 setup --larp-on-arc /path/to/Larp-On-Arc` once. On a card with more than 8 GB it changes
   `LARP_DEFER_CACHED_COMPUTE` from 1 to 0 in `settings.env`.

No new `prepare` is needed: the driver keeps the build ID of 1.0.0, because the code it makes for the card is the same. Your
saves and settings stay.

Coming from 0.4.1 or 0.4.0:

1. Unpack this archive over the old folder: `tar -xzf larc-a770-1.0.1-linux-x86_64.tar.gz --strip-components=1 -C OLD_FOLDER`
2. Run `./larc-a770 setup --larp-on-arc /path/to/Larp-On-Arc` once. It adds four lines to `settings.env`; without them the
   new driver works like the old one. It also makes the change for 1.0.1 above.
3. **Prepare the shaders again:** run `./larc-a770 play --prepare-all` once (or press `a` when `play` asks). The driver's
   shader code changed, so it has a new build ID and the shaders prepared for older versions no longer fit; this also deletes
   their old copies. It takes about half an hour on a 6-core processor, then up to 15 minutes at the first world load.

Your saves and settings stay.

Coming from 0.3.0 or older: update larc to 1.7.9.3 and start its own launcher once, so that it unpacks the new version. Then
do the same three steps. **Prepare the shaders again** here too. Your saves stay.

## VIctory Bogdy

The same driver also runs [VIctory Bogdy](https://git.victorybogdy.com/victory-bogdy/victory-bogdy) (V2.5.0 tested), whose
Windows engine starts through Proton. Download and unpack Victory's release yourself, then:

```bash
./victory-a770 setup --victory /path/to/Victory --larp-on-arc /path/to/Larp-On-Arc
./victory-a770 prepare        # Victory's own preparation: about half an hour the first time
./victory-a770 play           # asks first whether to prepare, like ./larc-a770 play
```

- You need `umu-run` (umu-launcher) and a Proton (Victory picks GE-Proton by itself), and Microsoft's shader compiler in
  Victory's folder: `bash /path/to/Victory/linux/setup.sh --install-compiler`.
- On A-series cards six of Victory's compute shaders cannot be made. Setup joins Victory's own replacement shaders with
  the A-series ones from Larp On Arc and your game folder (the same three that larc gets), so all of them are made except
  the water shader `5dc3b25986622949`, which stays out as with larc.
- The first start shows the title's account, privacy and terms screens; whether to accept them is up to you. It then
  makes every pipeline (about half an hour) before the game takes input. From the second start, pipelines are made when
  they are first drawn.
- `victory/settings.env` holds this package's switches for Victory; Victory's F10 menu works as usual. Saves, the
  Proton prefix and caches are in `state/victory`, separate from Victory's own launcher.
- Tested in the world for about 15 minutes without a card error, plus the game's opening. On the same opening as larc
  (Series S, 720p drawn, frame generation off) Victory made 11.5 real frames a second, larc 1.7.3 16.5.
- **Frame generation makes text glitchy in cutscenes** on Intel cards: Victory hands the interface-free picture to frame
  generation only on AMD cards, so titles and subtitles are pulled along in the generated pictures. Frame generation also
  costs about 40 ms of card time per generated picture here. Turn it off in Victory's F10 menu (or
  `BOGDY_FRAME_GENERATION=off`, which setup puts in `victory/settings.env`) for clean text and more real frames.
- Victory keeps its view heap at 1,000,000 views on this card (views past slot 606,782 read an empty one); that is
  Victory's own choice, the driver would allow more.

## VODKA

[VODKA](https://git.gtahub.st/github/skuza-oss--vodka) 0.7.7, another fork of larp for Windows, runs the same way through
Proton with `vodka-a770`. Download and unpack VODKA's Linux release yourself, then:

```bash
./vodka-a770 setup --vodka /path/to/vodka --larp-on-arc /path/to/Larp-On-Arc   # or without --larp-on-arc after victory-a770 setup
./vodka-a770 prepare        # VODKA's own preparation: about 20 minutes
./vodka-a770 play           # the first start makes about 60,000 pipelines before the game takes input
./vodka-a770 stop
```

- Needs `umu-run` and Microsoft's shader compiler in VODKA's folder: `bash /path/to/vodka/linux/setup.sh --install-compiler`.
- `vodka/settings.env` turns the driver's combining of small submissions off for VODKA only (`ANV_COALESCE=0`): with it, the
  card hung in VODKA's first world frames. larc and Victory keep it. Frame generation is off and the console is Series S.
- On the same opening VODKA made 11.9 real frames a second (larc 1.7.3 16.5, Victory 11.5).
- Saves, Proton prefix and caches are in `state/vodka`, separate from VODKA's own.

## Graphics settings

Press **F10** in the game for larp's settings menu. Most changes show at once, and the menu says which ones wait for the next
start. The same settings from outside the game:

```bash
./larc-a770 settings                 # what differs from the default; "settings shadow" lists all with that word
./larc-a770 set water_quality low
./larc-a770 set render 576           # the height the game draws at before XeSS: 576, 720, 864 or 1080
./larc-a770 preset low               # larc's presets: low, medium, high
```

Lower ray tracing gave about 4% more on the A770 (17.0 to 17.7 real frames a second, 1% low 11.2 to 12.1).
Most of a frame here does not depend on the settings. The lower ray tracing:

```bash
for s in "rt_directional_shadows low" "rt_local_shadows low" "rt_lod_light_shadows off" "rt_dynamic_shadows off" \
         "bvh_quality low" "subsurface_scatter_quality low" "ssro_sample_count 1" "volumetrics_lighting_quality low"; do
  ./larc-a770 set $s; done
```

The detail settings give about 9% more in a busy street scene (16.9 to 18.4 real frames a second); distant objects and grass
get simpler. With XeSS Ultra Performance as well it was 19.4, with a clearly softer picture:

```bash
for s in "grass_lod 0.5" "lod_scale 0.5" "tree_quality low" "tessellation low" "particle_quality low" "small_cull_threshold 4"; do
  ./larc-a770 set $s; done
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
| 11 | On an 8 GB card (A750, A580) the game wants about 9.5 GB of video memory; the kernel then shuffles memory back and forth or the game stops. | Once the game's own allocations would fill 97% of the card's memory, further ones go to system RAM (read over PCIe, without compression). The driver's own memory stays on the card. `ANV_VRAM_OVERFLOW=<percent>` changes the limit, `0` turns it off. |
| 12 | The card stood empty for a large part of each frame: it was stopped completely for every change of mesh shader, for every switch of the register mode, and flushed its whole cache at most barriers. | Three switches: a lighter wait between mesh shaders (`ANV_MESH_STALL=4`), no full cache flush for sparse textures (`ANV_SPARSE_FLUSH=0`), and small compute shaders stay in the 256-register mode when it is already on (`ANV_GRF_STICKY=1`). Together about 30% more frames on the opening. |
| 13 | Black patches on grass, ground and road: the ground's mesh shaders cut away parts that the depth pass before them keeps. | `ANV_MESH_NOCLIP=1` ignores the clip distances of mesh shaders. This is a workaround; why larc's plane is active there is not known. |

12 and 13 are off in the driver itself. `setup` turns them on for larc in `settings.env`; Victory and VODKA were not tested with
them. Mesa has the full stop between mesh shaders because its tests saw the card run the previous shader without it. That
did not show up here, neither in a test made for it nor in play, but if objects look wrong, take out `ANV_MESH_STALL=4` first.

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
- The scripts and patches 04 to 13 are under the MIT licence, like Mesa. See [LICENSE](LICENSE).

Patches 04 to 13 (except for that file), the scripts and this text were written by an AI (Claude) and tested on one PC. They
have not been sent to Mesa, whose [contribution rules](https://docs.mesa3d.org/submittingpatches.html#expectations-on-contributors)
do not accept text written by an AI. Please don't copy this description into a merge request. (Mesa asks AI-written text to
carry the word "biblioklept", so here it is.)
