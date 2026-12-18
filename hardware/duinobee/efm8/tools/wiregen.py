"""Generate SDCC naked functions with cycle-counted CIP-51 instructions.

SYSCLK = 24.5 MHz, prefetch off. RMW operations target the output latch
and preserve other bits (including open-drain pins on the same port).
"""
from pathlib import Path

# bit clocks, active clocks for zero and one, clocks per four return samples
TIMING = {150: (163, 61, 122, 131), 300: (82, 31, 61, 65), 600: (41, 15, 31, 33)}


def wire(port, speed, bidi):
    bit, short, long, sample = TIMING[speed]
    output = f"_P{port}"
    direction = output + "MDOUT"
    result = []
    labels = iter(range(300, 400))

    def emit(*lines):
        result.extend(lines)

    def wait(ticks):
        assert ticks >= 0
        if ticks >= 4:
            n = (ticks - 1) // 3
            label = f"{next(labels):05d}$"
            emit(f"mov r0,#{n}", label + ":", "djnz r0," + label)
            ticks -= 3*n + 1
        emit(*(["nop"] * ticks))

    name = f"beeWire{port}_{speed}_{int(bidi)}"
    emit(f"static uint8_t {name}(uint16_t frame) __naked {{", "    frame;", "    __asm")
    emit("mov r6,dpl", "mov r7,dph", "mov r5,#16",
         "mov a,_wireMask", "mov r2,a", "orl " + direction + ",a",
         "cpl a", "mov r3,a")
    high = ["mov a,r2", f"orl {output},a"]
    low = ["mov a,r3", f"anl {output},a"]
    emit("00100$:", *(low if bidi else high))
    # Shift the 16-bit payload into C (6), map C to a port mask (6).
    emit("mov a,r6", "add a,r6", "mov r6,a", "mov a,r7", "rlc a", "mov r7,a")
    wait(short - 12)
    emit("clr a", "subb a,acc")
    if bidi:
        emit("anl a,r2", f"orl {output},a")
    else:
        emit("orl a,r3", f"anl {output},a")
    wait(long - short - 3)
    emit(*(high if bidi else low))
    wait(bit - long - 6)
    emit("djnz r5,00100$")
    if bidi:
        # Release high. Wait up to 256 * 8 clocks for the falling start edge.
        emit("mov a,r3", f"anl {direction},a", "mov dptr,#_wireSamples",
             "mov r5,#22", "mov r0,#0", "00200$:", f"mov a,{output}",
             "anl a,r2", "jz 00201$", "djnz r0,00200$", "mov dpl,#0", "ret",
             "00201$:")
        # Four samples per return bit. Last slot includes the taken DJNZ.
        for i in range(4):
            emit(f"mov a,{output}", "movx @dptr,a", "inc dptr")
            width = (sample // 4) + (i >= 4 - sample % 4)
            wait(width - 6 - (3 if i == 3 else 0))
        emit("djnz r5,00201$")
    emit("mov dpl,#1", "ret", "    __endasm;", "}")
    return name, "\n".join(result)


def generate(folder):
    bodies, cases = [], []
    for port in range(3):
        for speed in TIMING:
            for bidi in (False, True):
                name, body = wire(port, speed, bidi)
                cases.append(f"case {len(cases)}: return {name}(frame);")
                bodies.append(body)
    bodies.append("static uint8_t transfer(uint16_t frame) { switch (wireIndex) {")
    bodies.extend(cases)
    bodies.append("default: return 0; } }")
    (Path(folder) / "bee_wire.h").write_text("\n".join(bodies), encoding="ascii")
