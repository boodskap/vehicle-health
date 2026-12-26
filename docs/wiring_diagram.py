"""Draws the wiring diagram as one page. Run it, then print w.html to PDF and PNG with a browser."""
S=[]
def a(x):S.append(x)
RD,BK,GN,BL,TX,MU,OR='#cc2a30','#1d1d1d','#2f8f3a','#2356a8','#16212e','#46546a','#d97b10'
def line(c,*p):a(f'<polyline points="{" ".join(f"{x},{y}" for x,y in p)}" fill="none" stroke="{c}" stroke-width="7.5" stroke-linejoin="round"/>')
def box(x,y,X,Y,f,s,r=16,e=''):a(f'<rect x="{x}" y="{y}" width="{X-x}" height="{Y-y}" rx="{r}" fill="{f}" stroke="{s}" stroke-width="3.5" {e}/>')
def t(x,y,s,sz=28,w=500,c=TX,an='start'):a(f'<text x="{x}" y="{y}" font-size="{sz}" font-weight="{w}" fill="{c}" text-anchor="{an}">{s}</text>')
def pin(x,y):a(f'<rect x="{x-13}" y="{y-13}" width="26" height="26" fill="#c9a227" stroke="#7a5f10" stroke-width="2"/>')
def many(x,y,l,sz=28,c=MU,an='start',d=38):
    for i,s in enumerate(l):t(x,y+i*d,s,sz,500,c,an)
def notes(x,y,items,d=39,sz=28):
    for it in items:
        t(x,y,'•',sz)
        for s in it:t(x+24,y,s,sz);y+=d
        y+=6
t(57,88,'Vehicle health reader wiring',64,800);t(57,140,'Follow the names printed on each board, not the positions drawn here.',30,500,MU)
# the car's side
box(57,200,560,470,'#eef1f6','#46608a');t(308,254,'12 V SOCKET IN THE CAR',30,700,an='middle')
many(308,302,['with a bought USB charger.','A socket that switches off','with the key is best.','Never wire to the car yourself.'],28,TX,'middle')
box(57,560,560,850,'#eef1f6','#46608a');t(308,614,'DIAGNOSTIC (OBD) PORT',30,700,an='middle')
many(308,662,['with a bought Bluetooth','adapter pushed into it,','clear of the pedals.','One that sleeps by itself.'],28,TX,'middle')
line(OR,(560,335),(960,335),(960,520))
t(590,300,'USB cable, only for power',28,700);t(590,380,'5 V',28,700,OR)
a(f'<path d="M575,705 H790" stroke="{BL}" stroke-width="7" stroke-dasharray="4 20" stroke-linecap="round"/>')
t(582,668,'Bluetooth',28,700,BL);many(582,752,['No wire','goes here'],27)
# xiao
box(810,530,1120,1120,'#e1eae2','#2f5c46');box(905,508,1015,546,'#a7adb8','#6c7480',8);t(1036,510,'USB-C',27,700)
t(965,602,'Seeed XIAO',31,700,an='middle');t(965,641,'nRF52840',31,700,an='middle')
box(848,672,1082,880,'none','#2f5c46',10,'stroke-dasharray="14 9"')
t(965,716,'Wio-SX1262',30,700,an='middle');many(965,756,['LoRa radio,','plugs on.','Antenna first'],28,MU,'middle')
t(965,1000,'BAT pads,',28,600,an='middle');t(965,1036,'underside',28,500,MU,'middle')
pin(1120,930);t(1092,941,'D0',32,700,an='end');pin(890,1120);t(890,1092,'+',36,800,RD,'middle');pin(1040,1120);t(1040,1092,'−',36,800,TX,'middle')
# capacitor
line(RD,(890,1120),(890,1400));line(BK,(1040,1120),(1040,1400))
box(760,1400,1170,1640,'#2f5f9e','#1d3f70');t(965,1462,'SUPERCAPACITOR',34,700,'#fff','middle')
for i,s in enumerate(['1.5 F, 5.4 V','Follow its minus mark.','Not a lithium battery']):t(965,1512+i*42,s,29,500,'#fff','middle')
t(850,1385,'+',36,800,RD,'middle');t(1080,1385,'−',36,800,TX,'middle')
many(1070,1240,['Two short, thick wires.','Check + and − with a meter.'],28)
# button
line(GN,(1120,930),(1300,930));box(1300,860,1560,1000,'#f4f4f4','#555');t(1430,915,'BUTTON',30,700,an='middle');t(1430,955,'6 x 6 mm',28,500,MU,'middle')
line(BK,(1430,1000),(1430,1170));
for i,w in enumerate((44,28,12)):a(f'<path d="M{1430-w},{1170+i*14} H{1430+w}" stroke="{BK}" stroke-width="6"/>')
t(1490,1180,'GND',30,700)
many(1150,720,['The button is only on the circuit','board. A unit wired by hand uses','the button on the radio board.'],28)
t(1150,834,'Hold it for 3 seconds: forget',27,700,GN)
# boxes
box(57,940,690,1330,'#fff4dc','#d3a63a');t(86,994,'Before power',32,700)
notes(86,1042,[['Fit the LoRa antenna.'],['Solder the capacitor wires before','the radio covers the pads.'],['Leave D1 to D5 and D8 to D10','free: the radio uses them.'],['D6 and D7 are free.']])
box(57,1370,690,1840,'#fdecec',RD);t(86,1424,'In the car',34,800,'#a01218')
notes(86,1474,[['Never connect a lithium cell here:','a parked car gets too hot for one.'],['Keep the reader, its cable and the','adapter away from pedals, airbags','and the steering.'],['Not on top of the dashboard.'],['Unplug an adapter that does not','sleep, or it drains the battery.']])
box(760,1700,1560,1840,'#f8f9fe','#bcc4d6')
for i,(c,s) in enumerate(((RD,'Capacitor +'),(BK,'GND (minus)'),(GN,'Button, D0'),(OR,'5 V from USB'))):
    x=790+(i%2)*390;y=1745+(i//2)*55;a(f'<path d="M{x},{y} h64" stroke="{c}" stroke-width="8"/>');t(x+84,y+10,s,29)
t(57,1910,'Have someone qualified check the wiring before use.',28,500,MU)
W,H=1621,1950
svg=f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" width="{W}" height="{H}" font-family="Inter,Arial,sans-serif"><rect width="{W}" height="{H}" fill="#fff"/>{"".join(S)}</svg>'
open('w.html','w').write(f'<meta charset=utf-8><style>@page{{size:{W}px {H}px;margin:0}}body{{margin:0}}svg{{display:block}}</style>'+svg)
