# PICO-8 "pxa" code decompressor (format from zepto8 / pico-8 0.2.0+)
import sys
def pxa_decompress(data):
    assert data[:4] == b'\0pxa', data[:4]
    length = (data[4] << 8) | data[5]
    pos = 8 * 8  # bit position after header
    def bit():
        nonlocal pos
        b = (data[pos >> 3] >> (pos & 7)) & 1
        pos += 1
        return b
    def bits(n):
        v = 0
        for i in range(n):
            v |= bit() << i
        return v
    mtf = list(range(256))
    out = bytearray()
    while len(out) < length:
        if bit():
            unary = 0
            while bit():
                unary += 1
            unary_mask = (1 << unary) - 1
            idx = bits(4 + unary) + (unary_mask << 4)
            c = mtf.pop(idx); mtf.insert(0, c)
            out.append(c)
        else:
            if bit():
                nbits = 5 if bit() else 10
            else:
                nbits = 15
            offset = bits(nbits) + 1
            if nbits == 10 and offset == 1:
                # raw block of bytes until 0
                while True:
                    c = bits(8)
                    if c == 0: break
                    out.append(c)
                continue
            ln = 3
            while True:
                part = bits(3)
                ln += part
                if part != 7: break
            for i in range(ln):
                out.append(out[-offset])
    return bytes(out[:length])
if __name__ == '__main__':
    d = open(sys.argv[1], 'rb').read()
    sys.stdout.buffer.write(pxa_decompress(d[0x4300:]))
