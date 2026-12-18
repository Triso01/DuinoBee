"""Install without replacing an existing platform or changing the system PATH."""
import argparse
from hashlib import sha256
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile
import tempfile
from urllib.request import urlopen

SDCC_URL = ("https://github.com/DeqingSun/ch55xduino/releases/download/0.0.20/"
            "sdcc-mcs51-i586-mingw32msvc-20220422-13407_4.tar.bz2")
DIGEST = "dac0abbbe932997409cadc404fc0922f297f56ffd6cf309c70f9a2c1191c03bb"
SOURCE = Path(__file__).resolve().parent / "hardware" / "duinobee" / "efm8"


def fetch_sdcc(folder, tools):
    archive = folder / "sdcc.tar.bz2"
    print("Downloading SDCC 4.2.2 (MCS-51, ch55xduino distribution)...")
    with urlopen(SDCC_URL, timeout=60) as response:
        payload = response.read(4000000)
    if sha256(payload).hexdigest() != DIGEST:
        raise ValueError("SDCC SHA-256 mismatch")
    archive.write_bytes(payload)
    with tarfile.open(archive, "r:bz2") as package:
        for entry in package:
            parts = Path(entry.name).parts
            if (not parts or parts[0] != "sdcc" or ".." in parts or
                    not (entry.isfile() or entry.isdir())):
                raise ValueError("Unexpected archive member")
        package.extractall(tools, filter="data")
    return tools / "sdcc" / "bin" / "sdcc.exe"


def install():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sketchbook", type=Path, default=Path.home() / "Documents" / "Arduino")
    parser.add_argument("--system-sdcc", action="store_true", help="use SDCC on PATH")
    options = parser.parse_args()
    target = options.sketchbook.resolve() / "hardware" / "duinobee" / "efm8"
    if target.exists():
        sys.exit(f"Already present, nothing changed: {target}")
    if sys.version_info < (3, 12):
        sys.exit("Use Python 3.12 or newer for installation")
    target.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=target.parent) as tmp:
        folder = Path(tmp)
        stage = folder / "efm8"
        shutil.copytree(SOURCE, stage, ignore=shutil.ignore_patterns("__pycache__", "sdcc"))
        if os.name == "nt" and not options.system_sdcc:
            compiler = fetch_sdcc(folder, stage / "tools")
        else:
            compiler = shutil.which("sdcc")
            if not compiler or not shutil.which("sdar"):
                sys.exit("Install SDCC with mcs51 support and sdar first.")
        subprocess.run([compiler, "--version"], check=True)
        python = Path(sys.executable).as_posix()
        (stage / "platform.local.txt").write_text(
            f"bee.python={python}\nbee.python.windows={python}\n", encoding="utf-8")
        stage.rename(target)
    print("Installed:", target)
    try:
        import serial
        assert hasattr(serial, "Serial")
    except (ImportError, AssertionError):
        print("For UART upload also run: python -m pip install pyserial")
    print("Restart Arduino IDE and choose DuinoBee EFM8BB21F16.")


if __name__ == "__main__":
    install()
