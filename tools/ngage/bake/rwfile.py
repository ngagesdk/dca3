"""RenderWare chunk and GTA III IMG/DIR helpers for the N-Gage asset baker."""
import struct

ID_STRUCT, ID_STRING, ID_EXTENSION = 0x01, 0x02, 0x03
ID_TEXTURENATIVE, ID_TEXDICTIONARY = 0x15, 0x16
SECTOR = 2048


def chunks(buf, start=0, end=None):
    """Yield (type, payload_start, payload_size, version) for the chunks in buf[start:end]."""
    end = len(buf) if end is None else end
    o = start
    while o + 12 <= end:
        t, size, ver = struct.unpack_from('<III', buf, o)
        if o + 12 + size > end:
            break
        yield t, o + 12, size, ver
        o += 12 + size


def chunk(t, payload, ver):
    return struct.pack('<III', t, len(payload), ver) + payload


def read_img(dir_path, img_path):
    """Return [(name, bytes)] in directory order."""
    d = open(dir_path, 'rb').read()
    out = []
    with open(img_path, 'rb') as f:
        for i in range(0, len(d), 32):
            off, size = struct.unpack_from('<II', d, i)
            name = d[i + 8:i + 32].split(b'\0')[0].decode('latin-1')
            f.seek(off * SECTOR)
            out.append((name, f.read(size * SECTOR)))
    return out


def write_img(dir_path, img_path, entries):
    """entries: [(name, bytes)]. Each entry starts on a sector boundary."""
    dir_out = bytearray()
    sector = 0
    with open(img_path, 'wb') as f:
        for name, data in entries:
            n = (len(data) + SECTOR - 1) // SECTOR
            f.write(data + b'\0' * (n * SECTOR - len(data)))
            dir_out += struct.pack('<II', sector, n) + name.encode('latin-1')[:23].ljust(24, b'\0')
            sector += n
    open(dir_path, 'wb').write(dir_out)
    return sector * SECTOR
