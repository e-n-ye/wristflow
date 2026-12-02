"""Audit an exported V2 EPRO against the official reference and B-R2 contracts."""
import argparse
import csv
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path

from epro import Archive

PIN_GROUPS = {
    'POWER': {
        'U2': {'A1':'SCREEN_VBAT_SW', 'A2':'VSYS', 'B2':'EN_VSYS1'},
        'U4': {'5':'SCREEN_3V3_SW', '1':'VSYS', '3':'EN_3V3'},
        'U17': {'1':'DOCK_PROTECTED', '8':'VBUS_OVP'},
        'D19': {'1':'DOCK_PROTECTED', '2':'DOCK_5V_IN'},
        'U3': {'A1':'VBUS_OVP', 'A2':'VSYS', 'A3':'VBAT', 'B2':'CHG_INT_AW',
               'B1':'CHG_NTC', 'B3':'CHG_VDD', 'C1':'CHG_SDA', 'C2':'CHG_SCL'},
        'R5': {'1':'CHG_INT_AW', '2':'CHG_VDD'},
        'R60': {'1':'CHG_VDD', '2':'CHG_NTC'},
        'R42': {'1':'CHG_PULLUP_TBD', '2':'CHG_SCL'},
        'R43': {'1':'CHG_PULLUP_TBD', '2':'CHG_SDA'},
        'J1': {'1':'GND', '2':'VBAT'},
    },
    'DEBUG': {
        'R14': {'2':'VBUS_OVP', '1':'VBUS_DET'},
        'R15': {'2':'VBUS_DET', '1':'GND'},
        'R11': {'1':'RESCUE_TX', '2':'UART1_TX'},
        'R12': {'1':'RESCUE_RX', '2':'UART1_RX'},
        **{f'TP{i}': {'1': name} for i, name in enumerate(
            ('GND','MOD_VSYS','RESCUE_RX','RESCUE_TX','RESCUE_RTS_N'),11)},
    },
    'SF32LB52-MOD-1': {'U19': {'B2':'RESCUE_RTS_N'}},
    'GPIO': {'Q1':{'3':'CHG_INT_AW', '1':'SHIP_WAKE_GATE'},
             'R34':{'2':'PWRKEY_DRV', '1':'PWRKEY'},
             'K4':{'1':'CROWN_KEY_N','2':'CROWN_KEY_N'}},
    'LCM_QSPI AND TP': {
        'R49': {'2':'SCREEN_VBAT_SW', '1':'VBAT_R49'},
        'R50': {'2':'SCREEN_3V3_SW', '1':'LCD_3V3'},
        'R204': {'1':'VBAT_R49', '2':'VBAT_STRAP'},
        'R205': {'1':'LCD_3V3', '2':'LCD_VBAT'},
        'R206': {'1':'VBAT_STRAP', '2':'LCD_VBAT'},
        'J201': {'1':'AVDD_EN','4':'LCD_VBAT','5':'LCD_VBAT','6':'LCD_ID',
                 '8':'QSPI_CLK_R','9':'QSPI_D0_R','10':'QSPI_D1_R','11':'QSPI_D2_R',
                 '12':'QSPI_D3_R','13':'QSPI_TE','14':'QSPI_CS','15':'QSPI_RSTB',
                 '19':'LCD_3V3','20':'TP_SDA','21':'TP_SCL','22':'TP_INT','23':'TP_RST'},
    },
    'Sensor': {'U15':{'1':'VSYS'}, 'U13':{'9':None},
               'U302':{'1':'VSYS','2':'GND','3':'PPG_VDD_EN','5':'PPG_1V8'},
               'J2': dict(zip(map(str,range(1,11)),
                   ('SPK_OUTP','SPK_OUTN','GND','PPG_VLED','PPG_1V8','SENS_SCL',
                    'SENS_SDA','PPG_INT','GND','DOCK_5V_IN'), strict=True)) | {'11':None,'12':None}},
    '后盖柔板': {'JF1':dict(zip(map(str,range(1,11)),
                   ('SPK_OUTP','SPK_OUTN','PPG_GND','PPG_VLED','PPG_1V8','SENS_SCL',
                    'SENS_SDA','PPG_INT','DOCK_RTN','DOCK_5V_IN'), strict=True)),
                 'U301':{'2':'SENS_SCL','3':'SENS_SDA','9':'PPG_VLED','10':'PPG_VLED',
                         '11':'PPG_1V8','13':'PPG_INT'}},
}

EXPECTED = dict(zip(
    'PA00 PA02 PA03 PA04 PA05 PA06 PA07 PA08 PA09 PA10 PA11 PA18 PA19 PA20 '
    'PA24 PA25 PA26 PA27 PA28 PA29 PA30 PA31 PA32 PA33 PA34 PA37 PA38 PA39 '
    'PA40 PA41 PA42 PA43 PA44'.split(),
    'QSPI_RSTB QSPI_TE QSPI_CS QSPI_CLK QSPI_D0 QSPI_D1 QSPI_D2 QSPI_D3 TP_RST '
    'CHG_SCL CHG_SDA UART1_RX UART1_TX MOTOR_PWM CROWN_A CROWN_B EN_3V3 PPG_INT '
    'PPG_SCL PPG_SDA EN_SENSOR IMU_INT1 IMU_INT2 TP_SDA PWRKEY TP_SCL EN_VSYS1 '
    'SENS_SDA SENS_SCL TP_INT PA_EN CHG_INT VBUS_DET'.split(), strict=True))
EXPECTED.update({'#17':'VDD33_VOUT2', '#27':'MOD_VSYS', '#33':'DAC1P', '#34':'DAC1N',
                 '#36':'MIC_BIAS', '#37':'MIC_ADC_IN', '#61':'VBAT',
                 'PA01':None,'PA35':None,'PA36':None})


def all_parts(archive):
    return {(p['name'], prop['Designator'][4])
            for _,p,_,sheet in archive.sheets() for cid, prop in sheet.attrs.items()
            if 'Designator' in prop and cid in sheet.components}


def audit(source, export, changes, report, pins_csv):
    official, out = Archive(source), Archive(export)
    original, current = all_parts(official), all_parts(out)
    with changes.open(encoding='utf-8',newline='') as handle:
        rows = list(csv.DictReader(handle))
    claimed_orig = Counter((r['原图页'],r['原位号']) for r in rows if r['原位号'])
    claimed_new = Counter((r['B-R2 图页'],r['B-R2 位号']) for r in rows if r['B-R2 位号'])
    deleted = {(r['原图页'],r['原位号']) for r in rows if r['处理']=='删除'}
    added = {ref for _,ref in current}
    # Some reference designators repeat on the retired LCD schematic and main schematic.
    # For a deleted source ref check absence on its source page. Also check the whole
    # archive where the same designator is not legitimately retained elsewhere.
    available = {ref for _,ref in claimed_new}
    errors = {
        '未列原位号': sorted(original - claimed_orig.keys()),
        '多列或重复原位号': sorted((claimed_orig.keys() - original) | {k for k,v in claimed_orig.items() if v!=1}),
        '未列新位号': sorted(current - claimed_new.keys()),
        '多列或重复新位号': sorted((claimed_new.keys() - current) | {k for k,v in claimed_new.items() if v!=1}),
        '删除后仍存在': sorted((deleted & current) | {(p,r) for p,r in deleted if r in added-available}),
    }
    module = []
    comments = []
    contents = {}
    for group,page,_,sheet in out.sheets():
        page_name = page['name']
        local = {}
        for _,ref,pin,name,point,nets in sheet.pin_networks():
            local.setdefault(ref,{})[pin] = nets
            if ref=='U1' and page_name=='SF32LB52-MOD-1':
                network = nets[0] if len(nets)==1 else None
                module.append({'脚号':int(pin),'模组脚':name,'网络':network,'同一点网络':nets})
        contents[page_name] = {'原理图':group,'器件网络':local}
        comments.extend({'图页':page_name, '坐标':r[2:4], '说明':r[5]}
                        for r in sheet.rows if r[0]=='TEXT' and '需工程师补齐' in r[5])
    module.sort(key=lambda p:p['脚号'])
    found = {p['模组脚']:p['网络'] for p in module if p['模组脚'].startswith('PA')}
    found.update({f"#{p['脚号']}":p['网络'] for p in module})
    pin_errors = [{'模组脚':p, '期望':v, '回读':found.get(p)} for p,v in EXPECTED.items()
                  if p not in found or found[p]!=v]
    if [p['脚号'] for p in module] != list(range(1,69)):
        pin_errors.append({'错误':'模组物理脚号未覆盖 1–68'})
    if any(len(p['同一点网络'])>1 for p in module):
        pin_errors.append({'错误':'模组引脚同一点有多个网络名'})
    connection_errors = []
    for page, parts in PIN_GROUPS.items():
        actual_parts = contents.get(page, {}).get('器件网络', {})
        for ref, pins in parts.items():
            for pin, expected in pins.items():
                actual = actual_parts.get(ref, {}).get(pin)
                if actual != ([] if expected is None else [expected]):
                    connection_errors.append({'图页':page, '位号':ref, '脚号':pin,
                                              '期望':expected, '回读':actual})
    data = {'EPRO_SHA256':sha256(export.read_bytes()).hexdigest(), '原位号数':len(original),
            '新位号数':len(current),'位号不一致':errors,'暂定引脚不一致':pin_errors, '供电及接口差异':connection_errors,
            '无PCB':not out.project['pcbs'] and not any(n.startswith('PCB/') for n in out.files)
                    and not any(board.get('pcb') for board in out.project['boards'].values()),
            '图页':contents, '模组引脚':module,'需工程师补齐':comments}
    report.write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    with pins_csv.open('w',encoding='utf-8',newline='') as handle:
        keys = ['脚号','模组脚','网络']
        writer = csv.DictWriter(handle,fieldnames=keys,extrasaction='ignore')
        writer.writeheader()
        writer.writerows(module)
    if pin_errors or connection_errors or any(errors.values()) or not data['无PCB'] or len(contents)!=11:
        raise SystemExit('回读发现差异，详见 JSON')


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('source','export','changes','report','pins_csv'):
        parser.add_argument(key,type=Path)
    args = parser.parse_args()
    audit(args.source,args.export,args.changes,args.report,args.pins_csv)
