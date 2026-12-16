#!/usr/bin/env python3
"""Makes three compute shaders on your own PC, from your own game folder, with Larp On Arc's translator. "larc-a770 setup
--larp-on-arc DIR" calls it. Translated game shaders may not be passed on, so they are not in the download.
   own-shaders.py GAME LARP_ON_ARC SHADERS TEMP
The translator is a Windows program. It runs through Wine or umu-run, without a window and without the graphics card, in a
Windows folder of its own below TEMP, which is deleted afterwards."""
import glob, mmap, os, shutil, struct, subprocess, sys, time, zlib

# shader -> its name in the game's shaders.rpf, what it is
WANTED = {
    "a53a7977fe762268": ("indirect_light_probes:CS_IrradianceCache_Shade_823aad37_Wrapped", "indirect light"),
    "12b0005a30bc18a9": ("shadowmask:CS_GenerateShadowMasks_Raytraced_59d8d235_Wrapped", "ray-traced shadow masks"),
    "6f225b641c5b0708": ("water_shading:CS_TransmissionVolumetrics_Tiled_LocalLights_ff333313_Wrapped", "water with lamps"),
}


def stop(text):
    print("own shaders: " + text)
    sys.exit(1)


def windows(path):
    return "Z:" + os.path.realpath(path).replace("/", "\\")


def cut(archive, folder):
    """Copies the wanted shaders out of the game's archive. A record there: name, 0, kind (1 byte), n, marker, n, unpacked size
    (4 bytes each), raw deflate (n - 12 bytes)."""
    count = 0
    with open(archive, "rb") as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as m:
        for shader, (name, _) in WANTED.items():
            at = m.find(name.encode() + b"\0")
            while at >= 0:
                head = at + len(name) + 2
                n, marker, again, size = struct.unpack("<4I", m[head:head + 16])
                if marker == 0x000DDCE7 and n == again and 12 < n < 16 << 20 and size < 64 << 20:
                    data = zlib.decompressobj(-15).decompress(m[head + 16:head + 4 + n], size)
                    if len(data) == size:
                        count += 1
                        with open(f"{folder}/{shader}-{count}.bin", "wb") as out:
                            out.write(data)
                at = m.find(name.encode() + b"\0", at + 1)
    return count


def main(game, arc, shaders, temp):
    exe = next((p for d in (arc, arc + "/larp-intel-arc") for p in (d + "/AlanWake2.exe", d + "/larp.exe") if os.path.isfile(p)), None)
    if not exe:
        stop(f"no translator (AlanWake2.exe or larp.exe) in {arc}")
    runner = os.environ.get("WINE") or shutil.which("wine") or shutil.which("umu-run")
    if not runner:
        stop("neither wine nor umu-run is installed")
    archive = game + "/shaders.rpf"
    if not os.path.isfile(archive):
        stop(f"no shaders.rpf in {game}")
    shutil.rmtree(temp, ignore_errors=True)
    for d in ("in", "out", "prefix"):
        os.makedirs(f"{temp}/{d}")
    try:
        if not cut(archive, temp + "/in"):
            stop("this version of the game has other shaders")
        env = {k: v for k, v in os.environ.items() if not k.startswith(("LARP_", "LD_PRELOAD"))}
        env.update(WINEPREFIX=temp + "/prefix", WINEDEBUG="-all", WINEDLLOVERRIDES="mscoree,mshtml,winemenubuilder.exe=", GAMEID="umu-0", PROTON_VERB="run",
                   LARP_NO_ADVISOR="1", LARP_LOG="warn", LARP_GAME_DIR=windows(game), LARP_CACHE_DIR=windows(temp), LARP_SHADER_REPLACE="0",
                   LARP_INTEL_IGC="1", LARP_INTEL_FAMILY="alchemist", LARP_HOST_INTEL="1", LARP_HOST_MAX_WAVE="32", LARP_HOST_MIN_WAVE="8",
                   LARP_VIEW_LIMIT="999999", LARP_EMIT_DUMP=windows(temp + "/out"))
        start = time.time()
        with open(temp + "/log", "wb") as log:
            subprocess.run([runner, exe, "translate", windows(temp + "/in"), "--list", "--jobs", "4"], cwd=os.path.dirname(exe), env=env,
                           stdin=subprocess.DEVNULL, stdout=log, stderr=log, timeout=900)
        made = []
        for name in WANTED:
            files = glob.glob(f"{temp}/out/*__{name}__*.dxil")
            if files and os.path.getsize(files[0]) > 1000:
                shutil.copyfile(files[0], f"{shaders}/{name}.compute.dxil.new")
                os.replace(f"{shaders}/{name}.compute.dxil.new", f"{shaders}/{name}.compute.dxil")
                made.append(name)
        for name in made:
            print(f"own shaders: {name} ({WANTED[name][1]})")
        if len(made) < len(WANTED):
            tail = open(temp + "/log", "rb").read()[-600:].decode("utf-8", "replace").strip()
            stop(f"{len(WANTED) - len(made)} of {len(WANTED)} could not be made. The translator's last words:\n{tail}")
        print(f"own shaders: done in {time.time() - start:.0f} s")
    except subprocess.TimeoutExpired:
        stop("the translator did not finish within 15 minutes")
    finally:
        shutil.rmtree(temp, ignore_errors=True)


if len(sys.argv) != 5:
    sys.exit(__doc__)
main(*sys.argv[1:])
