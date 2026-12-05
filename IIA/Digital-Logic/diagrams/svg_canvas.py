"""Small SVG writer for the logic diagrams. Coordinates are in viewBox units."""
import xml.etree.ElementTree as ET

INK = '#17212c'


class Canvas:
    def __init__(self, width, height):
        self.root = ET.Element('svg', xmlns='http://www.w3.org/2000/svg',
                               viewBox=f'0 0 {width} {height}')
        ET.SubElement(self.root, 'rect', width='100%', height='100%', fill='white')

    def line(self, points, color=INK, width=2):
        ET.SubElement(self.root, 'polyline', points=' '.join(f'{x:g},{y:g}' for x, y in points),
                      fill='none', stroke=color, attrib={'stroke-width': str(width)})

    def rect(self, x, y, width, height):
        ET.SubElement(self.root, 'rect', x=str(x), y=str(y), width=str(width), height=str(height),
                      fill='white', stroke=INK, attrib={'stroke-width': '2'})

    def circle(self, x, y, radius, filled=False):
        ET.SubElement(self.root, 'circle', cx=str(x), cy=str(y), r=str(radius),
                      stroke=INK, fill=INK if filled else 'white', attrib={'stroke-width': '2'})

    def text(self, x, y, label, size=24, anchor='start', color=INK):
        ET.SubElement(self.root, 'text', x=str(x), y=str(y), fill=color,
                      attrib={'font-family': 'sans-serif', 'font-size': str(size),
                              'text-anchor': anchor, 'dominant-baseline': 'central'}).text = label

    def save(self, path):
        ET.indent(self.root)
        ET.ElementTree(self.root).write(path, encoding='utf-8', xml_declaration=True)
        return path
