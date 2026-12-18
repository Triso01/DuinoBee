"""No connected hardware required."""
from pathlib import Path
import struct
import sys
import tempfile
import unittest

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "hardware/duinobee/efm8/tools"))
import upload
from firmware import LIMIT, PAGE, load_hex


def xmodem(data):
    crc = 0
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            crc = ((crc << 1) ^ (0x1021 if crc & 0x8000 else 0)) & 0xffff
    return crc


class Bootloader:
    def __init__(self, chip="3203", fault=None):
        self.chip = bytes.fromhex(chip)
        self.fault = fault
        self.flash = bytearray(16384)
        self.ops = []
        self.ready = False
        self.writes = []

    def reset_input_buffer(self):
        self.autobaud = False

    def flush(self):
        pass

    def read(self, n):
        assert n == 1
        return self.reply

    def write(self, frame):
        if frame == b"\xff":
            self.autobaud = True
            return 1
        assert self.autobaud and frame[0] == 0x24 and frame[1] == len(frame)-2
        op, payload = frame[2], frame[3:]
        self.ops.append(op)
        self.reply = b"\x40"
        if op == 0x30:
            if payload != self.chip:
                self.reply = b"\x42"
            if self.fault == "timeout":
                self.reply = b""
        elif op == 0x31:
            assert payload == b"\xa5\xf1\x00"
            self.ready = True
        else:
            assert self.ready
            addr = int.from_bytes(payload[:2], "big")
            if op == 0x32:
                assert addr % PAGE == 0 and addr < LIMIT
                self.flash[addr:addr+PAGE] = b"\xff" * PAGE
            elif op == 0x33:
                block = payload[2:]
                assert 1 <= len(block) <= 128 and addr+len(block) <= LIMIT
                assert addr // PAGE == (addr + len(block)-1) // PAGE
                assert self.flash[addr:addr+len(block)] == b"\xff" * len(block)
                self.flash[addr:addr+len(block)] = block
                self.writes.append(addr)
            elif op == 0x34:
                start, end, crc = struct.unpack(">HHH", payload)
                assert start <= end < LIMIT
                if self.fault == "crc" or crc != xmodem(self.flash[start:end+1]):
                    self.reply = b"\x43"
            elif op == 0x36:
                assert payload == bytes(2)
            else:
                raise AssertionError(f"Forbidden command {op}")
        return len(frame)


def record(addr, values, kind=0):
    body = struct.pack(">BHB", len(values), addr, kind) + values
    return ":" + (body + bytes([-sum(body) & 255])).hex() + "\n"


class UploadTest(unittest.TestCase):
    def test_roundtrip(self):
        for size in (127, 128, 129, 511, 512, 513, LIMIT):
            device = Bootloader("3202")
            image = bytes((i+2) & 255 for i in range(size))
            upload.program(device, image, "3202")
            self.assertEqual(device.flash[:size], image)
            self.assertEqual(device.flash[LIMIT:], bytes(512))
            self.assertEqual(device.writes[-1], 0)
            self.assertEqual(device.ops[-4:], [0x34, 0x33, 0x34, 0x36])

    def test_wrong_device(self):
        device = Bootloader()
        with self.assertRaisesRegex(OSError, "wrong chip"):
            upload.program(device, bytes(512), "3202")
        self.assertEqual(device.ops, [0x30])

    def test_timeout(self):
        device = Bootloader(fault="timeout")
        with self.assertRaises(OSError):
            upload.program(device, bytes(512), "3203")
        self.assertEqual(device.ops, [0x30])

    def test_corruption(self):
        device = Bootloader(fault="crc")
        with self.assertRaisesRegex(OSError, "CRC"):
            upload.program(device, bytes(512), "3203")
        self.assertEqual(device.flash[0], 255)
        self.assertNotIn(0x36, device.ops)

    def test_too_large(self):
        device = Bootloader()
        with self.assertRaises(ValueError):
            upload.program(device, bytes(LIMIT+1), "3203")
        self.assertFalse(device.ops)

    def test_hex(self):
        first = record(0, bytes([2, 0, 3, 0x22]))
        irq = record(0x2b, bytes([2, 0, 3]))
        end = record(0, b"", 1)
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "test.hex"
            path.write_text(first + irq + end)
            self.assertEqual(len(load_hex(path)), 46)
            for bad in (first + end, first + irq, first + first + irq + end,
                        first + irq + end + end, first + irq + ":00000001FF00",
                        first + irq + record(LIMIT, bytes(1)) + end,
                        first + irq + ":00000001FE"):
                path.write_text(bad)
                with self.assertRaises(ValueError):
                    load_hex(path)


if __name__ == "__main__":
    unittest.main()
