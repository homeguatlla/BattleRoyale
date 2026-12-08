"""Generates the visor skill icons as white solid glyphs on transparent PNGs (the HUD tints them).

Solid shapes instead of outlines, and textures at about the size they are drawn (the HUD shows them at
~44 px and Slate does not use mips), so they stay sharp and readable.

Run with any Python that has Pillow:  python Tools/Visor/create_skill_icons.py
Output: Tools/Visor/Icons/T_SkillIcon_*.png, to import into the editor
(Texture Group: UI, Compression: UserInterface2D, Mip Gen: NoMipmaps).
"""
import os

from PIL import Image, ImageDraw

SIZE = 64
# Shapes are designed on a 256 grid and drawn supersampled, then reduced to SIZE.
DESIGN = 256
SUPERSAMPLE = 16
S = SIZE * SUPERSAMPLE
OUTPUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "Icons")


def px(value):
    return int(round(value * S / DESIGN))


def new_canvas():
    mask = Image.new("L", (S, S), 0)
    return mask, ImageDraw.Draw(mask)


def rounded_line(draw, x0, y0, x1, y1, width, fill=255):
    draw.line([px(x0), px(y0), px(x1), px(y1)], fill=fill, width=px(width))
    r = px(width) / 2
    for x, y in ((x0, y0), (x1, y1)):
        draw.ellipse([px(x) - r, px(y) - r, px(x) + r, px(y) + r], fill=fill)


def circle(draw, x, y, r, fill=255):
    draw.ellipse([px(x - r), px(y - r), px(x + r), px(y + r)], fill=fill)


def save(mask, name):
    alpha = mask.resize((SIZE, SIZE), Image.LANCZOS)
    image = Image.new("RGBA", (SIZE, SIZE), (255, 255, 255, 0))
    image.putalpha(alpha)
    os.makedirs(OUTPUT_DIR, exist_ok=True)
    path = os.path.join(OUTPUT_DIR, name)
    image.save(path)
    print("Written", path)


def smoke():
    # Solid cloud with two wisps underneath.
    mask, draw = new_canvas()
    for x, y, r in ((74, 124, 46), (126, 92, 60), (184, 122, 46), (128, 134, 50)):
        circle(draw, x, y, r)
    draw.rectangle([px(74), px(124), px(184), px(170)], fill=255)
    # Gap between the cloud and the wisps.
    draw.rectangle([px(0), px(170), px(DESIGN), px(DESIGN)], fill=0)
    rounded_line(draw, 52, 196, 150, 196, 24)
    rounded_line(draw, 106, 232, 204, 232, 24)
    save(mask, "T_SkillIcon_Smoke.png")


def cross_walls():
    # Solid wall with brick joints, crossed by an arrow (the wall is cut around it).
    mask, draw = new_canvas()
    draw.rectangle([px(86), px(28), px(170), px(228)], fill=255)
    for y in (78, 178):
        draw.line([px(86), px(y), px(170), px(y)], fill=0, width=px(10))
    for x, y0, y1 in ((128, 28, 78), (128, 178, 228)):
        draw.line([px(x), px(y0), px(x), px(y1)], fill=0, width=px(10))
    # Band through the wall, then the arrow.
    draw.rectangle([px(86), px(100), px(170), px(156)], fill=0)
    rounded_line(draw, 14, 128, 70, 128, 28)
    rounded_line(draw, 106, 128, 150, 128, 28)
    draw.rectangle([px(186), px(114), px(204), px(142)], fill=255)
    draw.polygon([(px(250), px(128)), (px(196), px(88)), (px(196), px(168))], fill=255)
    save(mask, "T_SkillIcon_CrossWalls.png")


def shield_dome():
    # Solid dome with an inner ring cut out, over a ground bar.
    mask, draw = new_canvas()
    draw.pieslice([px(28), px(56), px(228), px(256)], 180, 360, fill=255)
    draw.arc([px(76), px(104), px(180), px(208)], 180, 360, fill=0, width=px(14))
    rounded_line(draw, 20, 186, 236, 186, 26)
    save(mask, "T_SkillIcon_ShieldDome.png")


if __name__ == "__main__":
    smoke()
    cross_walls()
    shield_dome()
