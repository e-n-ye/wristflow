"""Prepare a schematic-only EasyEDA Pro import from the audited V1.2 source."""
import argparse
import csv
from hashlib import sha256
import json
from pathlib import Path
from uuid import NAMESPACE_URL, uuid5
from zipfile import ZIP_DEFLATED, ZipFile

from epro import Archive, Sheet, encode

TITLE = 'WristFlow-B-R2-原理图起点'
SOURCE_SHA = '61065a6b55fedf6b9a67f69013560476748bb5ac7dd4841563924a358f760a96'
OLD_NETS = {
    'PA_01_LCD_BL_PWM': '', 'PA_09_TP_RSTN': 'TP_RST',
    'PA_10_I2C0_SCL': 'CHG_SCL', 'PA_11_I2C0_SDA': 'CHG_SDA',
    'PA_18_UART_RXD': 'UART1_RX', 'PA_19_UART_TXD': 'UART1_TX',
    'PA_20_VIB_PWM': 'MOTOR_PWM', 'PA_24_SPI1_DO': 'CROWN_A',
    'PA_25_SPI1_DI': 'CROWN_B', 'PA_26': 'EN_3V3', 'PA_27_SD_DET': 'PPG_INT',
    'PA_28_SPI1_CLK': 'PPG_SCL', 'PA_29_SPI1_CS': 'PPG_SDA',
    'PA_30': 'EN_SENSOR', 'PA_31': 'IMU_INT1', 'PA_32': 'IMU_INT2',
    'PA_33_TP_SDA': 'TP_SDA', 'PA_34_PWRKEY': 'PWRKEY', 'PA_37_TP_SCL': 'TP_SCL',
    'PA_38': 'EN_VSYS1', 'PA_39_I2C1_SDA': 'SENS_SDA', 'PA_40_I2C1_SCL': 'SENS_SCL',
    'PA_41_TP_INT': 'TP_INT', 'PA_42': 'PA_EN', 'PA_43': 'CHG_INT',
    'PA_44_VBUSDET': 'VBUS_DET', 'ADCIN': 'MIC_ADC_IN', 'VDD33_VOUT': 'VDD33_VOUT2',
    'CH_RTS#': 'RESCUE_RTS_N', 'UART_RXD': 'RESCUE_RX', 'UART_TXD': 'RESCUE_TX',
    'USB_VBUS_5V': 'DOCK_PROTECTED', 'VBUS_5V': 'VBUS_OVP',
    'VSYS_S': 'VSYS', 'VBAT_S': 'VBAT', 'VSYS_1': 'SCREEN_VBAT_SW',
    'VCC_3V3_S': 'SCREEN_3V3_SW', 'VCC_3V3': 'LCD_3V3',
}
OLD_NETS.update({f'PA_{num:02}_LCD_QSPI_{name}': f'QSPI_{name}' for num, name in
                 [(0, 'RSTB'), (2, 'TE'), (3, 'CS'), (4, 'CLK'), (5, 'D0'),
                  (6, 'D1'), (7, 'D2'), (8, 'D3')]})
REAR_NETS = ['SPK_OUTP', 'SPK_OUTN', 'PPG_GND', 'PPG_VLED', 'PPG_1V8',
             'SENS_SCL', 'SENS_SDA', 'PPG_INT', 'DOCK_RTN', 'DOCK_5V_IN']
CROWN_NETS = ['CROWN_A', 'GND', 'CROWN_B', 'CROWN_KEY_N']


def stable_id(key):
    return uuid5(NAMESPACE_URL, 'wristflow/b-r2/schematic/' + key).hex


class Drawing(Sheet):
    def __init__(self, archive, rows):
        super().__init__(archive, [r.copy() for r in rows])
        self.last_id = self.rows[1][1]['maxId']

    def add(self, kind, *fields):
        self.last_id += 1
        row = [kind, f'e{self.last_id}', *fields]
        self.rows.append(row)
        return row[1]

    def remove(self, ids):
        ids = set(ids)
        self.rows[:] = [r for r in self.rows if not (isinstance(r[1], str) and r[1] in ids)
                        and not (r[0] == 'ATTR' and r[2] in ids)]

    def refs(self):
        return {r[4]: cid for cid, props in self.attrs.items()
                if (r := props.get('Designator')) and cid in self.components}

    def remove_parts(self, refs, keep_wires=()):
        dead = {self.refs()[name] for name in refs.split()}
        pins = list(self.pins())
        touched = {wire[1]: wire for cid, _, _, _, point in pins if cid in dead
                   for wire in self.wire_at(point)}
        keep_wires = set(keep_wires)
        terminals = {point for cid, _, _, _, point in pins if cid not in dead}
        attrs = self.attrs
        for wid, wire in touched.items():
            if wid in keep_wires:
                continue
            points = {tuple(seg[i:i+2]) for seg in wire[2] for i in (0, 2)}
            if points & terminals:
                continue
            dead.add(wid)
            dead.update(c for c, r in self.components.items() if c != 'e1'
                        and 'Designator' not in attrs[c] and tuple(r[3:5]) in points)
        for cid, r in self.components.items():
            if cid != 'e1' and 'Designator' not in attrs[cid] and tuple(r[3:5]) in {
                point for c, _, _, _, point in pins if c in dead}:
                if not any(w[1] not in dead for w in self.wire_at(tuple(r[3:5]))):
                    dead.add(cid)
        self.remove(dead)

    def net(self, wid, name):
        props = self.attrs[wid]
        old = props['NET'][4]
        props['NET'][4] = name
        pts = {tuple(seg[i:i+2]) for r in self.rows if r[0] == 'WIRE' and r[1] == wid
               for seg in r[2] for i in (0, 2)}
        for cid, r in self.components.items():
            p = self.attrs[cid] if tuple(r[3:5]) in pts else {}
            if 'Designator' not in p:
                for key in ('Name', 'Global Net Name'):
                    if key in p and p[key][4] == old:
                        p[key][4] = name

    def segments(self, wid, remove):
        wire = next(r for r in self.rows if r[0] == 'WIRE' and r[1] == wid)
        wire[2] = [s for s in wire[2] if tuple(s) not in remove]
        assert wire[2], wid

    def flag(self, point, name, left=True):
        x, y = point
        cid = self.add('COMPONENT', '', x, y, 0, int(left), {}, 0)
        self.attr(cid, 'Symbol', 'b1390b85bab943edb49d3205146c7dad')
        xy = (round(x-43-len(name)*6), y) if left else (None, None)
        self.attr(cid, 'Name', name, xy, style='stBR2Port')
        self.rows[-1][5:7] = [None, None]
        self.attr(cid, 'Device', '3936af9ba7114e3992565aa158cb1476')

    def attr(self, cid, key, value, xy=(None, None), visible=0, style='stBR2Attr'):
        return self.add('ATTR', cid, key, value, 0, visible, *xy, 0, style, 0)

    def wire(self, segments, name, show=False):
        wid = self.add('WIRE', segments, 'stBR2Wire', 0)
        x, y, xx, yy = segments[0]
        self.attr(wid, 'NET', name, ((x+xx)/2, (y+yy)/2), int(show))
        return wid

    def wire_to(self, point, name, dx):
        x, y = point
        end = (x+dx, y)
        self.wire([[x,y,*end]], name)
        self.flag(end, name, dx < 0)

    def label_pin(self, ref, pin, name, dx=-25):
        point, = [pt for _, r, n, _, pt in self.pins() if r == ref and str(pin) == n]
        assert not list(self.wire_at(point)), (ref, pin, point)
        self.wire_to(point, name, dx)

    def label_wire(self, wid, point, name, dx):
        self.net(wid, name)
        x, y = point
        end = (x+dx,y)
        next(r for r in self.rows if r[0] == 'WIRE' and r[1] == wid)[2].append([x,y,*end])
        self.flag(end, name, dx < 0)

    def note(self, x, y, msg):
        for i, line in enumerate(msg.splitlines()):
            self.add('TEXT', x, y - i*17, 0, line, 'stBR2Pink', 0)

    def box(self, x, y, width, *lines):
        self.add('RECT', x, y, x+width, y-53-17*len(lines), 12, 12, 0, 'stBR2Box', 0)
        self.add('TEXT', x+15, y-32, 0, 'B-R2 修改说明', 'stBR2Subtitle', 0)
        self.note(x+15, y-48, '\n'.join(lines))

    def title(self, x, y, name):
        self.add('TEXT', x, y, 0, name, 'stBR2Title', 0)

    def finalize(self):
        styles = [
            ['FONTSTYLE','stBR2Title',None,'#9933CC',None,30,None,1,None,None,None,None],
            ['FONTSTYLE','stBR2Subtitle',None,'#9933CC',None,17,None,1,None,None,None,None],
            ['FONTSTYLE','stBR2Pink',None,'#FF00FF',None,12,None,None,None,None,None,None],
            ['FONTSTYLE','stBR2Attr',None,None,None,10,None,None,None,None,None,None],
            ['FONTSTYLE','stBR2Port',None,None,None,10,None,None,None,None,1,0],
            ['LINESTYLE','stBR2Wire',None,None,None,None],
            ['LINESTYLE','stBR2Box',None,'#9900FF',None,None],
        ]
        self.rows[1] = ['HEAD', {**self.rows[1][1], 'maxId': self.last_id}]
        self.rows[2:2] = styles
        return encode(self.rows)


def part(drawing, src, old, new, x, y, *, compact=False, name=None):
    cid = src.refs()[old]
    r = src.components[cid]
    px, py = r[3:5]
    new_id = drawing.add('COMPONENT', r[2], x, y, r[5], r[6], {}, 0)
    props = src.attrs[cid]
    if src.archive is not drawing.archive:
        device = props['Device'][4]
        data = src.archive.project['devices'][device]
        dest = drawing.archive
        dest.project['devices'][device] = data
        for key, ext in [('Symbol', 'esym'), ('Footprint', 'efoo')]:
            value = data['attributes'].get(key)
            if not value:
                continue
            dest.project[key.lower()+'s'][value] = src.archive.project[key.lower()+'s'][value]
            path = f'{key.upper()}/{value}.{ext}'
            dest.files[path] = src.archive.files[path]
    for key, row in props.items():
        if key in {'Unique ID', 'Reuse Block', 'Group ID', 'Channel ID', 'Relevance'}:
            continue
        value = new if key == 'Designator' else name if key == 'Name' and name else row[4]
        xy = ((row[7]+x-px, row[8]+y-py) if row[7] is not None and row[8] is not None
              else (None, None))
        visible = row[6]
        if compact and key == 'Designator':
            top = {'J2':63, 'JF1':63, 'U301':85, 'ENC1':43}.get(old, 24)
            xy = (x-24,y+top)
        if compact and key == 'Name':
            visible = 0
        drawing.attr(new_id, key, value, xy, visible)
    return new_id


def blank(frame):
    return Drawing(frame.archive, [r for r in frame.rows if r[0] in ('DOCTYPE','HEAD','FONTSTYLE','LINESTYLE')
                                   or (r[0] == 'COMPONENT' and r[1] == 'e1')
                                   or (r[0] == 'ATTR' and r[2] == 'e1')])


def rename(d, names):
    for r in d.rows:
        if r[0] == 'ATTR' and r[3] in {'NET','Name','Global Net Name'} and r[4] in names:
            r[4] = names[r[4]]


def copy_bank(d, lcd):
    dx, dy = 120, 25
    part(d, lcd, 'CN1', 'J201', 760+dx, 525+dy)
    rows = [('R1','LCD_3V3','LCD_ID'), ('R2','LCD_3V3','AVDD_EN'),
            ('R3',None,None), ('R4','VBAT_R49','VBAT_STRAP'),
            ('R5','LCD_3V3','LCD_VBAT'), ('R6','VBAT_STRAP','LCD_VBAT')]
    for i, (old, n1, n2) in enumerate(rows, 1):
        new = f'R20{i}'
        cid = part(d, lcd, old, new, 880, 410-40*i)
        for key in ('Designator','Name'):
            d.attrs[cid][key][8] += 6
        if n1:
            d.label_pin(new, 1, n1, -25)
            d.label_pin(new, 2, n2, 25)
    wires = {'e1794':'GND', 'e5809':'GND', 'e5885':'LCD_3V3',
             'e1756':'QSPI_CLK_R', 'e1750':'QSPI_D0_R', 'e1744':'QSPI_D1_R',
             'e1739':'QSPI_D2_R', 'e1734':'QSPI_D3_R', 'e5694':'QSPI_RSTB',
             'e5695':'QSPI_CS', 'e5696':'QSPI_TE', 'e5889':'TP_RST',
             'e5888':'TP_INT', 'e5887':'TP_SCL', 'e5886':'TP_SDA'}
    attrs = lcd.attrs
    for row in lcd.rows:
        if row[0] != 'WIRE' or row[1] not in wires:
            continue
        label = wires[row[1]]
        d.wire([[a+dx,b+dy,c+dx,e+dy] for a,b,c,e in row[2]], label)
        pts = {tuple(seg[i:i+2]) for seg in row[2] for i in (0,2)}
        for cid, obj in lcd.components.items():
            x,y = obj[3:5]
            props = attrs[cid]
            if (x,y) not in pts or 'Designator' in props:
                continue
            if row[1] in {'e1756','e1750','e1744','e1739','e1734'}:
                d.flag((x+dx,y+dy), label, True)
                continue
            new = d.add('COMPONENT','',x+dx,y+dy,obj[5],obj[6],{},0)
            for key in ('Symbol','Name','Global Net Name','Device'):
                if key in props:
                    d.attr(new,key,label if key in ('Name','Global Net Name') else props[key][4])
                    d.rows[-1][5:7] = props[key][5:7]
    for pin, label in [(1,'AVDD_EN'),(4,'LCD_VBAT'),(5,'LCD_VBAT'),(6,'LCD_ID')]:
        d.label_pin('J201',pin,label,-65)


def move_left(d, distance):
    for r in d.rows:
        if r[0] == 'COMPONENT' and r[1] != 'e1':
            r[3] -= distance
        elif r[0] == 'ATTR' and r[2] != 'e1' and isinstance(r[7], (int,float)):
            r[7] -= distance
        elif r[0] == 'WIRE':
            r[2] = [[x-distance,y,xx-distance,yy] for x,y,xx,yy in r[2]]
        elif r[0] == 'RECT':
            r[2] -= distance
            r[4] -= distance
        elif r[0] == 'POLY':
            r[2] = [p-distance if i%2==0 else p for i,p in enumerate(r[2])]
        elif r[0] == 'TEXT':
            r[2] -= distance


def original_groups(z):
    return {page['id']: Drawing(z,s.rows) for _,page,_,s in z.sheets()}


def references(root):
    names = ['WristFlow-B-R2','WristFlow-B-Crown','WristFlow-B-Crown-Contacts','WristFlow-B-Rear-FPC']
    return [[Drawing(z,s.rows) for _,_,_,s in z.sheets()]
            for z in (Archive(root / (n+'.epro')) for n in names)]


def build(source, refs, output, csv_output):
    assert sha256(source.read_bytes()).hexdigest() == SOURCE_SHA, '官方归档 SHA-256 不符'
    z = Archive(source)
    pages = original_groups(z)
    originals = {i:set(d.refs()) for i,d in pages.items()}
    main, crown_src, contacts_src, rear_src = references(refs)
    edits = {}

    def change(page, refs, status, reason):
        edits.update({(page, ref):(status, ref if status != '删除' else '', reason)
                      for ref in refs.split()})

    cover = pages[34] = blank(pages[31])
    cover.title(155,650,'WristFlow B-R2')
    cover.title(155,580,'四板原理图起点')
    cover.note(155,525,'改自立创·黄山派 V1.2（GPL 3.0），原理图起点，工程师补齐并定稿。\n'
               '主板 · 表冠立板 · 水平触点板 · 后盖柔板\n'
               '引脚分配暂定，工程师可改。供电、倒灌和验收依据见交接资料 power.md。')
    cover.box(140,400,850,'沿用模组、屏触、充电、音频、电机及三种板载传感器。',
              '去掉开发板 USB、TF、KEY2、RGB 及扩展排针，新增表冠、后盖柔板和磁吸座接口。',
              '三路受控电源独立。各页粉色说明列出工程师需补齐的电路。')

    d = pages[2]
    d.remove_parts('R55 R56')
    d.remove(['e91643','e98864','e98907'])
    # Remove the PA01 output port and leave the three spare pins unwired.
    d.remove([cid for cid,r in d.components.items() if d.attrs[cid].get('Name',[0]*5)[4]=='PA_01_LCD_BL_PWM'])
    d.net('e93902','MOD_VSYS')
    d.attrs['e93902']['NET'][6]=0
    d.segments('e93902',{(850,390,810,390)})
    next(r for r in d.rows if r[0]=='WIRE' and r[1]=='e93902')[2].extend(
        [[850,390,825,390],[825,390,810,390],[825,390,825,475],[825,475,870,475]])
    d.flag((870,475),'MOD_VSYS',False)
    d.note(105,960,'暂定，工程师可改。PA01、PA35、PA36 备用，悬空。\n'
           'PA28/PA29 可并入传感器总线，PA32 的 IMU_INT2 可选。\n'
           'VBATS（61 脚）接电池正极 VBAT。')
    d.box(1010,1085,580,'保留 U1、U19 和原功耗测点，U19 EN 改由 TP15 的开漏 RTS 拉低。',
          '删除 USB 22 Ω 串阻和旧背光用途，更新表冠、PPG、充电中断及可选引脚。')
    change(2,'U1 U19 R58','修改','更新暂定网络和救援开漏使能')
    change(2,'R55 R56','删除','取消原生 USB')

    d = pages[32]
    d.remove_parts('LED1 R6')
    d.remove(['e47593','e54172','e55961','e41578'])
    d.segments('e35937',{(375,655,405,655),(405,650,405,655)})
    d.net('e1776','VSYS')
    # Label the two original wire groups without changing the R60 circuit.
    for wid, net in [('e61853','CHG_VDD'), ('e61845','CHG_NTC')]:
        d.net(wid,net)
        d.attrs[wid]['NET'][6]=0
    d.net('e46245','CHG_INT_AW')
    d.net('e41591','CHG_PULLUP_TBD')
    d.flag((235,275),'CHG_PULLUP_TBD',True)
    part(d, main[1], 'D19','D19',525,710,compact=True)
    d.label_pin('D19',1,'DOCK_PROTECTED',-25)
    d.label_pin('D19',2,'DOCK_5V_IN',25)
    d.note(477,680,'B5819W 反接保护')
    d.note(395,590,'过流点按 J2 0.5 A 重算。\n原 20 kΩ 对应约 1.25 A。')
    d.note(60,224,'R42/R43 上拉电源工程师按 power.md 需求 3 选。')
    d.note(57,176,'需工程师补齐外围电路：掉电安全的单向接收，见 power.md 需求 4。\n'
                    'CHG_INT_AW → 单向缓冲 → CHG_INT（PA43），保留约 256 µs 脉冲。')
    d.note(57,125,'需工程师补齐外围电路：磁吸入口 ESD、浪涌与防反送。\n'
                    '无电池靠座电开机，核对 VSYS 和整机峰值，需求 7、9、10。')
    for r in d.rows:
        if r[0]=='TEXT' and r[5] in ('VSYS 转 VSYS_1','VSYS 转 VCC_3V3'):
            if r[5].endswith('VSYS_1'):
                r[5] = 'VSYS → 屏 VBAT'
            else:
                r[5] = 'VSYS → 屏侧 3.3 V'
                r[3] -= 15
    d.attrs[d.refs()['CN1']]['Designator'][4]='J1'
    d.box(720,535,400,'磁吸经 D19、U17，取消电源灯。三路独立。',
          'J1 两线，NTC 经 R60（100 kΩ）接 VDD。')
    change(32,'LED1 R6','删除','取消电源灯')
    change(32,'R60','保留','原 100 kΩ，NTC/B1 经 R60 接 U3 VDD/B3')
    change(32,'U17 U2 U4 U3 R4 R5 R42 R43 C2 C6 C9','修改','按名义磁吸输入、三独立电源和充电域改网')
    edits[32,'CN1']=('修改','J1','沿用原两线插座，改位号')

    d = pages[29]
    d.remove_parts('USB1 U5 U18 D3 D4 R8 R13 C11 C12 C36 C37 TP4 TP5 TP6')
    d.remove(['e6394','e6398','e6403','e6409','e9246','e9256','e8516','e11736','e12033'])
    for cid,r in list(d.components.items()):
        if r[3:5] in ([980,550],[980,540]): d.remove([cid])
    for r in d.rows:
        if r[0]=='TEXT' and r[5]=='5V POWER IN': r[5]='充电插入检测'
    for i, (ref, n) in enumerate(zip(range(11,16), ['GND','MOD_VSYS','RESCUE_RX','RESCUE_TX','RESCUE_RTS_N'])):
        part(d, main[8], f'TP{ref}',f'TP{ref}',750,635-55*i,compact=True)
        d.label_pin(f'TP{ref}',1,n)
    for ref,net,y in [('R11','TX',550),('R12','RX',470)]:
        cid = d.refs()[ref]
        shift = y - d.components[cid][4]
        d.components[cid][4] = y
        for attr in d.attrs[cid].values():
            if attr[8] is not None:
                attr[8] += shift
        d.attrs[cid]['Name'][4:7] = ['100 Ω', None, 1]
        d.label_pin(ref,1,'RESCUE_'+net,-30)
        d.label_pin(ref,2,'UART1_'+net,20)
    d.note(510,345,'夹具侧 TX/RX 串约 1 kΩ，RTS 开漏。\n'
                    'RX/TX 命名以模组方向为准，夹具交叉连接。\n'
                    '需工程师补齐外围电路：验证双侧掉电注入，电源检测高阻，需求 10。')
    d.note(88,430,'在过压保护后检测有效座电。\n按 Hibernate 上下拉核算高低电平余量，需求 6。')
    d.box(65,245,385,'删 USB、CH340N 及旧测试点。',
          '保留串阻和分压，分压取 U17 输出。')
    change(29,'USB1 U5 U18 D3 D4 R8 R13 C11 C12 C36 C37 TP4 TP5 TP6','删除','由五针救援测试点替代 USB 调试')
    change(29,'R11 R12 R14 R15','修改','保留串阻和分压，改为救援及保护后座电')

    d = pages[20]
    d.remove(['e27967','e27992','e19169'])
    d.remove_parts('FPC1', {'e32162','e32208','e32248','e32291','e32377','e34914','e11228'})
    # Keep the damping resistors, measurement points and ESD where drawn.
    d.segments('e34914',{(665,530,630,530)})
    d.label_wire('e34914',(630,530),'VBAT_R49',25)
    d.attrs['e34914']['NET'][6]=0
    d.segments('e11228',{(360,370,665,370)})
    d.net('e11228','LCD_3V3')
    next(r for r in d.rows if r[0]=='WIRE' and r[1]=='e11228')[2].extend([[315,370,275,370],[275,370,275,405]])
    d.flag((275,405),'LCD_3V3',True)
    for wid, y, n in zip(('e32162','e32208','e32248','e32291','e32377'),
                          (510,500,410,400,380),('D2','D3','CLK','D0','D1')):
        d.net(wid,f'QSPI_{n}_R')
        d.attrs[wid]['NET'][6]=0
        d.flag((665,y),f'QSPI_{n}_R',False)
    for r in d.rows:
        if r[0] == 'WIRE' and r[1] in {'e29589','e29602','e29615','e29628'}:
            r[2] = [seg for seg in r[2] if seg[2]!=665 and seg[0]!=665]
    for wid,y,x in [('e33341',130,585),('e33346',120,610),('e33351',110,630)]:
        d.segments(wid,{(665,y,x,y)})
    d.net('e34952','SCREEN_3V3_SW')
    move_left(d, 150)
    next(r for r in d.rows if r[0]=='TEXT' and r[5]=='LCM_QSPI_Panel')[3] -= 20
    copy_bank(d, pages[1])
    d.note(680,135,'屏座型号 OK-118-RF024/2-35。\nR205/R206（原 R5/R6）不能同时贴。\n'
                    '默认贴 R206，R205 不贴。R203 为旧背光预留，保持不贴。')
    d.note(45,190,'需工程师补齐外围电路：核对屏触断电安全、\n关断漏电、反向阻断和输出放电，见 power.md 需求 1、2。')
    d.box(45,800,1070,'取消双 22P 板间排线，将屏板座与六个电阻并入；保留原测流、阻尼、上拉和 ESD。')
    change(20,'FPC1','删除','取消核心板一侧板间 FPC')
    change(20,'R16 R17 R18 R19 R20 R49 R50 R46 R47 R48 C13 C14 C15','修改','用具名网络直达 J201，保留器件和测流位置')
    for old in originals[1]:
        edits[1,old] = (('搬移','J201','屏座原符号并入主板') if old=='CN1' else
                        ('搬移','R20'+old[1:],'并入屏页，区分原主板重号') if old.startswith('R') else
                        ('删除','','取消独立屏板、排线及重复去耦或安装件'))

    d = pages[31]
    d.remove_parts('CN2')
    d.note(720,660,'喇叭经 J2.1 SPK_OUTP / J2.2 SPK_OUTN。\nBTL 两线均为输出，后盖 SP1、SP2 接喇叭。')
    d.note(150,268,'VSYS 直供功放；储能靠近 U6，BTL 回流避开麦克风与 PPG，需求 9。')
    d.box(35,188,400,'沿用功放和麦克风原电路。','喇叭两线改接后盖柔板。')
    change(31,'CN2','删除','扬声器改走后盖柔板 J2 第 1、2 脚')

    d = pages[14]
    d.remove_parts('SW1 SW2 R31 R32 D14 U20 LED3 R33 R51 TP9 CN3 M1 M2 M3 M4')
    d.remove(['e17534','e17536','e22164','e30505','e30507','e30509','e45730','e45731',
              'e45735','e51192','e51194','e51195','e51196','e51197'])
    d.segments('e35487',{(270,525,295,525)})
    d.net('e35487','PWRKEY_DRV')
    d.net('e35878','SHIP_WAKE_GATE')
    d.net('e35934','CHG_INT_AW')
    for i, n in enumerate(CROWN_NETS,1):
        part(d, main[7],f'K{i}',f'K{i}',690,740-65*i,compact=True)
        d.label_pin(f'K{i}',1,n)
        d.label_pin(f'K{i}',2,n)
    d.note(470,444,'需工程师补齐外围电路：表冠 A/B/KEY 入口低漏电 ESD、\n上拉及掉电状态，power.md 需求 8、10。K4 按下接地。')
    d.note(62,700,'需工程师补齐外围电路：极性转换，见 power.md 需求 4、5。\n'
                   'PWRKEY_DRV 与 SHIP_WAKE_GATE 分开，不共用节点。\n'
                   '船运退出硬件支路不依赖模组，按压约 2 s。')
    d.box(875,720,255,'删除 KEY2、RGB、排针及孔。','K1–K4 接表冠。','保留电机电路和 Q1。')
    change(14,'SW1 SW2 R31 R32 D14 U20 LED3 R33 R51 TP9 CN3 M1 M2 M3 M4','删除','取消开发板功能；按键由 K4 接入')
    change(14,'Q1 R34 R35 D15 TP8','修改','两条按键功能支路断开，待补极性转换及船运驱动')

    d = pages[33]
    d.net('e5371','VSYS')
    part(d,main[9],'J2','J2',335,535,compact=True)
    d.note(202,620,'FH34SRJ-10S-0.5SH(50)')
    for i,n in enumerate(REAR_NETS,1): d.label_pin('J2',i,'GND' if i in (3,9) else n)
    part(d,d,'U15','U302',850,420,name='ETA5055 系列 1.8 V（占位）')
    for pin,n,dx in [(1,'VSYS',-20),(2,'GND',-20),(3,'PPG_VDD_EN',-20),(5,'PPG_1V8',20)]:
        d.label_pin('U302',pin,n,dx)
    # The borrowed U15 symbol supplies the provisional pin geometry only.
    ldo = d.refs()['U302']
    device_row = d.attrs[ldo]['Device']
    tmp = stable_id('eta5055-18-placeholder')
    data = z.project['devices'][device_row[4]]
    z.project['devices'][tmp] = {**data,'title':'ETA5055 系列 1.8 V（占位）',
                                 'attributes':{k:v for k,v in data['attributes'].items()
                                               if k in {'Symbol','Footprint'}}}
    device_row[4]=tmp
    d.note(620,768,'需工程师补齐外围电路：1.8 V 稳压、LED 时序，需求 8。\n'
                     'MAX30102：VDD 1.8 V 先于 VLED 3.3 V 上电。\n'
                     'PPG_VLED 待工程师补齐受控 3.3 V 供电。')
    d.note(645,478,'PPG_VDD_EN、PPG_VLED 当前无来源：')
    d.note(645,465,'使能可接备用脚 PA01/PA35/PA36，或跟随 EN_SENSOR；')
    d.note(645,452,'VLED 可取 GS_3V3 经受控开关，由工程师定。')
    d.note(185,400,'J2.6/7 暂并入传感器总线。\nPPG_SCL/SDA 可独立，工程师按布局决定。\nIMU_INT2 可选，U13.9 预留接 PA32。')
    # PPG ground and dock return are explicit contacts, tied to board ground on this side.
    d.note(185,300,'J2.3 为 PPG 地，J2.9 为充电回线。\n需求 8、9：安排各自回流路径。')
    d.box(42,140,390,'U15 改取 VSYS，沿用传感器及功耗测点。',
          '新增 J2、1.8 V LDO 占位和可选 IMU_INT2。')
    change(33,'U15 C33','修改','传感器轨改独立取电')

    page_crown = blank(pages[31]); page_crown.title(135,730,'表冠立板')
    part(page_crown,crown_src[0],'ENC1','ENC1',375,560,compact=True)
    page_crown.note(365,635,'BMQ22-N1A1-2012-A')
    for p,n in zip(('A','C','B','S1','S2'),CROWN_NETS+['GND']): page_crown.label_pin('ENC1',p,n)
    for i,n in enumerate(CROWN_NETS,1):
        ref=f'JC{i}'
        part(page_crown,crown_src[0],ref,ref,770,640-65*i,compact=True)
        page_crown.label_pin(ref,1,n)
    page_crown.box(135,295,900,'新增 BMQ22-N1A1-2012-A（C52740763）与直角焊端。',
                   'JC1–JC4 对接 JC11–JC14，顺序 A、GND、B、KEY，按键按下接地。')
    page_contacts = blank(pages[31]); page_contacts.title(135,730,'水平触点板')
    for i,n in enumerate(CROWN_NETS,1):
        for ref,x in [(f'JC{10+i}',375),(f'P{i}',770)]:
            part(page_contacts,contacts_src[0],ref,ref,x,650-70*i,compact=True)
            page_contacts.label_pin(ref,1,n)
    page_contacts.box(135,295,900,'新增四个顶面直角焊端与四个底面金面。',
                      'JC11–JC14 → P1–P4 → 主板 K1–K4，顺序 A、GND、B、KEY。')
    page_rear = blank(pages[31]); page_rear.title(135,740,'后盖柔板')
    for ref,x,y in [('JF1',365,570),('U301',690,560),('SP1',955,620),('SP2',955,555),
                    ('CH1',365,360),('CH2',365,295)]:
        part(page_rear,rear_src[0],ref,ref,x,y,compact=True)
    page_rear.note(665,675,'MAX30102EFD+T')
    for i,n in enumerate(REAR_NETS,1): page_rear.label_pin('JF1',i,n)
    for p,n in {2:'SENS_SCL',3:'SENS_SDA',4:'PPG_GND',9:'PPG_VLED',10:'PPG_VLED',
                11:'PPG_1V8',12:'PPG_GND',13:'PPG_INT'}.items():
        page_rear.label_pin('U301',p,n)
    for ref,n in [('SP1','SPK_OUTP'),('SP2','SPK_OUTN'),('CH1','DOCK_RTN'),('CH2','DOCK_5V_IN')]:
        page_rear.label_pin(ref,1,n)
    page_rear.note(565,360,'需工程师补齐外围电路：MAX30102 去耦、上拉与跨域时序，需求 8。\n'
                          'VDD 1.8 V 先上电，再上 VLED 3.3 V。CH1/CH2 极性待实测。')
    page_rear.box(135,270,900,'新增 U301、10P 尾指、喇叭焊盘和磁吸针，线序与主板 J2 对应。')

    groups = [
        ('主板',[(34,'封面'),(2,'SF32LB52-MOD-1'),(32,'POWER'),(29,'DEBUG'),
                 (20,'LCM_QSPI AND TP'),(31,'AUDIO'),(14,'GPIO'),(33,'Sensor')]),
        ('表冠立板',[(101,'表冠立板')]),('水平触点板',[(102,'水平触点板')]),('后盖柔板',[(103,'后盖柔板')]),
    ]
    pages.update({101:page_crown,102:page_contacts,103:page_rear})
    for pid in (2,32,29,20,31,14,33): rename(pages[pid],OLD_NETS)
    for ref in originals[19]: edits[19,ref]=('删除','','取消整页 MicroSD 卡电路')
    z.project['schematics']={}
    z.project['pcbs']={}
    z.project['boards']={}
    z.project['panels']={}
    z.project['config']['title']=TITLE
    generated={}
    for group, entries in groups:
        uuid=stable_id(group)
        z.project['schematics'][uuid]={'name':group,'sheets':[]}
        for index,(pid,name) in enumerate(entries,1):
            d=pages[pid]
            d.attrs['e1'].get('Company',[0]*5)[4]='WristFlow'
            for key,value in {'@Project Name':TITLE,'@Page Count':str(len(entries)),
                              '@Page No':str(index),'@Page Name':name,'@Schematic Name':group,
                              '@Board Name':group,'Description':'改自立创·黄山派 V1.2（GPL 3.0）'}.items():
                if key in d.attrs['e1']: d.attrs['e1'][key][4]=value
            z.project['schematics'][uuid]['sheets'].append({'name':name,'id':pid,'uuid':stable_id('page/'+name)})
            generated[f'SHEET/{uuid}/{pid}.esch']=d.finalize()
    with ZipFile(output,'x',ZIP_DEFLATED) as package:
        for n,data in z.files.items():
            if n.split('/')[0] in {'SYMBOL','FOOTPRINT','FONT','BLOB'}:
                package.writestr(n,data)
        for n,data in generated.items(): package.writestr(n,data)
        package.writestr('project.json',json.dumps(z.project,ensure_ascii=False))
    page_names={pid:name for _,entries in groups for pid,name in entries}
    page_names.update({1:'P1',19:'MicroSD_Card'})
    with csv_output.open('w',encoding='utf-8',newline='') as file:
        writer=csv.writer(file)
        writer.writerow(['原图页','原位号','处理','B-R2 图页','B-R2 位号','说明'])
        for pid, refs_set in originals.items():
            target=20 if pid==1 else pid
            for ref in sorted(refs_set):
                status,new,reason=edits.get((pid,ref),('保留',ref,'沿用黄山派器件及主要连接'))
                writer.writerow([page_names[pid],ref,status,page_names[target] if new else '',new,reason])
        for pid in sorted(page_names.keys()-{1,19}):
            matched={v[1] for (page,_),v in edits.items() if (20 if page==1 else page)==pid}
            for ref in sorted(set(pages[pid].refs())-originals.get(pid,set())-matched):
                writer.writerow(['','','新增',page_names[pid],ref,'B-R2 核心器件或结构接口'])


if __name__ == '__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    for field in ('source','refs','output','changes'):
        cli.add_argument(field,type=Path)
    args=cli.parse_args()
    build(args.source,args.refs,args.output,args.changes)
