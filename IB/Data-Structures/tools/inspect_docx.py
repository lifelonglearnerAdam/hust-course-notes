"""Print paragraphs and table rows from a local DOCX file."""
import argparse

import docx

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('document', help='Path to a local .docx file')
doc = docx.Document(parser.parse_args().document)

for i, para in enumerate(doc.paragraphs):
    if para.text.strip():
        print(f'[{i}] [{para.style.name}] {para.text}')

for ti, table in enumerate(doc.tables):
    print(f'\n=== TABLE {ti+1} ===')
    for ri, row in enumerate(table.rows):
        cells = [cell.text for cell in row.cells]
        print(f'  Row {ri}: ' + ' | '.join(cells))
