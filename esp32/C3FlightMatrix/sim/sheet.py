from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops
import sys
rows = [r.split(':') for r in sys.argv[1].split(';')]       # label:tag
frames = [int(x) for x in sys.argv[2].split(',')]
cell, gap, pad, lab = 14, 18, 24, 34
pw = 16 * cell
Wd = pad + len(frames) * (pw + gap) - gap + pad
Hd = pad + len(rows) * (pw + lab + gap) - gap + pad
img = Image.new('RGB', (Wd, Hd), (8, 6, 16)); d = ImageDraw.Draw(img)
try: font = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf', 18)
except: font = ImageFont.load_default()
for si, (name, tag) in enumerate(rows):
    y0 = pad + si * (pw + lab + gap)
    d.text((pad, y0), name, fill=(230, 220, 255), font=font)
    for fi, f in enumerate(frames):
        x0 = pad + fi * (pw + gap)
        src = Image.open(f'out/{tag}_{f:03d}.ppm').convert('RGB')
        panel = Image.new('RGB', (pw, pw)); glow = Image.new('RGB', (pw, pw))
        pd, gd = ImageDraw.Draw(panel), ImageDraw.Draw(glow)
        for y in range(16):
            for x in range(16):
                c = tuple(int(255 * (v / 255) ** 0.75) for v in src.getpixel((x, y)))
                cx, cy = x * cell + cell / 2, y * cell + cell / 2
                base = c if max(c) > 18 else (20, 16, 34)
                pd.ellipse([cx - 5.2, cy - 5.2, cx + 5.2, cy + 5.2], fill=base)
                gd.ellipse([cx - 6, cy - 6, cx + 6, cy + 6], fill=c)
        panel = ImageChops.add(panel, glow.filter(ImageFilter.GaussianBlur(5)), scale=1.4)
        img.paste(panel, (x0, y0 + lab))
img.save(sys.argv[3]); print(img.size)
