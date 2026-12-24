from reportlab.pdfgen.canvas import Canvas
from reportlab.lib.utils import simpleSplit
c=Canvas('Durin-Bench-Guide.pdf',pagesize=(792,612))
ink='#152e43'; teal='#006e66'; rust='#a14119'
def t(x,y,s,n=11,b=False,k=ink):
 f='Helvetica'+('-Bold' if b else '')
 c.setFillColor(k);c.setFont(f,n);c.drawString(x,612-y,s)
 assert x+c.stringWidth(s,f,n)<790,s
def line(x,y,X,Y,k=teal):
 c.setStrokeColor(k);c.setLineWidth(1.4);c.line(x,612-y,X,612-Y)
def box(x,y,w,h,a,z,k=teal):
 c.setStrokeColor(k);c.setFillColor('#f2f7f8');c.roundRect(x,612-y-h,w,h,5,fill=1)
 t(x+10,y+20,a,12,True,k);t(x+10,y+38,z,10)
def page(p,s,sub):
 t(34,33,'DOORS OF DURIN     /     R4 CONTROLLER     +     BENCH REV A',10,True,teal);t(703,33,f'0{p} / 03',10,True)
 t(34,68,s,25,True);t(34,91,sub,12);line(34,106,758,106)
 line(34,569,758,569);t(34,589,'PROTOTYPE    /    No powered door trials.    |    Dashed lines indicate unresolved interfaces.    |    22 DEC 2026',10,True,rust)
def note(y,a,z,k=teal):
 t(34,y,a,12,True,k)
 for i,s in enumerate(simpleSplit(z,'Helvetica',11,719)):t(34,y+17+14*i,s)
page(1,'Start here   /   Test the encoders off the doors','Use the new UNO R4 WiFi by itself. Leave the working controller and motor shield in place.')
box(34,179,161,54,'UNO R4 WiFi','Qwiic  /  Wire1  /  3.3 V')
line(195,206,307,206);t(219,197,'#4210',10,True)
box(307,179,149,54,'PCA9548  /  #5626','IN at left    |    CH0, CH1')
for i,y in enumerate([150,262]):
 line(456,194+i*24,474,194+i*24);line(474,194+i*24,474,y);line(474,y,600,y)
 t(487,y-7,f'CH{i}   /   #4528',10,True)
 box(600,y-25,158,52,['Left','Right'][i]+'  /  AS5600','Grove   |   I2C 0x36')
note(320,'1    Prepare the bench','Keep the R4 unplugged. Leave motor power, shield, door wiring and external supplies off the bench. Label the two encoder boards L and R. Use short, uncut factory cables first.')
note(378,'2    Connect the four-wire buses','Connect the R4 Qwiic socket to a multiplexer upstream socket. Plug the left adapter into channel 0 and right into channel 1. Each cable carries power, ground, SDA and SCL. Never feed 5 V into Qwiic.')
note(436,'3    Test only with an encoder diagnostic','Power the R4 by USB-C. A diagnostic must use Wire1, check the default mux address 0x70 and select only one channel at a time (mask 0x01 or 0x02). The existing R3 motor sketch is unsuitable. Use DurinEncoders.ino at 115200 baud.')
note(494,'4    Pass criteria before cutting cables','Rotate one centered diametric magnet by hand over each sensor. Record raw angle, direction and field status. Only the corresponding channel should change. Removing a magnet must invalidate its reading. Repeat after extending the cables.',rust)
c.showPage()
page(2,'Electrical schematic   /   Controller inputs','Proposed R4 wiring from the existing R3 design. All ground labels on this sheet refer to R4 GND.')
def wire(y,a,s,k=teal):
 t(35,y+4,a,11,True);line(116,y,145,y,k);t(154,y+4,s,11)
t(34,131,'A0    /    OPEN AND CLOSE',12,True,teal)
for y,r,l in [(158,'10 k ohm','+5 V'),(190,'10 k ohm','OPEN    /    NO'),(222,'4.7 k ohm','CLOSE  /    NO'),(284,'10 k ohm','GND'),(316,'','STOP    /    NO')]:
 line(111,y,168,y)
 if r:
  c.rect(168,612-y-9,77,18);t(178,y+4,r,10);line(245,y,280,y)
 else:line(168,y,280,y)
 if 'NO' in l:
  line(280,y,304,y-10);line(309,y,337,y);t(349,y+4,'+5 V' if y==316 else 'GND',10,True);t(246,y-13,l,9,True)
 else:t(290,y+4,l,10,True)
for a,b,p in [(158,222,'A0'),(284,316,'D2')]:
 line(111,a,111,b);line(72,(a+b)/2,111,(a+b)/2);t(35,(a+b)/2+4,p,12,True)
t(34,261,'D2    /    SOFTWARE STOP',12,True,teal)
for y,s in [(147,'Expected A0 at 5 V'),(166,'Idle 5.0 V   /   OPEN 2.5 V   /   CLOSE 1.6 V'),(185,'Both pressed ~1.2 V. Reject this combination.'),(204,'Measure all four before choosing thresholds.'),(263,'D2 is LOW at rest and HIGH when pressed.'),(282,'A broken wire can look like idle. An independent'),(301,'motor cutoff is still required before door trials.')]:t(443,y,s,11,y in [147,263])
line(34,344,758,344)
t(34,367,'LIMIT INPUTS    /    INTERNAL PULL-UPS',12,True,teal)
for i,s in enumerate(['Left closed     NO to GND     LOW at limit','Right closed   NO to GND     LOW at limit','Left open        NC to GND     HIGH at limit','Right open      NC to GND     HIGH at limit']):wire(393+i*27,['D12','D11','D3','D4'][i],s)
t(443,367,'JOG INPUTS    /    10 k ohm LINEAR',12,True,teal)
for i,s in enumerate(['A1    Left potentiometer wiper','A2    Right potentiometer wiper','Outer lugs on each pot go to +5 V and GND.','D8 / D9 optional LEDs. Leave off for first tests.']):t(443,397+i*27,s)
note(506,'Verify with no motors attached','NO means normally open. NC means normally closed. Check COM and contact labels with a meter. Open limits are disabled in baseline firmware. An open NC cable must inhibit unsafe motion. A broken NO closed-limit lead can hide arrival.',rust)
c.showPage()
page(3,'Integration plan   /   Keep motion isolated','Future wiring only. Verify supplies, motor ratings, jumper positions and clearance before joining subsystems.')
for i,(a,z,b,v) in enumerate([('R4   /   A4 SDA, A5 SCL','Primary Wire bus','Motor Shield V2.3','Left M3 + M4     |     Right M1 + M2'),('R4   /   Serial1','Proposed status output','Waveshare 25948','RS485 A/B    |    ESP32-S3 touch'),('R4   /   Motion state','Audio transport undecided','Mega or METRO 328','Music Maker #1788   /   microSD')]):
 y=122+68*i;box(34,y,202,51,a,z);box(499,y,259,51,b,v)
 if i:c.setDash(5,4)
 line(236,y+31,499,y+31);c.setDash();t(249,y+21,['I2C via shield headers','R4-side RS485 transceiver needed','Choose link after serial pin review'][i],10,True)
note(342,'Console and sound','Test the screen independently by USB. Keep WLED on Wi-Fi. Plan a return path for touch settings. Check the older sound shield SPI jumpers. Connect its 3.5 mm line output to Vizio AUX. Leave amplified terminals unused.')
note(398,'Mechanical checks   /   record separately for each door','Model bore 8 mm, plate 3.175 mm. Measure actual bore, free depth, screw sweep and overhead space. Confirm magnet size and field before printing. Support the stationary sensor independently of the rotating carrier.')
note(456,'Power review   /   hold before motor tests','Record supply labels, DC toggle rating, rear switch coverage and USB backfeed paths. Check motor voltage and coil current, shield VIN jumper, fuse sizing and independent cutoff. Keep mains wiring unchanged.',rust)
note(514,'Commission only after the R4 port and fault tests','Verify STOP, no automatic restart, timeout, missing feedback, endpoint disagreement and reversal delay on an unloaded rig. Follow the repository commissioning plan before connecting doors. Never infer travel from timing alone.',rust)
c.save()
