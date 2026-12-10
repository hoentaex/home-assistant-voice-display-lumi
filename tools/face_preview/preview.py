#!/usr/bin/env python3
"""LUMI-CUSTOM: Vorschau des Gesichts ohne Geraet.

Liest Widgets und Animations-Lambda aus packages/*.yaml, uebersetzt sie mit der
LVGL-Version des letzten ESPHome-Builds und schreibt ein Video und ein
Uebersichtsbild, dazu je Emotion ein Bild fuer die README. Braucht clang, ffmpeg
und einen vorherigen `esphome compile`.

    ~/.venvs/esphome-lumi/bin/python tools/face_preview/preview.py AUSGABEORDNER
"""
import concurrent.futures
import pathlib
import re
import subprocess
import sys

import yaml
from PIL import Image, ImageDraw

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent.parent
BUILD = pathlib.Path.home() / ".cache/esphome-lumi/build/lumi"
LVGL = BUILD / "managed_components/lvgl__lvgl"
WORK = pathlib.Path.home() / ".cache/esphome-lumi/face_preview"
W = 466

# Name, Phase, result_kind, Wetter-Emotion (Nummer in emotions.h), Takte zu 33 ms
SCENES = [
    ("neutral", 1, 0, 0, 60),
    ("listening", 2, 0, 0, 90),
    ("thinking", 3, 0, 0, 80),
    ("talking", 4, 0, 0, 80),
    ("happy", 5, 2, 0, 70),
    ("neutral", 1, 0, 0, 50),
    ("listening", 2, 0, 0, 45),
    ("confused", 11, 0, 0, 80),
    ("neutral", 1, 0, 0, 45),
    ("weather_sunny", 5, 3, 7, 110),
    ("weather_cloudy", 5, 3, 8, 110),
    ("weather_rain", 5, 3, 9, 110),
    ("weather_snow", 5, 3, 10, 130),
    ("weather_fog", 5, 3, 11, 110),
    ("neutral", 1, 0, 0, 45),
    ("sleepy", 5, 4, 0, 330),
    ("neutral", 1, 0, 0, 45),
]


class Loader(yaml.SafeLoader):
    pass


Loader.add_multi_constructor("!", lambda l, s, n: getattr(n, "value", None))


def load(name):
    return yaml.load((ROOT / name).read_text(), Loader)


def generate():
    subs = {k: str(v) for k, v in load("common-substitutions.yaml").items()}

    def sub(text):
        return re.sub(r"\$\{(\w+)\}", lambda m: subs[m.group(1)], str(text))

    ui = load("packages/ui.yaml")
    page = next(p for p in ui["lvgl"]["pages"] if p["id"] == "page_face")
    out = ["static void create_widgets(lv_obj_t *page) {"]
    for widget in page["widgets"]:
        o = {k: sub(v) for k, v in widget["obj"].items()}
        n = o["id"]
        opa = int(o["shadow_opa"].rstrip("%")) * 255 // 100
        out += [
            f"  {n} = lv_obj_create(page); lv_obj_remove_style_all({n});",
            f"  lv_obj_set_size({n}, {o['width']}, {o['height']});",
            f"  lv_obj_align({n}, LV_ALIGN_CENTER, {o['x']}, {o['y']});",
            f"  lv_obj_set_style_radius({n}, {o['radius']}, 0);",
            f"  lv_obj_set_style_bg_color({n}, lv_color_hex({o['bg_color']}), 0);",
            f"  lv_obj_set_style_bg_opa({n}, 255, 0);",
            f"  lv_obj_set_style_shadow_width({n}, {o['shadow_width']}, 0);",
            f"  lv_obj_set_style_shadow_color({n}, lv_color_hex({o['shadow_color']}), 0);",
            f"  lv_obj_set_style_shadow_opa({n}, {opa}, 0);",
        ]
        if o.get("hidden") == "True":
            out.append(f"  lv_obj_add_flag({n}, LV_OBJ_FLAG_HIDDEN);")
    out.append("}")

    tick = next(
        i["then"][0]["if"]["then"][0]["lambda"]
        for i in ui["interval"]
        if "lumi::face.draw" in str(i)
    )
    pick = next(
        s for s in load("packages/lumi_emotions.yaml")["script"]
        if s["id"] == "lumi_pick_emotion"
    )["then"][0]["lambda"]
    out += ["static void pick_emotion() {", sub(pick), "}"]
    out += ["static void face_tick() {", sub(tick), "}"]
    (WORK / "generated.h").write_text("\n".join(out))


def build():
    WORK.mkdir(parents=True, exist_ok=True)
    generate()
    conf = (BUILD / "src/lv_conf.h").read_text()
    conf = re.sub(r"#define LV_(COLOR_DEPTH|COLOR_16_SWAP|USE_STDLIB_MALLOC|DRAW_SW_SUPPORT_XRGB8888) .*", "", conf)
    conf += (
        "\n#define LV_COLOR_DEPTH 32\n#define LV_DRAW_SW_SUPPORT_XRGB8888 1"
        "\n#define LV_USE_STDLIB_MALLOC LV_STDLIB_CLIB\n"
    )
    conf_file = WORK / "lv_conf.h"
    if not conf_file.exists() or conf_file.read_text() != conf:
        conf_file.write_text(conf)
    flags = ["-O2", "-w", "-DLV_CONF_INCLUDE_SIMPLE", "-DLV_LVGL_H_INCLUDE_SIMPLE",
             f"-I{WORK}", f"-I{LVGL}", f"-I{ROOT / 'lumi'}"]
    objects = []

    def compile_one(src):
        obj = WORK / "obj" / (str(src.relative_to(LVGL)).replace("/", "_") + ".o")
        obj.parent.mkdir(exist_ok=True)
        if not obj.exists() or obj.stat().st_mtime < conf_file.stat().st_mtime:
            subprocess.run(["clang", *flags, "-c", src, "-o", obj], check=True)
        return obj

    with concurrent.futures.ThreadPoolExecutor(8) as pool:
        objects = list(pool.map(compile_one, sorted((LVGL / "src").rglob("*.c"))))
    subprocess.run(["clang++", "-std=c++20", *flags, HERE / "main.cpp", *objects,
                    "-o", WORK / "preview"], check=True)


def main():
    target = pathlib.Path(sys.argv[1])
    target.mkdir(parents=True, exist_ok=True)
    build()
    raw = WORK / "frames.rgb"
    subprocess.run([WORK / "preview", raw, *[f"{p}:{k}:{w}:{n}" for _, p, k, w, n in SCENES]], check=True, timeout=240)
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "bgr0",
                    "-s", f"{W}x{W}", "-r", "30", "-i", raw, "-pix_fmt", "yuv420p",
                    target / "lumi-emotionen.mp4"], check=True)

    data = raw.read_bytes()
    size = W * W * 4

    def frame(i):
        img = Image.frombytes("RGBX", (W, W), data[i * size:(i + 1) * size], "raw", "BGRX").convert("RGB")
        mask = Image.new("L", (W, W), 0)
        ImageDraw.Draw(mask).ellipse((0, 0, W - 1, W - 1), fill=255)
        return Image.composite(img, Image.new("RGB", (W, W), (48, 48, 52)), mask)

    # Einzelbilder mit durchsichtigem Rand. Muede: halb geschlossene Lider
    faces = target / "faces"
    faces.mkdir(exist_ok=True)
    start, done = 0, set()
    for name, _, _, _, n in SCENES:
        if name not in done:
            done.add(name)
            t = n // 2 if name in ("neutral", "sleepy") else n - 5
            img = frame(start + t).resize((240, 240), Image.LANCZOS).convert("RGBA")
            mask = Image.new("L", (960, 960), 0)
            ImageDraw.Draw(mask).ellipse((2, 2, 957, 957), fill=255)
            img.putalpha(mask.resize((240, 240), Image.LANCZOS))
            img.save(faces / f"{name}.png", optimize=True)
        start += n

    # Uebersicht: je Emotion Uebergang (Takt 3, 7) und zwei spaetere Bilder
    seen, rows, start = set(), [], 0
    for name, _, _, _, n in SCENES:
        if name not in seen:
            seen.add(name)
            rows.append((name, [frame(start + t) for t in (3, 7, n // 2, n - 5)]))
        start += n
    s = 280
    sheet = Image.new("RGB", (4 * s, len(rows) * (s + 24)), (48, 48, 52))
    draw = ImageDraw.Draw(sheet)
    for r, (name, images) in enumerate(rows):
        draw.text((8, r * (s + 24) + 6), name, fill=(255, 255, 255))
        for c, img in enumerate(images):
            sheet.paste(img.resize((s, s)), (c * s, r * (s + 24) + 24))
    sheet.save(target / "lumi-emotionen.png")


main()
