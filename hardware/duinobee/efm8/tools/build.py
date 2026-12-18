"""Arduino recipe adapter. SDCC consumes C, REL and LIB instead of CPP, O and A."""
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

sys.dont_write_bytecode = True
from firmware import LIMIT, load_hex

TOOLS = Path(__file__).resolve().parent
FLAGS = ["-mmcs51", "--model-small", "--std-sdcc11", "--opt-code-size"]


def tool(name):
    exe = name + (".exe" if os.name == "nt" else "")
    local = TOOLS / "sdcc" / "bin" / exe
    path = os.getenv("DUINOBEE_SDCC")
    if path:
        return str(Path(path) / exe)
    if local.is_file():
        return str(local)
    found = shutil.which(exe)
    if not found:
        raise ValueError(f"{exe} not found. Run install.py or put SDCC on PATH.")
    return found


def run(cmd, *args, **options):
    subprocess.run([tool(cmd), *map(str, args)], check=True, **options)


def compile_file(action, source, output, *args):
    source = Path(source).resolve()
    # Temporary C suffix for .ino.cpp. No rewriting of user code.
    with tempfile.TemporaryDirectory(prefix="bee") as folder:
        src = source
        if source.suffix.lower() != ".c":
            src = Path(folder) / "sketch.c"
            src.write_bytes(source.read_bytes())
        # New Arduino CLI adds GCC-style dependency options. SDCC delegates
        # them to sdcpp, whose -MMD takes the destination directly.
        dep = None
        if args[-3:-1] == ("-MMD", "-MF"):
            dep = Path(args[-1])
            args = (*args[:-3], "-Wp,-MMD,includes.d")
        flags = [*FLAGS, f"-I{source.parent}", *args]
        if source.name == "dshot.c" and source.parent.name == "duinobee":
            from wiregen import generate
            generate(folder)
            flags.append(f"-I{folder}")
        if action == "preprocess":
            if output == "-":
                run("sdcc", *flags, "-E", src, cwd=folder)
            else:
                with open(output, "wb") as stream:
                    run("sdcc", *flags, "-E", src, stdout=stream, cwd=folder)
            if dep:
                deps = (Path(folder) / "includes.d").read_bytes()
                dep.write_bytes(deps.replace(os.fsencode(src), os.fsencode(source)))
        else:
            obj = Path(output)
            rel = obj.with_suffix(".rel")
            run("sdcc", *flags, "-c", src, "-o", rel)
            shutil.copyfile(rel, obj)


def link(output, archive, *objects):
    dest = Path(output).resolve()
    with tempfile.TemporaryDirectory(prefix="bee") as folder:
        stage = Path(folder)
        lib = stage / "core.lib"
        shutil.copyfile(archive, lib)
        # SDCC needs the translation unit with main and the interrupt vectors first.
        run("sdar", "x", lib, "main.c.rel", cwd=stage)
        units = ["main.c.rel"]
        for i, obj in enumerate(objects):
            name = f"object{i}.rel"
            shutil.copyfile(obj, stage / name)
            units.append(name)
        # ASlink regenerates relocated listings even if Arduino cached only .o.
        for name in units:
            (stage / name).with_suffix(".lst").touch()
        run("sdcc", *FLAGS, "--iram-size", 256, "--xram-size", 2048,
            "--code-size", LIMIT, "-o", "firmware.ihx", *units, "core.lib", cwd=stage)
        for suffix in (".ihx", ".map", ".mem"):
            shutil.copyfile(stage / ("firmware" + suffix), dest.with_suffix(suffix))


def main(action, *args):
    if action in ("compile", "preprocess"):
        compile_file(action, *args)
    elif action == "archive":
        archive, obj = map(Path, args)
        rel = obj.with_suffix(".rel")
        shutil.copyfile(obj, rel)
        run("sdar", "rcs", archive, rel)
    elif action == "link":
        link(*args)
    elif action == "hex":
        load_hex(args[0])
        shutil.copyfile(*args)
    elif action == "size":
        print("Flash:", len(load_hex(args[0])))
    else:
        raise ValueError("DuinoBee supports C-compatible sketches only")


if __name__ == "__main__":
    try:
        main(*sys.argv[1:])
    except subprocess.CalledProcessError as error:
        sys.exit(error.returncode)
    except (OSError, ValueError) as error:
        sys.exit(f"DuinoBee: {error}")
