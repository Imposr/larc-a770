#!/usr/bin/env python3
"""The game's graphics settings from outside the game: larc-a770 calls this for "settings", "set" and "preset".
They are in the engine's own file, state/.local/state/nativ64-launcher/larp-settings.ini. The menu in the game (F10) shows
and changes the same file."""
import os, re, sys

HERE = os.path.dirname(os.path.realpath(__file__))
INI = os.environ.get("LARC_A770_INI") or os.path.join(HERE, "state/.local/state/nativ64-launcher/larp-settings.ini")
ENV = os.environ.get("LARC_A770_ENV") or os.path.join(HERE, "settings.env")
COMMAND = os.environ.get("LARC_A770_COMMAND") or "./larc-a770"
# Environment values that would lock the same option in the menu: moved into the file, once.
MOVED = {"LARP_RESOLUTION": "resolution", "LARP_FRAME_RATE": "frame_rate", "LARP_FRAME_GENERATION": "frame_generation"}
# The menu's own names for the parts of the output size that it offers and that make a clean picture.
MODES = {"0.6666667": "quality", "1": "native"}
PICTURE = {"resolution", "frame_rate", "frame_generation", "upscaler_mode", "scaling_mode", "upscaler_sharpening", "motion_blur", "taa", "gamma"}
# Render height: part of the output's size, the title's own scaling_mode. Other sizes make speckles (larc's finding).
RENDER = {"1080": {"576": ("0.5333333", "2/3"), "720": ("0.6666667", "2/3"), "864": ("0.8", "4/5"), "1080": ("1", "1/1")},
          "1440": {"720": ("0.5", "1/2"), "864": ("0.6", "2/3"), "1008": ("0.7", "3/4"), "1440": ("1", "1/1")}}
BAD = {("global_illumination_quality", "low"): "crashes the game", ("local_shadow_quality", "ultra"): "hangs Arc cards"}
LOW = {"shadow_particle_shadows": "off", "directional_shadow_quality": "low", "volumetrics_quality": "low", "lod_scale": "0.75",
       "grass_lod": "0.5", "reflection_quality": "low", "tree_quality": "low", "water_quality": "low", "particle_quality": "low"}
HIGH = {"directional_shadow_quality": "high", "local_shadow_quality": "high", "shadow_long_shadows": "on", "lighting_quality": "ultra",
        "reflection_quality": "ultra", "vehicle_max_texture_quality": "ultra", "pom_quality": "ultra", "decal_quality": "ultra",
        "tex_lod_scale_global": "2", "tree_tessellation_enabled": "on"}
PRESETS = {"low": (LOW, "lowest"), "medium": ({}, "720"), "high": (HIGH, "720")}


def stop(text):
    sys.exit("larc-a770: " + text)


def read(path):
    try:
        return open(path, encoding="utf-8", errors="replace").read()
    except OSError:
        return ""


def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path + ".new", "w", encoding="utf-8") as f:
        f.write(text)
    os.replace(path + ".new", path)


def options(text):
    """key -> (value, allowed values or None, what it does), in the file's order"""
    found, about, values = {}, "", None
    for line in text.splitlines():
        if line.startswith("; Values: "):
            values = [v.strip() for v in line[10:].split(". Takes effect")[0].split(",")]
        elif line.startswith("; "):
            about = line[2:]
        elif m := re.match(r"\s*([a-z0-9_]+)\s*=\s*([^;#]*)", line):
            found[m[1]] = (m[2].strip(), values, about)
            about, values = "", None
    return found


def put(text, key, value):
    line = re.compile(rf"^(\s*{re.escape(key)}\s*=\s*)[^;#\n]*", re.M)
    if line.search(text):
        return line.sub(lambda m: m[1] + value, text, count=1)
    section = "[picture]" if key in PICTURE else "[untested]"
    if section not in text:
        text += ("\n" if text and not text.endswith("\n") else "") + section + "\n"
    return text.replace(section + "\n", f"{section}\n{key} = {value}\n", 1)


def env_value(name):
    m = re.findall(rf"^{name}=(.*)$", read(ENV), re.M)
    return m[-1].strip() if m else ""


def move():
    """Called before each start: what would lock the menu goes into the file, unless the file has a value of its own.
    A value chosen in the menu that stops the game from running is taken back, or it would never start again.
    The engine writes the complete file only if there is none, so nothing is done before its first start."""
    if not os.path.isfile(INI):
        return
    text, env = read(INI), read(ENV)
    have = options(text)
    for (key, value), what in BAD.items():
        if have.get(key, ("",))[0] == value:
            text = put(text, key, "default")
            print(f"{key} is back at default: {value} {what}")
    part = env_value("LARP_UPSCALER_SCALE")
    if part in MODES:
        if have.get("upscaler_mode", ("default",))[0] == "default":
            text = put(text, "upscaler_mode", MODES[part])
        env = re.sub(r"^LARP_UPSCALER_SCALE=.*\n?", "", env, flags=re.M)
    for name, key in MOVED.items():
        value = env_value(name)
        if value:
            if have.get(key, ("default",))[0] == "default":
                text = put(text, key, value)
            env = re.sub(rf"^{name}=.*\n?", "", env, flags=re.M)
    if text != read(INI):
        write(INI, text)
    if env != read(ENV):
        write(ENV, env)


def render(height):
    out = options(read(INI)).get("resolution", ("default",))[0]
    sizes = RENDER["1440" if out.endswith("x1440") else "1080"]
    if height == "lowest":
        height = next(iter(sizes))
    if height not in sizes:
        stop(f"render height {height} is not offered for this output size: {', '.join(sizes)}")
    part, mode = sizes[height]
    env = re.sub(r"^LARP_UPSCALER_SCALE=.*\n?", "", read(ENV), flags=re.M)
    if part not in MODES:  # the menu has no such size: from outside, which locks the menu's "Upscaler mode"
        env = env.rstrip("\n") + f"\nLARP_UPSCALER_SCALE={part}\n"
    write(ENV, env)
    write(INI, put(put(read(INI), "upscaler_mode", MODES.get(part, "default")), "scaling_mode", mode))
    free = " or ".join(h for h, v in sizes.items() if v[0] in MODES)
    print(f"render height: {height}" + ("" if part in MODES else f" (locks the menu's upscaler mode until you set {free})"))


def height_now():
    have = options(read(INI))
    tall = 1440 if have.get("resolution", ("",))[0].endswith("x1440") else 1080
    part = env_value("LARP_UPSCALER_SCALE") or {v: k for k, v in MODES.items()}.get(have.get("upscaler_mode", ("",))[0])
    return f"{min(tall, round(tall * float(part) / 16) * 16)}" if part else "as the menu's upscaler mode says"


def change(key, value):
    if key == "render":
        return render(value)
    text = read(INI)
    have = options(text)
    if key not in have:
        stop(f"no option called {key}" + ("" if len(have) > 20 else ": the game writes the full list at its first start"))
    allowed = have[key][1]
    if allowed and value not in allowed:
        stop(f"{key} takes: {', '.join(allowed)}")
    if (key, value) in BAD:
        stop(f"{key} = {value} {BAD[key, value]}")
    write(INI, put(text, key, value))
    print(f"{key} = {value}")


def preset(name):
    if name not in PRESETS:
        stop("presets: " + ", ".join(PRESETS))
    text, (values, height) = read(INI), PRESETS[name]
    for key in sorted({*LOW, *HIGH}):
        if key in values or options(text).get(key, ("default",))[0] != "default":
            text = put(text, key, values.get(key, "default"))
    write(INI, text)
    render(height)
    print(f"preset: {name}")


def show(word):
    have = options(read(INI))
    if not have:
        stop("no settings yet: the game writes them at its first start")
    print(f"render = {height_now()}   (height the game draws at, before XeSS)")
    for key, (value, allowed, _) in have.items():
        if word == "all" or word in key and (word or value != "default"):
            print(f"{key} = {value}" + (f"   ({', '.join(allowed)})" if word and allowed else ""))
    if not word:
        print(f"Everything else is at default. All options with their values: {COMMAND} settings all, or a part of a name, such as shadow")


args = sys.argv[1:] or ["show"]
if args[0] in ("set", "preset") and not os.path.isfile(INI):
    stop("no settings yet: the game writes them at its first start")
if args[0] == "move":
    move()
elif args[0] == "set" and len(args) == 3:
    change(args[1], args[2])
elif args[0] == "preset" and len(args) == 2:
    preset(args[1])
elif args[0] == "show" and len(args) <= 2:
    show(args[1] if len(args) == 2 else "")
else:
    stop("usage: settings [all | part of a name], set NAME VALUE, preset low | medium | high")
