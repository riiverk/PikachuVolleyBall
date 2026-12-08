"""Build the editable revision of the original six-chapter project plan."""
from pathlib import Path
import json
import sys
from docx import Document
from docx.shared import Inches, Pt, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_CELL_VERTICAL_ALIGNMENT
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from content import PAGES

sys.stdout.reconfigure(encoding='utf-8')
OUT = Path(__file__).resolve().parents[1]
BASE = '3팀_Project Progress Report'
results = json.loads((OUT.parent/'01_Test_Case/case-results.json').read_text(encoding='utf-8-sig'))
assert results['automated'] == 38 and results['manual'] == 5
assert results['counts'] == {'PASS': 43}
assert len(PAGES) == 20

doc = Document()
sec = doc.sections[0]
sec.page_width, sec.page_height = Inches(8.5), Inches(11)
sec.top_margin = sec.bottom_margin = sec.left_margin = sec.right_margin = Inches(1)
sec.header_distance = sec.footer_distance = Inches(.35)
sec.different_first_page_header_footer = True

for name, size, bold in [('Normal',12,False),('Title',19,True),('Heading 1',15,True),('Heading 2',12,True),('Caption',10,False),('Header',9,False),('Footer',9,False)]:
    style = doc.styles[name]
    style.font.name = 'Times New Roman'
    style.font.size = Pt(size)
    style.font.bold = bold
    style.font.color.rgb = RGBColor(0,0,0)
    fonts = style.element.get_or_add_rPr().get_or_add_rFonts()
    for attr in ('asciiTheme','hAnsiTheme','eastAsiaTheme','cstheme'):
        fonts.attrib.pop(qn('w:'+attr),None)
    for attr, value in [('ascii','Times New Roman'),('hAnsi','Times New Roman'),('eastAsia','맑은 고딕')]:
        fonts.set(qn('w:'+attr),value)
    pf = style.paragraph_format
    pf.line_spacing = 1.1
    pf.space_before = Pt(10 if name == 'Heading 2' else 0)
    pf.space_after = Pt(6)
    pf.line_spacing = Pt(17 if name == 'Normal' else 20 if name in ('Title','Heading 1') else 16 if name == 'Heading 2' else 13)
for border in doc.styles['Title'].element.xpath('./w:pPr/w:pBdr/w:bottom'):
    border.set(qn('w:val'),'nil')
doc.styles['Heading 1'].paragraph_format.space_after = Pt(12)

sec.header.paragraphs[0].text = 'PikachuVolleyBall   Project Progress Report'
footer = sec.footer.paragraphs[0]
footer.alignment = WD_ALIGN_PARAGRAPH.CENTER
field = OxmlElement('w:fldSimple')
field.set(qn('w:instr'),'PAGE')
footer._p.append(field)

def table(headers, rows, widths):
    widths = widths or [6.5/len(headers)]*len(headers)
    widths = [w*6.5/sum(widths) for w in widths]
    t = doc.add_table(rows=1, cols=len(headers))
    t.alignment = WD_TABLE_ALIGNMENT.CENTER
    t.autofit = False
    props = t._tbl.tblPr
    borders = OxmlElement('w:tblBorders')
    for edge in ('top','left','bottom','right','insideH','insideV'):
        line = OxmlElement('w:'+edge)
        for key,val in [('val','single'),('sz','4'),('color','D9D9D9')]: line.set(qn('w:'+key),val)
        borders.append(line)
    props.append(borders)
    for col,w in zip(t.columns,widths): col.width = Inches(w)
    for n, data in enumerate([headers]+rows):
        row = t.rows[0] if n == 0 else t.add_row()
        rp = row._tr.get_or_add_trPr()
        rp.append(OxmlElement('w:cantSplit'))
        if n == 0: rp.append(OxmlElement('w:tblHeader'))
        for cell,text,w in zip(row.cells,data,widths):
            cell.width = Inches(w)
            cell.vertical_alignment = WD_CELL_VERTICAL_ALIGNMENT.TOP
            cp = cell._tc.get_or_add_tcPr()
            margins = OxmlElement('w:tcMar')
            for side in ('top','bottom','left','right'):
                item = OxmlElement('w:'+side)
                item.set(qn('w:w'),'65' if side in ('top','bottom') else '85')
                item.set(qn('w:type'),'dxa')
                margins.append(item)
            cp.append(margins)
            if n == 0:
                shade = OxmlElement('w:shd'); shade.set(qn('w:fill'),'EEEEEE'); cp.append(shade)
            p = cell.paragraphs[0]
            p.paragraph_format.space_after = Pt(2)
            p.paragraph_format.line_spacing = Pt(14.5)
            p.paragraph_format.keep_with_next = n == 0
            r = p.add_run(str(text))
            r.font.size = Pt(10.5)
            r.bold = n == 0
    # A small, deliberate gap separates the table from the following block.
    gap = doc.add_paragraph()
    gap.paragraph_format.space_after = Pt(0)
    gap.paragraph_format.line_spacing = Pt(4)
    gap.paragraph_format.space_before = Pt(0)
    gap.add_run().font.size = Pt(3)

def center(text, size=12, bold=False, before=0, after=6):
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(before)
    p.paragraph_format.space_after = Pt(after)
    p.paragraph_format.line_spacing = Pt(size*1.4)
    r = p.add_run(text); r.font.size=Pt(size); r.bold=bold
    return p

center('네트워크 게임 프로그래밍 Term Project',14,before=62,after=20)
center('Project Progress Report',22,True,after=12)
center('피카츄 배구',20,True,after=20)
center('추진계획서 수정·보완본',13,after=72)
center('3팀',14,True,after=18)
center('2024180002  강석주')
center('2022180038  정진영')
center('2022184005  김경준',after=66)
center('2026년 12월 8일',12)

for title, blocks in PAGES:
    heading = doc.add_heading(title,level=1)
    heading.paragraph_format.page_break_before = True
    for block in blocks:
        kind = block[0]
        if kind == 'p':
            doc.add_paragraph(block[1])
        elif kind == 'h':
            doc.add_heading(block[1],level=2)
        elif kind == 't':
            table(*block[1:])
        elif kind == 'i':
            _, name, caption, width = block
            p = doc.add_paragraph()
            p.alignment = WD_ALIGN_PARAGRAPH.CENTER
            p.paragraph_format.keep_with_next = True
            p.paragraph_format.line_spacing = 1.0
            p.paragraph_format.space_after = Pt(4)
            p.add_run().add_picture(str(OUT/'assets'/name),width=Inches(width))
            p = doc.add_paragraph(caption,'Caption')
            p.paragraph_format.keep_with_next = False
        else:
            raise ValueError(kind)

doc.core_properties.title = '피카츄 배구 Project Progress Report'
doc.core_properties.subject = '원본 추진계획서의 구현 결과와 진행 현황 반영'
doc.core_properties.author = '3팀 강석주, 정진영, 김경준'
doc.save(OUT/(BASE+'.docx'))
print(f'Created editable report: {len(PAGES)+1} planned pages')
