"""Draw the two-decoder multiplier with repeated pin labels to avoid crossings."""

from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


OUT = Path(__file__).parent
SCALE = 2
INK = '#17212c'
MUTED = '#485a6b'
CJK = '/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc'
LATIN = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
SUBSCRIPTS = str.maketrans('01234567', '₀₁₂₃₄₅₆₇')

# Each pair denotes (chip number, output index), using actual active-low levels.
OUTPUT_PINS = {
    0: [(1, 5), (1, 7), (2, 5), (2, 7)],
    1: [(1, 6), (1, 7), (2, 1), (2, 3), (2, 5), (2, 6)],
    2: [(2, 2), (2, 3), (2, 6)],
    3: [(2, 7), (2, 7)],
}


class Canvas:
    def __init__(self, width, height):
        self.image = Image.new('RGB', (width * SCALE, height * SCALE), 'white')
        self.draw = ImageDraw.Draw(self.image)

    def line(self, points, color=INK, width=3):
        self.draw.line([(round(x * SCALE), round(y * SCALE)) for x, y in points],
                       fill=color, width=width * SCALE, joint='curve')

    def text(self, x, y, text, size=28, anchor='lm', color=INK):
        path = CJK if any('\u4e00' <= c <= '\u9fff' for c in text) else LATIN
        font = ImageFont.truetype(path, size * SCALE)
        self.draw.text((x * SCALE, y * SCALE), text, font=font,
                       anchor=anchor, fill=color)
        return self.draw.textlength(text, font=font) / SCALE

    def rect(self, left, top, right, bottom):
        self.draw.rectangle((left * SCALE, top * SCALE, right * SCALE, bottom * SCALE),
                            outline=INK, width=3 * SCALE)

    def circle(self, x, y, radius=7, filled=False):
        self.draw.ellipse(((x-radius)*SCALE, (y-radius)*SCALE,
                           (x+radius)*SCALE, (y+radius)*SCALE),
                          fill=INK if filled else 'white', outline=INK, width=3*SCALE)

    def low_pin(self, x, y, chip, index, size=27):
        width = self.text(x, y, f'第{chip}片 ', size=size)
        label = 'Y' + str(index).translate(SUBSCRIPTS)
        label_width = self.text(x + width, y, label, size=size)
        self.line([(x + width, y-size*0.65), (x+width+label_width, y-size*0.65)], width=2)

    def save(self, filename):
        path = OUT / filename
        self.image.save(path)
        print(path)


def draw_inputs():
    c = Canvas(1800, 1040)
    c.text(55, 53, '第1题（3）：两片74138的输入接线', size=40)
    c.text(55, 112, '方框外是题目中的信号；框内 A2、A1、A0 是芯片地址接口。', size=28)
    c.text(55, 159, '两片地址均按 A0、B1、B0 输入；题目的 A1 决定哪片工作。', size=28)

    for chip, left, right in ((1, 250, 560), (2, 1130, 1440)):
        top, bottom = 280, 850
        c.text((left+right)/2, 220, f'第{chip}片：A1 = {chip-1} 时工作',
               size=29, anchor='mm')
        c.rect(left, top, right, bottom)
        c.text((left+right)/2, 550, '74138', size=31, anchor='mm')
        for y, outer, inner in ((350, 'A₀', 'A2（高）'),
                                (415, 'B₁', 'A1（中）'),
                                (480, 'B₀', 'A0（低）')):
            c.text(left-155, y, outer, size=31)
            c.line([(left-95, y), (left, y)])
            c.text(left+14, y, inner, size=25)

        enable_values = ('1', 'A₁', '0') if chip == 1 else ('A₁', '0', '0')
        for y, name, value, low in zip((645, 710, 775), ('G1', 'G2A', 'G2B'),
                                       enable_values, (False, True, True)):
            c.text(left-155, y, value, size=31)
            end = left-14 if low else left
            c.line([(left-95, y), (end, y)])
            if low:
                c.circle(left-7, y)
            c.text(left+14, y, name, size=25)

        for index in range(8):
            y = 325 + 66*index
            c.text(right-15, y, 'Y'+str(index).translate(SUBSCRIPTS),
                   size=26, anchor='rm')
            c.circle(right+7, y)
            c.line([(right+14, y), (right+62, y)])
            c.low_pin(right+78, y, chip, index, size=25)

        c.text((left+right)/2, 880, 'VCC 接 +5 V；GND 接地', size=25, anchor='mm')

    c.text(55, 952, '使能端小圆圈：输入0才有效。输出端小圆圈：被选中的那路输出0。', size=28)
    c.text(55, 999, '下一张图重复使用这些输出名称；同名端口接在一起，未用输出悬空。', size=28)
    c.save('第1题_3_74138输入接线.png')


def draw_outputs():
    c = Canvas(1720, 1070)
    c.text(55, 53, '第1题（3）：四路乘积输出接线', size=40)
    c.text(55, 112, '每根输入线均来自上一张图的同名输出端；所有方框都是与非门。', size=28)
    c.text(55, 156, '输出名称上的横线表示低有效引脚，不需要在线上另外加非门。', size=27)

    def output_gate(bit, left, top, right, bottom):
        cy = (top+bottom)/2
        c.rect(left, top, right, bottom)
        c.text((left+right)/2, cy, '&', size=43, anchor='mm')
        c.circle(right+7, cy)
        c.line([(right+14, cy), (right+112, cy)])
        c.text(right+130, cy, 'P'+str(bit).translate(SUBSCRIPTS), size=35)
        return cy

    for bit, title_x, title_y, left, top, right, bottom in (
        (0, 55, 225, 365, 290, 505, 500),
        (1, 895, 225, 1235, 275, 1375, 575),
        (2, 55, 675, 365, 740, 505, 910),
    ):
        c.text(title_x, title_y, f'P{bit}：'+('四输入与非门' if bit == 0 else
               '六输入与非门' if bit == 1 else '三输入与非门'), size=32)
        output_gate(bit, left, top, right, bottom)
        pins = OUTPUT_PINS[bit]
        for i, (chip, index) in enumerate(pins):
            y = top+24 + i*(bottom-top-48)/(len(pins)-1)
            c.low_pin(title_x+20, y, chip, index, size=28)
            c.line([(title_x+215, y), (left, y)])

    c.text(895, 675, 'P3：两输入并接，实现取反', size=32)
    left, top, right, bottom = 1235, 775, 1375, 900
    cy = output_gate(3, left, top, right, bottom)
    c.low_pin(915, cy, 2, 7, size=28)
    branch = 1150
    c.line([(1110, cy), (branch, cy)])
    c.line([(branch, top+25), (branch, bottom-25)])
    c.line([(branch, top+25), (left, top+25)])
    c.line([(branch, bottom-25), (left, bottom-25)])
    c.circle(branch, cy, radius=5, filled=True)

    c.text(55, 997, '同名输出可以分支送到多个门；不同的译码输出不能直接并在一起。', size=28)
    c.text(55, 1040, '此处为逻辑电路图，门输入数按图中数量。两片74138的使能与地址按上一张图连接。', size=25)
    c.save('第1题_3_74138输出接线.png')


def verify():
    for a in range(4):
        for b in range(4):
            a1, a0 = a >> 1, a & 1
            b1, b0 = b >> 1, b & 1
            address = (a0 << 2) | (b1 << 1) | b0
            pins = {}
            for chip, levels in ((1, (1, a1, 0)), (2, (a1, 0, 0))):
                g1, g2a, g2b = levels
                enabled = g1 == 1 and g2a == 0 and g2b == 0
                for y in range(8):
                    pins[chip, y] = int(not (enabled and address == y))
            assert sum(level == 0 for level in pins.values()) == 1
            result = 0
            for bit, inputs in OUTPUT_PINS.items():
                output = int(not all(pins[pin] for pin in inputs))
                result |= output << bit
            assert result == a*b, (a, b, result)
    print('PASS: all 16 input pairs match unsigned 2-bit multiplication')


if __name__ == '__main__':
    verify()
    draw_inputs()
    draw_outputs()
