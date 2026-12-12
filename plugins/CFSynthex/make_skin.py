# SPDX-License-Identifier: GPL-3.0-only
"""Generate the CFSynthex skin for the MPC's 1280 × 628 plugin content area."""
import argparse
import csv
import hashlib
import os
import json
import math
import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont

PROJECT = Path(__file__).resolve().parent
sys.path.insert(0, str(PROJECT.parents[1] / "tools"))
import gen_ui as ui

TEXT = "ffe8dfc7"
DARK = "ff222121"
PAPER = "#e8dfc7"
CENTRE = "horizontallyCentred verticallyCentred"
LEFT = "left verticallyCentred"
FRAMES = 41
FADER_FRAMES = 31
WIDTH, HEIGHT = 1280, 628

FX = [
    ("Chorus", "ch_"), ("Scintilla Reverb", "rv_"), ("TapeDelay2", "tape_"),
    ("BBD Delay", "bbd_"), ("Greyhole", "grey_"), ("Flanger", "flange_"),
    ("ChowPhaser", "phaser_"), ("Diffuse Echo", "diffuse_"), ("Space Mod", "space_"),
]

def b(rect):
    return " ".join(map(str, rect))


def visibility(handle, step, count):
    return [f"IndexedEnabling/{step}/{count}/{handle}"]


def entry(name, widget, data, rect, conditions=None, focus="No", remap=()):
    return ui.entry(name, widget, data, b(rect), focus, "Hide" if conditions else "Show",
                    "Always", remap=remap, invalidating=conditions)


def label(text, rect, size=29, colour=TEXT, justify=CENTRE, handle=None, conditions=None):
    if handle is None:
        art = {"text": text, "size": size, "colour": colour, "justify": justify}
        return entry(text, "_caption", art, rect, conditions)
    data = ui.label_data("Value" if handle else "Text", colour, size, justify,
                         None if handle else text)
    if handle:
        data[-1] = ("handleName", handle)
    return entry(text, "Label", data, rect, conditions)


def image(name, filename, rect, conditions=None):
    return entry(name, "Image", {"version": 2, "imageType": "Regular", "colour": "0", "image": filename},
                 rect, conditions)


def button(name, handle, step, count, rect, conditions=None, small=False, plain=False, artwork=None):
    prefix = "mini" if small else "cap"
    off = artwork or f"{prefix}-off.png"
    on = off if plain else f"{prefix}-on.png"
    data = ui.button_data(on, off, step, count)
    data = ui.Obj((key, handle if key == "handleName" else value) for key, value in data)
    return entry(name, "Button", data, rect, conditions, "Yes")


def cap(children, name, handle, step, count, x, y, *, small=False, conditions=None, plain=False, size=None):
    w, h = size or ((48, 38) if small else (130, 52))
    rect = (x, y, w, h)
    children.append(button(name, handle, step, count, rect, conditions, small, plain))
    dict(dict(children[-1])["componentData"])["data"].extend((("_legend", name), ("_plain", plain)))


def draw_assets(out):
    # Every box is stretched at load time; keep the bezel thin in its source.
    outline = Image.new("RGBA", (460, 360))
    d = ImageDraw.Draw(outline)
    d.rectangle((2, 2, 457, 357), outline="#bcb4a3", width=1)
    d.rectangle((3, 3, 456, 356), outline="#181717", width=1)
    outline.save(out / "section.png")
    for selected in (False, True):
        row = Image.new("RGBA", (574, 52))
        d = ImageDraw.Draw(row)
        d.rounded_rectangle((0, 0, 573, 51), 5, fill="#4b4235" if selected else "#1c1a19",
                            outline="#e8dfc7" if selected else "#746b5d")
        d.ellipse((16, 22, 24, 30), fill="#ed392b" if selected else "#584b40")
        row.save(out / f"preset-{'on' if selected else 'off'}.png")
    
    rng = random.Random(821)
    metal = Image.new("RGB", (WIDTH, HEIGHT))
    pixels = []
    for y in range(HEIGHT):
        light = 35 + round(12 * (1 - y / HEIGHT))
        for x in range(WIDTH):
            if x < 14 or x >= WIDTH - 14:
                grain = round(10 * math.sin(x * 1.95) + 3 * math.sin(y * 0.19)) + rng.randint(-4, 4)
                pixels.append((91 + grain, 55 + grain, 32 + grain))
            else:
                grain = rng.randint(-7, 7)
                pixels.append((light + grain, light + grain, light + grain + 1))
    metal.putdata(pixels)
    d = ImageDraw.Draw(metal)
    d.line((14, 0, 14, HEIGHT - 1), fill="#13100e", width=3)
    d.line((WIDTH - 15, 0, WIDTH - 15, HEIGHT - 1), fill="#13100e", width=3)
    logo = Image.open(PROJECT / "artwork" / "wordmark.png").convert("RGBA")
    box = logo.getchannel("A").point(lambda n: 255 if n >= 32 else 0).getbbox()
    logo = logo.crop(box)
    logo.thumbnail((460, 54), Image.Resampling.LANCZOS)
    metal.paste(logo, (36, 11), logo)
    d.line((26, 78, WIDTH - 27, 78), fill="#746c60", width=1)
    metal.save(out / "panel.png")

    photo = Image.open(PROJECT / "artwork" / "synthex.jpg").convert("RGB")
    photo = photo.resize((1090, round(photo.height * 1090 / photo.width)), Image.Resampling.LANCZOS)
    photo.thumbnail((1090, 416), Image.Resampling.LANCZOS)
    plate = Image.new("RGB", (1152, 430), "#181615")
    plate.paste(photo, ((plate.width - photo.width) // 2, (plate.height - photo.height) // 2))
    plate.save(out / "synthex-home.png")
    Image.blend(plate, Image.new("RGB", plate.size, "#100e0d"), 0.78).save(out / "synthex-home-dim.png")

    frame = Image.new("RGBA", (1174, 524))
    ImageDraw.Draw(frame).rounded_rectangle((0, 0, 1173, 523), 9, fill="#211e1b", outline=PAPER, width=2)
    frame.save(out / "browser-frame.png")

    picker = Image.new("RGBA", (625, 52))
    ImageDraw.Draw(picker).rounded_rectangle((0, 0, 624, 51), 6, fill="#181613", outline="#8a7866", width=2)
    picker.save(out / "home-picker.png")
    for lit in (False, True):
        segment = Image.new("RGBA", (180, 48))
        ImageDraw.Draw(segment).rounded_rectangle((0, 0, 179, 47), 6,
            fill="#e4d5b6" if lit else "#141414", outline=PAPER, width=2)
        segment.save(out / f"segment-{'on' if lit else 'off'}.png")

    for prefix, dims in (("cap", (130, 52)), ("mini", (48, 38))):
        w, h = dims
        for lit in (False, True):
            cap_img = Image.new("RGBA", dims)
            shadow = ImageDraw.Draw(cap_img)
            shadow.rounded_rectangle((2, 1, w - 2, h - 2), 5, fill="#171411", outline="#605446")
            shadow.rounded_rectangle((6, 3, w - 7, h - 6), 4, fill="#c4b28a", outline="#f5edda")
            for y in range(6, h - 10):
                tone = int(244 - 37 * (y - 6) / (h - 15))
                shadow.line((8, y, w - 9, y), fill=(tone, tone - 6, tone - 18))

            cap_img.save(out / f"{prefix}-{'on' if lit else 'off'}.png")

    for black, dims in ((False, (22, 72)), (True, (14, 45))):
        w, h = dims
        strip = Image.new("RGBA", (w, 2 * h))
        d = ImageDraw.Draw(strip)
        for lit in (0, 1):
            base = (255, 127, 119) if lit else ((35, 35, 36) if black else (238, 229, 207))
            for y in range(h):
                shade = 1.0 - 0.20 * y / h
                d.line((1, lit * h + y, w - 2, lit * h + y), fill=tuple(int(c * shade) for c in base))
            d.line((1, lit * h, 1, (lit + 1) * h - 2), fill="#77736d")
            d.line((w - 2, lit * h, w - 2, (lit + 1) * h - 2), fill="#181719")
        strip.save(out / f"key-{'black' if black else 'white'}.png")

    size = 86
    origin = size / 2
    def polar(angle, radius, y_offset=0):
        return origin + radius * math.sin(angle), origin - radius * math.cos(angle) + y_offset
    for silver in (False, True):
        sheet = Image.new("RGBA", (size, size * FRAMES))
        for i in range(FRAMES):
            frame = Image.new("RGBA", (size, size))
            sd = ImageDraw.Draw(frame)
            sd.ellipse((14, 19, 76, 78), fill=(0, 0, 0, 210))
            frame = frame.filter(ImageFilter.GaussianBlur(3))
            d = ImageDraw.Draw(frame)
            for mark in range(19):
                angle = math.radians(-135 + mark * 15)
                d.line([polar(angle, 35), polar(angle, 40 if mark % 3 == 0 else 38)],
                       fill=PAPER, width=1)
            d.ellipse((13, 17, 74, 75), fill="#141413", outline="#5d5750")
            for rib in range(24):
                angle = math.radians(rib * 15)
                d.line([polar(angle, 26, 7), polar(angle, 29, 7)], fill="#6a6359", width=1)
            for y in range(14, 70):
                radius = math.sqrt(max(0, 28**2 - (y - 42)**2))
                for x in range(int(43 - radius), int(43 + radius)):
                    if silver:
                        tone = int(154 + 48 * math.sin(3 * math.atan2(y - 42, x - 43)) - 0.38 * (y - 42))
                    else:
                        tone = max(20, int(48 - 0.50 * (y - 42) - 0.29 * (x - 43)))
                    d.point((x, y), fill=(tone, tone, tone))
            d.arc((15, 14, 71, 70), 185, 300, fill="#8b857c")
            angle = math.radians(-135 + 270 * i / (FRAMES - 1))
            d.line([polar(angle, 13, -1), polar(angle, 24, -1)], fill="#fbf1d6", width=3)
            sheet.paste(frame, (0, i * size))
        name = "knob-silver" if silver else "knob"
        sheet.save(out / (name + ".png"))
        compact = Image.new("RGBA", (62, 62 * FRAMES))
        for i in range(FRAMES):
            cell = sheet.crop((0, i * size, size, (i + 1) * size))
            compact.paste(cell.resize((62, 62), Image.Resampling.LANCZOS), (0, i * 62))
        compact.save(out / (name + "-small.png"))

    strip = Image.new("RGBA", (42, 250 * FADER_FRAMES))
    for frame in range(FADER_FRAMES):
        sprite = Image.new("RGBA", (42, 250))
        d = ImageDraw.Draw(sprite)
        d.rounded_rectangle((15, 12, 26, 235), 4, fill="#0b0a09", outline="#605e57")
        for y in range(19, 239, 22):
            d.line((3, y, 9, y), fill=PAPER)
            d.line((33, y, 39, y), fill=PAPER)
        y = 221 - round(frame * 195 / (FADER_FRAMES - 1))
        d.rounded_rectangle((6, y - 9, 37, y + 9), 3, fill="#201e1b")
        for dy in range(-7, 6):
            tone = 186 - 6 * abs(dy + 4)
            d.line((8, y + dy, 34, y + dy), fill=(tone, tone, tone - 3))
        d.line((9, y, 33, y), fill="#efdfb6")
        strip.paste(sprite, (0, 250 * frame))
    strip.save(out / "fader.png")


def read_controls(params):
    rows = [line for line in (PROJECT / "src" / "panel.inc").read_text().splitlines()
            if line.startswith("CF_")]
    parsed = {}
    part_start = 5 + len(rows) + 11 + 88
    for i, line in enumerate(rows):
        macro, args = line[:-1].split("(", 1)
        group, ident, name, *fields = next(csv.reader([args], skipinitialspace=True))
        base = params[i + 5]
        if base.name != name:
            raise ValueError(f"Parameter {i + 5} should be {name!r}, got {base.name!r}")
        handles = [base.handle]
        if fields[0].startswith(("L.", "C.")) or fields[0] == "releaseOverride[layer]":
            handles = [params[part_start].handle, params[part_start + 1].handle]
            if params[part_start].name != name + " Upper" or params[part_start + 1].name != name + " Lower":
                raise ValueError(f"Independent layer parameter order mismatch: {name}")
            part_start += 2
        choices = ["Patch", *fields[-1].split("|")] if macro == "CF_ENUM" else None
        parsed[ident] = (group, name, handles, choices)
    wave_start = part_start + 27
    for osc in range(2):
        name = f"DCO {osc + 1} Panel Wave"
        upper, lower = params[wave_start + osc], params[wave_start + 2 + osc]
        if upper.name != name + " Upper" or lower.name != name + " Lower":
            raise ValueError(f"Invalid DCO binding for {name}")
        parsed[f"dco{osc + 1}wave"] = ("OSC", "Waveform", [upper.handle, lower.handle],
                                      ["Patch", "Triangle", "Saw", "Square", "Pulse", "Cross PWM"])
    if wave_start + 18 != len(params):
        raise ValueError("Unmapped parameters. Build the native binary and regenerate params.json.")
    return parsed, 5 + len(rows), part_start


class Skin:
    def __init__(self, params, programs):
        self.params = params
        self.programs = programs
        self.controls, self.extra, self.seq_page = read_controls(params)
        self.tabs = []
        self.focus_components = {}
        self.qmaps = []
        self.replacements = {}
        self.panel_handle = self.param(self.extra + 1)
        self.upper = self.param(1)
        self.lower = self.param(self.extra)
        self.replacements.update({self.upper: programs, self.lower: ["Follow Upper", *programs],
                                  self.panel_handle: ["Upper", "Lower"]})
        self.nav = dict(zip(("home", "program", "banks", "fx", "panel", "upper_pick", "lower_pick",
                              "apply_upper", "apply_lower"),
                            (self.param(self.seq_page + 18 + i) for i in range(9))))
        for name, labels in (("home", ["Home", "Timbres"]),
                             ("program", ["Program", "Upper", "Lower"]),
                             ("banks", [f"Bank {i + 1}" for i in range(8)]),
                             ("fx", ["FX", *[name for name, _ in FX]]),
                             ("panel", ["OSC", "FILTER", "ENV", "LFO"]),
                             ("upper_pick", programs), ("lower_pick", ["Follow Upper", *programs])):
            self.replacements[self.nav[name]] = labels

    def param(self, i):
        return self.params[i].handle

    def tab(self, name, fn, sub, children, qhandles=()):
        root = [image("metal", "panel.png", (0, 0, WIDTH, HEIGHT)), *children]
        self.tabs.append({"version": 1, "tabName": name, "fnKeyIndex": fn, "fnKeySubIndex": sub,
                          "componentDefinition": ui.component_definition([], root, DARK),
                          "qlinkBoundsData": []})
        if not qhandles:
            knobs = [dict(dict(child)["componentData"])["data"] for child in children
                     if dict(dict(child)["componentData"])["type"] == "Knob"]
            ordered = list(dict.fromkeys(dict(knob)["handleName"] for knob in knobs))
            param_names = {param.handle: param.name for param in self.params}
            lower = [h for h in ordered if param_names[h].endswith(" Lower")]
            upper = [h for h in ordered if param_names[h].endswith(" Upper")]
            shared = [h for h in ordered if h not in upper and h not in lower]
            if upper and lower:
                qhandles = upper[:8] + [None] * (8 - min(len(upper), 8)) + lower[:8]
                qhandles += shared[:16 - len(qhandles)]
            else:
                qhandles = ordered[:16]
        assigned = {ui.slot_qlink(*divmod(i, 4)): int(h.split()[-1])
                    for i, h in enumerate(qhandles[:16]) if h}
        self.qmaps.append({"Tab": fn + 1, "SubTab": sub + 1, "Bank Direction": "RowTopDown",
                           "Q-Links": {f"Q-Link {i}": assigned.get(i, -1) for i in range(1, 17)}})

    def heading(self, name):
        return label(name, (590, 9, 647, 57), 36, justify="right verticallyCentred")

    def pane(self, children, name, contents, conditions):
        # On the Key 61, the old custom component bound to Invalid was hidden
        # in its entirety. Use concrete widgets and real VST selector handles.
        for widget in contents:
            box = widget[-1][1]
            existing = dict(box).get("additionalInvalidatingHandles", [])
            updated = ui.Obj((k, 2 if k == "version" else ("Hide" if k == "showWhenDataModelInvalid" else v))
                             for k, v in box if k != "additionalInvalidatingHandles")
            updated.append(("additionalInvalidatingHandles", [*conditions, *existing]))
            widget[-1] = ("bounds", updated)
            children.append(widget)

    def dial(self, children, name, handle, rect, conditions=None, silver=False):
        x, y, w, h = rect
        size = 62 if h < 140 else 86
        pic = "knob-silver" if silver else "knob"
        pic += "-small.png" if size == 62 else ".png"
        children.append(label(name, (x, y, w, 25), 20, conditions=conditions))
        data = ui.knob_filmstrip_data(pic, FRAMES)
        data[-1] = ("handleName", handle)
        children.append(entry(name, "Knob", data, (x + (w - size) // 2, y + 24, size, size), conditions, "Yes"))
        children.append(label(name + " value", (x, y + size + 24, w, 24),
                              20, handle=handle, conditions=conditions))

    def parameter(self, children, ident, rect, layer=None):
        _, name, handles, choices = self.controls[ident]
        x, y, w, h = rect
        if len(handles) == 2 and layer is not None:
            handles = [handles[layer]]
        for part, handle in enumerate(handles):
            conditions = visibility(self.panel_handle, part, 2) if len(handles) == 2 else None
            if choices:
                self.replacements[handle] = choices
                if choices == ["Patch", "Go"]:
                    cap(children, name, handle, 1, 1, x + (w - 130) // 2, y + 39, conditions=conditions)
                    continue
                children.append(label(name, (x, y, w, 25), 20, conditions=conditions))
                count = len(choices)
                # Increase area while preserving each section's available width and height.
                columns = min(count, max(1, w // 78))
                if h < 110:
                    columns = min(count, max(1, w // 55))
                rows = math.ceil(count / columns)
                key_width = min(124, w // columns - 4)
                key_height = max(25, min(79, (h - 32) // rows - 4))
                for i, choice in enumerate(choices):
                    row, col = divmod(i, columns)
                    short = {"Patch": "P", "Triangle": "TRI", "Square": "SQR", "Cross PWM": "X-PWM", "Pulse": "PUL",
                             "Portamento": "PORT", "Ramp Down": "R DN", "Ramp Up": "R UP",
                             "Real Time": "LIVE", "Single": "SNG", "Double": "DBL"}.get(choice, choice[:5])
                    pitch = key_width + 4
                    bx = x + (w - columns * pitch) // 2 + col * pitch
                    cap(children, short, handle, i, count, bx, y + 30 + row * (key_height + 4),
                        small=True, conditions=conditions, size=(key_width, key_height))
            else:
                self.dial(children, name, handle, rect, conditions,
                          name in ("Master Tune", "Frequency", "Gate"))

    def browser(self, name, local, panes, *, is_lower=False):
        candidate = self.nav["lower_pick" if is_lower else "upper_pick"]
        apply = self.nav["apply_lower" if is_lower else "apply_upper"]
        children = [image("Browser frame", "browser-frame.png", (53, 92, 1174, 524)),
                    label("PRESET BROWSER  /  " + name, (608, 10, 605, 56), 29)]
        self.section(children, "BANCOS", (65, 110, 201, 435))
        self.section(children, "LISTA DE TIMBRES", (278, 110, 934, 435))
        cap(children, "Voltar", local, 0, panes, 793, 564, plain=True)
        cap(children, "Aplicar", apply, 1, 1, 1087, 564, plain=True)
        bank = self.nav["banks"]
        for i in range(8):
            group, number = divmod(i, 4)
            x, y = 67 + 49 * number, 174 + 104 * group
            cap(children, str(number + 1), bank, i, 8, x, y, small=True, size=(48, 62))
        children.extend([
            label("ROM", (78, 137, 180, 34), 23, justify=LEFT),
            label("MEMÓRIAS", (78, 240, 180, 34), 23, justify=LEFT),
            label("Pré-seleção", (78, 381, 176, 28), 21, justify=LEFT),
            label("Pré-seleção", (78, 412, 176, 58), 19, justify=LEFT, handle=candidate),
        ])
        if is_lower:
            cap(children, "Follow Upper", candidate, 0, 81, 78, 330)
        offset = int(is_lower)
        for i, title in enumerate(self.programs):
            bank_index, item = divmod(i, 10)
            conditions = visibility(bank, bank_index, 8)
            x, y = 287, 140 + item * 39
            data = ui.button_data("preset-on.png", "preset-off.png", i + offset, 80 + offset)
            data = ui.Obj((key, candidate if key == "handleName" else value) for key, value in data)
            children.append(entry(title, "Button", data, (x, y, 914, 37), conditions, "Yes"))
            data.append(("_preset", f"{i+1:03d}      {title}"))
        return children

    def home(self):
        local = self.nav["home"]
        children = []
        main = [image("Instrument photo", "synthex-home.png", (64, 88, 1152, 430))]
        main.append(button("Timbres", local, 1, 2, (751, 12, 477, 52), plain=True, artwork="home-picker.png"))
        main.append(label("Timbre", (771, 12, 380, 52), 27, handle=self.upper, justify=LEFT))
        main.append(label("TIMBRES  ▾", (1151, 12, 73, 52), 14))
        white = 0
        white_keys, black_keys = [], []
        for note in range(21, 109):
            is_black = note % 12 in (1, 3, 6, 8, 10)
            x = 68 + white * 22
            rect = (x - 7, 533, 14, 45) if is_black else (x, 533, 22, 72)
            layer = black_keys if is_black else white_keys
            layer.append(entry(f"Note {note}", "Image",
                               {"version": 2, "imageType": "FilmStrip", "colour": "0",
                                "image": "key-black.png" if is_black else "key-white.png",
                                "numFrames": 2, "handleName": self.param(self.extra + 11 + note - 21),
                                "animated": False}, rect))
            white += not is_black
        if white != 52:
            raise ValueError("A 88-key keyboard must have 52 white keys")
        main += white_keys + black_keys
        main += [label("A0", (26, 552, 42, 40), 18), label("C8", (1212, 552, 42, 40), 18)]
        self.pane(children, "home normal", main, visibility(local, 0, 2))
        browser = [image("Dimmed instrument", "synthex-home-dim.png", (64, 88, 1152, 430))]
        browser += self.browser("UPPER", local, 2)
        self.pane(children, "home presets", browser, visibility(local, 1, 2))
        self.tab("HOME", 0, 0, children, [self.upper])

    def program(self):
        local = self.nav["program"]
        children = []
        main = [self.heading("PROGRAM")]
        for side, title, handle in ((0, "Upper", self.upper), (1, "Lower", self.lower)):
            y = 100 + side * 63
            cap(main, title, self.panel_handle, side, 2, 44, y, size=(151, 58))
            main.append(label(title, (200, y, 780, 52), 29, justify=LEFT, handle=handle))
            cap(main, "Timbres", local, side + 1, 3, 1094, y, plain=True)
        for title, x, width in (("TUNING", 34, 280), ("MODE", 324, 307),
                                ("SPLIT POINT", 641, 235), ("VOLUME", 886, 360)):
            self.section(main, title, (x, 247, width, 351))
        self.parameter(main, "master_tune", (43, 346, 129, 140))
        self.parameter(main, "fine_tune", (174, 346, 129, 140))
        cap(main, "Vintage", self.params[-4].handle, 1, 1, 46, 509, size=(111, 65))
        age = self.params[-3]
        self.replacements[age.handle] = age.choices
        self.dial(main, "AGE (YEARS)", age.handle, (174, 465, 129, 124))
        mode = self.controls["layer_mode"][2][0]
        self.replacements[mode] = self.controls["layer_mode"][3]
        for index, name in enumerate(("Single", "Split", "Double"), 1):
            cap(main, name, mode, index, 4, 345 + (index - 1) * 93, 389, small=True, size=(84, 74))
        split = self.controls["split_note"][2][0]
        data = ui.knob_filmstrip_data("fader.png", FADER_FRAMES)
        data[-1] = ("handleName", split)
        main.append(entry("Split Point", "Knob", data, (688, 317, 42, 250), focus="Yes"))
        main.append(label("Split note value", (748, 402, 100, 46), 28, handle=split))
        self.parameter(main, "balance", (893, 346, 169, 140))
        self.dial(main, "Master", self.param(0), (1064, 346, 169, 140))
        self.pane(children, "program normal", main, visibility(local, 0, 3))
        self.pane(children, "program upper presets", self.browser("UPPER", local, 3),
                  visibility(local, 1, 3))
        self.pane(children, "program lower presets", self.browser("LOWER", local, 3, is_lower=True),
                  visibility(local, 2, 3))
        self.tab("PROGRAM", 1, 0, children, [self.controls[k][2][0] for k in
                 ("master_tune", "fine_tune", "split_note", "balance")] + [self.param(0), age.handle])

    def section(self, content, title, rect):
        x, y, w, _ = rect
        content.append(image("Section bezel", "section.png", rect))
        content.append(label(title, (x + 12, y + 3, w - 24, 24), 21, justify=LEFT))

    def grid(self, content, title, ids, rect, columns=4):
        self.section(content, title, rect)
        x, y, w, h = rect
        cell = (w - 16) // columns
        row_h = (h - 34) // math.ceil(len(ids) / columns)
        for index, ident in enumerate(ids):
            row, col = divmod(index, columns)
            self.parameter(content, ident, (x + 8 + col * cell, y + 28 + row * row_h, cell, row_h))

    def segment(self, children, title, handle, step, count, rect):
        control = button(title, handle, step, count, rect, artwork="segment-off.png", plain=True)
        data = dict(dict(control)["componentData"])["data"]
        for i, (key, _) in enumerate(data):
            if key == "onImage":
                data[i] = (key, "segment-on.png")
        data.append(("_legend", title))
        children.append(control)

    def panel_header(self, name, title=True):
        children = [self.heading(name)] if title else []
        for part, title in enumerate(("UPPER", "LOWER")):
            self.segment(children, title, self.panel_handle, part, 2, (514 + part * 103, 14, 98, 46))
        return children

    def panel_keys(self, children, ident, captions, x, y, width, height):
        _, _, handles, choices = self.controls[ident]
        for part, handle in enumerate(handles):
            self.replacements[handle] = choices
            conditions = visibility(self.panel_handle, part, 2) if len(handles) == 2 else None
            for col, (step, caption) in enumerate(captions):
                cap(children, caption, handle, step, len(choices), x + col * (width + 8), y,
                    conditions=conditions, size=(width, height))

    def panel_dial(self, children, ident, name, rect):
        _, _, handles, choices = self.controls[ident]
        for part, handle in enumerate(handles):
            if choices:
                self.replacements[handle] = choices
            conditions = visibility(self.panel_handle, part, 2) if len(handles) == 2 else None
            self.dial(children, name, handle, rect, conditions)

    def editing(self):
        active = self.panel_header("PANEL", title=False)
        handle = self.nav["panel"]
        self.replacements[handle] = ["OSC", "Filter / Env", "Envelope Controls", "LFO / Glide"]
        for step, title, x, w in ((0, "OSC", 730, 91), (1, "FILTER / ENV", 829, 178),
                                  (3, "LFO / GLIDE", 1015, 222)):
            self.segment(active, title, handle, step, 4, (x, 14, w, 46))

        osc = []
        for y, n in ((91, 1), (347, 2)):
            self.section(osc, f"OSCILLATOR {n}", (34, y, 1212, 226))
            waves = list(enumerate(("TRI", "SAW", "SQR", "PUL", "X-PWM"), 1))
            self.panel_keys(osc, f"dco{n}wave", waves, 64, y + 62, 99, 104)
            self.panel_keys(osc, f"dco{n}wave", [(0, "PATCH")], 64, y + 174, 99, 41)
            self.panel_dial(osc, f"o{n}oct", "OCTAVE", (627, y + 50, 188, 151))
            self.panel_dial(osc, f"o{n}pw", "PULSE WIDTH", (819, y + 50, 188, 151))
            self.panel_dial(osc, f"o{n}mix", "VOLUME", (1011, y + 50, 198, 151))

        filters = []
        self.section(filters, "FILTER", (34, 91, 1212, 226))
        modes = [(1, "LP 24"), (2, "LP 12"), (3, "BP1"), (4, "BP2"), (5, "HP")]
        self.panel_keys(filters, "mode", modes, 64, 147, 92, 101)
        self.panel_keys(filters, "mode", [(0, "PATCH")], 64, 256, 92, 43)
        for j, (ident, name) in enumerate((("frequency", "FREQ"), ("res", "RES"), ("env_amount", "ENV"))):
            self.panel_dial(filters, ident, name, (636 + 193 * j, 137, 184, 152))
        for x, prefix, title in ((34, "f", "FILTER ENVELOPE"), (648, "a", "AMPLIFIER ENVELOPE")):
            self.section(filters, title, (x, 347, 598, 226))
            for j, name in enumerate(("Attack", "Decay", "Sustain", "Release")):
                self.panel_dial(filters, f"{prefix}_{name.lower()}", name.upper(),
                                (x + 14 + 143*j, 407, 139, 145))

        env = []
        self.grid(env, "ENVELOPE CONTROLS", ["retrigger", "release_enable", "env_pitch", "panel_hold"],
                  (34, 92, 1212, 230))
        self.grid(env, "FILTER ROUTING", ["track", "env_cut", "vel_cut", "vel_amp"],
                  (34, 345, 1212, 228))

        lfo = []
        self.section(lfo, "LOW FREQUENCY OSCILLATOR (LFO)", (34, 91, 1212, 226))
        self.panel_keys(lfo, "lfo1shape", [(1, "TRI"), (2, "SQR"), (3, "S & H"), (5, "RAMP +"), (6, "RAMP −")],
                        59, 151, 92, 101)
        self.panel_keys(lfo, "lfo1shape", [(0, "PATCH"), (4, "RAND"), (7, "PULSE")], 59, 260, 92, 43)
        self.panel_dial(lfo, "lfo1rate", "FREQUENCY", (595, 132, 181, 153))
        self.panel_dial(lfo, "lfo1delay", "DELAY", (790, 132, 181, 153))
        self.panel_dial(lfo, "lfo1cut", "FILTER", (985, 132, 181, 153))
        self.section(lfo, "GLIDE / PORTAMENTO", (34, 347, 720, 226))
        self.panel_dial(lfo, "glide_time", "SPEED", (65, 405, 163, 151))
        self.panel_keys(lfo, "glide_mode", [(0, "PATCH"), (1, "OFF"), (2, "GLIDE"), (3, "PORT")],
                        247, 414, 111, 108)
        self.section(lfo, "NOISE GENERATOR", (767, 347, 479, 226))
        self.panel_keys(lfo, "noise_type", [(2, "PINK"), (1, "WHITE")], 789, 414, 102, 108)
        self.panel_keys(lfo, "noise_type", [(0, "PATCH")], 789, 529, 102, 36)
        self.panel_dial(lfo, "noise", "VOLUME", (1032, 405, 182, 151))

        for i, elements in enumerate((osc, filters, env, lfo)):
            self.pane(active, "panel " + str(i), elements, visibility(handle, i, 4))
        self.tab("PANEL", 2, 0, active)
        for sub, (name, ids) in enumerate([
            ("TUNING", ["o2tune", "osc_sync", "cross12", "cross21", "ring", "assign", "unison"]),
            ("LFO 2", [k for k, data in self.controls.items() if data[0] == "LFO 2"]),
            ("GLIDE", [k for k, data in self.controls.items() if data[0] == "GLIDE"]),
            ("MOD", [k for k, data in self.controls.items() if data[0] == "LFO 1"]),
            ("PERF", [k for k, data in self.controls.items() if data[0] == "PERF"]),
        ]):
            page = self.panel_header(name)
            if name == "PERF":
                self.grid(page, "PERFORMANCE", ids, (33, 151, 1207, 451))
            else:
                self.grid(page, name, ids, (33, 151, 1207, 451), 5)
            self.tab(name, 3, sub, page)
        page = self.panel_header("ENV ROUTING")
        self.grid(page, "ENVELOPE CONTROLS", ["retrigger", "release_enable", "env_pitch", "panel_hold"],
                  (34, 92, 1212, 230))
        self.grid(page, "FILTER ROUTING", ["track", "env_cut", "vel_cut", "vel_amp"],
                  (34, 345, 1212, 228))
        self.tab("ENV ROUT", 3, 5, page)

    def fx(self):
        slot_lists = [next(csv.reader([line.removeprefix("FX_KNOBS(")[:-1]], skipinitialspace=True))
                      for line in (PROJECT / "src" / "effect_knobs.inc").read_text().splitlines()
                      if line.startswith("FX_KNOBS(")]
        editor = [param.handle for param in self.params[-13:-5]]
        local = self.nav["fx"]
        children = []
        main = [self.heading("FX ROUTER")]
        for i, col, row in ((0, 0, 0), (2, 0, 1), (3, 0, 2), (4, 0, 3),
                            (5, 1, 0), (6, 1, 1), (7, 1, 2), (8, 1, 3), (1, 0, 4)):
            title, prefix = FX[i]
            x, y = 44 + 609 * col, 104 + 100 * row
            gate = self.param(self.extra + 2 + i)
            self.replacements[gate] = ["Auto", "Off", "On"]
            main.extend([image("FX bezel", "section.png", (x - 12, y - 10, 557, 90)),
                         label(title, (x, y, 250, 50), 27, justify=LEFT),
                         label("State", (x, y + 48, 245, 30), 19, handle=gate, justify=LEFT)])
            cap(main, "Off", gate, 1, 3, x + 237, y, small=True, size=(78, 68))
            cap(main, "On", gate, 2, 3, x + 319, y, small=True, size=(78, 68))
            cap(main, "Set", local, i + 1, 10, x + 404, y, plain=True)
            section = [self.heading(title.upper()),
                       image("Effect bezel", "section.png", (29, 153, 1222, 447))]
            cap(section, "← FX", local, 0, 10, 42, 92, plain=True)
            for j, ident in enumerate(slot_lists[i]):
                name = self.controls[ident][1]
                if prefix == "grey_":
                    rect = (42 + 199 * j, 273, 190, 140)
                else:
                    row, col = divmod(j, 4)
                    rect = (39 + 307 * col, 171 + 180 * row, 280, 140)
                self.dial(section, name, editor[j], rect)
            choices = [k for k, data in self.controls.items()
                       if k.startswith(prefix) and data[3] and k not in ("ch_on", "rv_on")]
            for j, ident in enumerate(choices):
                self.parameter(section, ident, (652 + 304 * j, 417, 576, 138))
            self.pane(children, "FX " + title, section, visibility(local, i + 1, 10))
        self.pane(children, "FX router", main, visibility(local, 0, 10))
        self.tab("FX", 4, 0, children, editor)

    def sequencer(self):
        children = [self.heading("SEQUENCER")]
        self.section(children, "CLOCK", (34, 92, 482, 239))
        self.parameter(children, "seq_rate", (39, 140, 231, 144))
        self.parameter(children, "seq_gate", (275, 140, 231, 144))
        self.section(children, "SEQUENCE", (531, 92, 711, 239))
        sequence = self.controls["seq_track"][2][0]
        self.replacements[sequence] = self.controls["seq_track"][3]
        for i in range(4):
            cap(children, str(i + 1), sequence, i + 1, 5, 545 + i * 174, 130, size=(163, 100))
            ident = f"seq_line{i + 1}"
            self.parameter(children, ident, (549 + i * 168, 230, 163, 97))
        self.section(children, "TRANSPORT", (34, 345, 1208, 182))
        transport = [("WRITE", self.controls["seq_write"][2][0]),
                     ("BEATS / RESTS", self.controls["seq_rest"][2][0]),
                     ("DELETE", self.controls["seq_delete"][2][0]),
                     ("PLAY", self.params[-14].handle),
                     ("STOP / READY", self.controls["seq_ready"][2][0]),
                     ("RESET", self.controls["seq_reset"][2][0])]
        for i, (title, target) in enumerate(transport):
            cap(children, title, target, 1, 1, 44 + 199 * i, 366, size=(185, 84))
        self.parameter(children, "seq_loop", (64, 448, 390, 72))
        self.parameter(children, "seq_rec_mode", (476, 448, 490, 72))
        cap(children, "Clear Track", self.params[-5].handle, 1, 1, 1000, 453, size=(211, 60))
        page = self.param(self.seq_page)
        self.replacements[page] = [str(i) for i in range(1, 9)]
        children.append(label("EVENT PAGE", (39, 530, 165, 35), 18, justify=LEFT))
        for i in range(8):
            cap(children, str(i + 1), page, i, 8, 200 + i * 54, 529, small=True)
        cap(children, "Previous", self.params[-2].handle, 1, 1, 676, 529, size=(144, 38))
        cap(children, "Next", self.params[-1].handle, 1, 1, 830, 529, size=(144, 38))
        highlight = self.param(self.seq_page + 17)
        for i in range(16):
            rect = (37 + i * 76, 574, 72, 43)
            children.append(image("Step outline", "section.png", rect))
            children.append(label("▶", (rect[0] + 2, 578, 19, 34), 14,
                                  conditions=visibility(highlight, i + 1, 17)))
            children.append(label("Recorded note", (rect[0] + 19, 578, 50, 34), 18,
                                  handle=self.param(self.seq_page + 1 + i)))
        self.tab("SEQ", 5, 0, children, [self.controls[k][2][0] for k in
                 ("seq_rate", "seq_gate", "seq_track", "seq_loop")])
        setup = [self.heading("SEQUENCER SETUP")]
        self.grid(setup, "KEY SET / SPLIT", ["seq_keyset", "seq_splitset"], (34, 93, 1208, 205), 2)
        self.grid(setup, "SEQUENCE VOICE ASSIGNMENT",
                  [f"seq_voice{i}" for i in range(1, 5)], (34, 319, 1208, 284))
        self.tab("SEQ CFG", 5, 1, setup)

    def add_encoder_focus(self, content):
        for index, widget in enumerate(content):
            record = dict(widget)
            spec = dict(record["componentData"])
            if spec["type"] != "Knob":
                continue
            fields = dict(spec["data"])
            handle = fields["handleName"]
            _, _, width, height = map(int, dict(record["bounds"])["bounds"].split())
            key = "Focused " + fields["filmStrip"]
            if key not in self.focus_components:
                fields["handleName"] = "Data"
                local_rect = (0, 0, width, height)
                focus = ui.entry("focus", "Focus", ui.focus_data("ffd7bd8e"),
                                 b(local_rect), "No", "Show", "WhenFocussed")
                knob = entry("adjust", "Knob", fields, local_rect)
                actions = [ui.action("Mouse Down", "Q-Link", "Data", "")]
                self.focus_components[key] = ui.component_definition(actions, [focus, knob], "00000000")
            replacement = record
            replacement["componentData"] = ui.obj(("version", 1), ("name", spec["name"]),
                                                  ("type", key), ("data", ui.obj(("version", 1), ("handleName", "Data"))))
            replacement["handle remapping"] = {"version": 1, "map": [{"key": "Data", "value": handle}]}
            content[index] = ui.Obj(replacement.items())

    def save(self, output):
        self.home()
        self.program()
        self.editing()
        self.fx()
        self.sequencer()
        for tab in self.tabs:
            content = dict(tab["componentDefinition"])["componentsData"]
            materialize(content, output)
            self.add_encoder_focus(content)
        # Restore the explicit order of physical function keys and their subpages.
        self.tabs.sort(key=lambda t: (t["fnKeyIndex"], t["fnKeySubIndex"]))
        self.qmaps.sort(key=lambda m: (m["Tab"], m["SubTab"]))
        data = {"pageData": {"version": 1,
                 "componentDefinitions": {"version": 2, "importFiles": [],
                     "localComponentDefinitions": [{"key": key, "value": value}
                         for key, value in self.focus_components.items()]},
                 "replacementStrings": [{"key": key, "value": v} for key, v in self.replacements.items()],
                 "info": {"version": 1, "type": "CompleteDescription"}, "tabs": self.tabs}}
        qlinks = {"version": 4, "info": {"version": 1, "type": "CompleteDescription"},
                  "Screen Mode Q-Links": {"version": 4, "map": self.qmaps},
                  "Program Mode Q-Links": {f"Q-Link {i}": i - 1 if i <= 4 else -1 for i in range(1, 17)}}
        for name, content in (("TUI.json", data), ("Q-Links.json", qlinks)):
            (output / name).write_text(ui.dump_json(content) + "\n", encoding="utf-8")


def materialize(components, output):
    """Rasterize fixed legends and match every static PNG to its on-device bounds."""
    font_path = os.getenv("CFSYNTHEX_FONT", "/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf")

    def render_text(data, width, height):
        factor = 2
        canvas = Image.new("RGBA", (width * factor, height * factor))
        d = ImageDraw.Draw(canvas)
        text = data["text"]
        size = min(data["size"], height - 1)
        font = ImageFont.truetype(font_path, size * factor)
        while size > 10 and d.textlength(text, font=font) > (width - 4) * factor:
            size -= 1
            font = ImageFont.truetype(font_path, size * factor)
        colour = "#" + data["colour"][2:]
        left = data["justify"].startswith("left")
        right = data["justify"].startswith("right")
        x = 2 * factor if left else (width - 2) * factor if right else width * factor // 2
        d.text((x, height * factor // 2), text, fill=colour, font=font,
               anchor="lm" if left else "rm" if right else "mm")
        return canvas.resize((width, height), Image.Resampling.LANCZOS)

    def attach_static_handle(widget, data, name, w, h):
        rules = dict(dict(widget)["bounds"]).get("additionalInvalidatingHandles", [])
        if not rules:
            return data
        handle = rules[0].split("/", 3)[-1]
        asset = f"art-{Path(name).stem}-static.png"
        if not (output / asset).exists():
            with Image.open(output / name) as original:
                sheet = Image.new("RGBA", (w, h * 2))
                for y in (0, h):
                    sheet.paste(original, (0, y))
                sheet.save(output / asset)
        return {"version": 2, "imageType": "FilmStrip", "colour": "0", "image": asset,
                "numFrames": 2, "handleName": handle, "animated": False}

    for widget in components:
        spec = dict(widget)["componentData"]
        fields = dict(spec)
        kind = fields["type"]
        geom = dict(dict(widget)["bounds"])["bounds"]
        _, _, w, h = map(int, geom.split())
        data = dict(fields["data"])
        legend = data.pop("_legend", None)
        plain = data.pop("_plain", False)
        preset = data.pop("_preset", None)
        if kind == "_caption":
            key = json.dumps([data, w, h], ensure_ascii=False, sort_keys=True)
            asset = "art-" + hashlib.sha256(key.encode()).hexdigest()[:16] + ".png"
            if not (output / asset).exists():
                render_text(data, w, h).save(output / asset)
            spec[:] = ui.obj(("version", 1), ("name", fields["name"]), ("type", "Image"),
                             ("data", attach_static_handle(widget, {"version": 1, "colour": "0", "image": asset}, asset, w, h)))
            continue
        if kind == "Image" and data.get("imageType") != "FilmStrip":
            keys = ("image",)
        elif kind == "Button":
            keys = ("onImage", "offImage")
        else:
            continue
        # The Key 61 uses native PNG dimensions. In the 0.5.0 hardware
        # photos the 460px bezel visibly stopped at x≈460 in a 1226px slot.
        for key in keys:
            png = output / data[key]
            with Image.open(png) as original:
                if original.size == (w, h) and legend is None and preset is None:
                    continue
                sized = f"art-{png.stem}-{w}x{h}.png"
                if legend is not None or preset is not None:
                    digest = hashlib.sha256((legend or preset).encode()).hexdigest()[:16]
                    sized = f"art-{png.stem}-{w}x{h}-{digest}.png"
                if not (output / sized).exists():
                    canvas = original.convert("RGBA").resize((w, h), Image.Resampling.LANCZOS)
                    if legend is not None:
                        ink = TEXT if png.name == "segment-off.png" else DARK
                        imprint = {"text": legend, "size": 15 if w <= 48 else 20,
                                   "colour": ink, "justify": CENTRE}
                        if not plain and png.name.startswith(("cap-", "mini-")):
                            lens = max(5, min(15, round(h * 0.19)))
                            cx, cy = w // 2, max(lens + 4, int(h * 0.29))
                            draw = ImageDraw.Draw(canvas)
                            lit = png.name.endswith("-on.png")
                            for inset, ink in enumerate(("#32271e", "#e63825", "#ff6e42") if lit
                                                        else ("#39322b", "#141313", "#222324")):
                                r = lens - inset
                                draw.ellipse((cx-r, cy-r, cx+r, cy+r), fill=ink)
                            shine = "#ffe3c8" if lit else "#6b6966"
                            draw.ellipse((cx-3, cy-4, cx+1, cy-1), fill=shine)
                            top = min(cy + lens + 2, h - 13)
                        else:
                            top = 7
                        canvas.alpha_composite(render_text(imprint, w, h - top - 3), (0, top))
                    elif preset is not None:
                        ink = DARK if key == "onImage" else TEXT
                        imprint = {"text": preset, "size": 24, "colour": ink, "justify": LEFT}
                        canvas.alpha_composite(render_text(imprint, w - 62, h), (31, 0))
                    canvas.save(output / sized)
            data[key] = sized
        if kind == "Image":
            data = attach_static_handle(widget, data, data["image"], w, h)
        spec[:] = ui.obj(("version", 1), ("name", fields["name"]), ("type", kind), ("data", data))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("params", type=Path)
    args = parser.parse_args()
    out = PROJECT / "skins"
    out.mkdir(exist_ok=True)
    for generated in out.glob("art-*.png"):
        generated.unlink()
    programs = json.loads(args.params.read_text(encoding="utf-8"))["programs"]
    if len(programs) != 80:
        parser.error("expected 80 programs from host_sim")
    draw_assets(out)
    Skin(ui.load_params(args.params), programs).save(out)


if __name__ == "__main__":
    main()
