"""Check the actual SDCC binary for all DShot timings (CIP-51, prefetch off)."""
from pathlib import Path
import re
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "hardware/duinobee/efm8/tools"))
from firmware import load_hex


def execute(rom, pc, port, mask, frame, bidir, reply):
    reg = [0]*8
    acc = carry = clocks = 0
    pin, direction = 128 + 16 * port, 164 + port
    latch = 0xa5 & ~mask | (mask if bidir else 0)
    mem = {0x82: frame & 255, 0x83: frame >> 8, rom[pc+7]: mask, pin: latch, direction: 0}
    edges, samples = [], []
    released = None
    while clocks < 10000:
        op = rom[pc]
        arg = rom[pc+1]
        pc += 1
        if op == 0x22:
            return edges, samples, released, mem[0x82]
        if op in (0xae, 0xaf):
            reg[op & 7] = mem[arg]
            clocks += 2
            pc += 1
        elif op in (0x78, 0x7d):
            reg[op & 7] = arg
            pc += 1
            clocks += 2
        elif op == 0xe5:
            acc = mem[arg]
            if arg == pin and reply and released is not None and clocks >= released + 735:
                acc &= ~mask
            clocks += 2
            pc += 1
        elif op in (0x42, 0x52):
            old = mem[arg]
            mem[arg] = (old | acc) if op == 0x42 else (old & acc)
            clocks += 2
            pc += 1
            assert not (old ^ mem[arg]) & ~mask
            if arg == pin and old != mem[arg]:
                edges.append((clocks, bool(mem[arg] & mask)))
            if arg == direction and not mem[arg]:
                released = clocks
        elif 0xf8 <= op <= 0xff:
            reg[op & 7] = acc
            clocks += 1
        elif 0xe8 <= op <= 0xef:
            acc = reg[op & 7]
            clocks += 1
        elif op == 0xf4:
            acc ^= 255
            clocks += 1
        elif op == 0x2e:
            carry, acc = divmod(acc + reg[6], 256)
            clocks += 1
        elif op == 0x33:
            carry, acc = divmod(2*acc + carry, 256)
            clocks += 1
        elif op == 0xe4:
            acc = 0
            clocks += 1
        elif op == 0x95 and arg == 0xe0:
            acc = (-carry) & 255
            clocks += 2
            pc += 1
        elif op == 0x5a:
            acc &= reg[2]
            clocks += 1
        elif op == 0x4b:
            acc |= reg[3]
            clocks += 1
        elif op in (0xd8, 0xdd, 0x60):
            if op == 0x60:
                jump = acc == 0
            else:
                reg[op & 7] = (reg[op & 7]-1) & 255
                jump = reg[op & 7] != 0
            pc += 1
            if jump:
                pc += arg - 256 if arg > 127 else arg
            clocks += 2 + jump
        elif op == 0x75:
            mem[arg] = rom[pc+1]
            pc += 2
            clocks += 3
        elif op == 0x90:
            pc += 2
            clocks += 3
        elif op == 0xf0:
            samples.append(clocks)
            clocks += 3
        elif op in (0, 0xa3):
            clocks += 1
        else:
            raise AssertionError(f"Unexpected opcode {op:02x}")
    raise AssertionError("Wire routine did not return")


def verify(rom):
    starts = list(re.finditer(bytes.fromhex("ae82af837d10e5"), rom))
    assert len(starts) == 18
    for i, entry in enumerate(starts):
        port = i // 6
        bidi = bool(i & 1)
        speed = (150, 300, 600)[(i // 2) % 3]
        period = 24500 / speed
        for bit in range(4 if port == 2 else 8):
            for word in (0, 0xffff, 0x79a5):
                wire = word ^ (0xffff if bidi else 0)
                edges, samples, released, result = execute(
                    rom, entry.start(), port, 1 << bit, wire, bidi, True)
                assert result == 1 and len(edges) == 32
                for pos in range(16):
                    rise, active = edges[pos*2]
                    fall, idle = edges[pos*2+1]
                    assert idle == bidi and active != bidi
                    if pos:
                        assert abs(rise - edges[pos*2-2][0] - period) < 1
                    target = period * (0.75 if word & (0x8000 >> pos) else 0.375)
                    assert abs(fall-rise-target) < 1
                if bidi:
                    assert 0 < released - edges[-1][0] < period
                    assert len(samples) == 88
                    for j in range(84):
                        assert abs(samples[j+4]-samples[j] - 0.8*period) < 1
                    assert execute(rom, entry.start(), port, 1 << bit, wire, bidi, False)[-1] == 0
                else:
                    assert released is None and not samples
    print("18 compiled wire routines: polarity, bit order, pulse widths, port masks, RX clock and timeout OK")


if __name__ == "__main__":
    verify(load_hex(sys.argv[1]))
