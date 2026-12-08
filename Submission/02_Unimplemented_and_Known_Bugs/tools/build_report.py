"""Author submission item 2 using the reviewed scope and the current test record."""
from pathlib import Path
import json
import hashlib
from docx import Document
from docx.shared import Inches, Pt, RGBColor
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_CELL_VERTICAL_ALIGNMENT
from docx.enum.text import WD_ALIGN_PARAGRAPH

ROOT = Path(__file__).resolve().parents[3]
OUT = Path(__file__).resolve().parents[1]
case_dir = ROOT / 'Submission/01_Test_Case'
cases = json.loads((case_dir/'case-results.json').read_text(encoding='utf-8'))
metadata = json.loads((case_dir/'evidence/verification.json').read_text(encoding='utf-8-sig'))
assert cases['automated'] == 38 and cases['counts'] == {'PASS': 43}
assert all(r['exit_code'] == 0 for r in metadata['runs'])
snapshot = json.loads((case_dir/'evidence/artifact-hashes.json').read_text(encoding='utf-8'))
for name, digest in snapshot['files'].items():
    assert hashlib.sha256((ROOT/name).read_bytes()).hexdigest() == digest, f'Review snapshot changed: {name}'

doc = Document()
s = doc.sections[0]
s.page_width, s.page_height = Inches(8.5), Inches(11)
s.top_margin = s.bottom_margin = s.left_margin = s.right_margin = Inches(1)
s.header_distance = s.footer_distance = Inches(0.35)

for name, size, bold in [('Normal',12,False),('Title',18,True),('Heading 1',15,True),('Header',9,False),('Footer',9,False)]:
    style = doc.styles[name]
    style.font.name = 'Times New Roman'
    style.font.size = Pt(size)
    style.font.bold = bold
    style.font.color.rgb = RGBColor(0,0,0)
    fonts = style.element.get_or_add_rPr().rFonts
    for attr in ('asciiTheme','hAnsiTheme','eastAsiaTheme','cstheme'):
        fonts.attrib.pop(qn('w:'+attr),None)
    fonts.set(qn('w:ascii'),'Times New Roman')
    fonts.set(qn('w:hAnsi'),'Times New Roman')
    fonts.set(qn('w:eastAsia'),'맑은 고딕')
    style.paragraph_format.line_spacing = 1.1
    style.paragraph_format.space_before = Pt(12 if name=='Heading 1' else 0)
    style.paragraph_format.space_after = Pt(6)
for border in doc.styles['Title'].element.xpath('./w:pPr/w:pBdr/w:bottom'):
    border.set(qn('w:val'),'nil')

doc.sections[0].header.paragraphs[0].text = 'PikachuVolleyBall   네트워크 게임 프로그래밍 3팀'
footer = doc.sections[0].footer.paragraphs[0]
footer.alignment = WD_ALIGN_PARAGRAPH.CENTER
footer.text = '미구현 기능 및 잔여 버그 목록   '
field = OxmlElement('w:fldSimple'); field.set(qn('w:instr'),'PAGE'); footer._p.append(field)

def table(rows):
    t = doc.add_table(rows=0,cols=2)
    t.alignment = WD_TABLE_ALIGNMENT.CENTER
    t.autofit = False
    widths = [1.1,5.4]
    for col,w in zip(t.columns,widths): col.width = Inches(w)
    for row in rows:
        cells = t.add_row().cells
        for cell,w,text in zip(cells,widths,row):
            cell.width = Inches(w)
            cell.vertical_alignment = WD_CELL_VERTICAL_ALIGNMENT.TOP
            cell.text = text
            tcpr = cell._tc.get_or_add_tcPr()
            borders = OxmlElement('w:tcBorders')
            for side in ('top','left','bottom','right'):
                edge = OxmlElement('w:'+side)
                for key,value in [('val','single'),('sz','4'),('color','D9D9D9')]: edge.set(qn('w:'+key),value)
                borders.append(edge)
            tcpr.append(borders)
            mar = OxmlElement('w:tcMar')
            for side in ('top','left','bottom','right'):
                edge = OxmlElement('w:'+side); edge.set(qn('w:w'),'90'); edge.set(qn('w:type'),'dxa'); mar.append(edge)
            tcpr.append(mar)
            for p in cell.paragraphs:
                p.paragraph_format.space_after = Pt(2)
                for run in p.runs: run.font.size = Pt(11)
            if text == 'N/A':
                for run in cell.paragraphs[0].runs: run.bold = True
        t.rows[-1]._tr.get_or_add_trPr().append(OxmlElement('w:cantSplit'))

doc.add_heading('미구현 기능 및 잔여 버그 목록',0)
doc.add_paragraph('프로젝트: PikachuVolleyBall, 네트워크 게임 프로그래밍 3팀')
doc.add_paragraph('팀원: 강석주, 정진영, 김경준')
doc.add_paragraph('작성일: 2026년 12월 8일')
doc.add_paragraph('검토 기준: 기존 추진일정 검토 내용, 현재 구현 소스 및 Test Case 평가서의 자동 38개·수동 5개 통과 결과를 기준으로 작성했다.')

doc.add_heading('1. 미구현 기능 목록',level=1)
table([
    ['판정','N/A'],
    ['검토 결과','현재 확인한 추진일정과 구현 범위에서 미구현 기능으로 분류할 항목이 없다.'],
])
doc.add_paragraph('접속과 방 매칭, 서버 경기 처리와 득점, 채팅, 2스테이지, 화면과 사운드, 정상 종료와 기권 및 자원 정리의 구현을 확인했다.')

doc.add_heading('2. 잔여 버그 목록',level=1)
table([
    ['판정','N/A'],
    ['검토 결과','현재 공유된 내용과 소스 점검, 최종 자동 검증 결과에서 인지된 미해결 버그가 없다.'],
])

doc.add_heading('확인 범위',level=1)
doc.add_paragraph('수동-01부터 수동-05까지의 실제 PC 간 접속, 한글 IME, 소리 청취, 실제 창 조작과 로컬 대전은 김경준이 2026년 12월 8일 직접 확인했고 모두 정상 작동했다. 현재 확인된 미해결 버그는 없으며 추가로 발견되면 목록에 반영한다.')

doc.core_properties.title = 'PikachuVolleyBall 미구현 기능 및 잔여 버그 목록'
doc.core_properties.author = '네트워크 게임 프로그래밍 3팀'
doc.core_properties.subject = '현재 파악된 미구현 기능 및 인지된 미해결 버그'
path=OUT/'3팀_미구현 기능 리스트 및 잔여 버그 리스트.docx'
doc.save(path)
print('Created submission item 2: unimplemented features N/A; known unresolved bugs N/A.')
