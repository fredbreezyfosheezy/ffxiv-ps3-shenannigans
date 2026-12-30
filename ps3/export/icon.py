# Draws ps3/icon.png, the viewer's picture on the XMB. Everything in it is made here.
import math, random, sys
from PIL import Image, ImageDraw, ImageFilter, ImageFont
W, H, S = 320, 176, 4
im = Image.new('RGB', (W * S, H * S)); d = ImageDraw.Draw(im)
top, low = (24, 30, 66), (232, 150, 92)
for y in range(H * S):
    t = (y / (H * S)) ** 1.3
    d.line([(0, y), (W * S, y)], fill=tuple(round(a + (b - a) * t) for a, b in zip(top, low)))
r = random.Random(14)
for _ in range(70):
    x, y = r.random() * W * S, r.random() ** 2 * H * S * .55
    q = r.choice((1, 2, 3)); d.ellipse([x, y, x + q, y + q], fill=(255, 240, 220))
glow = Image.new('L', im.size); ImageDraw.Draw(glow).ellipse([210 * S, 30 * S, 290 * S, 110 * S], fill=150)
im.paste(Image.new('RGB', im.size, (255, 226, 170)), mask=glow.filter(ImageFilter.GaussianBlur(26 * S))); d = ImageDraw.Draw(im)
for base, tall, colour, k in ((118, 22, (150, 84, 74), 1.7), (136, 18, (98, 52, 60), 2.9), (154, 10, (48, 28, 44), 4.3)):
    pts = [(0, H * S)]
    for x in range(0, W + 4, 4):
        y = base - tall * (math.sin(x * .021 * k + k) * .6 + abs(math.sin(x * .05 + k * 3)) * .6)
        pts.append((x * S, round(y / 5) * 5 * S if base == 118 else y * S))
    d.polygon(pts + [(W * S, H * S)], fill=colour)
def text(size, at, what, fill):
    f = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf', size * S)
    d.text((at[0] * S + S, at[1] * S + S), what, font=f, fill=(20, 14, 30)); d.text((at[0] * S, at[1] * S), what, font=f, fill=fill)
text(40, (18, 24), '1.23b', (255, 246, 228)); text(17, (20, 74), 'Map Viewer', (255, 220, 176))
im.resize((W, H), Image.LANCZOS).save(sys.argv[1])
