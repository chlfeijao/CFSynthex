#!/usr/bin/env python3
"""Package the three Zig cross-build outputs as Windows and Universal macOS VST3 bundles."""
import argparse
import json
from pathlib import Path
import plistlib
import shutil
import struct
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]


def make_universal(intel, arm, output):
    alignment = 14
    boundary = 1 << alignment
    header = struct.pack(">II", 0xCAFEBABE, 2)
    offset = boundary
    slices = []
    for source, expected_cpu in ((intel, 0x01000007), (arm, 0x0100000C)):
        data = source.read_bytes()
        magic, cpu, subtype = struct.unpack_from("<III", data)
        if magic != 0xFEEDFACF or cpu != expected_cpu:
            raise ValueError(f"Incorrect Mach-O architecture: {source}")
        if not all(symbol in data for symbol in (b"_GetPluginFactory", b"_bundleEntry", b"_bundleExit")):
            raise ValueError(f"VST3 exports are missing: {source}")
        header += struct.pack(">IIIII", cpu, subtype, offset, len(data), alignment)
        slices.append((offset, data))
        offset = (offset + len(data) + boundary - 1) & ~(boundary - 1)
    with output.open("wb") as file:
        file.write(header)
        for offset, data in slices:
            file.seek(offset)
            file.write(data)
    output.chmod(0o755)


def write_windows(source, output):
    data = source.read_bytes()
    if data[:2] != b"MZ":
        raise ValueError(f"Invalid PE binary: {source}")
    offset, = struct.unpack_from("<I", data, 60)
    if data[offset:offset + 6] != b"PE\0\0\x64\x86":
        raise ValueError(f"Incorrect Windows architecture: {source}")
    if not all(symbol in data for symbol in (b"GetPluginFactory", b"InitDll", b"ExitDll")):
        raise ValueError(f"VST3 exports are missing: {source}")
    output.write_bytes(data)
    output.chmod(0o755)


def write_macos(folder, destination, manifest):
    path = destination / "MacOS" / "CFSynthex"
    path.parent.mkdir(parents=True)
    make_universal(folder / "CFSynthex-mac-intel", folder / "CFSynthex-mac-arm64", path)
    (destination / "Info.plist").write_bytes(plistlib.dumps({
        "CFBundleDevelopmentRegion": "en",
        "CFBundleDisplayName": manifest["name"],
        "CFBundleExecutable": path.name,
        "CFBundleIdentifier": "com.synthpatchvault.cfsynthex.vst3",
        "CFBundleInfoDictionaryVersion": "6.0",
        "CFBundleName": manifest["name"],
        "CFBundlePackageType": "BNDL",
        "CFBundleShortVersionString": manifest["version"],
        "CFBundleVersion": manifest["version"],
        "LSMinimumSystemVersion": "13.0",
    }))


def add_documents(destination):
    files = {
        "desktop/README.md": "LEIA-ME.md",
        "desktop/third-party/DPF/LICENSE": "LICENSE-DPF.txt",
        "plugins/CFSynthex/LICENSE": "LICENSE-CFSynthex.txt",
        "CREDITOS.md": "CREDITOS.md",
    }
    for source, name in files.items():
        shutil.copy2(ROOT / source, destination / name)
    shutil.copytree(ROOT / "plugins/CFSynthex/licenses", destination / "licenses")


def save_zip(source, output):
    with zipfile.ZipFile(output, "w", zipfile.ZIP_DEFLATED) as archive:
        for path in sorted(source.rglob("*")):
            if path.is_file():
                archive.write(path, path.relative_to(source))


def main():
    arguments = argparse.ArgumentParser(description=__doc__)
    arguments.add_argument("binaries", type=Path)
    arguments.add_argument("output", type=Path)
    args = arguments.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    manifest = json.loads((ROOT / "plugins/CFSynthex/plugin.json").read_text())
    prefix = f'{manifest["name"]}-{manifest["version"]}-VST3'
    with tempfile.TemporaryDirectory(prefix="cfsynthex-vst3-") as directory:
        root = Path(directory)
        win = root / "windows"
        path = win / "CFSynthex.vst3/Contents/x86_64-win/CFSynthex.vst3"
        path.parent.mkdir(parents=True)
        write_windows(args.binaries / "CFSynthex-win.vst3", path)
        add_documents(win)
        save_zip(win, args.output / f"{prefix}-Windows-x64.zip")

        mac = root / "macos"
        write_macos(args.binaries, mac / "CFSynthex.vst3/Contents", manifest)
        add_documents(mac)
        save_zip(mac, args.output / f"{prefix}-macOS-Universal.zip")


if __name__ == "__main__":
    main()
