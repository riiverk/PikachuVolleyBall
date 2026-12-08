"""Record current report, source, evidence and executable hashes after verification."""
from pathlib import Path
import hashlib
import json
import sys

sys.stdout.reconfigure(encoding='utf-8')
ROOT = Path(__file__).resolve().parents[3]
OUT = Path(__file__).resolve().parents[1]
EVIDENCE = OUT/'evidence'
metadata = json.loads((EVIDENCE/'verification.json').read_text(encoding='utf-8-sig'))
results = json.loads((OUT/'case-results.json').read_text(encoding='utf-8-sig'))
assert all(run['exit_code'] == 0 for run in metadata['runs'])
assert results['base_commit'] == metadata['base_commit']

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

assert sha(ROOT/'PikachuVolleyBall/Tests/Source/main.cpp') == metadata['test_source_sha256']
assert sha(OUT/'tools/faults/FaultTests.cpp') == metadata['fault_source_sha256']
manual_path = EVIDENCE/'manual-update.json'
if manual_path.exists():
    manual = json.loads(manual_path.read_text(encoding='utf-8-sig'))
    manual['automatic_basis_retained'] = metadata['base_commit']
    manual['counts'] = results['counts']
    manual['files'] = {name: sha(OUT/name) for name in manual['files']}
    manual_path.write_text(json.dumps(manual,ensure_ascii=False,indent=2),encoding='utf-8')

paths = []
for part in ('Client/Source','Client/Resources','Server/Source','Common','Tests/Source'):
    paths.extend(p for p in (ROOT/'PikachuVolleyBall'/part).rglob('*') if p.is_file())
paths.extend((ROOT/'PikachuVolleyBall').glob('*.props'))
paths.extend((ROOT/'PikachuVolleyBall').glob('*.slnx'))
for project in ('Client','Server','Tests'):
    paths.append(ROOT/f'PikachuVolleyBall/{project}/{project}.vcxproj')
snapshot_path = EVIDENCE/'artifact-hashes.json'
paths.extend(p for p in (ROOT/'Submission').rglob('*') if p.is_file() and p != snapshot_path
    and '__pycache__' not in p.parts and not p.name.endswith('-render.txt'))
build_root = Path(metadata['build_root'])
executables = {}
for configuration in ('Release','Debug'):
    for project in ('Client','Server','Tests','Faults'):
        path = build_root/f'bin/{configuration}/{project}/{project}.exe'
        executables[path.relative_to(build_root).as_posix()] = sha(path)
snapshot = dict(base_commit=metadata['base_commit'],test_source_sha256=metadata['test_source_sha256'],
    fault_source_sha256=metadata['fault_source_sha256'],
    files={p.relative_to(ROOT).as_posix():sha(p) for p in sorted(set(paths))},verified_executables=executables)
snapshot_path.write_text(json.dumps(snapshot,ensure_ascii=False,indent=2),encoding='utf-8')
print(f'Refreshed {len(snapshot["files"])} file hashes and {len(executables)} verified executable hashes.')
