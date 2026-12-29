"""Compare charset.h with ICU and iconv, sequence by sequence.

Run from the text module: python3 tests/charset.py
"""

import ctypes
from multiprocessing import Pool
from pathlib import Path
import runpy
import subprocess
import tempfile

root = Path(__file__).parent.parent
tool = runpy.run_path(str(root / "tools/charsets.py"))
WIDE = [entry[0] for entry in tool["MULTI"]]


def sequences(name):
    """Every byte, every pair and the longer forms of a set."""
    yield from (bytes([a]) for a in range(256))
    if name not in WIDE:
        return
    high, cells = range(0x80, 0x100), range(0xA1, 0xFF)
    yield from (bytes([a, b]) for a in high for b in range(256))
    if name == "EUC-JP":
        yield from (bytes([0x8F, a, b]) for a in high for b in high)
    if name == "EUC-TW":
        yield from (bytes([0x8E, p, a, b]) for p in range(0xA1, 0xB1) for a in cells for b in cells)
    if name == "GB18030":
        for first in (*range(0x81, 0x86), 0x8F, 0x90, 0xE3, 0xE4, 0xFE):
            for second in range(0x30, 0x3A):
                for third in range(0x81, 0xFF):
                    yield from (bytes([first, second, third, d]) for d in range(0x30, 0x3A))


def compare(task):
    path, name = task
    code = ctypes.CDLL(path)
    output, encoded = (ctypes.c_uint32 * 16)(), ctypes.create_string_buffer(4)
    decoded = written = 0

    def ours(data):
        code.charset_decode(data, len(data), output)
        return output[1 : 1 + output[0]]

    assert code.charset_select(name.encode()), name
    if name in tool["ICONV"]:
        for byte in (*range(0x20, 0x7F), *range(0x80, 0x100)):
            command = ["iconv", "-f", name, "-t", "UTF-32LE"]
            text = subprocess.run(command, input=bytes([byte]), capture_output=True).stdout
            expected = int.from_bytes(text, "little") or 0xFFFD
            assert ours(bytes([byte])) == [expected], (name, byte, text)
        return 223, 0
    icu, wide = tool["Converter"](name), name in WIDE
    # Bytes that no standard assigns but ICU reads. It also permutes three
    # controls of the IBM code pages, so controls are left out below.
    unassigned = {"BIG5": (b"\x80", b"\xff"), "EUC-JP": tuple(b"\x8e" + bytes([b]) for b in range(0xE0, 0xE5))}
    for data in sequences(name):
        if min(data) < 0x20 or 0x7F in data or data.startswith(unassigned.get(name, b"none")):
            continue
        expected, result = icu.convert("ucnv_toUnicode", data), ours(data)
        if expected is None:
            assert 0xFFFD in result, (name, data, result)
        else:
            text = expected.decode("utf-16-le", "surrogatepass")
            assert result == [ord(c) for c in text], (name, data, result)
        decoded += 1
    for value in (*range(0x20, 0x7F), *range(0x80, 0xD800), *range(0xE000, 0x30000)):
        data, count = icu.encode(value), code.charset_encode(value, encoded)
        result = encoded.raw[:count] if count >= 0 else None
        # Legacy tables also accept private-use characters they never decode.
        private = wide and (value == 0x80 or 0xE000 <= value < 0xF900)
        assert data == result or private, (name, hex(value), data, result)
        written += 1
    return decoded, written


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as folder, Pool(8) as pool:
        library = str(Path(folder, "charset.so"))
        flags = "-std=c99 -O2 -Wall -Wextra -Werror -fsanitize=undefined -shared -fPIC".split()
        subprocess.check_call(["cc", *flags, "-o", library, root / "tests/charset.c"])
        # The largest sets come last in the list. Start them first.
        names = [*reversed(WIDE), *tool["SINGLE"], *tool["ICONV"]]
        counts = pool.map(compare, [(library, name) for name in names], chunksize=1)
        decoded, written = map(sum, zip(*counts))
        version = tool["Converter"].version
        print(f"{decoded} byte sequences and {written} characters match ICU {version} and iconv")
