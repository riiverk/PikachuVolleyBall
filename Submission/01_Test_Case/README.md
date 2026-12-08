# Test Case 및 평가서

제출 항목 1의 문서와 실제 실행 증거를 모은 폴더다. PDF는 제출용이고 DOCX는 수동 확인 결과를 추가할 수 있는 편집용이다. 게임 소스 기준은 `317f57c`이며, GDI 자원 검사 보정을 포함한 제출 브랜치의 시험 코드로 자동 검증을 갱신했다.

- `3팀_Test Case 및 평가서.pdf`: 기능별 절차, 기대 결과, 실제 결과와 판정
- `3팀_Test Case 및 평가서.docx`: 같은 내용의 편집용 원본
- `case-results.json`: 평가 항목과 시험 함수, 로그 행 번호의 연결
- `evidence/verification.json`: 실행한 명령의 종료 코드와 환경
- `evidence/artifact-hashes.json`: 소스, 리소스, 실행 파일과 최종 로그의 SHA-256
- `evidence/tests-Release.txt`, `tests-Debug.txt`: 최종 전체 기능 시험
- `evidence/audio-Release.txt`, `audio-Debug.txt`: 별도 오디오 API 시험
- `evidence/faults-Release.txt`, `faults-Debug.txt`: 자동-38의 실제 송신 제한시간 초과 및 방 스레드 생성 실패 주입
- `evidence/*-initial.txt`: 진단 전에 중단된 최초 실행 기록. 최종 판정에는 사용하지 않는다.

## 다시 검증하기

저장소 루트의 PowerShell에서 실행한다. Visual Studio C++ v145 및 Windows SDK가 필요하다. 빌드 출력은 기본적으로 시스템 임시 폴더에 생성한다. 오디오 시험은 Client와 동일하게 리소스 폴더가 있는 작업 디렉터리에서 실행한다. 시험 중 소리가 재생될 수 있다.

```powershell
& ./Submission/01_Test_Case/tools/verify.ps1
```

`Release` 또는 `Debug` 한 구성만 재검증할 때는 `-Configurations Release`처럼 지정한다. 다른 구성의 결과는 시험 소스 SHA-256과 BuildRoot가 같을 때만 유지한다. 게임 소스가 바뀌면 두 구성을 모두 재검증한다. 전체 검증은 자동-38도 실행한다. 장애 시험만 다시 실행하려면 `tools/verify_faults.ps1`을 사용한다.

문서 내용은 실제 로그에서 생성한다. `python-docx`가 필요하며 문서와 JSON을 함께 갱신한다.

```powershell
python ./Submission/01_Test_Case/tools/build_report.py
& ./Submission/01_Test_Case/tools/export_pdf.ps1
```

PDF 변환은 로컬 Microsoft Word의 문서 변환 기능을 사용한다. 생성한 PDF의 모든 페이지를 렌더링해 표 잘림과 글자 표시를 확인한 후 제출한다. `artifact-hashes.json`은 검증 당시 스냅샷이므로 재검증 또는 소스 변경 후에는 함께 갱신해야 한다.

## 판정 해석

자동 검사 PASS는 실제 LAN의 별도 PC 접속, 실제 IME 조합, 사람이 듣는 음질과 모니터에서의 전체 조작을 대신하지 않는다. 수동-01~05는 김경준이 2026년 12월 8일(화) 모두 정상 작동했다고 전달한 직접 확인 결과를 반영해 PASS로 기록했다. 결과와 관찰 내용을 항목별로 정리한 원본은 `manual-results.json`이다. 자동 38개와 수동 5개를 합친 현재 판정은 PASS 43개다.

수동 기록 반영 후 공유 시점에는 최신 게임 수정 기준으로 자동 검증을 다시 실행했다. `python Submission/01_Test_Case/tools/build_report.py --recorded-auto`는 기존 자동 결과를 보존하면서 수동 확인 기록으로 문서를 재생성한다. 이 옵션은 변경된 게임 소스를 새로 검증하는 명령이 아니다. 현재 소스를 기준으로 자동 검증 결과까지 갱신하려면 먼저 전체 검증을 다시 실행해야 한다. 제출 문서와 재생성 도구, 검증 기록은 submission 브랜치에서 공유한다.

자동-38은 임시 포트에 자체 서버를 띄운 별도 시험 실행 파일에서 동작한다. 수신을 멈춘 TCP 연결의 송신 제한시간 초과는 실제 Winsock 동작으로 재현한다. 방 스레드 생성 실패는 시험 실행 파일에서만 Room.cpp의 CreateThread 호출에 한 번 NULL을 반환한다. 일반 Client와 Server 실행 파일 및 게임 소스에는 장애 주입을 넣지 않는다. 두 실패 뒤 같은 방 번호로 두 참가자가 재매칭되어 1스테이지를 시작하는지도 검사한다.

소스·문서·실행 파일 해시 갱신: `python Submission/01_Test_Case/tools/refresh_snapshot.py`. 전체 검증과 문서 생성이 끝난 뒤 실행한다.
