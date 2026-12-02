"""Check every fixed screen and choice bank, and render the shipped assets for inspection."""
import argparse
import json
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


def visible(entry, values):
    rules = entry["bounds"].get("additionalInvalidatingHandles", [])
    for rule in rules:
        operation, wanted, count, handle = rule.split("/", 3)
        if operation != "IndexedEnabling" or not handle.startswith("Parameter "):
            raise AssertionError(f"Unsupported visibility rule {rule!r}")
        if not 0 <= int(wanted) < int(count):
            raise AssertionError(f"Invalid selector step in {rule!r}")
        if values.get(handle, 0) != int(wanted):
            return False
    return True


def run(skins, params, renders):
    tui = json.loads((skins / "TUI.json").read_text())["pageData"]
    definitions = {entry["key"]: entry["value"]
                   for entry in tui["componentDefinitions"]["localComponentDefinitions"]}
    assert definitions
    for definition in definitions.values():
        assert definition["actions"][0]["handler"] == "Q-Link"
        assert definition["actions"][0]["onAction"] == "Mouse Down"
        assert not definition["disableCoarseDataWheel"]
    tabs = {t["tabName"]: t["componentDefinition"]["componentsData"] for t in tui["tabs"]}
    for items in tabs.values():
        for index, item in enumerate(items):
            spec = item["componentData"]
            if spec["type"] not in definitions:
                continue
            assert item["bounds"]["acceptsHWFocus"] == "Yes"
            mapping, = item["handle remapping"]["map"]
            assert mapping["key"] == "Data"
            knob_spec = definitions[spec["type"]]["componentsData"][1]["componentData"]
            items[index] = dict(item, componentData=dict(spec, type="Knob",
                                data=dict(knob_spec["data"], handleName=mapping["value"])))
    names = {p["name"]: "Parameter " + str(p["index"]) for p in params["params"]}
    known_handles = set(names.values())
    programs = params["programs"]
    assert len(programs) == 80
    for entries in tabs.values():
        for item in entries:
            spec = item["componentData"]
            x, y, w, h = map(int, item["bounds"]["bounds"].split())
            assert x >= 0 and y >= 0 and w > 0 and h > 0 and x + w <= 1280 and y + h <= 628, item
            data = spec["data"]
            if spec["type"] in ("Button", "Knob", "Label") or data.get("imageType") == "FilmStrip":
                assert data["handleName"] in known_handles, spec
            if spec["type"] == "Button":
                group = data["numButtonsInGroup"]
                assert 0 <= data["buttonId"] < max(group, 2), spec
            assert spec["type"] != "Label" or data["type"] == "Value", item
            for key in ("image", "onImage", "offImage", "filmStrip"):
                if key in data:
                    with Image.open(skins / data[key]) as asset:
                        assert asset.size == (w, h * data.get("numFrames", 1)), (spec, asset.size, w, h)

    def entries(tab, changes):
        return [e for e in tabs[tab] if visible(e, {names[k]: v for k, v in changes.items()})]

    def labels(items):
        return {item["componentData"]["name"] for item in items}

    assert {"Instrument photo", "Note 21", "Note 108", "TIMBRES  ▾"} <= labels(entries("HOME", {}))
    program = {item["componentData"]["name"]: item["componentData"]["data"]
               for item in entries("PROGRAM", {}) if item["componentData"]["type"] == "Knob"}
    assert program["Master"]["handleName"] == "Parameter 0"
    assert program["Split Point"]["handleName"] == names["Split Note"]
    assert program["Split Point"]["filmStrip"] == "fader.png"
    for side, value in (("Upper", 0), ("Lower", 1)):
        buttons = [i["componentData"]["data"] for i in entries("PANEL", {"Panel Layer": value})
                   if i["componentData"]["type"] == "Button"]
        assert {d["handleName"] for d in buttons} >= {
            names[f"DCO 1 Panel Wave {side}"], names[f"DCO 2 Panel Wave {side}"]}
    for tab, state, side in [("HOME", "Home View", 1), ("PROGRAM", "Program View", 1),
                             ("PROGRAM", "Program View", 2)]:
        for bank in range(8):
            visible_items = entries(tab, {state: side, "Timbre Bank": bank})
            preset_buttons = [e for e in visible_items if e["componentData"]["type"] == "Button"
                              and e["componentData"]["name"] in programs]
            assert [i["componentData"]["name"] for i in preset_buttons] == programs[bank*10:bank*10+10]
            assert {"Aplicar", "Voltar"} <= labels(visible_items)
    assert sum(item["componentData"]["name"] == "Set" and item["componentData"]["type"] == "Button" for item in entries("FX", {})) == 9
    for index in range(1, 10):
        elements = labels(entries("FX", {"Effect View": index}))
        assert "← FX" in elements and "Set" not in elements
    transport = {"WRITE", "BEATS / RESTS", "DELETE", "PLAY", "STOP / READY", "RESET"}
    seq_buttons = {item["componentData"]["name"]: item for item in entries("SEQ", {})
                   if item["componentData"]["type"] == "Button"}
    assert transport <= seq_buttons.keys()
    for title in transport:
        _, _, width, height = map(int, seq_buttons[title]["bounds"]["bounds"].split())
        assert width * height >= 130 * 52 * 1.99
    assert seq_buttons["PLAY"]["componentData"]["data"]["handleName"] == names["Play Sequence"]
    qlinks = json.loads((skins / "Q-Links.json").read_text())["Screen Mode Q-Links"]["map"]
    fx_map = next(mapping for mapping in qlinks if (mapping["Tab"], mapping["SubTab"]) == (5, 1))
    grey = {item["componentData"]["name"]: item["componentData"]["data"]["handleName"]
            for item in entries("FX", {"Effect View": 5}) if item["componentData"]["type"] == "Knob"}
    for slot, label in enumerate(("Greyhole Time", "Greyhole Size", "Greyhole Damp", "Greyhole Diff"), 13):
        assert grey[label] == f"Parameter {fx_map['Q-Links'][f'Q-Link {slot}']}"
    seq_map = next(mapping for mapping in qlinks if (mapping["Tab"], mapping["SubTab"]) == (6, 1))
    assert seq_map["Bank Direction"] == "RowTopDown"
    for slot, name in enumerate(("Frequency", "Gate", "Sequence", "Loop"), 13):
        assert names[name] == f"Parameter {seq_map['Q-Links'][f'Q-Link {slot}']}"
    cases = [("HOME", {}), ("HOME", {"Home View": 1}), ("PROGRAM", {}),
             ("PANEL", {}), ("PANEL", {"Panel View": 1}), ("PANEL", {"Panel View": 2}),
             ("PANEL", {"Panel View": 3}), ("FX", {}), ("FX", {"Effect View": 5}), ("SEQ", {})]
    for index, (tab, state) in enumerate(cases):
        selected = entries(tab, state)
        assert len(selected) > 10, (tab, state)
        if renders is not None:
            output = render(selected, skins, {names[k]: v for k, v in state.items()}, params)
            output.convert("RGB").save(renders / f"{index:02d}-{tab}.jpg", quality=94)
    print("Checked native PNG sizes, encoder focus, Q-Link banks, 24 preset states, 9 FX views, 88 keys and sequencer controls.")


def render(entries, skins, values, params):
    image = Image.new("RGBA", (1280, 628), "#222121")
    displays = {"Parameter " + str(p["index"]): p["display"] for p in params["params"]}
    font_path = "/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf"
    for item in entries:
        spec = item["componentData"]
        x, y, w, h = map(int, item["bounds"]["bounds"].split())
        data = spec["data"]
        kind = spec["type"]
        source = data.get("image", data.get("filmStrip"))
        if kind == "Button":
            active = values.get(data["handleName"], 0) == data["buttonId"]
            source = data["onImage" if active else "offImage"]
        if source:
            with Image.open(skins / source) as art:
                image.alpha_composite(art.crop((0, 0, w, h)).convert("RGBA"), (x, y))
        if kind == "Label":
            text = displays.get(data["handleName"], "—")
            styling = data["textStyle"]
            font = ImageFont.truetype(font_path, int(styling["font"]["height"]))
            ImageDraw.Draw(image).text((x + w//2, y + h//2), text, font=font, anchor="mm",
                                        fill="#" + styling["colour"][2:])
    return image


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("skins", type=Path)
    parser.add_argument("params", type=Path)
    parser.add_argument("--renders", type=Path)
    args = parser.parse_args()
    if args.renders:
        args.renders.mkdir(parents=True, exist_ok=True)
    run(args.skins, json.loads(args.params.read_text()), args.renders)
