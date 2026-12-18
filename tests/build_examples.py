"""Build the complete examples matrix in a temporary sketchbook environment."""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from test_upload import Bootloader, load_hex, upload
from test_wire import verify

root = Path(__file__).resolve().parents[1]
platform = root / "hardware/duinobee/efm8"
examples = platform / "libraries/DuinoBee/examples"
parser = argparse.ArgumentParser()
parser.add_argument("--cli", default="arduino-cli")
parser.add_argument("--export", type=Path)
opts = parser.parse_args()
env = dict(os.environ, ARDUINO_DIRECTORIES_USER=str(root))
with tempfile.TemporaryDirectory(prefix="Bee builds ") as tmp:
    probe = Path(tmp) / "CoreAPI"
    probe.mkdir()
    # Link test only. No application logic or upload.
    (probe / "CoreAPI.ino").write_text("""
void setup() {
    Serial.begin(115200);
    pwmBegin(P1_3);
    pwmSetFrequency(25000);
    analogWrite(P0_2, 128);
    tachoBegin(P1_1, 2);
#ifdef DUINOBEE_QSOP24
    dshotBegin(P2_3, DSHOT150, DSHOT_BIDIR);
#else
    dshotBegin(P0_7, DSHOT600, DSHOT_BIDIR);
#endif
}
void loop() {
    pwmRead();
    pwmReadHz();
    tachoWrite(0);
    dshotStop();
    Serial.printNumber(dshotRPM(14));
}
""", encoding="ascii")
    for variant, chip in (("qfn20", "3203"), ("qsop24", "3202")):
        for folder in [probe, *sorted(examples.iterdir())]:
            if not folder.is_dir():
                continue
            build = Path(tmp) / variant / folder.name
            subprocess.run([opts.cli, "compile", "--fqbn", "duinobee:efm8:bb21:package="+variant,
                            "--build-path", build, folder], env=env, check=True)
            path = build / (folder.name + ".ino.hex")
            image = load_hex(path)
            if folder == probe:
                verify(image)
                assert image[0x73] == 2  # Timer 3 vector
                assert bytes.fromhex("7597de7597ad") in image
            sim = Bootloader(chip)
            upload.program(sim, image, chip)
            if sim.flash[:len(image)] != image:
                sys.exit("Simulated flash differs")
            if opts.export and folder != probe:
                dest = opts.export / variant
                dest.mkdir(parents=True, exist_ok=True)
                (dest / path.name).write_bytes(path.read_bytes())
            print(f"{variant} {folder.name} {len(image)} bytes, simulated upload OK", flush=True)
