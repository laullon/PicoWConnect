#!/usr/bin/env python3
"""Prepare a local sketch, compile for Pico W and verify the signed image."""
import argparse
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
FQBN = "rp2040:rp2040:rpipicow:flash=2097152_1048576"
MAC_CLI = "/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli"


def run(*args, **kwargs):
    return subprocess.run(args, check=True, **kwargs)


def initialize(folder):
    private = folder / "private.key"
    public = folder / "public.key"
    if any(p.exists() for p in (private, public)):
        raise SystemExit("Local files already exist. Reuse them with build or back them up first.")
    run("openssl", "genrsa", "-out", private, "2048")
    run("openssl", "rsa", "-in", private, "-pubout", "-out", public)
    print("Back up the signing keys and keep private.key secret:", folder)


def wifi_qr(folder, ssid):
    try:
        from segno import helpers
    except ImportError:
        raise SystemExit("Install QR support with python3 -m pip install segno==1.6.6")
    if not ssid or len(ssid.encode()) > 32 or not ssid.isprintable():
        raise SystemExit("Pass the access point name with --ssid (1 to 32 bytes)")
    code = helpers.make_wifi(ssid=ssid, security="nopass")
    target = ROOT / "dist" / folder.name / "wifi.png"
    target.parent.mkdir(parents=True, exist_ok=True)
    code.save(str(target), scale=12, border=4)
    print("Open Wi-Fi QR:", target)


def verify(folder, image):
    data = image.read_bytes()
    if not 4096 + 260 <= len(data) <= 1024 * 1024 - 32768:
        raise SystemExit("Invalid image size for the 1 MiB LittleFS layout")
    if data[-4:] != struct.pack("<I", 256):
        raise SystemExit("Expected an RSA-2048 signature")
    with tempfile.TemporaryDirectory() as tmp:
        sig = Path(tmp) / "signature"
        sig.write_bytes(data[-260:-4])
        run("openssl", "dgst", "-sha256", "-verify", folder / "public.key",
            "-signature", sig, input=data[:-260])


def build(folder):
    cli = os.getenv("ARDUINO_CLI") or shutil.which("arduino-cli") or MAC_CLI
    if not Path(cli).is_file():
        raise SystemExit("Install arduino-cli or set ARDUINO_CLI to its path")
    for name in ("public.key", "private.key"):
        if not (folder / name).is_file():
            raise SystemExit(
                f"Missing {folder / name}. Restore the original keys for an existing Pico. "
                "Use init only for a new signing identity. See docs/Firma-OTA.md."
            )
    out = ROOT / "build" / folder.name
    target = ROOT / "dist" / folder.name
    out.mkdir(parents=True, exist_ok=True)
    target.mkdir(parents=True, exist_ok=True)
    base = out / (folder.name + ".ino")
    signed = Path(str(base) + ".bin.signed")
    signed.unlink(missing_ok=True)
    run(cli, "compile", "--fqbn", FQBN, "--library", ROOT,
        "--build-path", out, folder)
    verify(folder, signed)
    if signed.read_bytes()[:-260] != Path(str(base) + ".bin").read_bytes():
        raise SystemExit("Signed image does not match the build")
    for src, ext in ((signed, ".bin.signed"), (Path(str(base) + ".uf2"), ".uf2")):
        dest = target / (folder.name + ext)
        shutil.copyfile(src, dest)
        print(dest)


if __name__ == "__main__":
    os.umask(0o077)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=["init", "build", "verify", "qr"])
    parser.add_argument("--ssid", help="Access point name for the Wi-Fi QR code")
    parser.add_argument("--sketch", type=Path, default=ROOT / "examples" / "Portal")
    parser.add_argument("--image", type=Path)
    args = parser.parse_args()
    folder = args.sketch.resolve()
    if not (folder / (folder.name + ".ino")).is_file():
        parser.error("Pass the folder containing a sketch of the same name")
    if args.command == "init":
        initialize(folder)
    elif args.command == "qr":
        wifi_qr(folder, args.ssid)
    elif args.command == "build":
        build(folder)
    elif args.image:
        verify(folder, args.image)
    else:
        parser.error("verify requires --image")
