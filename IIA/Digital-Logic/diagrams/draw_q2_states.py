"""Reproducible state table/graph for exercise 6.1 (homework question 2)."""
from pathlib import Path
import math
import json
import xml.etree.ElementTree as ET

from svg_canvas import Canvas

ROOT = Path(__file__).resolve().parent / 'build'
STATES = ('00', '01', '10', '11')
INPUTS = ('00', '01', '10', '11')


def transition(state, inp):
    y1, y2 = map(int, state)
    x1, x2 = map(int, inp)
    t1 = x2
    t2 = y1 & x2 & (1-x1)
    return f'{y1 ^ t1}{y2 ^ t2}', (1-x1) & (1-y2)


# Independently enumerated via hold/toggle rules, not an XOR implementation.
def reference(state, inp):
    y1, y2 = map(int, state)
    x1, x2 = map(int, inp)
    n1 = 1-y1 if x2 else y1
    n2 = 1-y2 if y1 == 1 and x2 == 1 and x1 == 0 else y2
    return f'{n1}{n2}', int(x1 == 0 and y2 == 0)


# Every graph edge carries one or two paired input/output labels.
EDGES = [
    ('00','00',('00/1','10/0')),
    ('00','10',('01/1','11/0')),
    ('01','01',('00/0','10/0')),
    ('01','11',('01/0','11/0')),
    ('10','10',('00/1','10/0')),
    ('10','01',('01/1',)),
    ('10','00',('11/0',)),
    ('11','11',('00/0','10/0')),
    ('11','00',('01/0',)),
    ('11','01',('11/0',)),
]


def validate():
    seen = set()
    for src, dst, labels in EDGES:
        for label in labels:
            inp, out = label.split('/')
            assert (src, inp) not in seen
            seen.add((src, inp))
            assert transition(src, inp) == reference(src, inp) == (dst, int(out))
    assert seen == {(s, i) for s in STATES for i in INPUTS}
    assert all(transition(s, '00')[0] == s and transition(s, '10')[0] == s for s in STATES)
    assert [transition(s, '01')[0] for s in ('00','10','01','11')] == ['10','01','11','00']
    (ROOT/'state-check.json').write_text(json.dumps({
        'state_bit_order': 'y1 y2',
        'input_bit_order': 'x1 x2',
        'edge_label': 'x1x2/Z, Z evaluated from current state',
        'verified_state_input_pairs': len(seen),
        'graph_edges': len(EDGES),
        'transitions': [{'current':s,'input':i,'next':transition(s,i)[0],'Z':transition(s,i)[1]} for s in STATES for i in INPUTS],
        'passed': True,
    }, ensure_ascii=False, indent=2), encoding='utf-8')


def save(c, name):
    path = c.save(ROOT/name)
    ET.parse(path)
    print(path)


def table():
    c = Canvas(1580, 820)
    c.text(70,55,'第2题（教材6.1） 状态表',size=38)
    c.text(70,115,'状态位序：y1 y2；输入位序：x1 x2。每格填写“下一状态 / 当前输出Z”。',size=27)
    x0,y0 = 70,180
    widths = (280,290,290,290,290)
    xs=[x0]
    for w in widths:
        xs.append(xs[-1]+w)
    row_h=95
    for x in xs:
        c.line([(x,y0),(x,y0+5*row_h)],width=2)
    for r in range(6):
        c.line([(x0,y0+r*row_h),(xs[-1],y0+r*row_h)],width=2)
    headings=('当前状态 y1 y2','输入 00','输入 01','输入 10','输入 11')
    for col,label in enumerate(headings):
        c.text((xs[col]+xs[col+1])/2,y0+row_h/2,label,size=28,anchor='middle')
    for row,s in enumerate(STATES,1):
        cy=y0+(row+0.5)*row_h
        c.text((xs[0]+xs[1])/2,cy,s,size=35,anchor='middle')
        for col,inp in enumerate(INPUTS,1):
            nxt,z=transition(s,inp)
            c.text((xs[col]+xs[col+1])/2,cy,f'{nxt} / {z}',size=34,anchor='middle')
    c.text(70,710,"T1 = x2     T2 = y1·x2·x1'     Z = x1'·y2'",size=28)
    c.text(70,765,'说明：Z由该行的当前状态和当前输入计算；不是用下一状态计算。',size=25)
    save(c,'state-table.svg')


def arrow(c, points):
    c.line(points,width=3)
    (x0,y0),(x1,y1)=points[-2:]
    angle=math.atan2(y1-y0,x1-x0)
    length=17
    for d in (-0.46,0.46):
        c.line([(x1-length*math.cos(angle+d),y1-length*math.sin(angle+d)),(x1,y1)],width=3)


def graph():
    c=Canvas(1580,1480)
    c.text(70,55,'第2题（教材6.1） Mealy型状态图',size=38)
    c.text(70,115,'圆内：当前状态 y1 y2；箭头标签：输入x1x2 / 输出Z。',size=28)
    c.text(70,160,'逗号分隔的两个标签表示两种输入情况，共用同一根箭头。',size=25)
    pos={'00':(440,440),'10':(1120,440),'01':(1120,1040),'11':(440,1040)}
    r=70
    offset=30
    dx=math.sqrt(r*r-offset*offset)
    # Route all edges on the square perimeter; no crossing wires.
    routes={
        ('00','10'): ([(440+dx,410),(1120-dx,410)],(780,365)),
        ('10','00'): ([(1120-dx,470),(440+dx,470)],(780,520)),
        ('10','01'): ([(1120,510),(1120,970)],(1260,740)),
        ('01','11'): ([(1120-dx,1070),(440+dx,1070)],(780,1120)),
        ('11','01'): ([(440+dx,1010),(1120-dx,1010)],(780,960)),
        ('11','00'): ([(440,970),(440,510)],(300,740)),
        ('00','00'): ([(370,440),(155,440),(155,250),(440,250),(440,370)],(300,210)),
        ('10','10'): ([(1120,370),(1120,250),(1405,250),(1405,440),(1190,440)],(1260,210)),
        ('01','01'): ([(1190,1040),(1405,1040),(1405,1250),(1120,1250),(1120,1110)],(1260,1300)),
        ('11','11'): ([(440,1110),(440,1250),(155,1250),(155,1040),(370,1040)],(300,1300)),
    }
    assert set(routes)=={(src,dst) for src,dst,_ in EDGES}
    for src,dst,labels in EDGES:
        points,(tx,ty)=routes[src,dst]
        arrow(c,points)
        c.text(tx,ty,'，'.join(labels),size=29,anchor='middle')
    for state,(x,y) in pos.items():
        c.circle(x,y,r,filled=False)
        c.text(x,y,state,size=40,anchor='middle')
    c.text(70,1390,'注意：状态始终写成y1y2；解释模4计数值时，以y2为高位、y1为低位。',size=25)
    c.text(70,1440,'已逐项核对4种状态×4种输入，共16种组合；每个状态的4种输入均有对应箭头。',size=24)
    save(c,'state-graph.svg')


if __name__=='__main__':
    ROOT.mkdir(exist_ok=True)
    validate()
    table()
    graph()
    print('PASS: all 16 state/input pairs and all 10 grouped graph edges verified.')
