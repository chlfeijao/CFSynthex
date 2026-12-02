"""Compare the 40 Synthex ROM presets with the supplied emulator ZIP."""
import argparse
import re
from pathlib import Path
from zipfile import ZipFile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("emulator_zip", type=Path)
    args = parser.parse_args()
    with ZipFile(args.emulator_zip) as archive:
        (entry,) = [
            name for name in archive.namelist()
            if name.endswith("/public_html/synthexmemory.js")
        ]
        source = archive.read(entry).decode("utf-8-sig")
    rom_text = source.split("var SynthexRom", 1)[1].split("];", 1)[0]
    rom = bytes(int(value, 16) for value in re.findall(r"0x[0-9a-fA-F]+", rom_text))

    bank_path = Path(__file__).parent / "src/engine/sc_presets_data.h"
    bank_text = bank_path.read_text().split("SC_PRESET_RECORDS[80][25] = {", 1)[1].split("};", 1)[0]
    bank = bytes(int(value) for value in re.findall(r"\d+", bank_text))

    size = 40 * 25
    if len(rom) < size or len(bank) < size or rom[:size] != bank[:size]:
        raise SystemExit("Os 40 registros de presets do ZIP divergem do banco Scintilla.")
    print("40 presets de 25 bytes conferidos com a ROM do anexo (1.000 bytes idênticos).")


if __name__ == "__main__":
    main()
