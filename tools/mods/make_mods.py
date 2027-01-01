#!/usr/bin/env python3
"""Red Two's own mods (a folder each here, with its mod.ini; what a mod is: src/runtime/modstore.h).

  make_mods.py --out FOLDER    writes each as a mod's folder, FOLDER/<id>/ (to try: R2_MODS_DIR=FOLDER)
  make_mods.py --site FOLDER   writes them into a checkout of github.com/gminustwo/mods, game folder FOLDER
                               (e.g. ../../mods/red_two): mod.json, the .zip and a picture of each

Needs Pillow. The textures and the pictures are drawn here: nothing of the game is in them."""
import argparse, io, json, math, os, random, zipfile

from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
DATE = '2027-01-01'
AI = 'Made with Claude.'

# Where the codes write, in each release of the game (tools/region_match.py found the others from the USA's):
#   hud    gHud.mAlpha, f32: at 0 the displays are not drawn; the game sets it to 1 again each frame
#   lives  the lives left, a byte (the one after it is the front end's screen)
#   craft  the player's craft; its data is at +0x37C, the damage of its laser bolts at +0x118 there
#          (weak, weak with the better lasers, strong, strong with the better lasers)
RELEASES = {
    #            hud         lives       craft
    'GSWE64': (0x7FDF6314, 0x800962EE, 0x7FDEFE14),
    'GSWP64': (0x7FDF73C4, 0x8009318E, 0x7FDF0EC4),
    'GSWF64': (0x7FDF83C4, 0x8009318E, 0x7FDF1EC4),
    'GSWD64': (0x7FDFB3C4, 0x8009318E, 0x7FDF4EC4),
    'GSWI64': (0x7FDF83C4, 0x8009318E, 0x7FDF1EC4),
    'GSWS64': (0x7FDFF3C4, 0x8009318E, 0x7FDF8EC4),
    'GSWJ13': (0x7FDF93C4, 0x800931CE, 0x7FDF2EC4),
}


def clean_screen(hud, lives, craft):
    return f'[OnFrame]\n$No displays\n0x{hud:08X}:dword:0x00000000\n'


def one_life(hud, lives, craft):
    at = lives & 0x01FFFFFF
    return ('[Gecko]\n$One life\n'
            f'*If there is more than one life left, there is one\n'
            f'{0x2C000000 | at:08X} 00FF0100\n'
            f'{at:08X} 00000001\n'
            'E0000000 80008000\n')


def heavy_lasers(hud, lives, craft):
    damage = ''.join(f'{0x14000118 + 4 * i:08X} {d:08X}\n' for i, d in enumerate((20, 30, 40, 60)))
    return ('[Gecko]\n$Twice the damage\n'
            "*The player's craft, its data, the damage of its four kinds of bolts (10, 15, 20, 30 in the game)\n"
            f'48000000 {craft:08X}\n'
            'DE000000 80008180\n'
            '58010000 0000037C\n'
            'DE000000 80008180\n'
            f'{damage}'
            'E0000000 80008000\n')


CODES = {'clean-screen': clean_screen, 'one-life': one_life, 'heavy-lasers': heavy_lasers}


# ---------------------------------------------------------------- the crosshair's four textures
# Each is white with its brightness as its alpha too: the game gives it its color. Smaller levels (_mip1 ...)
# have lines of their own, never thinner than a pixel and a half: on a small picture they would fade away.
def texture(w, h, draw, level=0):
    k, n = 8, 1 << level
    im = Image.new('L', (w * k // n, h * k // n), 0)
    draw(ImageDraw.Draw(im), lambda *v: [x * k / n for x in v], max(6.5, 0.8 * n))
    im = im.resize((w // n, h // n), Image.LANCZOS)
    return Image.merge('RGBA', (im, im, im, im))


def bar(d, at, x0, y0, x1, y1, t):  # a line from one point to another (level or upright), t to each side
    q = at(min(x0, x1) - t, min(y0, y1) - t, max(x0, x1) + t, max(y0, y1) + t)
    d.rounded_rectangle(q, radius=min(q[2] - q[0], q[3] - q[1]) / 2, fill=255)


def marks(d, at, t):  # the near one, 32x48 in the game: a dot and four short marks
    cx, cy, r = 128, 192, t * 2.1
    d.ellipse(at(cx - r, cy - r, cx + r, cy + r), fill=255)
    for x, y in ((1, 0), (-1, 0), (0, 1), (0, -1)):
        bar(d, at, cx + x * 46, cy + y * 46, cx + x * 88, cy + y * 88, t)


def corners(d, at, t):  # the far one, 64x48: four corners
    for x in (-1, 1):
        for y in (-1, 1):
            cx, cy = 256 + x * 196, 192 + y * 138
            bar(d, at, cx, cy, cx - x * 62, cy, t)
            bar(d, at, cx, cy, cx, cy - y * 62, t)


def nothing(d, at, t):
    pass


TEXTURES = {'fine-crosshair': {
    'tex1_32x48_3ddad38dfb0685a8_1': (256, 384, marks),
    'tex1_64x48_4b56e729e1d2abea_1': (512, 384, corners),
    'tex1_8x48_c463ba9dbded709f_1': (64, 384, nothing),     # (the lines at the rings' sides)
    'tex1_8x48_f39e81072e38b53b_1': (64, 384, nothing),
}}


# ---------------------------------------------------------------- the mods
def png(im):
    b = io.BytesIO()
    im.save(b, 'PNG', optimize=True)
    return b.getvalue()


def mods():
    for name in sorted(os.listdir(HERE)):
        path = os.path.join(HERE, name, 'mod.ini')
        if not os.path.isfile(path):
            continue
        text = open(path, encoding='utf-8').read().replace('\r\n', '\n')
        m = {'text': []}
        for line in text.split('\n')[1:]:
            if '=' in line:
                k, v = (x.strip() for x in line.split('=', 1))
                m['text'].append(v) if k == 'text' else m.__setitem__(k, v)
        assert text.startswith('[mod]\n') and m['id'] == name and len(m['about']) <= 70, name
        files = {'mod.ini': text.encode()}
        if name in CODES:
            for release, at in RELEASES.items():
                files['codes.ini' if release == 'GSWE64' else f'codes_{release}.ini'] = CODES[name](*at).encode()
        for file, (w, h, draw) in TEXTURES.get(name, {}).items():
            for level in range(4):
                files[f'textures/{file}{f"_mip{level}" if level else ""}.png'] = png(texture(w, h, draw, level))
        assert len(files) > 1, name
        yield m, files


# ---------------------------------------------------------------- the pictures (drawn at twice their size)
K = 2
W, H = 1280, 720
GOLD, HOLO, GREEN, RED, INK = (255, 200, 92), (112, 205, 255), (128, 255, 150), (255, 84, 60), (6, 9, 18)


class Picture:
    def __init__(self, seed):
        rnd = random.Random(seed)
        top, low = Image.new('RGB', (W * K, H * K), (4, 6, 16)), Image.new('RGB', (W * K, H * K), (16, 40, 74))
        self.im = Image.composite(low, top, Image.linear_gradient('L').resize((W * K, H * K)))
        d = ImageDraw.Draw(self.im)
        for _ in range(260):
            x, y, r, b = rnd.random() * W, rnd.random() * 450, rnd.choice((0.7, 0.9, 1.5)), rnd.randint(90, 230)
            d.ellipse([v * K for v in (x - r, y - r, x + r, y + r)], fill=(b, b, min(255, b + 20)))
        # the ground: a grid of light going away over low hills
        def at(x, z):
            y = 26 * math.sin(x * 0.9 + 1.3) * math.cos(z * 0.55) + 16 * math.sin(x * 2.1 + z)
            return (640 + x * 1500 / z, 400 + (230 - y * 1.6) * 2.2 / z)
        xs = [i * 0.5 for i in range(-26, 27)]
        zs = [1.0 * 1.17 ** i for i in range(19)]
        for near, far in reversed(list(zip(zs, zs[1:]))):
            fade = max(0.16, 1 - far / 20)
            line = tuple(int(a * fade * 0.62) for a in HOLO)
            fill = tuple(int(a + (b - a) * (1 - fade) * 0.5) for a, b in zip((7, 15, 30), (16, 40, 74)))
            for a, b in zip(xs, xs[1:]):
                q = [at(a, near), at(b, near), at(b, far), at(a, far)]
                d.polygon([(x * K, y * K) for x, y in q], fill=fill, outline=line)

    def glow(self, draw, blur=9, strength=1.0):
        """What draw(d) paints, with a shine around it"""
        layer = Image.new('RGBA', self.im.size, (0, 0, 0, 0))
        draw(ImageDraw.Draw(layer))
        shine = layer.filter(ImageFilter.GaussianBlur(blur * K))
        shine.putalpha(shine.getchannel('A').point(lambda v: min(255, int(v * 1.5 * strength))))
        base = self.im.convert('RGBA')
        self.im = Image.alpha_composite(Image.alpha_composite(base, shine), layer).convert('RGB')

    def line(self, points, color, width, blur=9):
        self.glow(lambda d: d.line([(x * K, y * K) for x, y in points], fill=color, width=int(width * K), joint='curve'), blur)

    def text(self, x, y, text, size, color, anchor='mm'):
        font = ImageFont.truetype('bahnschrift.ttf', size * K)
        font.set_variation_by_name('Bold SemiCondensed')
        self.glow(lambda d: d.text((x * K, y * K), text, font=font, fill=color, anchor=anchor), 12, 0.6)

    def craft(self, x, y, s, color, fill=None, roll=0.0, blur=8):
        """A small dart of a ship from behind: this project's own"""
        shape = [(0, -20), (10, -6), (92, 10), (96, -14), (102, 14), (30, 22), (12, 18), (0, 24)]
        shape += [(-a, b) for a, b in reversed(shape[1:-1])]
        c, n = math.cos(roll), math.sin(roll)
        pts = [((x + (a * c - b * n) * s) * K, (y + (a * n + b * c) * s) * K) for a, b in shape]
        def draw(d):
            d.polygon(pts, fill=fill or INK)
            d.line(pts + pts[:2], fill=color, width=int(3 * K), joint='curve')
        self.glow(draw, blur)

    def save(self):
        return png(self.im.resize((W, H), Image.LANCZOS))


def tinted(im, size, color):
    im = im.resize(size, Image.LANCZOS)
    return Image.merge('RGBA', [Image.new('L', size, c) for c in color] + [im.getchannel('A')])


def picture_crosshair():
    p = Picture(3)
    p.craft(660, 322, 0.62, RED, roll=-0.3)
    for im, w, h, color in ((texture(512, 384, corners), 600, 450, HOLO), (texture(256, 384, marks), 300, 450, GREEN)):
        layer = Image.new('RGBA', p.im.size, (0, 0, 0, 0))
        layer.paste(tinted(im, (w * K, h * K), color), ((640 - w // 2) * K, (322 - h // 2) * K))
        shine = layer.filter(ImageFilter.GaussianBlur(7 * K))
        p.im = Image.alpha_composite(Image.alpha_composite(p.im.convert('RGBA'), shine), layer).convert('RGB')
    return p.save()


def picture_screen():
    p = Picture(8)
    p.craft(640, 430, 1.5, GOLD, roll=0.16)
    def frame(d):  # where the displays were: dashes only
        def dashes(pts):
            for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
                n = max(1, int(math.hypot(x1 - x0, y1 - y0) / 13))
                for i in range(0, n, 2):
                    a, b = i / n, min(1, (i + 1) / n)
                    d.line([(x0 + (x1 - x0) * a) * K, (y0 + (y1 - y0) * a) * K, (x0 + (x1 - x0) * b) * K, (y0 + (y1 - y0) * b) * K],
                           fill=HOLO + (190,), width=3 * K)
        for x, y, r in ((150, 590, 82), (1130, 590, 82), (1130, 128, 62)):
            n = int(r * 0.24) * 2
            for i in range(0, n, 2):
                d.arc([v * K for v in (x - r, y - r, x + r, y + r)], i * 360 / n, (i + 1) * 360 / n, fill=HOLO + (190,), width=3 * K)
        dashes([(68, 66), (372, 66), (372, 128), (68, 128), (68, 66)])
        dashes([(400, 612), (880, 612), (880, 672), (400, 672), (400, 612)])
    p.glow(frame, 6, 0.5)
    return p.save()


def picture_life():
    p = Picture(21)
    for x in (250, 1030):
        p.craft(x, 330, 1.45, (74, 92, 118), (10, 15, 27), blur=1)
        p.line([(x - 104, 250), (x + 104, 414)], RED, 9)
        p.line([(x + 104, 250), (x - 104, 414)], RED, 9)
    p.craft(640, 330, 2.0, GOLD, (44, 30, 10), blur=16)
    p.text(640, 560, '1', 150, GOLD)
    return p.save()


def picture_lasers():
    p = Picture(34)
    aim = (668, 236)
    for x in (462, 818):
        for a, b in ((0.0, 0.3), (0.42, 0.66), (0.74, 0.88)):
            at = lambda t: (x + (aim[0] - x) * t, 520 + (aim[1] - 520) * t)
            w = 21 * (1 - a) + 4
            p.line([at(a), at(b)], RED, w, 15)
            p.line([at(a + 0.012), at(b - 0.012)], (255, 226, 205), w * 0.4, 2)
    def burst(d):
        rnd = random.Random(5)
        for i in range(26):
            t, r = i * math.tau / 26, rnd.uniform(44, 132)
            d.line([aim[0] * K, aim[1] * K, (aim[0] + r * math.cos(t)) * K, (aim[1] + r * math.sin(t)) * K], fill=GOLD, width=int(rnd.uniform(2, 6) * K))
        d.ellipse([v * K for v in (aim[0] - 30, aim[1] - 30, aim[0] + 30, aim[1] + 30)], fill=(255, 244, 210))
    p.glow(burst, 15)
    p.craft(640, 546, 2.0, GOLD, (44, 30, 10), blur=12)
    p.text(1120, 590, '×2', 130, GOLD)
    return p.save()


PICTURES = {'fine-crosshair': picture_crosshair, 'clean-screen': picture_screen, 'one-life': picture_life, 'heavy-lasers': picture_lasers}


def packed(files):
    b = io.BytesIO()
    with zipfile.ZipFile(b, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for name, data in files.items():
            info = zipfile.ZipInfo(name, (2027, 1, 1, 0, 0, 0))  # (the same file each time)
            info.compress_type, info.external_attr = zipfile.ZIP_DEFLATED, 0o644 << 16
            z.writestr(info, data)
    return b.getvalue()


def write(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    if not os.path.exists(path) or open(path, 'rb').read() != data:
        open(path, 'wb').write(data)


a = argparse.ArgumentParser()
a.add_argument('--out')
a.add_argument('--site')
a = a.parse_args()
for m, files in mods():
    if a.out:
        for name, data in files.items():
            write(os.path.join(a.out, m['id'], name), data)
    if a.site:
        folder = os.path.join(a.site, m['id'])
        about = {'name': m['name'], 'author': m['author'], 'kind': m['kind'], 'version': m['version'], 'date': DATE,
                 'about': m['about'], 'description': m['text'], 'file': m['id'] + '.zip', 'pictures': ['1.png'], 'ai': AI}
        write(os.path.join(folder, 'mod.json'), (json.dumps(about, indent=2, ensure_ascii=False) + '\n').encode())
        write(os.path.join(folder, m['id'] + '.zip'), packed(files))
        write(os.path.join(folder, '1.png'), PICTURES[m['id']]())
    print(m['id'], m['version'], len(files), 'files')
