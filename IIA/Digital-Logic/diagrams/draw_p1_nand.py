from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


SCALE = 2
WIDTH, HEIGHT = 1560, 850
INK = '#18222d'
CJK_FONT = '/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc'
LATIN_FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
image = Image.new('RGB', (WIDTH * SCALE, HEIGHT * SCALE), 'white')
draw = ImageDraw.Draw(image)


def line(points):
    draw.line([(x * SCALE, y * SCALE) for x, y in points],
              fill=INK, width=3 * SCALE, joint='curve')


def text(x, y, value, size=30, anchor='lm'):
    font_path = CJK_FONT if any('\u4e00' <= char <= '\u9fff' for char in value) else LATIN_FONT
    font = ImageFont.truetype(font_path, size * SCALE)
    draw.text((x * SCALE, y * SCALE), value, font=font, fill=INK, anchor=anchor)


def dot(x, y):
    radius = 5
    draw.ellipse(((x - radius) * SCALE, (y - radius) * SCALE,
                  (x + radius) * SCALE, (y + radius) * SCALE), fill=INK)


def nand_gate(left, center_y):
    middle, right = left + 55, left + 110
    top, bottom = center_y - 45, center_y + 45
    line([(left, top), (middle, top)])
    line([(left, top), (left, bottom), (middle, bottom)])
    draw.arc((left * SCALE, top * SCALE, right * SCALE, bottom * SCALE),
             -90, 90, fill=INK, width=3 * SCALE)
    draw.ellipse((right * SCALE, (center_y - 8) * SCALE,
                  (right + 16) * SCALE, (center_y + 8) * SCALE),
                 fill='white', outline=INK, width=3 * SCALE)


text(55, 47, '第1题（2）：用6个与非门实现 P1 这一路', size=36)
text(55, 107, '左边2个产生反向乘积，右边4个组成异或电路。', size=27)

# Two complemented partial products feed a conventional four-NAND XOR.
nand_gate(205, 230)
nand_gate(205, 670)
for y, upper, lower in ((230, 'A₁', 'B₀'), (670, 'A₀', 'B₁')):
    text(80, y - 20, upper, anchor='rm')
    text(80, y + 20, lower, anchor='rm')
    line([(100, y - 20), (205, y - 20)])
    line([(100, y + 20), (205, y + 20)])

nand_gate(590, 450)
nand_gate(960, 250)
nand_gate(960, 650)
nand_gate(1270, 450)

line([(331, 230), (960, 230)])
line([(490, 230), (490, 430), (590, 430)])
dot(490, 230)
line([(331, 670), (960, 670)])
line([(440, 670), (440, 470), (590, 470)])
dot(440, 670)

line([(716, 450), (820, 450)])
line([(820, 270), (820, 630)])
line([(820, 270), (960, 270)])
line([(820, 630), (960, 630)])
dot(820, 450)

line([(1086, 250), (1180, 250), (1180, 430), (1270, 430)])
line([(1086, 650), (1180, 650), (1180, 470), (1270, 470)])
line([(1396, 450), (1460, 450)])
text(1480, 450, 'P₁', size=34)

text(55, 795, '门输出端的小圆圈表示取反；黑色实心点表示接线相连。', size=27)
output = Path(__file__).with_name('第1题_2_P1_与非门.png')
image.save(output)
print(output)
