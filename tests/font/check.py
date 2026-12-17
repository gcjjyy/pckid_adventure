"""Check UTF-8 layout and DEJAVU 8x14 and SAMHERO 16x14 rasters without DOSBox."""
import ctypes
import hashlib
import pathlib
import struct
import subprocess
import tempfile
import unicodedata


PITCH, HEIGHT = 320, 200
ASCII, HANGUL, LINE = 8, 16, 14
ROOT = pathlib.Path(__file__).resolve().parents[2]
FONT = ROOT / 'art' / 'font'
BITS = [bytes((b >> n) & 1 for n in range(7, -1, -1)) for b in range(256)]


def samhero_reference():
    raw = (FONT / 'ALL_FONT.16P').read_bytes()
    assert hashlib.sha256(raw).hexdigest() == (
        '526a46e654b2f18dcd808c3a66a0366a61884107f136d46a0b356302489b660d')
    # Little-endian KS X 1001 index, then 14 big-endian 16-bit raster rows.
    # Let Python decode the Wansung index independently of the C lookup.
    masks = {}
    for index, bitmap in struct.iter_unpack('<H28s', raw):
        if 0xB0A1 <= index <= 0xC8FE or 0xA4A1 <= index <= 0xA4D3:
            char = index.to_bytes(2, 'big').decode('euc_kr')
            masks[char] = b''.join(BITS[b] for b in bitmap)
    assert sum('가' <= c <= '힣' for c in masks) == 2350
    assert sum('ㄱ' <= c <= 'ㅣ' for c in masks) == 51
    return masks


def check(lib):
    size = PITCH * HEIGHT
    guard = LINE * PITCH + PITCH
    storage = ctypes.create_string_buffer(size + 2 * guard)
    page = ctypes.addressof(storage) + guard
    draw, width = lib.text_draw, lib.text_width
    draw.restype = None
    draw.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int,
                     ctypes.c_int, ctypes.c_char_p]
    width.argtypes = [ctypes.c_char_p]

    def glyph(s):
        ctypes.memset(page, 0, (LINE + 2) * PITCH)
        draw(page, 0, 0, 1, s)
        assert not any(ctypes.string_at(page + LINE * PITCH, 2 * PITCH)), s
        return b''.join(ctypes.string_at(page + y * PITCH, HANGUL)
                        for y in range(LINE))

    reference = samhero_reference()
    latin = (FONT / 'ASCII.FNT').read_bytes()
    assert len(latin) == 96 * 16
    assert hashlib.sha256(latin).hexdigest() == (
        '4493fa541814577c6a0b001159ad2c78bb41976e8da7b4fecac392523a750ef5')
    rasters = set()
    for code in range(0xAC00, 0xD7A4):
        char = chr(code)
        a = char.encode()
        b = unicodedata.normalize('NFD', char).encode()
        assert width(a) == width(b) == HANGUL, char
        pixels = glyph(a)
        assert pixels == glyph(b) and any(pixels), char
        if char in reference:
            assert pixels == reference[char], char
        assert pixels not in rasters, char
        rasters.add(pixels)

    for start, stop, advance in [(32, 127, ASCII), (0x3131, 0x3164, HANGUL)]:
        for code in range(start, stop):
            s = chr(code).encode()
            assert width(s) == advance, chr(code)
            pixels = glyph(s)
            assert pixels not in rasters and (code == 32 or any(pixels)), chr(code)
            if advance == ASCII:
                # Compare all 16 original rows, including the two blank margins.
                base = (code - 31) * 16
                rows = [pixels[i:i+HANGUL] for i in range(0, len(pixels), HANGUL)]
                ink = bytes(sum(bit << (7-j) for j, bit in enumerate(row[:ASCII]))
                            for row in rows)
                assert bytes(1) + ink + bytes(1) == latin[base:base+16], chr(code)
                assert all(not any(row[ASCII:]) for row in rows), chr(code)
            else:
                assert pixels == reference[chr(code)], chr(code)
            rasters.add(pixels)

    for text, expected in [
            ('', 0), (' ', 8), ('PCKID', 40), ('피시키드의 모험', 120),
            ('1-2  언덕', 72), ('♥', 8), ('🍄', 8), ('Ä', 8),
            ('PC\n한글', 32), ('한글\r\nPC', 32), ('\nabc\n', 24),
            ('A' * 40, 320), ('한' * 20, 320), ('Z한!ㄱㅏ', 64)]:
        assert width(text.encode()) == expected, repr(text)
    assert not any(glyph(b' '))
    assert glyph(b'\xea') == glyph(b'?')
    assert width(b'\x80\xe0\xf0') == 3 * ASCII

    # Build a reference one glyph at a time, independent of the renderer's
    # horizontal advances, newline handling and clipping. VGA index 0 is ink.
    lines = ['피시키드 PC', '모험!']
    text = (lines[0] + '\r\n' + unicodedata.normalize('NFD', lines[1])).encode()
    assert width(text) == 88
    ink = []
    for line, value in enumerate(lines):
        column = 0
        for char in value:
            advance = ASCII if char.isascii() else HANGUL
            pixels = glyph(char.encode())
            for i, pixel in enumerate(pixels):
                if pixel:
                    ink.append((column + i % HANGUL, line * LINE + i // HANGUL))
            column += advance

    for x in (-90, -50, -15, -2, 0, 200, 284, 312, 319, 320):
        for y in (-28, -20, -13, -1, 0, 172, 186, 187, 199, 200):
            ctypes.memset(storage, 7, len(storage))
            draw(page, x, y, 0, text)
            want = bytearray([7]) * len(storage)
            for dx, dy in ink:
                if 0 <= x + dx < PITCH and 0 <= y + dy < HEIGHT:
                    want[guard + (y + dy) * PITCH + x + dx] = 0
            assert storage.raw == want, (x, y)
    print('SAMHERO pixel match for 2,350 Wansung syllables and 51 Jamo. '
          'DEJAVU pixel match for 95 ASCII glyphs. Verified 11,172 NFC/NFD syllables, '
          '8x14 / 16x14 layout and clipping.')


if __name__ == '__main__':
    source = ROOT / 'engine' / 'text.c'
    with tempfile.TemporaryDirectory() as tmp:
        obj = str(pathlib.Path(tmp) / 'text.so')
        subprocess.run(['cc', '-std=c89', '-pedantic', '-Wall', '-Wextra',
                        '-Werror', '-O2', '-shared', '-fPIC', '-D__far=',
                        str(source), '-o', obj], check=True)
        check(ctypes.CDLL(obj))
