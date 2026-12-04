# PikachuVolleyBall

네트워크 게임 프로그래밍 3팀 텀 프로젝트. 공통 프로토콜, 양방향 TCP 송수신, 키 입력·방 입장 요청 전송, 서버의 캐릭터 이동과 공의 중력·벽·천장·네트 반사 및 피카츄 머리 타격을 구현했다.

## 열기와 실행

- Visual Studio에서 `PikachuVolleyBall/PikachuVolleyBall.slnx`를 연다. `Client`를 시작 프로젝트로 설정한다.
- C++20, Windows SDK, Visual Studio C++ 도구가 필요하다. 팀 기준 v145를 우선 사용하며 설치되어 있지 않으면 기존 설정대로 v143을 사용한다.
- 저장소 루트에서 PowerShell로 `./Tools/Build.ps1 -Verify`를 실행하면 세 프로젝트를 빌드하고 검증한다. `-Configuration Release`, `-Platform Win32`도 지원한다.
- 실행 파일은 `PikachuVolleyBall/bin/x64/Debug/Client/Client.exe`에 생성된다. `Resources`도 자동 복사하고 실행 시 실행 파일 위치에서 리소스를 찾으므로 다른 작업 디렉터리에서 시작해도 된다.
- Client를 실행하면 온라인 대전 접속 화면이 열린다. **로컬 2인 대전**을 선택하면 기존 게임으로 들어간다. 1P는 R(점프), D/G(좌우), Z(스파이크/슬라이딩), 2P는 방향키와 Enter를 사용한다.
- `Server.exe`는 TCP 포트 9000에서 메인 스레드가 접속을 수락하며, 콘솔에서 Enter를 누르면 종료한다. `Server.exe --check`는 임시 포트로 접속·세션 스레드 생성·종료까지 확인한다. 점검 모드에서만 테스트 클라이언트를 보조 스레드로 실행하고, 접속 수락은 동일하게 메인 스레드에서 수행한다. 세션별 패킷 수신은 연결했으며 방 배정과 패킷별 게임 처리는 후속 일정이다.
- 접속 화면에서 서버 IPv4·방 번호·닉네임을 입력하고 **서버 접속**을 누르면 TCP 9000 포트로 연결하고 `JOIN_ROOM`을 보낸다. 전송 결과는 접속 화면에 표시하며, 서버의 입장 응답을 화면에 반영하는 기능은 후속 일정이다.

## 11/22~11/25 채팅

방 입장 후 대기실과 온라인 경기 화면 아래에서 채팅할 수 있다. Enter로 입력창을 열고, Enter 또는 **전송** 버튼으로 보내며, Esc로 입력을 취소한다. 한글 IME 조합 중 Enter는 글자 완성에 사용한다. 입력 중에는 이동·점프·Z 입력을 서버에 보내지 않으며 입력을 시작할 때 누르고 있던 게임 키를 해제한다.

메시지는 UTF-8 최대 63바이트(일반 한글 최대 21자)이며 빈 내용·잘못된 문자·줄바꿈·초과 길이는 전송하지 않는다. 초과 길이를 자동으로 잘라 보내지 않고 입력창에 남겨 수정할 수 있게 한다. 서버는 접속 세션의 실제 발신자 번호로 같은 방의 플레이어에게만 중계한다. 닉네임과 받은 메시지를 최근 100줄까지 표시하며, 방을 나가면 기록과 입력을 비운다.

자동 검증은 화면에 표시하지 않는 Win32 컨트롤과 실제 TCP 연결을 사용한다. 일반·최소 창 크기의 컨트롤 배치, Enter/Esc/버튼, 한글 왕복, 길이 경계, 잘못된 메시지, 발신자 위조, 방 격리, 게임 입력 차단을 검사한다. 실제 화면의 글꼴·색·IME 사용감은 별도로 확인해야 한다.

## 11/26 다음 스테이지 요청과 정상 종료

`NetworkClient::SendNextStage()`는 3바이트 `NEXT_STAGE` 패킷을 전송하고 성공 여부를 반환한다. 연결이 없거나 전송에 실패하면 `false`와 `GetLastError()`로 결과를 확인한다. 스테이지 종료 화면과 Z 키 연결은 11/27 작업으로 남겨 둔다.

`Disconnect()`는 일반 송신과 순서를 맞춰 `LEAVE`를 마지막 패킷으로 한 번 전송하고 송신을 종료한다. 수신 스레드가 남은 상태 패킷과 서버의 종료를 짧게 기다린 뒤 소켓·스레드·Winsock을 정리해, 읽지 않은 수신 데이터 때문에 종료 알림이 유실되는 것을 방지한다. 서버가 응답하지 않으면 제한 시간 후 수신을 취소하고 정리한다. 이미 연결이 닫혔거나 오류로 종료된 경우에는 알림을 생략하며, 연결·연결 종료는 기존처럼 같은 소유 스레드에서 호출한다.

실제 Microsoft 한글 IME 확인은 키보드로 진행한다. 서버와 클라이언트를 실행하고 `127.0.0.1`의 방에 입장한 뒤 Enter로 채팅을 연다. 한글 모드에서 공백이나 클릭 없이 `가`를 입력해 마지막 글자가 조합 중인 상태로 만든다. 첫 Enter는 글자만 확정하고 전송하지 않아야 하며, 다음 Enter에서 메시지가 한 번 표시되고 입력창이 비워져야 한다. `안녕`처럼 여러 글자로도 반복한다. 자동 테스트의 완성된 한글 문자열 입력과 실제 IME 조합 입력은 별도로 검증한다.

## 11/27 스테이지 종료 화면

`STAGE_OVER`를 받으면 스테이지 번호·승자·양쪽 최종 점수·닉네임을 카드로 표시한다. 기존 피카츄 승패 애니메이션을 유지하고, 경기 영역 아래의 채팅창은 계속 사용할 수 있다. 기존 스프라이트와 GDI 도형·글꼴을 사용하며 추가 이미지 에셋은 필요하지 않다.

첫 스테이지 종료 후 Z 또는 **다음 준비 [Z]**를 누르면 준비 요청을 한 번 보내고 상대를 기다린다. 채팅 입력 중 Z는 전송 요청으로 처리하지 않는다. 두 플레이어가 모두 준비해 서버가 `GAME_START`를 보내면 다음 경기로 돌아간다. 마지막 스테이지에는 다음 준비 버튼을 숨기며, **방 나가기**로 접속 화면에 돌아갈 수 있다. 최종 경기 결과는 아래 11/28의 전용 화면에서 표시한다.

## 11/28 최종 경기 결과 화면

김경준 작업. 정상 경기 종료 또는 플레이어 퇴장의 `GAME_OVER`를 받으면 별도의 `Result` 장면으로 이동한다. 선택한 **코트 엔딩** 디자인으로 원래 하늘·산·코트와 피카츄 승리·패배 동작, 숫자 스프라이트를 사용한다. 내 결과는 `WINNER` 또는 `LOSER`로 표시하며, 서버에서 2P로 배정받아도 내 닉네임·캐릭터·점수가 왼쪽에 나온다. 표시하는 점수는 전체 스테이지 합계가 아닌 마지막으로 진행한 스테이지의 서버 점수다.

정상 종료와 퇴장 종료를 안내 문구로 구분한다. 종료 이후 이동·Z·다음 준비 요청은 보내지 않으며, 중복 결과나 늦게 도착한 시작·득점 패킷으로 결과를 바꾸지 않는다. 마지막 상태 패킷이 없어도 결과를 그리며, 이후 연결이 끊겨도 화면을 유지한다. 연결 중에는 채팅을 계속할 수 있고 **방 나가기**는 접속 화면으로 돌아가 결과와 채팅을 초기화한다.

자동 검증은 보이지 않는 Win32 창과 실제 TCP 연결을 사용한다. 양쪽 플레이어 번호와 승자, 정상·퇴장 종료, 잘못된·중복·지연 패킷, 종료 후 입력·채팅·연결 종료, 최소 창 크기의 버튼 배치를 검사한다. `Tests.exe` 실행 시 `PIKACHU_RESULT_PREVIEW_DIR`에 기존 폴더를 지정하면 실제 GDI 결과 버퍼의 승리·패배·퇴장 화면을 BMP로 저장하므로 모니터 조작 없이 시각 검증할 수 있다.

## 11/30 2스테이지 배경 반전

김경준 작업. 서버의 `GAME_START` 스테이지 번호를 온라인 Renderer에 전달해 2스테이지에서 하늘과 산의 색상을 반전한다. 원본 로컬 게임과 같은 `NOTSRCCOPY` 방식이며, 구름·코트·네트·캐릭터·공·점수는 기존 색상으로 그린다. 스테이지 종료 카드와 최종 결과 화면에서도 해당 스테이지의 배경을 유지하고, 새 경기의 1스테이지에서는 원래 색상으로 돌아온다. `evil` 여부나 상태 패킷의 틱으로 스테이지를 추측하지 않으며 프로토콜은 변경하지 않는다.

## 12/1 각성 경고 표시

김경준 작업. 서버 `GAME_STATE`의 `evil` 값에 따라 2스테이지에서 각성한 피카츄 위에 원본 경고 아이콘을 표시한다. 준비·경기·서브 대기 중에는 캐릭터 위치를 따라가며, 경기 영역 경계에서는 아이콘이 잘리지 않도록 위치를 제한한다. 공보다 앞에 그리되 점수 표시는 가리지 않는다. 1스테이지, 각성 해제, 스테이지 종료와 경기 종료에서는 표시하지 않는다.

별도 에셋이나 프로토콜 변경 없이 기존 경고 비트맵을 사용한다. 자동 검증은 화면에 표시하지 않는 Win32 렌더러와 실제 TCP 상태 패킷으로 양쪽 플레이어의 표시·해제·이동·종료 전환을 검사한다.

## 12/4 구름 연출 이식

김경준 작업. 원본 48×24 구름 스프라이트를 96×48로 그리며, 구름 7개가 서로 다른 높이에서 원본의 1~5픽셀/16ms 속도로 오른쪽으로 흐른다. 구름 전체가 오른쪽을 벗어나면 왼쪽 바깥에서 다시 들어온다. 추가 이미지나 GDI 자원은 생성하지 않는다.

연결 후 경과한 클라이언트 시간을 사용하므로 서버 상태 수신이 잠시 멈추거나 스테이지가 바뀌어 틱이 초기화되어도 위치가 되돌아가지 않는다. 스테이지 종료·최종 결과 화면에서도 계속 움직이며, 방을 나갔다 다시 접속하면 연출 시간을 초기화한다. 화면을 다시 그리는 횟수로 위치를 누적하지 않아 프레임 속도가 달라도 같은 시간에는 같은 위치를 그린다.

## 12/5 대기 화면의 방 번호·닉네임 표시

김경준 작업. 대기 화면은 편집 중인 접속 입력칸 대신 실제 `JOIN_ROOM` 요청에 사용한 방 번호와 닉네임을 표시한다. 방 번호의 앞자리 0은 정리하며, 한글·최대 길이 닉네임도 그대로 표시한다. 대기 중에서 매칭 완료로 바뀌어도 입장 정보를 유지하고, 방을 나가면 입장 정보와 대기 화면의 문구를 비운다. 다른 방·닉네임으로 재접속하면 새 요청 정보로 갱신한다.

보이지 않는 Win32 컨트롤과 실제 TCP 패킷으로 표시 내용, 매칭 전환, 재접속, 최대 방 번호·닉네임, 일반·최소 창 크기에서의 글자 맞춤을 검사한다.

## 12/6 Renderer GDI 객체 해제

김경준 작업. Renderer의 비트맵·DC·기존 선택 객체를 한 묶음으로 해제하고 즉시 핸들을 비운다. 정상 종료뿐 아니라 일부 자원만 생성된 상태에서도 DC를 먼저 정리해 선택된 비트맵이 남지 않도록 한다. 비트맵 선택 실패의 `HGDI_ERROR`도 초기화 실패로 처리한다. 경고 비트맵·결과 화면 글꼴도 함께 해제하며, 중복 `Shutdown()`과 소멸자 호출은 안전하게 처리한다.

자동 검증은 경기·각성·스파이크 잔상·스테이지 종료·최종 결과 화면을 실제로 그린 뒤 반복 재초기화, 일부 초기화 상태, 창 파괴 후 종료에서 프로세스의 GDI 객체 수가 기존 값으로 돌아오는지 검사한다.

## 접속·대기 화면 배경

접속·대기 화면은 `Client/Resources/images/menu_background.bmp`의 고해상도 하늘·언덕 배경을 사용한다. 그림은 비율을 유지해 영역을 채우고 HALFTONE으로 축소하며, 원래의 낮은 해상도 산·구름 스프라이트는 이 화면에서 사용하지 않는다. 피카츄·메뉴는 기존 그래픽을 유지하고 모래 코트에는 부드러운 색상 변화를 적용한다. 배경은 실행 파일에 비트맵 리소스로 포함되며 화면 종료 시 해제한다.

배경은 내장 imagegen 도구로 생성한 이미지를 화질 손실 없이 RGB BMP로 변환했다. 생성 프롬프트:

<details>
<summary>배경 생성 프롬프트</summary>

```text
Use case: stylized-concept
Asset type: production 2D volleyball game menu background, not a screenshot or UI mockup.
Primary request: A beautiful clean panoramic countryside background that replaces an enlarged noisy pixel mountain strip. Wide 2.35:1 landscape composition, ideally 2048 by 864 pixels. Sunny soft blue sky with a few airy rounded white clouds in the upper corners, distant hazy blue-green mountain silhouettes, and gently overlapping lush green hills along the lower third. The hills should rise gently at the sides and leave the center visually calm behind a centered menu. Bring the green hill bases right to the bottom edge; no foreground ground plane is needed, because the game renders its golden sand court separately below this image.
Style/medium: polished hand-painted 2D casual game background, anime-inspired landscape, smooth clean color transitions and soft organic contours, restrained outlines, cheerful and natural. Sky-blue, sage green, soft teal, warm sunlight; moderate saturation that complements yellow pixel-art Pikachu characters and a navy/cream/gold menu.
Constraints: Background art only. No characters, no Pokemon, no balls, no volleyball net, no buildings, no UI, no cards, no text, no symbols, no logos, no watermark. No pixel art, no dithering, no checkerboard texture, no scanlines, no grain or noisy small texture. Not photorealistic. Do not depict a frame or device.
```

</details>

## 구조

```text
PikachuVolleyBall/
  PikachuVolleyBall.slnx
  Directory.Build.props
  Client/        기존 Source·Resources, 새 클라이언트 클래스 틀
  Server/        서버·세션·방·게임 로직 클래스 틀
  Common/        GameConst.h, Protocol.h, Common.h/.cpp
  Tests/         패킷 규약·TCP 수신·클래스 연결 검증
Tools/Build.ps1
```

`original` 태그는 작업 전 원본 커밋 `cde49abe32c4f9255d928c89ad6386929ebaedf8`를 이미 가리키고 있어 변경하지 않았다. 로컬 게임의 규칙·스프라이트 좌표는 유지하고 창 크기, 틱, 이동/점프, 공 물리, 서브, 득점 상수는 `Common/GameConst.h`로 추출하여 기존 코드에서 참조한다.

## 10/31~11/1 작업 범위

| 담당 | 날짜 | 완료 내용 |
|---|---|---|
| 강석주 | 10/31 | 기존 프로젝트 Client 전환, Server·Common 추가, original 태그 확인 |
| 정진영 | 10/31 | GameConst.h 상수 추출과 기존 게임 연결 |
| 김경준 | 10/31 | Common.h와 recvn 정리 |
| 강석주 | 11/1 | Protocol.h, Server·ClientSession·RoomManager·Room 헤더 및 빈 함수 |
| 정진영 | 11/1 | GameWorld·GameEvent 헤더 및 빈 함수 |
| 김경준 | 11/1 | NetworkClient·InputManager·GameClient·Renderer 헤더 및 빈 함수 |

나머지 빈 함수에는 이후 구현 일정의 TODO를 표시했다. RoomThread는 아직 `ERROR_CALL_NOT_IMPLEMENTED`를 반환한다. 온라인 UI 전환과 득점은 아직 연결하지 않았다.

## 11/2 작업 범위

| 담당 | 완료 내용 |
|---|---|
| 강석주 | Server::InitServer의 Winsock 초기화, 소켓 생성, bind·listen 및 오류 처리 |
| 정진영 | 키 입력을 이동·점프·슬라이딩·스파이크 요청으로 변환, 눌림·유지·뗌 구분 |
| 김경준 | NetworkClient::Connect의 IPv4 TCP 연결과 실패 후 재시도 |

초기화와 접속을 테스트할 수 있도록 소멸자와 소켓 정리도 함께 구현했다. 중복 초기화·중복 접속은 기존 연결을 보존하고 실패하며 `GetLastError()`로 Winsock 오류를 확인한다. 서버의 `GetPort()`는 실제 바인딩한 포트이며 0으로 초기화하면 빈 포트를 자동 배정받는다. `IsConnected()`는 소켓 연결 여부이고 서버의 EOF·수신 오류도 수신 스레드에서 반영한다. Connect·Disconnect·WaitForReceiveEnd는 동일한 제어 스레드에서 순서대로 호출한다.

`GameWorld::Update`는 `ApplyInputs`로 두 플레이어의 입력을 해석하고 좌우 이동과 점프를 갱신한다. `GetPlayerInput(index)`에서 이동 방향과 동작 요청을 얻으며 공 물리·애니메이션은 후속 일정에서 갱신한다. 좌우 동시 입력은 상쇄되고, 점프·액션은 새로 누른 순간만 요청한다. 슬라이딩·승패 동작 중에는 다른 동작 요청을 막는다. 공중 액션은 스파이크, 지상에서 방향+액션은 슬라이딩으로 변환한다.

## 11/3 작업 범위

| 담당 | 완료 내용 |
|---|---|
| 강석주 | Server::AcceptLoop에서 접속 수락, ClientSession 생성과 세션 스레드 시작 |
| 정진영 | 두 피카츄의 좌우 이동, 코트 경계 제한과 이동·정지 상태 반영 |
| 김경준 | InputManager::OnKeyDown·OnKeyUp의 방향키·Z 처리와 키 상태 변경 판정 |

계획서대로 `main`에서 `Server::AcceptLoop()`를 직접 호출한다. 접속마다 `ClientSession::Start()`가 `CreateThread`로 해당 클라이언트의 스레드를 만들고, `CRITICAL_SECTION`으로 서버의 공유 상태를 보호한다. 메인 스레드는 select의 대기 사이에 콘솔 Enter 입력도 확인하므로 별도 접속 수락·입력 스레드는 만들지 않는다. Enter 확인은 일반 실행에서만 활성화하며, Tests와 `--check`에서는 콘솔 입력을 읽지 않는다. 종료할 때는 소켓·세션·스레드를 정리한다. 다른 스레드에서 종료를 요청하는 점검 코드도 지원하도록 수동 리셋 이벤트와 `WaitForSingleObject`로 접속 대기 루프의 완료를 기다리며, 동시에 들어오는 종료 요청은 별도 임계 영역으로 순서대로 처리한다. 리슨 소켓에는 select와 논블로킹 accept를 사용하며, 수락한 클라이언트 소켓은 다시 블로킹 모드로 바꾼다. ClientThread 본체는 아래 11/4 작업에서 구현했으며 세션과 스레드 핸들은 서버 종료까지 보관한다. `GetAcceptedCount()`는 누적 수락 수, `GetClientCount()`는 서버가 소유한 세션 수다. 테스트에서 AcceptLoop를 별도 스레드로 호출한 경우에는 서버 종료 후 해당 스레드의 종료를 기다리고 핸들을 정리해야 한다.

GameWorld 생성 시 피카츄를 기존 시작 위치에 놓는다. 좌우 이동은 틱마다 일반 속도 10, 각성 상태는 15를 사용하고 마지막 이동에서 코트 경계를 넘지 않게 제한한다. 공중에서도 좌우 이동이 가능하고, 슬라이딩·승패 동작 중에는 일반 걷기를 막는다. 슬라이딩 자체의 이동은 후속 일정이다.

InputManager는 왼쪽·오른쪽·위쪽 방향키와 Z를 각각 LEFT·RIGHT·UP·ACTION으로 변환한다. 최초 키 입력과 실제 키 해제에만 true를 반환하며 키 반복, 이미 해제된 키, Enter 등 무관한 키에는 false를 반환한다. `Reset()`은 키 상태를 모두 비운다. 실제 화면 메시지 및 SendInput 연결은 후속 일정이고 현재 로컬 게임의 조작은 유지한다.

## 11/4 작업 범위와 강의자료 적용

| 담당 | 완료 내용 |
|---|---|
| 강석주 | ClientSession::ClientThread의 세션별 반복 수신·ProcessPacket 전달·종료 |
| 정진영 | 두 피카츄의 점프 속도·중력·착지와 중복 점프 방지 |
| 김경준 | NetworkClient::SendJoinRoom의 방 번호·닉네임 검증과 JOIN_ROOM 전송 |

참고 자료는 `네트워크게임프로그래밍_시험정리.pdf` Ch5(13·15쪽), Ch6(16~19쪽)와 `네트워크게임프로그래밍_이론정리.pdf` Ch5·Ch6이다. 강의자료의 클라이언트별 CreateThread·LPVOID 인수·반복 수신·소켓 종료 구조를 적용한다. 메인 스레드의 accept와 Win32 임계 영역은 계획서 및 기존 수정 사항을 따른다.

ClientThread는 LPVOID로 받은 세션에서 패킷을 반복 수신하고 ProcessPacket으로 넘긴다. 정상 EOF, 수신 오류 또는 종료 요청이 오면 스레드가 소켓을 닫고 리턴한다. `Stop()`은 종료 플래그를 설정하고 소켓을 닫아 수신 대기를 취소한 뒤 WaitForSingleObject로 종료를 기다리고 핸들을 닫는다. 11/5부터 수신에는 아래의 공용 recvn 방식을 사용한다. 상태와 수신 횟수는 CRITICAL_SECTION으로 보호한다. Start·Stop·WaitForFinish는 세션 소유 스레드에서 순서대로 호출한다.

수신 스레드의 실제 실행에 필요한 RecvPacket 기본 처리를 함께 연결했다. TCP 메시지 경계를 헤더와 본문으로 구분하되 계획서의 `uint16_t size + uint8_t type` 3바이트 헤더와 패킷별 크기를 우선한다. 짧게 도착한 데이터는 누적하고 범위를 벗어난 크기·알 수 없는 타입·타입별 크기 불일치·중간 종료는 실패로 처리한다. ProcessPacket의 방 입장·입력 분기는 후속 일정이다. Disconnect의 방 이탈 알림은 아래 11/7 작업에서 연결했다.

점프는 플레이어별 수직 속도를 저장하고 기존 상수 JumpPower=-25, JumpGravity=1을 사용한다. 공중에서 새 점프를 시작하지 않으며 착지할 때 바닥 위치와 속도를 초기화한다. Up을 계속 누른 채 착지하면 다시 뛰지 않고, 해제 후 다시 누르면 점프한다. 점프 중에도 좌우 이동은 가능하다.

SendJoinRoom은 계획서의 23바이트 JoinRoomPacket을 보낸다. 방 번호는 양수, 닉네임은 비어 있지 않은 UTF-8 문자열이며 NUL을 포함한 16바이트 버퍼에 들어가야 한다. 유효하지 않은 요청은 데이터를 전송하지 않고 GetLastError에 WSAEINVAL을 남긴다. send가 일부 바이트만 보냈으면 나머지를 이어서 보내며, 전송 실패 시 연결을 정리하고 오류를 보존한다. 클라이언트 접속 화면 연결과 서버의 실제 방 배정은 후속 일정이다.

## 11/5 작업 범위

| 담당 | 완료 내용 |
|---|---|
| 강석주 | ClientSession::RecvPacket을 공용 `recvn`으로 헤더 3바이트 → 나머지 바이트 수신하도록 정리, 수신 로그 |
| 정진영 | 두 피카츄의 슬라이딩(원작 moveSlide와 같은 이동량·높이·벽 판정) |
| 김경준 | NetworkClient::SendInput의 INPUT 전송, 송신 반복을 SendAll로 분리 |

RecvPacket은 세션 전용 select 대기 대신 Common의 `recvn`을 쓴다. 블로킹 `recv`는 Windows에서 `shutdown`만으로 깨어난다는 보장이 없으므로 `Stop()`이 소켓을 닫아 대기 중인 수신을 취소한 뒤 스레드 종료를 기다린다. 패킷 사이에서 연결이 끊기면 정상 종료로, 패킷 중간에 끊기면 오류로 기록한다. ClientThread는 받은 패킷마다 `[session 스레드ID] recv type=… size=…`를 출력한다.

슬라이딩은 지상에서 방향키를 누른 채 ACTION을 누르는 순간 시작한다. 40틱 동안 처음 10틱은 3px씩 오르고 14틱은 2px씩 내려온 뒤 바닥에 붙으며, 15틱은 14px, 9틱은 7px 이동한다. 슬라이딩 중에는 걷기·점프·새 슬라이딩 입력을 받지 않고, 끝난 다음 틱부터 누르고 있던 방향으로 다시 걷는다.

SendInput은 LEFT·RIGHT·UP·ACTION 비트만 허용하고 4바이트 INPUT 패킷을 보낸다. 다른 비트가 있으면 보내지 않고 오류로 기록한다.

## 11/6 작업 범위

| 담당 | 완료 내용 |
|---|---|
| 강석주 | ClientSession::SendPacket의 패킷 검증·전체 전송과 동시 송신 직렬화 |
| 정진영 | 공의 서브 초기화와 중력·속도를 반영한 위치 갱신 |
| 김경준 | Connect에서 RecvThread 생성, 서버 패킷 반복 수신·종료·재접속 정리 |

강의자료 Ch4의 send/recv와 부분 송수신, Ch5의 메시지 경계 구분, Ch6의 CreateThread·LPVOID·CRITICAL_SECTION·WaitForSingleObject를 따른다. 패킷은 계획서의 3바이트 헤더와 기존 구조체 크기를 유지하고 수신에는 Common의 recvn을 사용한다.

SendPacket은 전달받은 버퍼 길이·헤더 size·타입별 크기가 맞는지 확인한 뒤 남은 바이트까지 전송한다. 세션별 송신 임계 영역(csSend_)은 패킷 전체에 걸쳐 잡아 여러 송신자의 바이트가 섞이지 않게 한다. 전송 오류가 발생하면 Disconnect를 통해 연결을 정리하고 오류를 기록한다. 잘못된 인자는 데이터를 보내지 않고 false를 반환한다.

GameWorld 생성 시 공은 왼쪽 서브 위치 x=120, y=0, vx=0, vy=400으로 초기화된다. ResetBall(0/1)은 왼쪽·오른쪽 서브 위치와 속도·스파이크 상태만 초기화한다. UpdateBall은 원본과 동일하게 중력을 속도에 먼저 더하고 위치를 갱신하며 TickSeconds=0.016과 BallTimeScale=2.3을 사용한다. GameWorld::Update에서 틱마다 호출한다. 벽·천장·네트 반사는 아래 11/7~11/8 작업에서, 피카츄 머리 타격은 11/9 작업에서 추가했으며 득점은 후속 일정이다.

NetworkClient는 접속 직후 별도의 수신 스레드를 시작한다. 헤더와 본문을 누적 수신하고 패킷 크기·타입을 확인한 뒤 ProcessPacket으로 넘긴다. 정상 EOF·잘못된 패킷·수신 오류 시 연결을 닫고, 소켓과 오류·수신 횟수는 Win32 임계 영역으로 보호한다. Disconnect는 대기 중인 recvn을 소켓 종료로 취소하고 스레드 핸들 및 Winsock 참조를 정리한다. 재접속 전에 이전 스레드가 끝나기를 기다려 새 소켓과 수신 상태가 섞이지 않게 한다. ProcessPacket의 상태 저장·UI 이벤트 분기는 11/7 일정이므로 아직 빈 함수이며 GetReceivedCount는 해당 함수로 전달한 완전한 패킷 수만 뜻한다.

## 11/7 작업 범위

| 담당 | 완료 내용 |
|---|---|
| 강석주 | ClientSession::Disconnect, 한 번만 실행되는 연결 종료 |
| 정진영 | 서버 공의 좌우 벽·천장 반사 |

Disconnect는 소켓을 닫고, 방에 들어가 있으면 Room::OnPlayerLeave로 알린다. 수신 실패(ClientThread)와 송신 실패(RoomThread)가 거의 동시에 부를 수 있으므로 `InterlockedExchange`로 처음 한 번만 실행된다. 다른 스레드에서 Disconnect하면 막혀 있던 수신이 깨어나 ClientThread가 정상 종료로 끝난다. ClientThread는 루프를 빠져나오면 Disconnect를 부른다.

공의 위치를 이동 후 검사하여 좌우 벽은 x=0~1060, 천장은 y=-25로 제한한다. 벽에서는 수평 속도를 반전하고 0.9배로 줄이며 천장에서는 위로 향하는 속도만 아래로 반전한다. 경계에서 이미 안쪽으로 움직이는 공은 다시 반사하지 않는다. `GameWorld::UpdateBall`과 `Update`에서 적용하며 바닥 득점 처리는 후속 일정이다.

## 11/8 작업 범위

| 담당 | 완료 내용 |
|---|---|
| 정진영 | 서버 공의 네트 반사 |

원본의 공 충돌 영역(x/y +10~+90)과 네트 영역(550,450~575,725)을 사용한다. 이전 위치부터 이번 위치까지의 경로에서 처음 닿는 면을 찾아 양옆에서는 수평 방향, 상단에서는 수직 방향을 반전한다. 반사 시 수평 속도는 0.95배, 수직 속도는 0.9배로 줄인다. 이동 경로를 검사하므로 빠른 공도 네트를 관통하지 않으며, 경계에서 멀어지거나 네트 위를 스치는 공은 다시 반사하지 않는다. 겹친 상태는 가까운 면으로 보정한다. 중력·이동 → 네트 반사 → 벽·천장 반사 순서로 갱신하며 충돌 지점에서 해당 틱의 이동을 마친다. 기존 로컬 Client의 물리는 그대로 사용하며 서버 GameWorld에 적용한 작업이다.

## 11/9 작업 범위

| 담당 | 완료 내용 |
|---|---|
| 정진영 | 공과 피카츄 머리 충돌, 일반 타격·스파이크·각성 타격 |

원본의 머리 영역(x+30~x+140, y~y+40)과 공 충돌 영역을 사용한다. 이전 위치와 현재 위치의 상대 이동으로 머리 위 접촉을 찾으므로 빠르게 떨어지는 공과 점프 중 올라오는 머리를 처리한다. 수평 위치도 접촉 시점으로 보간하며, 머리 아래에서 올라오는 공·옆 경계 스침·머리에서 멀어지는 공에는 타격을 적용하지 않는다. 기존에 머리에 조금 겹친 공은 안으로 이동할 때만 머리 위로 보정한다. 네트와 머리에 같은 틱에 닿으면 먼저 닿은 쪽을 적용한다.

일반 타격은 상대 코트 방향으로 vx=±450, vy=-600이며 스파이크는 vx=±720, vy=-800이다. 각성 상태는 일반 vx=±600, vy=-800, 스파이크 vx=±1120, vy=-1000이며 머리 중심에서 벗어난 거리의 0.2배(각성 0.4배)를 수평 속도에 더한다. 일반 타격은 이전 공의 스파이크 표시를 지운다. 점프 중 ACTION을 새로 누르면 Spike 동작을 착지까지 유지하며 키를 놓아도 취소하지 않는다. 착지하면 기존 이동·정지 동작으로 돌아간다.

`GameWorld::Update`는 이동 전 플레이어 위치를 보관해 점프·이동 후 공 충돌에 사용한다. `UpdateBall()`을 직접 호출할 때는 현재 플레이어 위치를 사용한다. 기존 로컬 Client의 물리는 유지하며 이번 작업은 서버 GameWorld에 적용했다.

## 11/10 작업 범위

| 담당 | 완료 내용 |
|---|---|
| 정진영 | GameWorld::Reset의 스테이지·서브·점수·플레이어·공 초기화 |

계획서의 `Reset(int stage, int serveSide)`를 유지한다. 기존 상태 구조체와 반복문을 사용해 점수, 위치·동작·프레임, 이전 입력, 점프 속도, 슬라이딩 진행, 대기 이벤트를 초기화한다. 상태 패킷은 Ready·tick 0으로 돌아가며 공은 지정한 서브 위치에서 vx=0, vy=400으로 시작한다. stage는 1/2, serveSide는 왼쪽 0/오른쪽 1이며 잘못된 인자는 기존 상태를 바꾸기 전에 거부한다.

1스테이지 시작은 두 플레이어의 각성을 지운다. 1→2스테이지 전환은 초기화 전 점수로 패자를 정해 해당 플레이어만 각성시키며 서브 차례와는 독립적이다. 같은 2스테이지를 다시 초기화하면 기존 각성을 유지하고, 이전 점수가 동점이면 패자를 임의로 정하지 않는다. 득점·패자 조회·방 루프·온라인 화면 연결은 후속 일정에 남겨둔다. 점수와 이벤트 초기화 검증을 위한 테스트 접근만 추가했으며 공개 함수와 패킷 필드는 늘리지 않았다.

## 공통 프로토콜

PDF 15~18쪽의 패킷 번호 1~12와 필드를 따른다. 문서에서 정하지 않은 세부 표현은 이번 코드에서 다음과 같이 명시했다. 서버와 클라이언트가 동일한 헤더를 공유해야 한다.

- TCP, 포트 9000, 3바이트 헤더(`uint16_t size`, `uint8_t type`), 전체 구조체 크기를 size에 기록.
- Windows x86/x64 little-endian, 1바이트 패킹, 32비트 좌표/float. 패킷 크기를 `static_assert`로 고정한다. 다른 플랫폼용 직렬화는 현재 범위에 포함하지 않는다.
- 플레이어 인덱스 0/1, 유효하지 않은 인덱스 255. 스테이지 번호는 1/2.
- 키 비트 LEFT=1, RIGHT=2, UP=4, ACTION=8. 온라인 조작은 추후 방향키+Z, Enter 채팅으로 연결한다.
- `Action`: Idle=0, Move=1, Jump=2, Slide=3, Spike=4, Win=5, Lose=6.
- `Phase`: Ready=0, Playing=1, ServeWait=2, StageOver=3, GameOver=4.
- `EventKind`: Jump=0, Slide=1, Spike=2, Hit=3, Score=4.
- `JoinResult`: Waiting=0, Matched=1, Full=2, Rejected=3. 기권 사유 Normal=0, Quit=1.
- `PlayerState`: int32 x/y, uint8 action, uint16 frame, uint8 evil. `BallState`: float x/y/vx/vy, uint8 spike.
- 닉네임 16바이트, 채팅 64바이트 버퍼는 NUL 포함 UTF-8 용량이다. 향후 입력 검증은 바이트 수와 UTF-8 문자 경계를 함께 확인해야 한다.

| 패킷 | 번호 | 바이트 |
|---|---:|---:|
| JOIN_ROOM | 1 | 23 |
| INPUT | 2 | 4 |
| NEXT_STAGE | 3 | 3 |
| LEAVE | 4 | 3 |
| CHAT | 5 | 68 |
| JOIN_RESULT | 6 | 5 |
| GAME_START | 7 | 37 |
| GAME_STATE | 8 | 49 |
| EVENT | 9 | 5 |
| SCORE | 10 | 6 |
| STAGE_OVER | 11 | 5 |
| GAME_OVER | 12 | 5 |

`recvn`은 블로킹 소켓에서 지정 길이만큼 읽는다. 정상 완료는 요청 길이, 정상 연결 종료는 실제 받은 짧은 길이(0 포함), 오류는 SOCKET_ERROR를 반환한다. 호출자는 반환 길이가 요청과 같은지 반드시 확인해야 한다. WSAStartup/WSACleanup, 소켓 수명, 타임아웃은 호출자 책임이며 MSG_PEEK는 지원하지 않는다.

## 검증 범위

`Tests.exe`는 실제 loopback TCP로 1바이트씩 나뉜 패킷, 한 번에 붙어 온 두 패킷, 중간 연결 종료, 소켓 오류와 잘못된 인자를 확인한다. 12개 패킷의 헤더·크기와 알려진 INPUT 바이트열을 검사하고 모든 클래스의 함수 정의가 연결되는지도 확인한다. 서버·클라이언트의 실제 TCP 연결, 사용 중인 포트, 재접속, 접속 거절, 잘못된 주소, Winsock 참조 수 정리도 확인한다. 입력 테스트는 최초 눌림, 유지, 해제, 동작 제한과 두 플레이어의 독립 처리를 검사한다. 전체 온라인 대전 테스트는 후속 일정에서 수신·방·게임 로직을 구현한 뒤 수행한다.

2026-11-01 로컬 검증 결과: v143 도구로 x64 Debug, x64 Release, Win32 Debug의 Client·Server·Tests 빌드와 기반 검증을 모두 통과했다. 이미지·사운드 11개는 원본과 바이트가 같으며 스프라이트 JSON도 내용이 같다. 기존 로컬 게임의 수치 변환 경고는 남아 있다.

Client.exe 실행 후 `Pikachu_VolleyBall` 창 생성과 프로세스 응답을 확인했다. UI 캡처 도구의 시간 초과 및 최소화된 창 상태로 경기 화면·키 조작은 자동 확인하지 못했다. 온라인 대전이 동작한다는 의미는 아니다.

2026-11-02 검증: x64 Debug·Release와 Win32 Debug의 빌드 및 확장 테스트를 통과했다. 기본 Server.exe를 별도로 실행해 포트 9000의 TCP 연결과 Enter 입력 후 정상 종료를 확인했다. Client.exe는 창 생성 및 시작 키 입력 후 응답을 확인했으나 화면 캡처 도구의 시간 초과로 화면 변화는 확인하지 못했다.

2026-11-03 검증: x64 Debug·Release와 Win32 Debug의 빌드·테스트를 통과했다. 구성별로 36개 세션의 수락·정리, 반복 서버 시작·종료, 대기 중 종료, 동시 종료 호출과 핸들 누수를 검사했다. 좌우 이동·경계·각성 속도·동작 제한, 키 반복·해제·조합·Reset 및 InputManager에서 GameWorld로 이어지는 이동도 검증했다. 기본 Server.exe를 따로 실행해 포트 9000에서 클라이언트 3개가 수락되고 Enter 입력 후 정상 종료되는 것을 확인했다.

2026-11-04 검증: x64 Debug·Release와 Win32 Debug의 빌드 및 전체 테스트를 통과했다. 실제 세션 스레드에서 조각난 헤더·연속 패킷·정상 EOF·잘못된 길이/타입·중간 종료·수신 취소를 검사했다. 점프의 최고점·중력·착지·좌우 이동·공중 재점프 제한·플레이어별 속도를 확인했고, 실제 TCP 연결에서 JOIN_ROOM의 23바이트 헤더·방 번호·UTF-8 닉네임·최대 길이와 잘못된 요청의 미전송을 검증했다. Server.exe --check의 메인 접속 수락·세션 생성·정상 종료도 세 구성에서 통과했다.

11/6 범위 검증(2026-11-07 실행): x64 Debug·Release와 Win32 Debug의 빌드, Server.exe --check 및 전체 Tests.exe를 통과했다. SendPacket의 잘못된 버퍼·헤더 거부, 두 송신자의 200개 패킷 전달, 실제 NetworkClient↔ClientSession의 JOIN/INPUT/START/STATE/SCORE 양방향 통신을 검사했다. 클라이언트 수신 스레드의 조각난 헤더·연속 패킷·정상 EOF·잘못된 길이/타입·중간 종료와 8회 재접속·부분 수신 중 취소·핸들 정리도 통과했다. 공은 좌우 서브 초기화·한 틱 및 누적 중력·수평 이동·상승에서 하강 전환·잔여 속도 초기화를 확인했다.

2026-11-08 병합 검증: 로컬의 패킷 검증·클라이언트 수신·공 이동과 원격의 단일 연결 종료 처리를 함께 유지했다. 송신 임계 영역은 csSend_ 하나로 통일하고 이름이 겹친 송신 테스트는 각각 실행하도록 정리했다. 양쪽의 동시 송신 테스트, 동시 Disconnect·수신 중 종료 및 실제 클라이언트/세션 왕복 테스트를 포함해 x64 Debug·Release와 Win32 Debug의 빌드·Server.exe --check·전체 Tests.exe를 통과했다.

11/7~11/8 정진영 작업 검증(2026-11-08 실행): x64 Debug·Release와 Win32 Debug의 빌드, Server.exe --check 및 전체 Tests.exe를 통과했다. 공의 좌우 벽·천장 반사, 감쇠율, 정확한 경계 접촉·모서리, 네트 양옆·상하단 반사, 고속 관통 방지, 스침과 겹침 보정 및 다음 틱에서의 중복 반사 방지를 검사했다. 기존 패킷·TCP·입력·이동·점프·슬라이딩·중력 테스트도 모두 통과했다. 이번 검증은 서버의 물리 코드 기준이며 온라인 화면 연동은 후속 일정이다.

11/9 정진영 작업 검증(2026-11-09 실행): x64 Debug·Release와 Win32 Debug의 빌드, Server.exe --check 및 전체 Tests.exe를 통과했다. 양쪽 머리의 일반·스파이크 타격과 각성 타격력, 중심에서 벗어난 타격, 고속 낙하·정확한 접촉·겹침 보정, 머리 아래·스침·반사 후 이탈 시 미타격, 움직이는 머리와 접촉 순서를 검사했다. 실제 GameWorld 갱신에서 양쪽 서브의 머리 반환, 점프+ACTION의 스파이크, 키 해제 후 유지와 착지 시 해제도 통과했다. 팀원의 패킷 분기 테스트를 포함한 기존 전체 테스트도 유지했다. 서버 물리와 입력 연결을 검증했으며 온라인 화면 연동은 후속 일정이다.

11/10 정진영 작업 검증(2026-11-10 실행): x64 Debug·Release와 Win32 Debug의 빌드, Server.exe --check 및 전체 Tests.exe를 통과했다. 좌우 서브 초기화, 점수·이벤트·이전 입력 정리, 점프·슬라이딩 중 초기화 후 정지와 같은 키 재입력, 양쪽 패자와 서브의 모든 조합에서 2스테이지 각성, 같은 스테이지 재초기화와 새 경기의 각성 해제, 잘못된 인자 거부 및 기존 상태 보존을 검사했다. 기존 물리·패킷·TCP·스레드 테스트도 모두 통과했다. 검증 대상은 서버 GameWorld이며 온라인 화면·방 루프·득점 구현은 후속 일정으로 유지했다. 기존 Client의 수치 변환 경고는 남아 있다.
