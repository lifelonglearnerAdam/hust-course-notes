from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


SCALE = 2
WIDTH, HEIGHT = 1540, 1040
FONT = '/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc'
LATIN_FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
image = Image.new('RGB', (WIDTH * SCALE, HEIGHT * SCALE), 'white')
draw = ImageDraw.Draw(image)


def line(points, width=3, fill='#18222d'):
    draw.line([(int(x * SCALE), int(y * SCALE)) for x, y in points],
              fill=fill, width=width * SCALE, joint='curve')


def text(x, y, value, size=30, anchor='lm', fill='#18222d'):
    font_path = FONT if any('\u4e00' <= char <= '\u9fff' for char in value) else LATIN_FONT
    font = ImageFont.truetype(font_path, size * SCALE)
    draw.text((x * SCALE, y * SCALE), value, font=font,
              fill=fill, anchor=anchor)


def and_gate(center_y, first, second):
    left, middle, right = 205, 260, 315
    top, bottom = center_y - 45, center_y + 45
    line([(left, top), (middle, top)])
    line([(left, top), (left, bottom), (middle, bottom)])
    draw.arc((left * SCALE, top * SCALE, right * SCALE, bottom * SCALE),
             start=-90, end=90, fill='#18222d', width=3 * SCALE)
    line([(100, center_y - 20), (left, center_y - 20)])
    line([(100, center_y + 20), (left, center_y + 20)])
    text(80, center_y - 20, first, anchor='rm')
    text(80, center_y + 20, second, anchor='rm')
    text(247, center_y, '与', size=24, anchor='mm')
    return right


def full_adder(left, top, right, bottom, title, sum_y, carry_y, zero_y):
    draw.rectangle((left * SCALE, top * SCALE,
                    right * SCALE, bottom * SCALE),
                   outline='#18222d', width=3 * SCALE)
    text((left + right) / 2, (top + bottom) / 2 - 14,
         title, size=26, anchor='mm')
    text((left + right) / 2, (top + bottom) / 2 + 26,
         '全加器', size=30, anchor='mm')
    text(right - 15, sum_y, 'S', size=24, anchor='rm')
    text(right - 15, carry_y, 'Cout', size=24, anchor='rm')
    text(left + 14, zero_y, 'Cin', size=24)


text(55, 47, '第1题（1）：2位二进制乘法器', size=38)
text(55, 102, '输入端的同名标记代表同一根信号；共4个与门、2个全加器。', size=26)

and_gate(210, 'A₀', 'B₀')
line([(315, 210), (505, 210)])
text(525, 210, 'P₀', size=34)
text(600, 210, '最低位', size=25)

and_gate(345, 'A₁', 'B₀')
and_gate(455, 'A₀', 'B₁')
line([(315, 345), (550, 345)])
line([(315, 455), (550, 455)])
text(470, 525, '0', anchor='rm')
line([(490, 525), (550, 525)])
full_adder(550, 290, 830, 565, '第1个', 345, 510, 525)
line([(830, 345), (1010, 345)])
text(1030, 345, 'P₁', size=34)

line([(830, 510), (905, 510), (905, 710), (1040, 710)])
text(930, 608, '上一列的进位', size=25)

and_gate(845, 'A₁', 'B₁')
line([(315, 845), (1040, 845)])
text(960, 915, '0', anchor='rm')
line([(980, 915), (1040, 915)])
full_adder(1040, 655, 1300, 965, '第2个', 710, 900, 915)
line([(1300, 710), (1410, 710)])
text(1430, 710, 'P₂', size=34)
line([(1300, 900), (1410, 900)])
text(1430, 900, 'P₃', size=34)

text(55, 995, 'S：本位和；Cout：向高位的进位。乘积从高位到低位依次为 P3、P2、P1、P0。', size=25)

output = Path(__file__).with_name('第1题_1_与门和全加器.png')
image.save(output)
print(output)
