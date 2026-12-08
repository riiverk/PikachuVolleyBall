from pathlib import Path
from math import atan2, cos, sin, pi
from html import escape
from reportlab.pdfgen import canvas
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import Paragraph
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.colors import HexColor, white

OUT = Path(__file__).resolve().parents[1]/'assets'
OUT.mkdir(exist_ok=True)
pdfmetrics.registerFont(TTFont('Korean','C:/Windows/Fonts/malgun.ttf'))
INK=HexColor('#18394e')
FILL=HexColor('#f0f3f5')
style=ParagraphStyle('box',fontName='Korean',fontSize=16,leading=23,alignment=1,textColor=INK)

def box(c,x,y,w,h,text):
    c.setFillColor(FILL); c.setStrokeColor(INK); c.setLineWidth(1.2)
    c.roundRect(x,y,w,h,6,fill=1,stroke=1)
    p=Paragraph(escape(text).replace('\n','<br/>'),style)
    _,ph=p.wrap(w-14,h-12)
    p.drawOn(c,x+7,y+(h-ph)/2)

def label(c,x,y,text,size=14):
    width=pdfmetrics.stringWidth(text,'Korean',size)
    c.setFillColor(white); c.rect(x-width/2-4,y-3,width+8,size+6,fill=1,stroke=0)
    c.setFillColor(INK); c.setFont('Korean',size); c.drawCentredString(x,y,text)

def arrow(c,x1,y1,x2,y2,text=None):
    c.setStrokeColor(INK); c.setFillColor(INK); c.setLineWidth(1.6); c.line(x1,y1,x2,y2)
    angle=atan2(y2-y1,x2-x1)
    p=c.beginPath(); p.moveTo(x2,y2)
    p.lineTo(x2-9*cos(angle-pi/7),y2-9*sin(angle-pi/7))
    p.lineTo(x2-9*cos(angle+pi/7),y2-9*sin(angle+pi/7)); p.close()
    c.drawPath(p,fill=1,stroke=0)
    if text: label(c,(x1+x2)/2,(y1+y2)/2+9,text)

def begin(name,height):
    c=canvas.Canvas(str(OUT/(name+'.pdf')),pagesize=(720,height))
    c.setTitle(name); return c

c=begin('architecture',370)
box(c,25,260,180,80,'클라이언트 A\n입력 · 화면 · 사운드')
box(c,270,260,180,80,'전용 서버\n물리 · 충돌 · 점수 · 승패')
box(c,515,260,180,80,'클라이언트 B\n입력 · 화면 · 사운드')
arrow(c,205,310,270,310); arrow(c,270,285,205,285)
arrow(c,515,310,450,310); arrow(c,450,285,515,285)
label(c,360,225,'클라이언트 → 서버: JOIN_ROOM / INPUT / CHAT / NEXT_STAGE / LEAVE',14)
label(c,360,195,'서버 → 클라이언트: 상태 / 이벤트 / 점수 / 입장 · 종료 결과',15)
box(c,25,25,670,140,'')
label(c,360,135,'서버의 실행 단위',16)
box(c,45,45,190,65,'메인 스레드\nAcceptLoop 접속 수락')
box(c,265,45,190,65,'세션별 ClientThread\n패킷 수신 · 분기')
box(c,485,45,190,65,'방별 RoomThread\n16ms 경기 갱신')
c.save()

c=begin('join_flow',440)
for x,title in [(100,'클라이언트'),(360,'ClientThread'),(620,'RoomThread')]:
    box(c,x-90,385,180,42,title)
    c.setStrokeColor(INK); c.setDash(4,4); c.line(x,375,x,30); c.setDash()
arrow(c,100,340,360,340,'TCP 연결 → JOIN_ROOM')
arrow(c,360,285,100,285,'JOIN_RESULT (Waiting / Matched)')
arrow(c,360,220,620,220,'ConfirmJoin → Start 성공')
arrow(c,620,145,100,145,'GAME_START: stage, serveSide, nick')
arrow(c,620,80,100,80,'초기 GAME_STATE → 경기 화면')
c.save()

c=begin('game_flow',470)
box(c,30,365,280,70,'ClientSession\nINPUT 수신 → SetInput')
box(c,410,365,280,70,'클라이언트\n키 변화 → INPUT 송신')
arrow(c,410,400,310,400,'INPUT')
box(c,30,240,280,80,'RoomThread 16ms\nCopyInputs → GameWorld 갱신\n상태 · 이벤트 · 점수 전송')
box(c,410,240,280,80,'RecvThread\nGAME_STATE 최신 상태 저장\n나머지 이벤트 PostMessage')
arrow(c,170,365,170,320)
arrow(c,310,280,410,280)
box(c,410,135,280,65,'UI 스레드\nOnTimer / OnNetEvent')
arrow(c,550,240,550,200)
label(c,360,105,'같은 방 채팅 경로',15)
box(c,30,20,180,60,'채팅 입력 · 송신')
box(c,270,20,180,60,'Room::OnChat\n실제 발신자 설정')
box(c,510,20,180,60,'같은 방 참가자\n수신 · 기록 표시')
arrow(c,210,50,270,50); arrow(c,450,50,510,50)
c.save()

c=begin('stage_flow',550)
items=[(470,'1스테이지 Playing\n한쪽이 5점에 도달'),(385,'STAGE_OVER → StageOver 화면\nZ 또는 다음 준비 버튼'),
       (300,'두 참가자의 NEXT_STAGE 확인\n패자 각성 · 이전 승자 서브'),(215,'GAME_START (stage=2)\n2스테이지 Playing'),
       (130,'GAME_OVER → Result 화면\nWINNER / LOSER · 최종 스테이지 점수'),(45,'방 나가기 → LEAVE · Disconnect\nConnect 복귀 / 모두 이탈한 방 정리')]
for y,text in items: box(c,35,y,430,60,text)
for (y,_),(next_y,_) in zip(items,items[1:]): arrow(c,250,y,250,next_y+60)
box(c,500,215,195,100,'경기 · 준비 중 이탈\nquitFlag 처리\nGAME_OVER (Quit)')
arrow(c,500,245,465,160)
c.save()
print('Created four updated implementation flow diagrams.')
