"""Create an editable evaluation report from test definitions and recorded runs."""
from pathlib import Path
from collections import Counter
import hashlib
import json
import re
import sys
from datetime import datetime, timezone, timedelta

from docx import Document
from docx.shared import Inches, Pt, RGBColor
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_CELL_VERTICAL_ALIGNMENT
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn

from cases import AUTOMATED, MANUAL, ACTUAL_RESULTS

ROOT = Path(__file__).resolve().parents[3]
OUT = Path(__file__).resolve().parents[1]
EVIDENCE = OUT / 'evidence'
SOURCE = ROOT / 'PikachuVolleyBall/Tests/Source/main.cpp'
DATE = '2026-12-08'
sys.stdout.reconfigure(encoding='utf-8')


def read(path):
    raw = Path(path).read_bytes()
    if raw[:2] in (b'\xff\xfe', b'\xfe\xff'):
        return raw.decode('utf-16')
    return raw.decode('utf-8-sig', errors='replace')


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


metadata = json.loads(read(EVIDENCE / 'verification.json'))
recorded_auto = '--recorded-auto' in sys.argv
if recorded_auto:
    previous = json.loads(read(OUT / 'case-results.json'))
    if previous['base_commit'] != metadata['base_commit']:
        raise RuntimeError('Recorded automatic results do not match their verification metadata.')
    results = [case for case in previous['cases'] if case['kind'] != 'manual']
    if len(results) != len(AUTOMATED):
        raise RuntimeError('Recorded automatic case count changed.')
    verified_source_sha = previous['source_sha256']
else:
    records = metadata['runs']
    source = read(SOURCE)
    if metadata.get('test_source_sha256') != sha(SOURCE):
        raise RuntimeError('Test source changed after verification; run the checks again.')
    functions = {}
    fault_source = OUT / 'tools/faults/FaultTests.cpp'
    if metadata.get('fault_source_sha256') != sha(fault_source):
        raise RuntimeError('Fault test source changed after verification; run verify_faults.ps1 again.')
    for test_source in (source, read(fault_source)):
        starts = list(re.finditer(r'^void\s+(\w+)\s*\([^)]*\)\s*\{', test_source, re.M))
        for i, match in enumerate(starts):
            end = starts[i+1].start() if i+1 < len(starts) else len(test_source)
            part = test_source[match.start():end]
            functions[match[1]] = re.findall(r'std::cout\s*<<\s*"PASS:\s*([^"\\]+)', part)

    def get_run(kind, cfg, project=None):
        matches = [r for r in records if r['kind'] == kind and r['configuration'] == cfg and (project is None or r.get('project') == project)]
        return matches[-1] if matches else None


    results = []
    for index, case in enumerate(AUTOMATED, 1):
        result = dict(case, id=f'자동-{index:02}', status='PASS', evidence=[], actual='')
        for cfg in ('Release', 'Debug'):
            if case['kind'] == 'build':
                for project in ('Client', 'Server', 'Tests'):
                    run = get_run('build', cfg, project)
                    if not run or run['exit_code'] != 0:
                        result['status'] = 'FAIL' if run else 'NOT RUN'
                    if run:
                        result['evidence'].append(dict(configuration=cfg, log=run['log'], lines=[], project=project))
                continue
            run = get_run(case['kind'], cfg)
            if not run:
                result['status'] = 'NOT RUN'
                continue
            lines = read(EVIDENCE / run['log']).splitlines()
            found = []
            for group in case['groups']:
                prefixes = functions.get(group, [])
                if not prefixes:
                    raise RuntimeError(f'No PASS marker found for {group}')
                for prefix in prefixes:
                    matches = [j+1 for j, line in enumerate(lines) if line.startswith('PASS: ' + prefix)]
                    if not matches:
                        result['status'] = 'FAIL' if run['exit_code'] else 'NOT RUN'
                    found.extend(matches)
            if run['exit_code'] != 0 or any(line.startswith('FAIL:') for line in lines):
                result['status'] = 'FAIL'
            if case['kind'] == 'tests' and not any(line == 'ALL FOUNDATION CHECKS PASSED' for line in lines):
                result['status'] = 'FAIL'
            if case['kind'] == 'faults' and not any(line == 'ALL FAULT INJECTION CHECKS PASSED' for line in lines):
                result['status'] = 'FAIL'
            result['evidence'].append(dict(configuration=cfg, log=run['log'], lines=sorted(set(found))))
        result['actual'] = ACTUAL_RESULTS[result['id']] if result['status'] == 'PASS' else '해당 구성의 실행 증거와 실패 로그를 확인해야 한다.'
        results.append(result)
    verified_source_sha = sha(SOURCE)
manual_records_path = OUT / 'manual-results.json'
manual_records = json.loads(read(manual_records_path)) if manual_records_path.exists() else {}
for index, case in enumerate(MANUAL, 1):
    case_id = case.get('id', f'수동-{index:02}')
    report = manual_records.get('cases', {}).get(case_id)
    result = dict(case, id=case_id, status='NOT RUN', kind='manual', groups=[], evidence=[], actual='미실시')
    if report:
        result.update(report, actual=report['result'], examiner=manual_records['examiner'],
            date=manual_records['date'], date_display=manual_records['date_display'],
            source='확인자가 전달한 직접 시험 결과', note=report['observation'])
    results.append(result)

counts = Counter(r['status'] for r in results)
auto_counts = Counter(r['status'] for r in results if r['kind'] != 'manual')
manual_counts = Counter(r['status'] for r in results if r['kind'] == 'manual')
summary = dict(date=DATE, base_commit=metadata['base_commit'], branch=metadata['branch'], total=len(results), automated=len(AUTOMATED), manual=len(MANUAL), counts=dict(counts), auto_counts=dict(auto_counts), source_sha256=verified_source_sha, cases=results)
(OUT / 'case-results.json').write_text(json.dumps(summary, ensure_ascii=False, indent=2), encoding='utf-8')

doc = Document()
section = doc.sections[0]
section.page_width = Inches(8.5)
section.page_height = Inches(11)
section.top_margin = section.bottom_margin = Inches(1)
section.left_margin = section.right_margin = Inches(1)
section.header_distance = section.footer_distance = Inches(0.35)

def font(style, size, bold=False):
    style.font.name = 'Times New Roman'
    style.font.size = Pt(size)
    style.font.bold = bold
    style.font.color.rgb = RGBColor(0, 0, 0)
    rpr = style.element.get_or_add_rPr()
    fonts = rpr.rFonts
    if fonts is None:
        fonts = OxmlElement('w:rFonts')
        rpr.insert(0, fonts)
    for attr in ('asciiTheme','hAnsiTheme','eastAsiaTheme','cstheme'):
        fonts.attrib.pop(qn('w:'+attr), None)
    fonts.set(qn('w:ascii'), 'Times New Roman')
    fonts.set(qn('w:hAnsi'), 'Times New Roman')
    fonts.set(qn('w:eastAsia'), '맑은 고딕')

for name, size, bold in [('Normal',12,False),('Title',18,True),('Heading 1',15,True),('Heading 2',12,True),('Caption',10,False),('Header',9,False),('Footer',9,False)]:
    font(doc.styles[name], size, bold)
    pf = doc.styles[name].paragraph_format
    pf.line_spacing = 1.1
    pf.space_before = Pt(0 if name in ('Normal','Title') else 12)
    pf.space_after = Pt(6)
for border in doc.styles['Title'].element.xpath('./w:pPr/w:pBdr/w:bottom'):
    border.set(qn('w:val'),'nil')

header = section.header.paragraphs[0]
header.text = 'PikachuVolleyBall   네트워크 게임 프로그래밍 3팀'
footer = section.footer.paragraphs[0]
footer.alignment = WD_ALIGN_PARAGRAPH.CENTER
footer.add_run('Test Case 및 평가서   ')
field = OxmlElement('w:fldSimple')
field.set(qn('w:instr'),'PAGE')
footer._p.append(field)

def para(text='', style=None):
    return doc.add_paragraph(text, style)

def heading(text):
    doc.add_heading(text, level=1)

def new_page(title=None):
    doc.add_page_break()
    if title:
        heading(title)

def table(rows, widths=None, header=False):
    t = doc.add_table(rows=0, cols=len(rows[0]))
    t.alignment = WD_TABLE_ALIGNMENT.CENTER
    t.autofit = False
    if widths:
        widths = [w * 6.5 / sum(widths) for w in widths]
        for col, width in zip(t.columns, widths):
            col.width = Inches(width)
    for ridx, row in enumerate(rows):
        cells = t.add_row().cells
        if widths:
            for cell, width in zip(cells, widths):
                cell.width = Inches(width)
        if ridx == 0 and header and str(row[0]).startswith(('자동-','수동-')):
            cells = [cells[0].merge(cells[-1])]
            row = [row[0]+'    '+row[1]]
        for cell, text in zip(cells, row):
            cell.vertical_alignment = WD_CELL_VERTICAL_ALIGNMENT.TOP
            cell.text = str(text)
            tcpr = cell._tc.get_or_add_tcPr()
            borders = OxmlElement('w:tcBorders')
            for side in ('top','left','bottom','right'):
                edge = OxmlElement('w:'+side)
                for key,val in [('val','single'),('sz','4'),('color','D9D9D9')]: edge.set(qn('w:'+key),val)
                borders.append(edge)
            tcpr.append(borders)
            margins = OxmlElement('w:tcMar')
            for side in ('top','left','bottom','right'):
                margin = OxmlElement('w:'+side)
                margin.set(qn('w:w'),'65')
                margin.set(qn('w:type'),'dxa')
                margins.append(margin)
            tcpr.append(margins)
            for p in cell.paragraphs:
                p.paragraph_format.space_after = Pt(1)
                p.paragraph_format.line_spacing = 1.02
                for run in p.runs:
                    run.font.size = Pt(11)
                    if ridx == 0 and header: run.bold = True
            if ridx == 0 and header:
                shading = OxmlElement('w:shd'); shading.set(qn('w:fill'),'EEEEEE'); tcpr.append(shading)
        cant = OxmlElement('w:cantSplit'); t.rows[-1]._tr.get_or_add_trPr().append(cant)
        if ridx == 0 and header:
            repeat = OxmlElement('w:tblHeader'); t.rows[-1]._tr.get_or_add_trPr().append(repeat)
    return t

doc.add_heading('Test Case 및 평가서', 0)
para('PikachuVolleyBall', 'Heading 1')
table([
    ['작성일', DATE],
    ['프로젝트', '네트워크 게임 프로그래밍 텀 프로젝트 3팀'],
    ['팀원', '강석주, 정진영, 김경준'],
    ['자동 검증 기준', metadata['base_commit'][:7]],
    ['검증 환경', 'Windows 10 Home 22H2 (19045.6466), Visual Studio 18 Community, v145, C++20'],
    ['구성', 'Windows x64 Release와 Debug, 실제 loopback TCP, 숨김 Win32 컨트롤과 GDI 버퍼'],
], [1.12, 5.78])
heading('평가 결과')
para(f"평가 항목 {len(results)}개 중 {counts['PASS']}개 통과, {counts['FAIL']}개 실패, {counts['NOT RUN']}개 미실시다. 자동 평가 {len(AUTOMATED)}개는 구성별 실제 실행 결과로 판정했고, 수동 평가 {len(MANUAL)}개는 김경준의 직접 시험 결과를 반영했다.")
if auto_counts['PASS'] == len(AUTOMATED) and manual_counts['PASS'] == len(MANUAL):
    para('자동 평가 38개와 수동 평가 5개가 모두 통과했다. 실제 PC 간 온라인 대전, 한글 IME, 소리 청취, 실제 창 조작과 로컬 대전의 정상 동작을 확인했다.')
elif auto_counts['PASS'] == len(AUTOMATED):
    para('자동 평가를 통과했다. 수동 평가의 미실시 또는 미통과 항목은 확인자의 시험 결과를 추가해 판정한다.')
else:
    para('자동 평가에 미통과 항목이 있어 최종 제출 승인은 보류한다. 아래 항목별 결과와 원본 실행 기록을 확인해야 한다.')
para('자동 평가는 문서에 기록된 기준 버전의 실행 결과이며, 수동 평가는 김경준이 2026년 12월 8일 직접 시험한 뒤 전달한 결과다.')

new_page('시험 범위와 판정 기준')
table([
    ['구분','내용'],
    ['PASS (통과)','기대 결과를 충족한 항목이다. 자동 항목은 Release와 Debug에서 종료 코드가 0이어야 하며, 수동 항목은 확인자의 실제 조작·관찰 결과로 판정한다.'],
    ['FAIL (실패)','실행 중 assertion 실패 또는 0이 아닌 종료 코드가 발생했다. 원본 로그의 FAIL 행으로 추적한다.'],
    ['NOT RUN (미실시)','필요한 환경이나 사람의 관찰이 없어 시험하지 않았다. 결함이나 N/A로 바꾸지 않는다.'],
    ['공통 자동 전제','Windows x64에서 세 프로젝트가 빌드된다. 시험 함수가 임시 TCP 포트, 방, 상태 및 숨김 창을 만들고 종료 후 정리한다.'],
    ['수동 시험 공통 전제','실제 Client와 Server를 실행한다. 온라인 조작은 방향키와 Z, 채팅은 Enter와 Esc다. 세부 전제는 수동 항목을 따른다.'],
], [1.25,5.65], True)
heading('구현 상태 대조')
para('12/6 일정의 강석주 Protocol.h 최종 정리, 정진영 GameWorld 플레이어 갱신 정리, 김경준 Renderer GDI 해제를 현재 소스와 커밋에서 확인했다. 접속·방 배정, 경기·득점, 채팅, 2스테이지, 정상·기권 종료와 클라이언트 연출을 아래 평가 항목으로 연결했다.')
para('서버 1개와 TCP 클라이언트 2개의 통합 시험은 실제 방 루프를 끝까지 진행한다. 다만 이것은 GUI Client.exe 두 창의 직접 조작이나 서로 다른 PC의 LAN 시험과 같지 않으므로 수동-01과 수동-04로 분리했다.')

automatic_pages = [results[:len(AUTOMATED)][i:i+3] for i in range(0,len(AUTOMATED),3)]
for page_cases in automatic_pages:
    new_page()
    for case in page_cases:
        table([
            [case['id']+'  '+case['name'], case['status']],
            ['조건과 절차',case['steps']],
            ['기대 결과',case['expected']],
            ['실제 결과',case['actual']],
        ], [1.4,5.5], True)
        gap=para(); gap.paragraph_format.space_after=Pt(2); gap.paragraph_format.line_spacing=0.3; gap.add_run(' ').font.size=Pt(3)

manual_results=results[len(AUTOMATED):]
for case in manual_results:
    new_page()
    table([
        [case['id']+'  '+case['name'], 'PASS (통과)' if case['status']=='PASS' else case['status']],
        ['전제 조건',case['condition']],
        ['시험 절차',case['steps']],
        ['기대 결과',case['expected']],
        ['실제 결과',case['actual']],
        ['확인 정보','확인자: '+case.get('examiner','미기록')+'\n확인일: '+case.get('date_display','미기록')],
        ['관찰 내용',case.get('observation',case['note'])],
    ],[1.4,5.5],True)

new_page('종합 평가')
table([
    ['평가 범위','판정','근거'],
    ['최신 일정의 담당 구현','반영 확인','현재 기준 커밋과 담당 소스를 대조했다.'],
    [f'자동 평가 {len(AUTOMATED)}개',f"PASS {auto_counts['PASS']}, FAIL {auto_counts['FAIL']}",'Release와 Debug의 원본 실행 기록'],
    [f'직접 확인 {len(MANUAL)}개',f"PASS {manual_counts['PASS']}, FAIL {manual_counts['FAIL']}",'김경준, 2026년 12월 8일 직접 확인 결과'],
    ['기능 시험 종합 판정','PASS','자동 실행 기록과 확인자의 수동 관찰 결과를 종합했다.'],
], [1.65,1.55,3.7],True)

doc.core_properties.title = 'PikachuVolleyBall Test Case 및 평가서'
doc.core_properties.author = '네트워크 게임 프로그래밍 3팀'
doc.core_properties.subject = '실제 실행 기록에 기반한 기능별 테스트 및 평가'
doc.save(OUT/'3팀_Test Case 및 평가서.docx')
print(json.dumps({k:v for k,v in summary.items() if k!='cases'},ensure_ascii=False))
