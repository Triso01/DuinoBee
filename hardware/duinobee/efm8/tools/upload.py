"""Silicon Labs AN945 UART host for EFM8BB21. No lock or signature commands."""
from binascii import crc_hqx
import struct
import sys
import time

sys.dont_write_bytecode = True
from firmware import LIMIT, PAGE, load_hex


def command(port, opcode, payload):
    frame = bytes((0x24, len(payload) + 1, opcode)) + payload
    if port.write(frame) != len(frame):
        raise OSError("Short UART write")
    reply = port.read(1)
    if not reply:
        raise OSError("No bootloader reply. Check port, RX/TX and reset with C2D low.")
    if reply != b"\x40":
        cause = {0x41: "address rejected", 0x42: "wrong chip or package",
                 0x43: "CRC mismatch"}.get(reply[0], "unexpected reply")
        raise OSError(f"AN945 command 0x{opcode:02x}: {cause} (0x{reply.hex()})")


def program(port, image, derivative):
    if derivative not in ("3202", "3203") or not 0 < len(image) <= LIMIT:
        raise ValueError("Invalid target or size")
    image += b"\xff" * (-len(image) % PAGE)
    port.reset_input_buffer()
    port.write(b"\xff")  # autobaud
    port.flush()
    time.sleep(0.02)
    command(port, 0x30, bytes.fromhex(derivative))
    command(port, 0x31, b"\xa5\xf1\x00")

    def verify(start, stop):
        crc = crc_hqx(image[start:stop], 0)
        command(port, 0x34, struct.pack(">HHH", start, stop - 1, crc))

    # Erase page 0 first. Leave the reset vector blank until the body verifies.
    for address in range(0, len(image), PAGE):
        command(port, 0x32, struct.pack(">H", address))
    for address in range(0, len(image), 128):
        start = max(1, address)
        stop = address + 128
        block = image[start:stop]
        if block != b"\xff" * len(block):
            command(port, 0x33, struct.pack(">H", start) + block)
    verify(1, len(image))
    command(port, 0x33, b"\x00\x00" + image[:1])
    verify(0, len(image))
    command(port, 0x36, b"\x00\x00")


def main(port_name, path, derivative):
    image = load_hex(path)
    try:
        import serial
    except ImportError:
        sys.exit("Install pyserial with python -m pip install pyserial")
    print(f"DuinoBee: {port_name}, {len(image)} bytes. Bootloader must already be active.")
    with serial.Serial(port_name, 115200, timeout=2, write_timeout=2) as port:
        program(port, image, derivative)
    print("CRC OK. RunApp acknowledged.")


if __name__ == "__main__":
    try:
        main(*sys.argv[1:])
    except (OSError, ValueError) as error:
        sys.exit(f"DuinoBee: {error}")
