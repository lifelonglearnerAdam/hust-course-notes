"""One-digit BCD adder: two four-bit adders and decimal correction logic."""
from pathlib import Path
import json
import xml.etree.ElementTree as ET

from svg_canvas import Canvas

HERE = Path(__file__).resolve().parent / 'build'


def verify():
    for a in range(10):
        for b in range(10):
            for cin in range(2):
                total = a+b+cin
                c4, raw = total>>4, total&15
                s3,s2,s1,s0 = [(raw>>i)&1 for i in (3,2,1,0)]
                k = int(bool(c4 or (s3 and s2) or (s3 and s1)))
                # Second adder's B3 B2 B1 B0 = 0 K K 0, Cin = 0.
                correction = (k<<2)|(k<<1)
                second = raw+correction
                assert k == total//10, (a,b,cin,k)
                assert second&15 == total%10, (a,b,cin,second)
    print('PASS: all 200 valid BCD input combinations, including Cin=0/1.')
    (HERE/'bcd-check.json').write_text(json.dumps({
        'scope':'A and B each 0..9, Cin=0 or 1; invalid BCD codes excluded',
        'tested_combinations':200,
        'passed':True,
        'decimal_carry':'K = C4 OR (S3 AND S2) OR (S3 AND S1)',
        'second_adder_operand':'B3 B2 B1 B0 = 0 K K 0',
        'second_adder_cin':0,
        'units':'second adder sum modulo 16',
        'example_9_plus_9':{'C4':1,'raw_sum':'0010','K':1,'second_sum':'1000','second_binary_carry':0}
    },ensure_ascii=False,indent=2),encoding='utf-8')


def draw():
    c=Canvas(1580,1510)
    c.text(55,50,'第5题：一位8421 BCD十进制加法器',size=38)
    c.text(55,105,'逻辑功能图（非封装引脚图）。同名端子相连；四位总线按高位到低位排列。',size=25)

    c.text(55,160,'① 先用第1个四位加法器做二进制相加',size=30)
    c.rect(525,205,430,255)
    c.text(740,285,'四位二进制并行加法器 ①',size=27,anchor='middle')
    c.text(740,350,'A + B + Cin',size=30,anchor='middle')
    for y,label,port in [(245,'A3 A2 A1 A0','A[3:0]'),(325,'B3 B2 B1 B0','B[3:0]'),(415,'Cin（低位来的进位）','Cin')]:
        c.text(65,y,label,size=27)
        c.line([(360,y),(525,y)])
        c.text(540,y,port,size=21)
    c.text(940,245,'S[3:0]',size=21,anchor='end')
    c.text(940,415,'C4',size=24,anchor='end')
    c.line([(955,245),(1090,245)])
    c.text(1110,245,'S3 S2 S1 S0',size=29)
    c.text(1110,285,'原始四位和',size=24,color='#485a6b')
    c.line([(955,415),(1090,415)])
    c.text(1110,415,'C4：二进制进位',size=26)

    c.line([(55,505),(1525,505)],color='#bdc9d6',width=1)
    c.text(55,550,'② 判断是否需要修正：K = C4 + S3·S2 + S3·S1',size=30)
    c.text(55,595,'这里的 + 是逻辑“或”。K=1 表示原始总和已达到10。',size=24,color='#485a6b')
    # Two pairwise ANDs and one three-input OR, without crossing wires.
    for top,labels in [(640,('S3','S2')),(800,('S3','S1'))]:
        c.rect(420,top,130,100)
        c.text(485,top+50,'&',size=39,anchor='middle')
        for y,label in zip((top+22,top+78),labels):
            c.text(220,y,label,size=29)
            c.line([(285,y),(420,y)])
        c.line([(550,top+50),(925,top+50)])
    c.rect(925,640,145,260)
    c.text(997,770,'≥1',size=38,anchor='middle')
    c.text(785,770,'C4',size=29)
    c.line([(850,770),(925,770)])
    c.line([(1070,770),(1200,770)])
    c.text(1220,770,'K',size=37)
    c.text(1160,825,'十进制进位',size=27)
    c.text(1160,865,'也控制“加6”',size=27)

    c.line([(55,945),(1525,945)],color='#bdc9d6',width=1)
    c.text(55,990,'③ 用第2个四位加法器修正：K=0 加0000，K=1 加0110',size=30)
    c.rect(525,1055,430,275)
    c.text(740,1145,'四位二进制并行加法器 ②',size=27,anchor='middle')
    c.text(740,1230,'原始四位和 + 修正数',size=26,anchor='middle')
    for y,label,port in [(1095,'S3 S2 S1 S0','A[3:0]'),(1185,'0    K    K    0','B[3:0]'),(1285,'0','Cin')]:
        c.text(150,y,label,size=29)
        c.line([(390,y),(525,y)])
        c.text(540,y,port,size=21)
    c.text(150,1230,'B3  B2  B1  B0',size=23,color='#485a6b')
    c.text(940,1095,'S[3:0]',size=21,anchor='end')
    c.line([(955,1095),(1090,1095)])
    c.text(1110,1095,'T3 T2 T1 T0',size=29)
    c.text(1110,1140,'个位：合法8421 BCD码',size=24)
    c.text(940,1285,'C4',size=24,anchor='end')
    c.line([(955,1285),(1090,1285)])
    c.text(1110,1285,'不作为十进制进位',size=25)
    c.text(55,1390,'最终结果：十进制进位 = K；个位 = T3 T2 T1 T0。',size=29)
    c.text(55,1440,'A、B各表示0～9；Cin取0或1。若本题不考虑低位进位，将第1个加法器Cin接0。',size=24)
    c.text(55,1480,'注意：第2个加法器的二进制进位不能代替K；图中加法器②的Cin固定接0。',size=24)
    path = c.save(HERE/'bcd-adder.svg')
    ET.parse(path)
    print(path)


if __name__=='__main__':
    HERE.mkdir(exist_ok=True)
    verify()
    draw()
