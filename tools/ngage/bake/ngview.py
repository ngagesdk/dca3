"""Decode N-Gage TXDs back to RGBA (reference for the device reader) and build
side-by-side contact sheets: original (left) vs baked (right), key shown magenta."""
import struct, sys, os
import numpy as np
from PIL import Image
from rwfile import chunks, ID_STRUCT, ID_TEXTURENATIVE, ID_TEXDICTIONARY
from txd import decode_d3d8_texture, NG_COLORKEY, NG_TEXF_COLORKEY


def decode_ng_txd(buf):
    out = {}
    for t, o, s, v in chunks(buf):
        for t2, o2, s2, v2 in chunks(buf, o, o + s):
            if t2 != ID_TEXTURENATIVE: continue
            for t3, o3, s3, v3 in chunks(buf, o2, o2 + s2):
                if t3 != ID_STRUCT: continue
                p = buf[o3:o3 + s3]
                plat, filt = struct.unpack_from('<II', p, 0)
                assert plat == 14
                name = p[8:40].split(b'\0')[0].decode('latin-1')
                lw, lh, fmt, flags, ncol, _ = struct.unpack_from('<BBBBHH', p, 72)
                w, h = 1 << lw, 1 << lh
                pal = np.frombuffer(p, '<u2', ncol, 80); o = 80 + 2 * ncol
                if fmt == 0:
                    b = np.frombuffer(p, np.uint8, (w * h + 1) // 2, o)
                    c = pal[np.stack([b & 15, b >> 4], 1).reshape(-1)[:w * h]]
                elif fmt == 1:
                    c = pal[np.frombuffer(p, np.uint8, w * h, o)]
                else:
                    c = np.frombuffer(p, '<u2', w * h, o)
                assert o + (w * h + 1) // 2 * (1 if fmt == 0 else 2 if fmt == 1 else 4) <= len(p) + 1
                c = c.reshape(h, w).astype(np.uint32)
                rgb = np.stack([(c >> 8 & 15) * 17, (c >> 4 & 15) * 17, (c & 15) * 17], -1).astype(np.uint8)
                if flags & NG_TEXF_COLORKEY:
                    rgb[c == NG_COLORKEY] = (255, 0, 255)
                out[name.lower()] = rgb
                break
    return out


def sheet(pc_buf, ng_buf, path, cell=64):
    from txd import ID_TEXTURENATIVE as TN
    orig = {}
    for t, o, s, v in chunks(pc_buf):
        for t2, o2, s2, v2 in chunks(pc_buf, o, o + s):
            if t2 != TN: continue
            for t3, o3, s3, v3 in chunks(pc_buf, o2, o2 + s2):
                if t3 == ID_STRUCT:
                    try: d = decode_d3d8_texture(pc_buf[o3:o3 + s3])
                    except Exception: break
                    a = d['rgba'].astype(np.float32) / 255
                    bg = np.array([255, 0, 255], np.float32) / 255
                    rgb = a[..., :3] * a[..., 3:4] + bg * (1 - a[..., 3:4])
                    orig[d['name'].lower()] = (rgb * 255).astype(np.uint8)
                    break
    ng = decode_ng_txd(ng_buf)
    names = [n for n in orig if n in ng][:24]
    cols = 4
    rows = (len(names) + cols - 1) // cols
    img = Image.new('RGB', (cols * (2 * cell + 8), rows * (cell + 4)), (40, 40, 40))
    for i, n in enumerate(names):
        x, y = (i % cols) * (2 * cell + 8), (i // cols) * (cell + 4)
        img.paste(Image.fromarray(orig[n]).resize((cell, cell), Image.Resampling.NEAREST), (x, y))
        img.paste(Image.fromarray(ng[n]).resize((cell, cell), Image.Resampling.NEAREST), (x + cell, y))
    img.save(path)
    return len(names)
