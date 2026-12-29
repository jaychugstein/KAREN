# turns the public IEEE maker list into a small table: who made a gadget, what it most likely is, and how much Karen thinks it cost
# oui.json is index.json from the oui-data package on npm
import json,re
d=json.load(open('oui.json'))
# id, name on screen, what it is, money, router class (0 none 1 from the internet company 2 cheap 3 decent 4 posh), pattern
M=[
('NONE','','UNKNOWN',0,0,None),
('SAMSUNG','Samsung','TV',2,0,r'^samsung electronics|^samsung electro'),('LG','LG','TV',2,0,r'^lg elec|^lg innotek(?!.*mobile)'),
('ROKU','Roku','TV',1,0,r'^roku'),('VIZIO','Vizio','TV',2,0,r'^vizio'),('TCL','TCL','TV',1,0,r'^tcl king|^shenzhen tcl|^tcl moka|^tcl techno'),('HISENSE','Hisense','TV',1,0,r'hisense'),('SKYWORTH','Skyworth','TV',1,0,r'skyworth'),
('SONYTV','Sony','TV',3,0,r'^sony (visual|home|video)'),('SONY','PlayStation','CONSOLE',3,0,r'^sony interactive|^sony computer'),('NINTENDO','Nintendo','CONSOLE',2,0,r'^nintendo'),('MICROSOFT','Xbox','CONSOLE',3,0,r'^microsoft( corp|$)'),('VALVE','Steam','CONSOLE',3,0,r'^valve corp'),
('AMAZON','Amazon','AMAZON',1,0,r'^amazon'),('GOOGLE','Google','GOOGLE',2,4,r'^google|^nest labs'),('SONOS','Sonos','SPEAKER',4,0,r'^sonos'),('BOSE','Bose','SPEAKER',4,0,r'^bose|transom post'),('DENON','Denon','SPEAKER',4,0,r'denon|^yamaha corp|harman'),
('RING','Ring','CAMERA',2,0,r'^ring llc'),('BLINK','Blink','CAMERA',1,0,r'^blink by'),('WYZE','Wyze','CAMERA',1,0,r'^wyze'),('ARLO','Arlo','CAMERA',3,0,r'^arlo'),('CCTV','security','CAMERA',3,0,r'hikvision|dahua|reolink'),
('TUYA','no-name','SMART',1,0,r'^tuya|^espressif'),('SHELLY','Shelly','SMART',2,0,r'shelly|sonoff|itead'),('LUTRON','Lutron','LIGHT',4,0,r'^lutron'),('PHILIPS','Philips Hue','LIGHT',4,0,r'^philips lighting|^signify'),('NANO','Nanoleaf','LIGHT',4,0,r'nanoleaf|^lifi labs|lifx'),('WIZ','WiZ','LIGHT',1,0,r'^wiz '),('IKEA','IKEA','LIGHT',1,0,r'^ikea'),
('HP','HP','PRINTER',1,0,r'^hp inc|^hewlett packard$'),('CANON','Canon','PRINTER',1,0,r'^canon inc'),('EPSON','Epson','PRINTER',1,0,r'epson'),('BROTHER','Brother','PRINTER',1,0,r'^brother ind'),
('TESLA','Tesla','CAR',12,0,r'^tesla(,| )inc'),('APPLE','Apple','APPLE',3,4,r'^apple, inc'),
('INTEL','laptop','LAPTOP',2,0,r'^intel corp'),('DELL','Dell','LAPTOP',2,0,r'^dell inc'),('LENOVO','Lenovo','LAPTOP',2,0,r'^lenovo$|^lcfc'),('AZURE','laptop','LAPTOP',2,0,r'azurewave|^liteon|^hon hai'),
('IROBOT','Roomba','VACUUM',4,0,r'^irobot'),('ROBO','Roborock','VACUUM',5,0,r'roborock|^dreame|ecovacs'),('DYSON','Dyson','DYSON',6,0,r'^dyson'),('PELOTON','Peloton','BIKE',8,0,r'^peloton inter'),('WAHOO','Wahoo','BIKE',5,0,r'^wahoo fit'),
('FRIDGE','smart','APPLIANCE',5,0,r'^whirlpool|^miele|^bsh |^qingdao haier|midea|electrolux'),('BED','smart','BED',9,0,r'^sleep number|^eight( sleep)?$|tempur'),('KOHLER','Kohler','TOILET',9,0,r'^kohler|^toto'),
('ECOBEE','ecobee','THERMO',3,0,r'^ecobee|honeywell home|resideo'),('GARAGE','garage','GARAGE',2,0,r'^the chamberlain|^chamberlain'),('BBQ','smart','BBQ',5,0,r'^weber-ste|traeger'),('PET','pet','PET',3,0,r'purina petcare|petlibro|^petkit'),('WITHINGS','Withings','WATCH',3,0,r'^withings'),('GARMIN','Garmin','WATCH',3,0,r'^garmin'),('FITBIT','Fitbit','WATCH',1,0,r'^fitbit'),
('META','Meta','VR',5,0,r'^meta platforms|^oculus'),('MOTO','Motorola','PHONE',1,0,r'^motorola mobility'),('XIAOMI','Xiaomi','PHONE',1,0,r'^xiaomi|^beijing xiaomi|^huawei device|^oneplus'),
('ENPHASE','Enphase','SOLAR',12,0,r'^enphase|^solaredge|^sma solar|^fronius'),('BALBOA','Balboa','POOL',12,0,r'^balboa'),('P3D','3D','MAKER3D',4,0,r'^prusa|^formlabs|^makerbot|^ultimaker'),('NASBOX','Synology','NAS',5,0,r'^synology|^qnap'),('RPI','Raspberry','PI',1,0,r'^raspberry pi'),('CONTROL','Control4','CONTROL',15,0,r'^control4|^crestron|^savant'),('ALARM','alarm','ALARM',4,0,r'^alarm\.com|^vivint|^adt tech|^simplisafe'),('ANKER','Eufy','CAMERA',3,0,r'^fantasia trading'),('SWITCHB','SwitchBot','SMART',2,0,r'^woan'),('RAIN','Rain Bird','SPRINKLER',3,0,r'^rain bird|^orbit irr'),('CARRIER','Carrier','AIRCON',6,0,r'^carrier corp|^mitsubishi electric corp|^lennox|^daikin|^trane'),('SUBZERO','Sub-Zero','FANCYKITCHEN',14,0,r'^sub-zero'),('DESK','office','DESKPHONE',2,0,r'^yealink|^polycom|^avaya|^mitel corp'),('ROW','Concept2','ROWER',6,0,r'^concept2|^tonal$'),('SHIELD','NVIDIA','TV',3,0,r'^nvidia'),('BANG','Bang & Olufsen','SPEAKER',12,0,r'^bang & olufsen'),('SKULL','Skullcandy','SPEAKER',1,0,r'^skullcandy'),('CARS','car','CAR',6,0,r'^ford motor|^bmw ag|^polestar|^lucid motors|^general motors|^rivian'),
# routers
('FORTI','office','ROUTER',4,4,r'^fortinet|^sonicwall|^watchguard|^juniper|^palo alto'),('MIKRO','MikroTik','ROUTER',3,4,r'^routerboard|^mikrotik'),('RUCKUS','Ruckus','ROUTER',6,4,r'^ruckus'),('PEP','Peplink','ROUTER',6,4,r'^peplink'),
('BELL','Bell','ROUTER',0,1,r'^sagemcom'),('HITRON','Hitron','ROUTER',0,1,r'^hitron'),('ISPBOX','rental','ROUTER',0,1,r'^arris|^commscope|^technicolor|^vantiva|^arcadyan|^sercomm|^askey|^actiontec|^calix|^compal broad|fiberhome|^kaon|mitrastar|^nokia shanghai|^dasan|^humax|^cisco spvtg|^zte|^adtran|^smartrg'),
('TPLINK','TP-Link','ROUTER',1,2,r'^tp-?link'),('DLINK','D-Link','ROUTER',0,2,r'^d-link'),('TENDA','Tenda','ROUTER',0,2,r'tenda|mercusys|totolink'),('BELKIN','Belkin','ROUTER',0,2,r'^belkin'),
('NETGEAR','Netgear','ROUTER',2,3,r'^netgear'),('ASUS','Asus','ROUTER',3,3,r'^asustek'),('LINKSYS','Linksys','ROUTER',2,3,r'linksys'),('HUAWEI','Huawei','ROUTER',1,3,r'^huawei tech'),
('EERO','eero','ROUTER',4,4,r'^eero'),('UBNT','Ubiquiti','ROUTER',6,4,r'^ubiquiti'),('CISCO','office','ROUTER',4,4,r'^cisco (systems|meraki)|^aruba'),('STARLINK','Starlink','ROUTER',4,1,r'^space exp|^starlink|spacex'),
('SKYUK','Sky','ROUTER',0,1,r'^sky uk|^bskyb|^british sky'),('TELSTRA','Telstra','ROUTER',0,1,r'^telstra'),('PLUME','Plume','ROUTER',4,4,r'^plume design'),('GOVEE','Govee','LIGHT',1,0,r'intellirocks'),
# TVs that only ever show up by name, never by maker code
('PHILTV','Philips','TV',2,0,None),('INSIGNIA','Insignia','TV',1,0,None),('TOSHIBA','Toshiba','TV',1,0,None),
]
rows=[]
for k,v in d.items():
    if len(k)!=6: continue
    n=v.split('\n')[0].lower()
    if 'mobile comm' in n and n.startswith('lg'): continue
    for i,m in enumerate(M):
        if m[5] and re.search(m[5],n): rows.append((int(k,16),i)); break
rows.sort()
kinds=['UNKNOWN','PHONE','TV','APPLE','LAPTOP','CONSOLE','AMAZON','GOOGLE','SPEAKER','CAMERA','SMART','LIGHT','PRINTER','CAR','VACUUM','DYSON','BIKE','APPLIANCE','BED','TOILET','THERMO','GARAGE','BBQ','PET','WATCH','VR','ROUTER','SOLAR','POOL','MAKER3D','NAS','PI','CONTROL','ALARM','SPRINKLER','AIRCON','FANCYKITCHEN','DESKPHONE','ROWER']
o='// made by tools/makers.py from the public IEEE list of makers\n#pragma once\n#include <stdint.h>\n'
o+='enum{%s,KINDS};\n'%','.join('G_'+k for k in kinds)+'enum{%s,MAKERS};\n'%','.join('M_'+m[0] for m in M)
o+='typedef struct{const char *name;uint8_t kind,money,router;}maker_t;\nstatic const maker_t MAKER[MAKERS]={%s};\n'%','.join('{"%s",G_%s,%d,%d}'%(m[1],m[2],m[3],m[4]) for m in M)
o+='#define OUIS %d\nstatic const uint32_t OUI[OUIS]={%s};\n'%(len(rows),','.join(hex(a<<8|b) for a,b in rows))
open('main/makers.h','w').write(o); print(len(rows))
