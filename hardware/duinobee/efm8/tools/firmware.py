"""Strict Intel HEX loader for the linear EFM8BB21 application space."""
from pathlib import Path

# Keep the last 512-byte code page free for factory bootloader compatibility.
LIMIT = 0x3e00
PAGE = 512


def load_hex(path):
    data = {}
    eof = False
    for number, line in enumerate(Path(path).read_text(encoding="ascii").splitlines(), 1):
        if not line.strip():
            continue
        if eof or not line.startswith(":"):
            raise ValueError(f"Unexpected data at line {number}")
        raw = bytes.fromhex(line[1:])
        if len(raw) < 5 or len(raw) != raw[0] + 5 or sum(raw) & 255:
            raise ValueError(f"Invalid record or checksum at line {number}")
        address = int.from_bytes(raw[1:3], "big")
        kind, payload = raw[3], raw[4:-1]
        if kind == 1 and not payload and address == 0:
            eof = True
        elif kind in (2, 4) and address == 0 and payload == bytes(2):
            continue
        elif kind == 0 and address + len(payload) <= LIMIT:
            for loc, value in enumerate(payload, address):
                if loc in data:
                    raise ValueError(f"Overlapping records at 0x{loc:04x}")
                data[loc] = value
        else:
            raise ValueError(f"Unsupported record or address outside flash, line {number}")
    if not eof or data.get(0) != 0x02:
        raise ValueError("Missing EOF or EFM8 LJMP reset vector")
    for vector in (0, 0x2b):
        if data.get(vector) != 2 or not all(i in data for i in (vector+1, vector+2)):
            raise ValueError(f"Missing vector at 0x{vector:04x}")
        target = (data[vector+1] << 8) | data[vector+2]
        if target not in data:
            raise ValueError(f"Invalid jump to 0x{target:04x}")
    return bytes(data.get(i, 0xff) for i in range(max(data)+1))
