from reportlab.pdfgen.canvas import Canvas
from reportlab.lib.colors import HexColor
c=Canvas('Durin-Illustrated-Handbook.pdf',pagesize=(792,612))
N='#122D42';G='#006858';B='#215BBC';O='#A94412';W='#FFFFFF';P='#EDF3F6';D='#486579';K='#17212E';M='#C9D6DD'
def rect(x,y,w,h,k,r=5):
 c.setFillColor(HexColor(k));c.roundRect(x,612-y-h,w,h,r,fill=1,stroke=0)
def dot(x,y,r,k):
 c.setFillColor(HexColor(k));c.circle(x,612-y,r,fill=1,stroke=0)
def txt(x,y,s,n=12,k=N,b=0,mid=0):
 f='Helvetica-Bold' if b else 'Helvetica';c.setFillColor(HexColor(k));c.setFont(f,n)
 if mid:x-=c.stringWidth(s,f,n)/2
 assert x>=0 and x+c.stringWidth(s,f,n)<790,s
 c.drawString(x,612-y,s)
def line(x,y,X,Y,k=N,w=2):
 c.setStrokeColor(HexColor(k));c.setLineWidth(w);c.line(x,612-y,X,612-Y)
def page(i,title,sub):
 rect(0,0,792,7,G,0);txt(32,33,'DOORS OF DURIN     /     ILLUSTRATED BENCH GUIDE',10,G,1);txt(695,33,'0%d    /    06'%i,11,D,1)
 txt(32,70,title,27,N,1);txt(32,94,sub,13,D);rect(32,111,728,303,P,10)
 line(32,562,760,562,M,1);txt(32,585,'REV C     /     Simplified drawings. Follow the labels on each board.',10,D)
def step(y,i,a,z,k=G):
 dot(48,y-2,13,k);txt(48,y+2,str(i),12,W,1,1);txt(74,y,a,13,k,1);txt(74,y+17,z,11)
def port(x,y,w,h,k=K):
 rect(x-3,y-3,w+6,h+6,k,3);rect(x,y,w,h,W,2);rect(x+3,y+3,w-6,h-6,M,1)
def mux(x,y):
 rect(x,y,320,160,K,9)
 for a in [x+13,x+307]:
  for b in [y+13,y+147]:dot(a,b,7,'#D7AD64');dot(a,b,4,P)
 for j in range(4):
  a=x+70+60*j
  for v,idx,ty in [(y+5,7-j,y+58),(y+120,j,y+111)]:
   k=[G,B][idx] if idx<2 else K
   if idx<2:rect(a-28,v-5,56,45,[ '#55DDAD','#88B8FF'][idx],4)
   port(a-22,v,44,35,K);txt(a,ty,str(idx),16,W,1,1)
 port(x+3,y+58,32,44,'#F9B66F');txt(x+47,y+84,'IN',12,'#FFD098',1)
 txt(x+174,y+85,'PCA9548    /    5626',14,W,1,1)
def lead(x,X,y,big):
 for j,k in enumerate([K,'#BC3935',B,'#DA9D00']):line(x,y-9+6*j,X,y-9+6*j,k,4)
 port(x-29,y-15,30,30,D);port(X,y-(25 if big else 15),45 if big else 30,50 if big else 30,D)
 if big:rect(X+10,y-12,36,24,W,1)
page(1,'Sort the cables before plugging anything in','Set out the UNO R4 WiFi, the black Adafruit #5626 board and two blue Grove AS5600 sensors.')
for i in range(2):
 y=187+143*i;txt(53,y-29,['A   /   Take one','B + C   /   Take two'][i],14,[O,G][i],1)
 txt(53,y+3,['#4210','#4528'][i],21,N,1);lead(264,547,y,i)
 txt(251,y+49,'Small QT',12,D,1,1);txt(564,y+49,['Small QT','Larger Grove'][i],12,D,1,1)
 txt(634,y+4,['R4 to hub','Hub to sensor'][i],13,N,1)
line(51,261,741,261,M,1)
step(440,1,'Unplug USB and keep the motor shield off the new Arduino.','No soldering, Cat5, external supply or changes to your working doors are needed for this test.')
step(485,2,'Match the plugs by shape and size.','The four lines represent one intact cable. Never rearrange individual wires based on the drawing.')
step(530,3,'Put tape labels L and R on the sensor boards.','Click for photos below. Hold plugs by their plastic housings and never force them.')
for i,(s,url) in enumerate([('UNO R4','https://docs.arduino.cc/hardware/uno-r4-wifi/'),('Hub','https://www.adafruit.com/product/5626'),('Sensor','https://www.seeedstudio.com/Grove-12-bit-Magnetic-Rotary-Position-Sensor-AS5600-p-4192.html'),('4210','https://www.adafruit.com/product/4210'),('4528','https://www.adafruit.com/product/4528')]):
 x=480+i*57;txt(x,585,s,10,B,1);c.linkURL(url,(x,20,x+50,44),relative=0)
c.showPage()
page(2,'Connect the three cables','Top view of the hub. Turn it so the single socket on the short edge faces left. Leave USB unplugged.')
mux(363,142)
rect(59,164,157,113,'#00787C');txt(137,187,'UNO R4 WiFi',14,W,1,1);txt(137,204,'socket detail',10,W,0,1);txt(110,235,'Qwiic',16,W,1,1);port(182,206,30,32,O)
line(215,222,361,222,O,7);txt(289,208,'A   #4210',13,O,1,1)
for x,X,s,k in [(433,319,'L',G),(493,611,'R',B)]:
 line(x,303,x,368,k,6);line(x,368,X,368,k,6);rect(X-58,336,116,63,'#175082')
 port(X+30 if s=='L' else X-54,348,24,40,D)
 txt(X-10 if s=='L' else X+12,362,s,17,W,1,1);txt(X-10 if s=='L' else X+12,382,'AS5600',11,W,1,1)
txt(400,351,'B',14,G,1);txt(515,351,'C',14,B,1)
txt(63,320,'Leave ports 2 through 7',12,D,1);txt(63,337,'empty for this test.',12,D)
step(440,'A','Arduino Qwiic to the single end socket on the hub','Use #4210. The R4 Qwiic port is 3.3 V only. Leave the separate 5 V header alone.',O)
step(485,'B','Bottom row, first from left, marked 0  /  Left sensor','Plug the small end of #4528 into 0. Fit its larger end into the white socket on sensor L.')
step(530,'C','Bottom row, second from left, marked 1  /  Right sensor','Use a second #4528. Recheck all three paths before plugging the R4 into your Mac by USB.',B)
c.showPage()
page(3,'Watch one angle change at a time','Use the separate DurinEncoders.ino sketch. No motors or moving door hardware are involved.')
for j in range(2):
 x=147+202*j;txt(x,143,['A   /   Start','B   /   Quarter turn'][j],13,G,1,1)
 rect(x-65,164,130,132,'#185489');rect(x-34,192,68,76,K)
 for i in range(4):
  for a in [-43,34]:rect(x+a,201+17*i,10,7,M,1)
 dot(x,230,32,W);dot(x,230,29,'#B63A34');c.setFillColor(HexColor(B));c.wedge(x-29,612-230-29,x+29,612-230+29,90-90*j,180,stroke=0,fill=1)
 for sign,s in [(-1,'S'),(1,'N')]:txt(x+sign*14*(1-j),235+sign*14*j,s,13,W,1,1)
 txt(x,318,['Hold centered','Rotate in place'][j],12,N,1,1)
rect(549,144,172,39,M);rect(549,144,86,39,D);txt(636,132,'Side view',12,N,1,1)
rect(531,246,210,15,B);rect(596,221,78,25,K);txt(635,207,'Air gap',12,G,1,1);txt(635,281,'Sensor chip facing up',12,D,1,1)
txt(638,316,'Keep the disc flat.',12,G,1,1)
rect(56,338,680,55,N);txt(74,360,'Example serial output',12,W,1);txt(262,360,'L  1024 counts   90.00 deg',13,W);txt(507,360,'R  2048 counts   180.00 deg',13,W)
txt(74,381,'Colors illustrate the poles. Your discs may be plain silver. The starting angle can be anything.',11,W)
step(440,1,'In Arduino IDE, select UNO R4 WiFi and the new USB port.','Open DurinEncoders.ino, verify, then upload to the isolated R4. Open Serial Monitor at 115200 baud.')
step(485,2,'Turn the left magnet, then the right. Watch the matching line.','A quarter turn changes the angle by about 90 degrees, in either direction. Values wrap at 360. These are raw angles.')
step(530,3,'Remove one magnet. That channel should stop reporting valid angles.','Weak field? Move closer. Strong? Move away. For MUX or SENSOR errors, unplug USB and check page 2.',O)
c.showPage()
page(4,'Read the button and switch drawings','Reference for later. These circuits are separate from the encoder test. Leave them disconnected today.')
for j,(title,pin,contact,state) in enumerate([('Left closed','D12','NO','LOW at limit'),('Left open','D3','NC','HIGH at limit')]):
 x=52+353*j;rect(x,129,334,141,W);txt(x+15,152,title,14,N,1);txt(x+315,152,state,11,G,1,1)
 rect(x+89,171,158,68,N);line(x+105,171,x+215,160,D,4);dot(x+216,160,7,D)
 for i,s in enumerate(['COM','NC','NO']):
  X=x+116+52*i;txt(X,198,s,11,W,1,1);dot(X,222,6,'#F0BD65' if s in ['COM',contact] else D)
 line(x+116,222,x+116,251,G,3);line(x+116,251,x+55,251,G,3);txt(x+20,255,'GND',11,G,1)
 X=x+116+52*(2-j);line(X,222,X,251,B,3);line(X,251,x+271,251,B,3);txt(x+279,255,pin,11,B,1)
txt(55,291,'Contact names only. Check markings or continuity on your own switch. Terminal order varies.',12,O,1)
for i,(s,p,v) in enumerate([('OPEN','10 k ohm','A0'),('CLOSE','4.7 k ohm','A0'),('STOP','no series resistor','D2')]):
 y=320+i*34;txt(60,y+4,v,12,B,1);line(88,y,185,y);rect(185,y-12,147,24,W);txt(258,y+4,p,11,N,1,1);line(332,y,397,y);dot(397,y,4,N);line(397,y,429,y-10);dot(435,y,4,N);line(435,y,482,y);txt(493,y+4,['GND','GND','+5 V'][i],11,G,1);txt(570,y+4,s+' button  /  NO',12,N,1)
step(440,1,'COM means common. NO closes when pressed. NC opens when pressed.','Right side uses D11 for closed and D4 for open. These inputs need firmware pull-ups. Open limits default to disabled.')
step(485,2,'Both A0 labels mean the same electrical point.','Add one 10 k ohm resistor from A0 to +5 V. Separately add one 10 k ohm resistor from D2 to GND. See Rev A page 2.')
step(530,3,'STOP is a software input. A broken STOP wire can look like an idle button.','Keep motor power disconnected pending independent cutoff design and testing. Never connect +5 V to Qwiic.',O)
from reportlab.lib.utils import simpleSplit
def lesson(i,title,sub):
 c.showPage();page(i,title,sub);rect(30,106,732,450,W)
def card(i,title,body,kind):
 x=32+368*(i%2);y=112+110*(i//2)
 rect(x,y,358,103,P,7);a=x+38;d=y+49
 if kind=='mag':
  dot(a,d,23,B);c.setFillColor(HexColor('#BE4233'));c.wedge(a-23,612-d-23,a+23,612-d+23,-90,180,stroke=0,fill=1)
  txt(a-12,d+4,'S',10,W,1,1);txt(a+12,d+4,'N',10,W,1,1)
 elif kind=='r':
  line(a-29,d,a+29,d);rect(a-20,d-8,40,16,'#E4BE87')
  for j,k in enumerate(['#784422',K,O,'#CDA140']):rect(a-13+j*8,d-8,4,16,k,0)
 elif kind=='cap':
  for dx in [-7,7]:line(a+dx,d,a+dx,d+29)
  rect(a-14,d-24,28,39,N);rect(a+4,d-22,8,35,M,1);txt(a+6,d,'-',10,N,1)
 elif kind=='switch':
  rect(a-23,d-7,46,23,K);line(a-19,d-8,a+16,d-20,D);dot(a+17,d-20,6,D)
  for b in [-15,0,15]:line(a+b,d+16,a+b,d+24,D)
 elif kind=='mux':
  rect(a-27,d-18,54,36,K);rect(a-27,d-4,6,8,W,0)
  for j in range(4):
   for h in [-17,9]:rect(a-16+j*11,d+h,8,8,W,0)
 elif kind=='motor':
  rect(a-23,d-23,46,46,K);dot(a,d,19,M);dot(a,d,8,D)
 elif kind=='screen':
  rect(a-29,d-19,58,38,K);rect(a-25,d-15,50,30,B);txt(a,d+4,'42 deg',11,W,1,1)
 elif kind=='wire':
  for j,k in enumerate([N,O,B,G]):line(a-19,d-6+4*j,a+19,d-6+4*j,k,2)
  for dx in [-23,15]:rect(a+dx,d-11,9,22,D,2)
 else:
  rect(a-26,d-20,52,40,G);rect(a-19,d-18,38,5,K);rect(a-19,d+13,38,5,K);txt(a,d+4,kind,10,W,1,1)
 txt(x+75,y+23,title,13,N,1)
 lines=simpleSplit(body,'Helvetica',11,268);assert len(lines)<=5
 for j,l in enumerate(lines):txt(x+75,y+41+13*j,l,11,N)
lesson(5,'What happens when you turn a magnet?','Follow the signal from the rotating disc to the numbers on your Mac. These are the parts used on pages 1-3.')
for i,v in enumerate([
('1    Diametric magnet','Its poles sit on opposite sides of the disc. As the disc turns, the direction of the magnetic field changes. Later, the magnet will turn with the door.','mag'),
('2    AS5600 encoder','The stationary chip reads that direction and reports a number from 0 to 4095 per turn. A quarter turn changes it by about 1024 counts, even across zero.','AS5600'),
('3    Grove adapter  #4528','The larger plug fits the sensor and the smaller one fits the hub. The cable carries power, ground, data and a timing signal. It does not change voltage.','wire'),
('4    PCA9548 multiplexer','Both sensors answer to the same address, 0x36. The Arduino selects one path at a time so only one answers. We assign port 0 to left and 1 to right.','mux'),
('5    Qwiic cable  #4210','Two small plugs link the hub to the Arduino. Qwiic names the connector system. I2C is the way the boards exchange messages over the wires.','wire'),
('6    UNO R4 WiFi','The Arduino runs your program, called a sketch. This test sketch reads each sensor, checks the magnetic field and converts counts into degrees.','R4'),
('7    USB-C data cable','This connection powers the bench setup and carries the sketch from your Mac to the Arduino. A charge-only cable can light the board without transferring data.','wire'),
('8    Serial Monitor','This window in Arduino IDE displays the results. Turn only the left magnet. L should change while R stays nearly steady. Raw zero is not yet door closed.','screen')]):card(i,*v)
lesson(6,'What happens when you press OPEN?','The planned system separates movement, position feedback and effects. Leave these parts off the first bench setup.')
for i,v in enumerate([
('Buttons and jog knobs','OPEN and CLOSE create different voltages on A0. STOP has its own input on D2. A potentiometer is a knob that changes a voltage. A1 and A2 read the jog knobs.','switch'),
('Resistors   /   ohms','A resistor limits current or sets a voltage. The 10 k and 4.7 k parts help A0 tell the buttons apart. A separate 10 k holds D2 low until STOP is pressed.','r'),
('Motor Shield V2.3','A shield is a board that plugs onto an Arduino. This one switches current through the motor coils in sequence. The R4 tells it when to take each step.','V2.3'),
('Geared stepper motors','Each step moves the motor a small amount. Gears slow the output and increase turning force. Counting requested steps alone cannot confirm the door moved.','motor'),
('Limit switches','The encoder reports angle. A switch reports one endpoint. A roller presses the switch as the door arrives. Both depend on correct mounting and controller logic.','switch'),
('Capacitors   /   microfarads','Capacitors store a little charge to smooth voltage changes. The ceramic part is 0.1 microfarad. The larger electrolytics have a negative stripe. Save them for later.','cap'),
('Waveshare and WLED','The touchscreen has its own ESP32-S3 computer to draw the doors. It can ask your existing WLED controller to change the lights while the R4 handles movement.','screen'),
('Music Maker and Vizio','A separate Mega or METRO tells the shield to play sound from microSD. The shield decodes the file. Its 3.5 mm line output feeds the soundbar AUX input.','Audio')]):card(i,*v)
c.save()
