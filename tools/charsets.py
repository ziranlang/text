"""Generate charset_data.h from the ICU converters and the C library's iconv.

ICU supplies every set it knows. The four single-byte sets it lacks come from
iconv. C0 controls and DEL always map to themselves: the IBM code pages of ICU
permute 0x1A, 0x1C and 0x7F, which would break a terminal.
"""

import ctypes
import ctypes.util
import re

SINGLE = """ISO-8859-1 ISO-8859-2 ISO-8859-3 ISO-8859-4 ISO-8859-5 ISO-8859-6
ISO-8859-7 ISO-8859-8 ISO-8859-9 ISO-8859-10 ISO-8859-11 ISO-8859-13 ISO-8859-14
ISO-8859-15 WINDOWS-1250 WINDOWS-1251 WINDOWS-1252 WINDOWS-1253 WINDOWS-1254
WINDOWS-1255 WINDOWS-1256 WINDOWS-1257 WINDOWS-1258 IBM850 IBM852 IBM855 IBM857
IBM862 IBM864 IBM874 KOI8-R KOI8-U TIS-620""".split()
ICONV = ["ISO-8859-16", "ISO-IR-111", "TCVN", "ARMSCII-8"]
LOW = list(range(0x40, 0x7F))
EUC = list(range(0xA1, 0xFF))
BIG5 = LOW + EUC
# Name, form, first lead byte, trail bytes and prefixes of the pointer space.
MULTI = [
    ("BIG5", "BIG5", 0x81, BIG5, [b""]),
    ("BIG5-HKSCS", "BIG5", 0x81, BIG5, [b""]),
    ("GB18030", "GB18030", 0x81, LOW + list(range(0x80, 0xFF)), [b""]),
    ("SHIFT_JIS", "SHIFT_JIS", 0x81, LOW + list(range(0x80, 0xFD)), [b""]),
    ("EUC-KR", "EUC", 0xA1, EUC, [b""]),
    ("EUC-JP", "EUC_JP", 0xA1, EUC, [b"", b"\x8f"]),
    (
        "EUC-TW",
        "EUC_TW",
        0xA1,
        EUC,
        [b""] + [bytes([0x8E, 0xA0 + p]) for p in (2, 3, 4, 5, 6, 7, 12, 13, 15)],
    ),
]


class Converter:
    """One ICU converter that stops at the first unmapped character."""

    library = ctypes.CDLL(ctypes.util.find_library("icuuc"))
    version = re.search(r"\.so\.(\d+)", ctypes.util.find_library("icuuc")).group(1)
    pointer, status = ctypes.c_void_p, ctypes.POINTER(ctypes.c_int)

    functions = {}

    def call(self, name, result, *types):
        if name not in self.functions:
            function = getattr(self.library, f"{name}_{self.version}")
            function.restype, function.argtypes = result, types
            self.functions[name] = function
        return self.functions[name]

    def __init__(self, name):
        p, e = self.pointer, self.status
        error = ctypes.c_int(0)
        self.handle = self.call("ucnv_open", p, ctypes.c_char_p, e)(name.encode(), error)
        if error.value > 0:
            raise ValueError(f"ICU has no converter for {name}")
        for direction in ("To", "From"):
            stop = getattr(
                self.library, f"UCNV_{direction.upper()}_U_CALLBACK_STOP_{self.version}"
            )
            self.call(f"ucnv_set{direction}UCallBack", None, p, p, p, p, p, e)(
                self.handle, ctypes.cast(stop, p), None, None, None, error
            )
        self.source, self.target = (ctypes.create_string_buffer(64) for _ in range(2))

    def convert(self, name, data):
        self.call("ucnv_reset", None, self.pointer)(self.handle)
        p, error = self.pointer, ctypes.c_int(0)
        self.source.raw = data.ljust(64, b"\0")
        start, base = ctypes.addressof(self.source), ctypes.addressof(self.target)
        source, target = p(start), p(base)
        types = (p, ctypes.POINTER(p), p, ctypes.POINTER(p), p, p, ctypes.c_byte, self.status)
        self.call(name, None, *types)(
            self.handle, target, base + 64, source, start + len(data), None, 1, error
        )
        return None if error.value > 0 else self.target.raw[: target.value - base]

    def decode(self, data):
        units = self.convert("ucnv_toUnicode", data)
        text = units.decode("utf-16-le", "surrogatepass") if units else ""
        return ord(text) if len(text) == 1 else 0

    def encode(self, code):
        return self.convert("ucnv_fromUnicode", chr(code).encode("utf-16-le"))


def iconv_table(name):
    libc = ctypes.CDLL(None)
    libc.iconv_open.restype = ctypes.c_void_p
    libc.iconv.argtypes = [ctypes.c_void_p] + [ctypes.c_void_p] * 4
    table = []
    for byte in range(128, 256):
        handle = libc.iconv_open(b"UTF-32LE", name.encode())
        # A combining letter stays buffered until the flush call below.
        source, target = ctypes.create_string_buffer(bytes([byte])), (ctypes.c_uint32 * 4)()
        at, out = ctypes.c_void_p(ctypes.addressof(source)), ctypes.c_void_p(ctypes.addressof(target))
        left, room = ctypes.c_size_t(1), ctypes.c_size_t(16)
        libc.iconv(handle, *(ctypes.addressof(x) for x in (at, left, out, room)))
        libc.iconv(handle, None, None, ctypes.addressof(out), ctypes.addressof(room))
        table.append(target[0] if room.value == 12 else 0)
        libc.iconv_close(ctypes.c_void_p(handle))
    return table


def symbol(value):
    return chr(value + 35 + (value >= 57))


def folded(code):
    """Plane 2 follows the BMP. No table uses another plane."""
    if code >> 16 not in (0, 2):
        raise ValueError(hex(code))
    return code if code < 0x10000 else code - 0x10000


def packed(table, base=None):
    """See zx_charset_unpack for the tokens."""
    out, at, previous = "", 0, 0
    pair = lambda n: symbol(n // 91) + symbol(n % 91)
    while at < len(table):

        def run(match):
            n = 0
            while at + n < len(table) and n < 8281 and match(at + n, n):
                n += 1
            return n

        blank = run(lambda i, n: not table[i])
        rising = run(lambda i, n: table[i] and table[i] == previous + n + 1)
        same = run(lambda i, n: base and table[i] and table[i] == base[i])
        count = max(blank, rising, same)
        if blank or count > 3:
            kind = 64 if blank == count else 66 if same == count else 65
            out += symbol(kind) + pair(count - 1)
            at += count
            previous = previous if kind == 64 else table[at - 1]
            continue
        delta = table[at] - previous
        if 1 <= delta <= 64:
            out += symbol(delta - 1)
        elif 65 <= delta < 65 + 8 * 91:
            out += symbol(83 + (delta - 65) // 91) + symbol((delta - 65) % 91)
        else:
            out += symbol(67 + table[at] // 8281) + pair(table[at] % 8281)
        previous = table[at]
        at += 1
    return out


def literal(name, text):
    lines = [text[i : i + 86] for i in range(0, len(text), 86)] or [""]
    quoted = "\n".join('    "' + line.replace("??", '?" "?') + '"' for line in lines)
    return f"static const char {name}[] =\n{quoted};\n"


def identifier(name):
    return "charset_" + name.lower().replace("-", "_")


def main():
    parts, sets, bases = [], [], {}
    for name in SINGLE + ICONV:
        if name in ICONV:
            table = iconv_table(name)
        else:
            icu = Converter(name)
            table = [icu.decode(bytes([b])) for b in range(128, 256)]
        parts.append(literal(identifier(name), packed(table)))
        sets.append((name, "SINGLE", identifier(name), "NULL", "NULL", 0, 0))
    for name, form, lead, trails, prefixes in MULTI:
        icu = Converter(name)
        table = [
            folded(icu.decode(prefix + bytes([first, trail])))
            for prefix in prefixes
            for first in range(lead, 0xFF)
            for trail in trails
        ]
        cells = len(trails) * (0xFF - lead)

        def pointer(data):
            if len(data) < 2 or data[:-2] not in prefixes:
                return None
            row = (data[-2] - lead) * len(trails) + trails.index(data[-1])
            return prefixes.index(data[:-2]) * cells + row

        # The encoder keeps the last pointer of a duplicated character unless
        # fewer exceptions remain with the first one. ICU decides each case.
        first, last = {}, {}
        for index, code in enumerate(table):
            if code:
                first.setdefault(code, index)
                last[code] = index
        chosen = {}
        for code, index in last.items():
            data = icu.encode(code if code < 0x10000 else code + 0x10000)
            # A character that only decodes has no pointer to send.
            chosen[code] = pointer(data) if data else 0xFFFFFFFF
            if chosen[code] is None:
                raise ValueError(f"{name} encodes U+{code:04X} outside its table")
        wrong = {
            rule: sorted((c, p) for c, p in chosen.items() if p is not None and ordered[c] != p)
            for rule, ordered in (("0", first), ("1", last))
        }
        keep = min(wrong, key=lambda rule: len(wrong[rule]))
        base = bases.get("BIG5") if name == "BIG5-HKSCS" else None
        bases[name] = table
        parts.append(literal(identifier(name), packed(table, base)))
        exceptions = "NULL"
        if wrong[keep]:
            exceptions = identifier(name) + "_choice"
            rows = ", ".join(f"{c}, {p}" for c, p in wrong[keep])
            parts.append(f"static const uint32_t {exceptions}[] = {{{rows}, 0}};\n")
        sets.append((name, form, identifier(name), exceptions, "NULL" if not base else identifier("BIG5"), len(table), int(keep)))
        if form == "GB18030":
            # Linear runs of the four-byte codes below U+10000.
            ranges, expected = [], None
            for index in range(39420):
                rest, data = index, []
                for size, low in ((10, 0x30), (126, 0x81), (10, 0x30), (126, 0x81)):
                    data.insert(0, rest % size + low)
                    rest //= size
                code = icu.decode(bytes(data))
                if code != expected:
                    ranges.append((index, code))
                expected = code + 1 if code else 0
            rows = ", ".join(f"{{{i}, {c}}}" for i, c in ranges)
            parts.append(f"static const uint32_t charset_gb18030_ranges[][2] = {{{rows}}};\n")

    ignored, start = [], None
    cyrillic = Converter("KOI8-R")
    for code in list(range(0x80, 0xD800)) + list(range(0xE000, 0x110000)):
        if cyrillic.encode(code) == b"":
            if start is None:
                start = code
        elif start is not None:
            ignored.append((start, code - 1))
            start = None
    rows = ", ".join(f"{{{a}, {b}}}" for a, b in ignored)
    parts.append(f"static const uint32_t charset_ignored[][2] = {{{rows}}};\n")

    print(f"""/* Legacy character sets, generated by tools/charsets.py from the converters of
     * ICU {Converter.version} (Unicode License, see UNICODE-LICENSE.txt). {", ".join(ICONV[:-1])}
     * and {ICONV[-1]} follow their published code charts. */
    #ifndef ZIRAN_TEXT_CHARSET_DATA_H
    #define ZIRAN_TEXT_CHARSET_DATA_H
    """)
    print("\n".join(parts))
    print("static const ZxCharsetTable charset_tables[] = {")
    for name, form, table, exceptions, base, size, keep in sets:
        print(f'    {{"{name}", ZX_CHARSET_{form}, {table}, {base}, {exceptions}, {size}, {keep}}},')
    print("};\n\n#endif")


if __name__ == "__main__":
    main()
