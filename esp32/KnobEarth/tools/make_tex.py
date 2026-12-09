#!/usr/bin/env python3
"""make_tex.py: builds tex.bin, the picture data EARTH.EXE reads from its own flash partition ("tex", at 0x310000).

Sources (all NASA imagery, public domain):
  earth-blue-marble.jpg, earth-night.jpg, earth-topology.png, earth-water.png   from the npm package three-globe (example/img)
  clouds.png                                                                       from the npm package three-globe (example/clouds)
  lroc_color_poles_1k.jpg, ldem_3_8bit.jpg                                         NASA SVS CGI Moon Kit (svs.gsfc.nasa.gov/4720)

  python3 -I make_tex.py <folder with those 7 files> <out tex.bin> [preview folder]

Layout (little endian; see tex.h):
  0      header (4096 bytes): "KNOBTEX1", version, offsets/sizes, bump scales
  ecol   Earth colour   2048 x 1024  uint16  panel order 565 (blue in the top 5 bits, red in the low 5: the ST7701 wiring)
  eaux   Earth extras   1024 x  512  uint32  byte0 clouds, byte1 city lights (bit0 = water), byte2/3 = bump A/B (int8)
  moon   Moon           1024 x  512  uint32  low 16 bits colour (panel 565), byte2/3 = bump A/B (int8)
Bump A/B: the height map's slope, ready for the renderer: A = -k dh/dlon / cos(lat)^2, B = -k dh/dlat / cos(lat),
so lighting needs no division per pixel (see globe.cpp). Float scales in the header turn the int8 back into slopes.
"""
import os, struct, sys
import numpy as np
from PIL import Image, ImageFilter

SRC, OUT = sys.argv[1], sys.argv[2]
PREV = sys.argv[3] if len(sys.argv) > 3 else None
P = lambda n: os.path.join(SRC, n)
BAYER = (np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) + 0.5) / 16.0 - 0.5

def load(n, size, mode='RGB'):
    im = Image.open(P(n))
    if mode == 'RGBA': im = im.convert('RGBA')
    else: im = im.convert(mode)
    if im.size != size: im = im.resize(size, Image.LANCZOS if im.size[0] > size[0] else Image.BICUBIC)
    return np.asarray(im).astype(np.float32)

def pack565(rgb):  # rgb float 0..255 (H,W,3) -> uint16 panel order, ordered dither
    h, w, _ = rgb.shape
    d = np.tile(BAYER, (h // 4 + 1, w // 4 + 1))[:h, :w]
    r = np.clip(np.floor(rgb[..., 0] / 255 * 31 + 0.5 + d), 0, 31).astype(np.uint16)
    g = np.clip(np.floor(rgb[..., 1] / 255 * 63 + 0.5 + d), 0, 63).astype(np.uint16)
    b = np.clip(np.floor(rgb[..., 2] / 255 * 31 + 0.5 + d), 0, 31).astype(np.uint16)
    return (b << 11) | (g << 5) | r

def unpack565(p):
    r = (p & 31).astype(np.float32) * 255 / 31; g = ((p >> 5) & 63).astype(np.float32) * 255 / 63; b = (p >> 11).astype(np.float32) * 255 / 31
    return np.stack([r, g, b], -1)

def bump(height, strength, rho_min=0.12):
    """height (H,W) float -> int8 A, int8 B and their float scales"""
    h, w = height.shape
    dlon, dlat = 2 * np.pi / w, np.pi / h
    lat = (0.5 - (np.arange(h) + 0.5) / h) * np.pi
    rho = np.maximum(np.cos(lat), rho_min)[:, None]
    dh_dlon = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) / (2 * dlon)
    up = np.vstack([height[:1], height[:-1]]); dn = np.vstack([height[1:], height[-1:]])
    dh_dlat = (up - dn) / (2 * dlat)                      # north is up (smaller row)
    se, sn = dh_dlon / rho, dh_dlat                        # slope east / north per radian of arc
    k = strength / max(np.percentile(np.abs(np.concatenate([se.ravel(), sn.ravel()])), 99.5), 1e-6)
    A = -k * se / rho
    B = -k * sn / rho
    mid = np.abs(lat) < np.radians(60)                     # scale on the mid latitudes; the poles just clip
    sa = max(np.percentile(np.abs(A[mid]), 99.9), 1e-6) / 127.0
    sb = max(np.percentile(np.abs(B[mid]), 99.9), 1e-6) / 127.0
    qa = np.clip(np.round(A / sa), -127, 127).astype(np.int8)
    qb = np.clip(np.round(B / sb), -127, 127).astype(np.int8)
    return qa, qb, sa, sb

# ---------- Earth colour 2048 x 1024 ----------
EW, EH = 2048, 1024
col = load('earth-blue-marble.jpg', (EW, EH))
water_hi = load('earth-water.png', (EW, EH), 'L') > 128
# oceans a little darker and deeper blue, as seen from space; land a touch more saturated
o = col[water_hi]
o = o * np.array([0.70, 0.80, 0.92], np.float32)
col[water_hi] = o
land = col[~water_hi]
grey = land.mean(axis=1, keepdims=True)
col[~water_hi] = np.clip(grey + (land - grey) * 1.12, 0, 255)
ecol = pack565(col)

# ---------- Earth extras 1024 x 512 ----------
AW, AH = 1024, 512
cl = load('clouds.png', (AW, AH), 'RGBA')[..., 3]
clouds = np.clip(cl * 1.08, 0, 255).astype(np.uint8)
night = load('earth-night.jpg', (AW, AH))
lights = np.maximum(0, night[..., 0] - 0.28 * night[..., 2] - 3.0)
lights = np.clip(lights / max(np.percentile(lights, 99.7), 1) * 255, 0, 255)
water = load('earth-water.png', (AW, AH), 'L') > 128
lights[water] *= 0.15                                   # ships / offshore glow only faint
lb = (lights.astype(np.uint8) & 0xFE) | water.astype(np.uint8)
topo = np.asarray(Image.open(P('earth-topology.png')).convert('L').resize((AW, AH), Image.LANCZOS).filter(ImageFilter.GaussianBlur(0.8))).astype(np.float32)
ea, eb, esa, esb = bump(topo, 0.55)
eaux = clouds.astype(np.uint32) | (lb.astype(np.uint32) << 8) | (ea.view(np.uint8).astype(np.uint32) << 16) | (eb.view(np.uint8).astype(np.uint32) << 24)

# ---------- Moon 1024 x 512 ----------
mc = load('lroc_color_poles_1k.jpg', (AW, AH))
mcol = pack565(mc)
mh = np.asarray(Image.open(P('ldem_3_8bit.jpg')).convert('L').resize((AW, AH), Image.LANCZOS).filter(ImageFilter.GaussianBlur(0.6))).astype(np.float32)
ma, mb, msa, msb = bump(mh, 0.8)
moon = mcol.astype(np.uint32) | (ma.view(np.uint8).astype(np.uint32) << 16) | (mb.view(np.uint8).astype(np.uint32) << 24)

# ---------- write ----------
HDR = 4096
off_ecol = HDR
off_eaux = off_ecol + ecol.nbytes
off_moon = off_eaux + eaux.nbytes
total = off_moon + moon.nbytes
hdr = struct.pack('<8sIIIIIIIIIIIffffI', b'KNOBTEX1', 1, HDR,
                  off_ecol, EW, EH, off_eaux, AW, AH, off_moon, AW, AH,
                  esa, esb, msa, msb, total)
hdr = hdr.ljust(HDR, b'\0')
with open(OUT, 'wb') as f:
    f.write(hdr); f.write(ecol.astype('<u2').tobytes()); f.write(eaux.astype('<u4').tobytes()); f.write(moon.astype('<u4').tobytes())
print(f'{OUT}: {total} bytes ({total / 1048576:.2f} MB)  earth bump {esa:.5f}/{esb:.5f}  moon bump {msa:.5f}/{msb:.5f}')

if PREV:
    os.makedirs(PREV, exist_ok=True)
    Image.fromarray(unpack565(ecol).astype(np.uint8)).resize((1024, 512)).save(os.path.join(PREV, 'ecol.png'))
    Image.fromarray(clouds).save(os.path.join(PREV, 'clouds.png'))
    Image.fromarray(lb).save(os.path.join(PREV, 'lights.png'))
    Image.fromarray((ea.astype(np.int16) + 128).astype(np.uint8)).save(os.path.join(PREV, 'ebumpA.png'))
    Image.fromarray(unpack565(mcol).astype(np.uint8)).save(os.path.join(PREV, 'moon.png'))
    Image.fromarray((mb.astype(np.int16) + 128).astype(np.uint8)).save(os.path.join(PREV, 'mbumpB.png'))
