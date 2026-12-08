# 3팀 제출 자료

팀원이 검토할 제출 문서와 수정용 Word 원본이다. 게임 코드의 최신 버그 수정을 포함한 main을 바탕으로 정리했다.

| 항목 | 제출용 PDF | 수정용 Word |
| --- | --- | --- |
| 1. Test Case 및 평가서 | [PDF](<01_Test_Case/3팀_Test Case 및 평가서.pdf>) | [Word](<01_Test_Case/3팀_Test Case 및 평가서.docx>) |
| 2. 미구현 기능 및 잔여 버그 목록 | [PDF](<02_Unimplemented_and_Known_Bugs/3팀_미구현 기능 리스트 및 잔여 버그 리스트.pdf>) | [Word](<02_Unimplemented_and_Known_Bugs/3팀_미구현 기능 리스트 및 잔여 버그 리스트.docx>) |
| 4. Project Progress Report | [PDF](<04_Project_Progress_Report/3팀_Project Progress Report.pdf>) | [Word](<04_Project_Progress_Report/3팀_Project Progress Report.docx>) |

평가서는 자동 38개와 수동 5개가 통과한 결과를 담고 있다. 수동 항목은 김경준이 2026년 12월 8일(화) 정상 작동했다고 전달한 직접 확인 결과다. 다른 문서의 수동 확인 상태도 같은 결과에 맞췄다.

영상과 제출용 전체 압축파일은 이 폴더에 포함돼 있지 않다. 하위 폴더의 tools와 evidence는 문서 생성 및 자동 검증에 사용한 자료다. 실제 제출 문서는 위 PDF를 사용하면 된다.

## 팀원이 받는 방법

GitHub Desktop에서 Fetch origin을 누르고 submission 브랜치를 선택한 다음 Pull origin을 실행한다. GitHub 웹에서도 submission 브랜치의 이 폴더에서 PDF를 열거나 내려받을 수 있다.

## 검증 코드 보정

제출 브랜치에는 접속 폼의 GDI 자원 검사를 실제 소유 핸들의 생성·해제 여부로 확인하도록 보정한 시험 코드가 포함된다. 프로세스 전체의 GDI 캐시 변동을 누수로 오판하는 기존 검사를 보완한 것으로, 게임 실행 동작을 변경하지 않는다.
