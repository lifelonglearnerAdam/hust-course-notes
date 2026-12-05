from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

S = 2
INK = '#18222d'
CJK = '/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc'
LATIN = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
OUT = Path(__file__).parent


def setup(width=1500, height=620):
    im = Image.new('RGB', (width * S, height * S), 'white')
    return im, ImageDraw.Draw(im)


def fnt(value, size):
    path = CJK if any('\u4e00' <= c <= '\u9fff' for c in value) else LATIN
    return ImageFont.truetype(path, size * S)


def text(d, x, y, value, size=30, anchor='lm'):
    d.text((x * S, y * S), value, fill=INK, font=fnt(value, size), anchor=anchor)


def wire(d, pts, width=3):
    d.line([(int(x * S), int(y * S)) for x, y in pts], fill=INK,
           width=width * S, joint='curve')


def dot(d, x, y, r=5):
    d.ellipse(((x-r) * S, (y-r) * S, (x+r) * S, (y+r) * S), fill=INK)


def nand(d, x, y, count=2, w=170):
    h = max(86, 34 * count + 28)
    d.rectangle((x*S, y*S, (x+w)*S, (y+h)*S), outline=INK, width=3*S)
    text(d, x+w/2, y+h/2, '&', size=38, anchor='mm')
    cy = y + h/2
    bx = x+w+8
    d.ellipse(((bx-8)*S, (cy-8)*S, (bx+8)*S, (cy+8)*S),
              fill='white', outline=INK, width=3*S)
    gap = (h-34)/(count-1) if count > 1 else 0
    inputs = [y+17+i*gap for i in range(count)] if count > 1 else [cy]
    return inputs, (bx+8, cy)


def title(d, name, formula):
    text(d, 55, 55, name, size=40)
    text(d, 55, 112, formula, size=30)


# P0: two NANDs, second has its inputs tied together.
im, d = setup()
title(d, 'P0：最低位', 'P0 = A0 B0')
ys, out = nand(d, 240, 205, 2)
text(d, 185, ys[0], 'A0', anchor='rm'); text(d, 185, ys[1], 'B0', anchor='rm')
wire(d, [(195, ys[0]), (240, ys[0])]); wire(d, [(195, ys[1]), (240, ys[1])])
branch_x = 650
wire(d, [out, (branch_x, out[1])]); dot(d, branch_x, out[1])
ys2, out2 = nand(d, 850, 245, 2)
wire(d, [(branch_x, min(out[1], *ys2)), (branch_x, max(out[1], *ys2))])
wire(d, [(branch_x, ys2[0]), (850, ys2[0])]); wire(d, [(branch_x, ys2[1]), (850, ys2[1])])
wire(d, [out2, (1300, out2[1])]); text(d, 1330, out2[1], 'P0', size=36)
text(d, 850, 405, '两个输入接同一根线，完成取反', size=26)
im.save(OUT/'第1题_2_P0_与非门.png')


# P2: A0/B0 NAND output feeds a 3-input NAND with A1 and B1, then invert.
im, d = setup(1650, 700)
title(d, 'P2：第二高位', 'P2 = A1 B1 · 非(A0 B0)')
ys0, out0 = nand(d, 150, 275, 2)
text(d, 95, ys0[0], 'A0', anchor='rm'); text(d, 95, ys0[1], 'B0', anchor='rm')
wire(d, [(105, ys0[0]), (150, ys0[0])]); wire(d, [(105, ys0[1]), (150, ys0[1])])
ys1, out1 = nand(d, 650, 230, 3)
text(d, 595, ys1[0], 'A1', anchor='rm'); text(d, 595, ys1[1], 'B1', anchor='rm')
wire(d, [(605, ys1[0]), (650, ys1[0])]); wire(d, [(605, ys1[1]), (650, ys1[1])])
wire(d, [out0, (470, out0[1]), (470, ys1[2]), (650, ys1[2])])
branch_x = 1060
wire(d, [out1, (branch_x, out1[1])]); dot(d, branch_x, out1[1])
ys2, out2 = nand(d, 1250, 275, 2)
wire(d, [(branch_x, min(out1[1], *ys2)), (branch_x, max(out1[1], *ys2))])
wire(d, [(branch_x, ys2[0]), (1250, ys2[0])]); wire(d, [(branch_x, ys2[1]), (1250, ys2[1])])
wire(d, [out2, (1570, out2[1])]); text(d, 1600, out2[1], 'P2', size=36)
text(d, 1250, 455, '最后一个与非门取反', size=26)
im.save(OUT/'第1题_2_P2_与非门.png')


# P3: 4-input NAND followed by tied-input NAND inverter.
im, d = setup(1650, 700)
title(d, 'P3：最高位', 'P3 = A1 A0 B1 B0')
ys0, out0 = nand(d, 370, 220, 4)
for label, y in zip(('A1', 'A0', 'B1', 'B0'), ys0):
    text(d, 315, y, label, anchor='rm'); wire(d, [(325, y), (370, y)])
branch_x = 900
wire(d, [out0, (branch_x, out0[1])]); dot(d, branch_x, out0[1])
ys1, out1 = nand(d, 1100, 265, 2)
wire(d, [(branch_x, min(out0[1], *ys1)), (branch_x, max(out0[1], *ys1))])
wire(d, [(branch_x, ys1[0]), (1100, ys1[0])]); wire(d, [(branch_x, ys1[1]), (1100, ys1[1])])
wire(d, [out1, (1570, out1[1])]); text(d, 1600, out1[1], 'P3', size=36)
text(d, 1100, 445, '两个输入接同一根线，完成取反', size=26)
im.save(OUT/'第1题_2_P3_与非门.png')

print('generated P0/P2/P3 diagrams')
