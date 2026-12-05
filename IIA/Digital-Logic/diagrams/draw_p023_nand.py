from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


SCALE = 2
WIDTH, HEIGHT = 1600, 1300
INK = '#18222d'
CJK = '/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc'
LATIN = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
image = Image.new('RGB', (WIDTH * SCALE, HEIGHT * SCALE), 'white')
draw = ImageDraw.Draw(image)


def font(value, size):
    path = CJK if any('\u4e00' <= c <= '\u9fff' for c in value) else LATIN
    return ImageFont.truetype(path, size * SCALE)


def txt(x, y, value, size=30, anchor='lm'):
    draw.text((x * SCALE, y * SCALE), value, font=font(value, size), fill=INK, anchor=anchor)


def wire(points, width=3):
    draw.line([(int(x * SCALE), int(y * SCALE)) for x, y in points], fill=INK,
              width=width * SCALE, joint='curve')


def dot(x, y, radius=5):
    draw.ellipse(((x-radius) * SCALE, (y-radius) * SCALE,
                  (x+radius) * SCALE, (y+radius) * SCALE), fill=INK)


def nand(x, y, inputs=2, label='与非门'):
    """Draw a rectangular NAND; return input y positions and output point."""
    w, h = 170, max(86, 34 * inputs + 28)
    draw.rectangle((x * SCALE, y * SCALE, (x+w) * SCALE, (y+h) * SCALE),
                   outline=INK, width=3 * SCALE)
    txt(x + w/2, y + h/2, '&', size=38, anchor='mm')
    bubble_x, cy = x + w + 13, y + h/2
    draw.ellipse(((bubble_x-8) * SCALE, (cy-8) * SCALE,
                  (bubble_x+8) * SCALE, (cy+8) * SCALE),
                 fill='white', outline=INK, width=3 * SCALE)
    if inputs == 1:
        ys = [cy]
    else:
        gap = (h - 34) / (inputs - 1)
        ys = [y + 17 + i * gap for i in range(inputs)]
    return ys, (bubble_x + 8, cy), (x+w, h)


def panel_title(y, title, formula):
    txt(55, y, title, size=38)
    txt(55, y + 53, formula, size=29)


# P0
panel_title(45, 'P0：最低位', 'P0 = A0 B0')
ys, out, _ = nand(390, 125, 2)
txt(345, ys[0], 'A0', anchor='rm')
txt(345, ys[1], 'B0', anchor='rm')
wire([(350, ys[0]), (390, ys[0])])
wire([(350, ys[1]), (390, ys[1])])
wire([out, (820, out[1])])
wire([(820, out[1]), (820, 225), (960, 225)])
wire([(820, out[1]), (820, 325), (960, 325)])
dot(820, out[1])
ys2, out2, _ = nand(960, 182, 2)
wire([(820, 225), (960, ys2[0])])
wire([(820, 325), (960, ys2[1])])
wire([out2, (1350, out2[1])])
txt(1380, out2[1], 'P0', size=34)
txt(960, 365, '两个输入接同一根线，相当于取反', size=24)

# P2
panel_title(455, 'P2：第二高位', 'P2 = A1 B1 overline(A0 B0)')
ys3, out3, _ = nand(210, 565, 2)
txt(165, ys3[0], 'A0', anchor='rm')
txt(165, ys3[1], 'B0', anchor='rm')
wire([(170, ys3[0]), (210, ys3[0])])
wire([(170, ys3[1]), (210, ys3[1])])
ys4, out4, _ = nand(790, 525, 3)
txt(745, ys4[0], 'A1', anchor='rm')
txt(745, ys4[1], 'B1', anchor='rm')
wire([(750, ys4[0]), (790, ys4[0])])
wire([(750, ys4[1]), (790, ys4[1])])
wire([out3, (610, out3[1]), (610, ys4[2]), (790, ys4[2])])
txt(625, ys4[2] - 22, '来自前一个与非门', size=22)
wire([out4, (1150, out4[1])])
wire([(1150, out4[1]), (1150, 680), (1280, 680)])
wire([(1150, out4[1]), (1150, 780), (1280, 780)])
dot(1150, out4[1])
ys5, out5, _ = nand(1280, 637, 2)
wire([(1150, 680), (1280, ys5[0])])
wire([(1150, 780), (1280, ys5[1])])
wire([out5, (1510, out5[1])])
txt(1540, out5[1], 'P2', size=34)
txt(1280, 825, '最后一个与非门取反', size=24)

# P3
panel_title(890, 'P3：最高位', 'P3 = A1 A0 B1 B0')
ys6, out6, _ = nand(620, 1010, 4)
labels = ['A1', 'A0', 'B1', 'B0']
for label, y in zip(labels, ys6):
    txt(575, y, label, anchor='rm')
    wire([(580, y), (620, y)])
wire([out6, (1060, out6[1])])
wire([(1060, out6[1]), (1060, 1130), (1180, 1130)])
wire([(1060, out6[1]), (1060, 1230), (1180, 1230)])
dot(1060, out6[1])
ys7, out7, _ = nand(1180, 1087, 2)
wire([(1060, 1130), (1180, ys7[0])])
wire([(1060, 1230), (1180, ys7[1])])
wire([out7, (1510, out7[1])])
txt(1540, out7[1], 'P3', size=34)
txt(1180, 1275, '两个输入接同一根线，相当于取反', size=24)

output = Path(__file__).with_name('第1题_2_P0_P2_P3_与非门.png')
image.save(output)
print(output)
