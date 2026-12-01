"""PC (D3D8) TXD -> N-Gage native TXD (see src/ngage/assets/ngasset.h)."""
import struct
import numpy as np
from PIL import Image
from rwfile import chunks, chunk, ID_STRUCT, ID_STRING, ID_EXTENSION, ID_TEXTURENATIVE, ID_TEXDICTIONARY

PLATFORM_D3D8, NG_PLATFORM = 8, 14
NG_TEX_PAL4, NG_TEX_PAL8, NG_TEX_RAW16 = 0, 1, 2
NG_TEXF_COLORKEY, NG_TEXF_TRANSLUCENT = 1, 2
NG_COLORKEY, NG_COLORKEY_SUBST = 0x0000, 0x0001
C1555, C565, C4444, LUM8, C8888, C888, C555 = 0x100, 0x200, 0x300, 0x400, 0x500, 0x600, 0xA00
PAL8, PAL4 = 0x2000, 0x4000


def _decode_dxt(data, w, h, comp):
    """DXT1/3 decoder (rare in GTA III PC). Returns RGBA uint8 array (h, w, 4)."""
    out = np.zeros((h, w, 4), np.uint8)
    bs = 8 if comp == 1 else 16
    o = 0
    for by in range(0, h, 4):
        for bx in range(0, w, 4):
            blk = data[o:o + bs]; o += bs
            alpha = None
            if comp != 1:
                a = int.from_bytes(blk[:8], 'little'); blk = blk[8:]
                alpha = [((a >> (4 * i)) & 15) * 17 for i in range(16)]
            c0, c1, bits = struct.unpack('<HHI', blk[:8])
            def rgb(c): return [((c >> 11) & 31) * 255 // 31, ((c >> 5) & 63) * 255 // 63, (c & 31) * 255 // 31, 255]
            p0, p1 = rgb(c0), rgb(c1)
            if c0 > c1 or comp != 1:
                pal = [p0, p1, [(2 * a + b) // 3 for a, b in zip(p0, p1)], [(a + 2 * b) // 3 for a, b in zip(p0, p1)]]
            else:
                pal = [p0, p1, [(a + b) // 2 for a, b in zip(p0, p1)], [0, 0, 0, 0]]
            for i in range(16):
                y, x = by + i // 4, bx + i % 4
                if y < h and x < w:
                    px = list(pal[(bits >> (2 * i)) & 3])
                    if alpha is not None: px[3] = alpha[i]
                    out[y, x] = px
    return out


def decode_d3d8_texture(p):
    """p: STRUCT payload of a D3D8 texture native. Returns dict with name, mask, filter, rgba."""
    plat, filt = struct.unpack_from('<II', p, 0)
    if plat != PLATFORM_D3D8:
        raise ValueError('platform %d' % plat)
    name = p[8:40].split(b'\0')[0].decode('latin-1')
    mask = p[40:72].split(b'\0')[0].decode('latin-1')
    fmt, has_alpha, w, h, depth, levels, rtype, comp = struct.unpack_from('<IIHHBBBB', p, 72)
    o = 88
    pal = None
    if fmt & (PAL4 | PAL8):
        n = 32 if fmt & PAL4 else 256
        pal = np.frombuffer(p, np.uint8, n * 4, o).reshape(n, 4); o += n * 4
    size = struct.unpack_from('<I', p, o)[0]; o += 4
    d = p[o:o + size]
    if comp:
        rgba = _decode_dxt(d, w, h, comp)
    elif pal is not None:
        if fmt & PAL4:
            b = np.frombuffer(d, np.uint8, (w * h + 1) // 2)
            idx = np.stack([b & 15, b >> 4], 1).reshape(-1)[:w * h]
        else:
            idx = np.frombuffer(d, np.uint8, w * h)
        rgba = pal[idx].reshape(h, w, 4).copy()
    else:
        base = fmt & 0xF00
        if base in (C8888, C888):
            px = np.frombuffer(d, np.uint8, w * h * 4).reshape(h, w, 4)
            rgba = px[:, :, [2, 1, 0, 3]].copy()           # stored BGRA
            if base == C888: rgba[:, :, 3] = 255
        else:
            v = np.frombuffer(d, '<u2', w * h).reshape(h, w).astype(np.uint32)
            rgba = np.zeros((h, w, 4), np.uint8)
            if base == C1555:
                rgba[..., 0] = (v >> 10 & 31) * 255 // 31; rgba[..., 1] = (v >> 5 & 31) * 255 // 31
                rgba[..., 2] = (v & 31) * 255 // 31; rgba[..., 3] = np.where(v & 0x8000, 255, 0)
            elif base == C565:
                rgba[..., 0] = (v >> 11 & 31) * 255 // 31; rgba[..., 1] = (v >> 5 & 63) * 255 // 63
                rgba[..., 2] = (v & 31) * 255 // 31; rgba[..., 3] = 255
            elif base == C4444:
                rgba[..., 0] = (v >> 8 & 15) * 17; rgba[..., 1] = (v >> 4 & 15) * 17
                rgba[..., 2] = (v & 15) * 17; rgba[..., 3] = (v >> 12 & 15) * 17
            elif base == C555:
                rgba[..., 0] = (v >> 10 & 31) * 255 // 31; rgba[..., 1] = (v >> 5 & 31) * 255 // 31
                rgba[..., 2] = (v & 31) * 255 // 31; rgba[..., 3] = 255
            else:
                raise ValueError('format 0x%x' % fmt)
    if not has_alpha:
        rgba[:, :, 3] = 255
    return dict(name=name, mask=mask, filter=filt, rgba=rgba)


def _pow2_floor(n):
    p = 1
    while p * 2 <= n: p *= 2
    return p


def encode_ng_texture(t, cap):
    """Resize to power-of-two <= cap, quantise to 12-bit, pick PAL4/PAL8/RAW16."""
    rgba = t['rgba']
    h, w = rgba.shape[:2]
    nw, nh = min(_pow2_floor(w), cap), min(_pow2_floor(h), cap)
    a = rgba[:, :, 3]
    translucent = bool(((a > 16) & (a < 240)).any())
    # Binary alpha (fences, foliage): cut out below 50%. Partial alpha (glass,
    # smoke): only near-zero alpha is cut out; the rest keeps its colour and the
    # renderer draws the texture with a fixed 50% blend (NG_TEXF_TRANSLUCENT).
    key_below = 16 if translucent else 128
    keyed = bool((a < key_below).any())
    if (nw, nh) != (w, h):
        # resize premultiplied so transparent texels don't bleed their colour in
        f = rgba.astype(np.float32) / 255.0
        f[..., :3] *= f[..., 3:4]
        img = Image.fromarray((f * 255 + 0.5).astype(np.uint8), 'RGBA').resize((nw, nh), Image.Resampling.BOX)
        f = np.asarray(img).astype(np.float32) / 255.0
        al = np.maximum(f[..., 3:4], 1e-6)
        f[..., :3] = np.where(f[..., 3:4] > 0, f[..., :3] / al, 0)
        rgba = np.clip(f * 255 + 0.5, 0, 255).astype(np.uint8)
    q = (rgba[..., :3].astype(np.uint32) * 15 + 127) // 255           # 0..15 per channel
    c12 = (q[..., 0] << 8) | (q[..., 1] << 4) | q[..., 2]
    if keyed:
        c12 = np.where(c12 == NG_COLORKEY, NG_COLORKEY_SUBST, c12)
        c12 = np.where(rgba[..., 3] < key_below, NG_COLORKEY, c12)
    flags = (NG_TEXF_COLORKEY if keyed else 0) | (NG_TEXF_TRANSLUCENT if translucent else 0)
    flat = c12.reshape(-1).astype(np.uint16)
    colours, inverse = np.unique(flat, return_inverse=True)
    if len(colours) <= 16:
        fmt, pal = NG_TEX_PAL4, colours
        idx = inverse.astype(np.uint8)
        if len(idx) % 2: idx = np.append(idx, 0)
        texels = (idx[0::2] | (idx[1::2] << 4)).astype(np.uint8).tobytes()
    elif len(colours) <= 256:
        fmt, pal = NG_TEX_PAL8, colours
        texels = inverse.astype(np.uint8).tobytes()
    else:
        # more than 256 12-bit colours: median-cut to 256 (the key colour stays exact)
        rgb = np.stack([(c12 >> 8 & 15) * 17, (c12 >> 4 & 15) * 17, (c12 & 15) * 17], -1).astype(np.uint8)
        pimg = Image.fromarray(rgb, 'RGB').quantize(255 if keyed else 256, Image.Quantize.MEDIANCUT)
        pi = np.asarray(pimg).reshape(-1)
        pp = np.array(pimg.getpalette()[:3 * 256], np.uint32).reshape(-1, 3)
        pq = (pp * 15 + 127) // 255
        p12 = ((pq[:, 0] << 8) | (pq[:, 1] << 4) | pq[:, 2]).astype(np.uint16)
        if keyed:
            p12 = np.where(p12 == NG_COLORKEY, NG_COLORKEY_SUBST, p12)
            keymask = flat == NG_COLORKEY
            n = len(p12)
            p12 = np.append(p12[:255], NG_COLORKEY)
            pi = np.where(keymask, len(p12) - 1, np.minimum(pi, 254))
        fmt, pal = NG_TEX_PAL8, p12
        texels = pi.astype(np.uint8).tobytes()
    lw, lh = nw.bit_length() - 1, nh.bit_length() - 1
    out = struct.pack('<II', NG_PLATFORM, t['filter'])
    out += t['name'].encode('latin-1')[:31].ljust(32, b'\0') + t['mask'].encode('latin-1')[:31].ljust(32, b'\0')
    out += struct.pack('<BBBBHH', lw, lh, fmt, flags, len(pal), 0)
    out += np.asarray(pal, '<u2').tobytes() + texels
    return out, dict(w=nw, h=nh, fmt=fmt, flags=flags, colours=len(pal))


def convert_txd(buf, cap_for):
    """buf: PC TXD file. cap_for(texture name) -> max size. Returns (ng_txd_bytes, [stats])."""
    stats = []
    for t, o, s, ver in chunks(buf):
        if t != ID_TEXDICTIONARY:
            continue
        natives = []
        dict_struct = None
        for t2, o2, s2, v2 in chunks(buf, o, o + s):
            if t2 == ID_STRUCT:
                dict_struct = buf[o2:o2 + s2]
            elif t2 == ID_TEXTURENATIVE:
                sub = list(chunks(buf, o2, o2 + s2))
                if sub and sub[0][0] == ID_STRUCT and struct.unpack_from('<I', buf, sub[0][1])[0] != PLATFORM_D3D8:
                    # non-PC texture (one stray PS2 TXD in the PC data): names come from the
                    # STRING chunks; bake a grey 8x8 placeholder so references still resolve
                    strs = [buf[o3:o3 + s3].split(b'\0')[0].decode('latin-1') for t3, o3, s3, v3 in sub if t3 == ID_STRING]
                    tex = dict(name=strs[0] if strs else 'unnamed', mask=strs[1] if len(strs) > 1 else '',
                               filter=0x1106, rgba=np.full((8, 8, 4), (128, 128, 128, 255), np.uint8))
                    payload, st = encode_ng_texture(tex, 8)
                    st['name'] = tex['name']; st['placeholder'] = True; stats.append(st)
                    natives.append(chunk(ID_TEXTURENATIVE, chunk(ID_STRUCT, payload, v2) + chunk(ID_EXTENSION, b'', v2), v2))
                    continue
                for t3, o3, s3, v3 in sub:
                    if t3 == ID_STRUCT:
                        tex = decode_d3d8_texture(buf[o3:o3 + s3])
                        payload, st = encode_ng_texture(tex, cap_for(tex['name']))
                        st['name'] = tex['name']; stats.append(st)
                        natives.append(chunk(ID_TEXTURENATIVE, chunk(ID_STRUCT, payload, v3) + chunk(ID_EXTENSION, b'', v3), v2))
                        break
        n = len(natives)
        dict_struct = struct.pack('<HH', n, 0)    # texture count, device id 0
        body = chunk(ID_STRUCT, dict_struct, ver) + b''.join(natives) + chunk(ID_EXTENSION, b'', ver)
        return chunk(ID_TEXDICTIONARY, body, ver), stats
    raise ValueError('no texture dictionary')
