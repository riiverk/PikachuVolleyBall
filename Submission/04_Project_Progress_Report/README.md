# Project Progress Report

제출본은 `3팀_Project Progress Report.pdf`이며 같은 이름의 DOCX는 수정용 원본이다.

원본 추진계획서의 1~6장 구조를 유지하고 현재 구현, 변경한 흐름도, 함수·프로토콜, 팀원별 산출물과 계획 대비 진행 결과를 반영했다. 7장에는 기존 평가서와 일치하는 자동 38개·수동 5개 통과 상태를 정리했다. 일정표의 날짜는 원본 계획일이며 실제 완료일을 뜻하지 않는다.

`reference/Original_Project_Plan.pdf`는 제공된 23쪽 원본의 보존 사본이다. `assets/`의 화면은 기존 구현 렌더링 미리보기이고 PC 두 대의 실플레이 증거가 아니다. 흐름도는 현재 코드를 기준으로 다시 그렸다.

재생성 순서는 `tools/draw_diagrams.py` 실행, 도식 PDF의 PNG 렌더링, `tools/build_report.py` 실행, Microsoft Word가 설치된 환경에서 `tools/export_pdf.ps1` 실행이다. Python 의존성은 python-docx, reportlab이다. 도식 한글 글꼴은 Windows의 맑은 고딕을 사용한다.

최종 PDF 21쪽을 모두 렌더링해 표, 이미지, 한글, 페이지 나눔을 확인했다. 최신 main의 채팅 스크롤·공 속도·득점 위치 복귀·종료음 수정 내용을 반영했다.
