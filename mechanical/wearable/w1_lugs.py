"""Add low strap lugs and a standard22mm band reference to a saved W1 draft.

Lug/pin dimensions are adjustable design inputs pending the selected physical
spring bar. This is a visual/native-geometry review, not manufacturing release.
"""
import argparse
import json
import math
import os
from pathlib import Path
import subprocess
import traceback


def build(req):
    import FreeCAD as App
    import Part
    source=Path(req['source'])
    out=Path(req['out'])
    previous=json.loads((source/'w1-report.json').read_text(encoding='utf-8'))
    doc=App.openDocument(str(source/'WristFlow_W1_REVIEW.FCStd'))
    doc.Label='WristFlow W1-L / 低位通用表带接口草案'
    cx,cy=-30.94926,20.70537
    lid_inner=previous['lid_inner_z_mm']
    pin_z=lid_inner+3.0
    body=doc.RearHousing.Shape
    roots=[]
    lid_reliefs=[]
    pins=[]
    print('W1-L source opened',flush=True)
    gap=22.2
    for sign in [-1,1]:
        yy=cy+sign*25.5
        for side in [-1,1]:
            x0=cx+gap/2 if side==1 else cx-gap/2-3.9
            # Root runs up the main perimeter, above the rear-cover parting
            # plane. It does not load the removable cover.
            y0=cy+18.0 if sign==1 else cy-25.5
            root=Part.makeBox(3.9,7.5,5.6,App.Vector(x0,y0,pin_z-2.6))
            lid_reliefs.append(Part.makeBox(4.3,7.9,1.4,App.Vector(x0-.2,y0-.2,lid_inner)))
            ear=Part.makeCylinder(2.7,3.9,App.Vector(x0,yy,pin_z),App.Vector(1,0,0))
            roots.append(root.common(body).Volume)
            body=body.fuse(root.fuse(ear))
            # Nominal blind hole for a spring-bar tip; actual diameter/depth
            # require the chosen finished strap/pin, not a width label alone.
            start=App.Vector(cx+side*(gap/2-.01),yy,pin_z)
            hole=Part.makeCylinder(.5,1.8,start,App.Vector(side,0,0))
            body=body.cut(hole)
        rod=Part.makeCylinder(.9,21.8,App.Vector(cx-10.9,yy,pin_z),App.Vector(1,0,0))
        tips=Part.makeCylinder(.4,25.0,App.Vector(cx-12.5,yy,pin_z),App.Vector(1,0,0))
        pin=doc.addObject('Part::Feature','SpringBarUpper' if sign==1 else 'SpringBarLower')
        pin.Shape=rod.fuse(tips)
        pin.Label='22mm 快拆生耳 / 尺寸待实物核准'
        pin.addProperty('App::PropertyString','EvidenceNote')
        pin.EvidenceNote='Nominal21.8mm barrel,25mm tip span,0.8mm tip diameter are design illustrations, not verified SKU dimensions'
        doc.Fasteners.addObject(pin)
        pins.append(pin)
    doc.RearHousing.Shape=body.removeSplitter()
    print('W1-L four lug roots fused',flush=True)
    doc.RearCover.Shape=doc.RearCover.Shape.cut(Part.makeCompound(lid_reliefs)).removeSplitter()
    doc.RearHousing.EvidenceNote+=' Low lugs fuse to the main perimeter; original upper strap slides remain unused reference interfaces.'
    # Replace the previous high decorative band with a common adjustable
    # strap path. This reference is independent of a particular user wrist.
    wrist_top=previous['lid_outer_z_mm']-.6
    wrist_cz=wrist_top-23.0
    for sign,name in [(-1,'StrapIllustrationLower'),(1,'StrapIllustrationUpper')]:
        path=[(cy+sign*25.5,pin_z),(cy+sign*29.7,pin_z-4.0),
              (cy+sign*32.6,wrist_cz+9),(cy+sign*33.0,wrist_cz),
              (cy+sign*30.7,wrist_cz-10),(cy+sign*25.0,wrist_cz-18)]
        wires=[]
        for i,(y,z) in enumerate(path):
            a=path[max(0,i-1)];b=path[min(len(path)-1,i+1)]
            dy,dz=b[0]-a[0],b[1]-a[1]
            length=math.hypot(dy,dz)
            ny,nz=-dz/length*.9,dy/length*.9
            pts=[App.Vector(cx-11,y+ny,z+nz),App.Vector(cx+11,y+ny,z+nz),
                 App.Vector(cx+11,y-ny,z-nz),App.Vector(cx-11,y-ny,z-nz)]
            wires.append(Part.makePolygon(pts+[pts[0]]))
        strap=doc.getObject(name)
        strap.Shape=Part.makeLoft(wires,True,True)
        strap.Label='22mm 可调成品表带 / 路径示意'
        strap.EvidenceNote='Standard adjustable finished strap direction; no custom wrist strap. Physical band end thickness and articulation need the selected product.'
    circle=Part.Wire([Part.makeCircle(1,App.Vector(0,0,0),App.Vector(1,0,0))])
    m=App.Matrix();m.A22=31;m.A33=23;m.A14=cx-20;m.A24=cy;m.A34=wrist_cz
    wrist=doc.addObject('Part::Feature','WristReferenceOnly')
    wrist.Shape=Part.Face(circle.transformGeometry(m)).extrude(App.Vector(40,0,0))
    wrist.Label='腕部截面 62×46mm / 仅路径参照，非用户实测'
    doc.References.addObject(wrist)
    checks=[]
    for a,b in [('RearHousing','RearCover'),('RearHousing','BatteryBody'),('RearHousing','BatteryPackageAllocation')]:
        v=doc.getObject(a).Shape.common(doc.getObject(b).Shape).Volume
        checks.append({'a':a,'b':b,'common_mm3':v,'pass':v<.001})
    for name in ['StrapIllustrationUpper','StrapIllustrationLower']:
        v=doc.getObject(name).Shape.common(wrist.Shape).Volume
        checks.append({'a':name,'b':'WristReferenceOnly','common_mm3':v,'pass':v<.01})
    for i,v in enumerate(roots):
        checks.append({'check':'lug_root_overlap_with_main_housing','index':i+1,'volume_mm3':v,'pass':v>1})
    print('W1-L low strap path and wrist-reference checks completed',flush=True)
    shapes={n:{'valid':doc.getObject(n).Shape.isValid(),'solids':len(doc.getObject(n).Shape.Solids),'volume_mm3':doc.getObject(n).Shape.Volume} for n in previous['shape_checks']}
    doc.recompute()
    doc.saveAs(str(out/'WristFlow_W1_REVIEW.FCStd'))
    App.closeDocument(doc.Name)
    doc=App.openDocument(str(out/'WristFlow_W1_REVIEW.FCStd'))
    valid=all(doc.getObject(n).Shape.isValid() and len(doc.getObject(n).Shape.Solids)==1 for n in shapes)
    band_valid=all(doc.getObject(n).Shape.isValid() for n in ['StrapIllustrationUpper','StrapIllustrationLower'])
    App.closeDocument(doc.Name)
    previous.update({'status':'ok' if valid and band_valid and all(c['pass'] for c in checks) else 'failed',
        'scope':'W1-L low-lug visual/native geometry study; original mount screw and STEP defects remain manufacturing blockers',
        'shape_checks':shapes,'collision_checks':checks,'native_reopen_valid':valid,
        'low_lugs':{'band_width_nominal_mm':22,'lug_inner_gap_proposal_mm':gap,'pin_axis_z_mm':pin_z,
                    'pin_axis_above_cover_outer_mm':pin_z-previous['lid_outer_z_mm'],
                    'axis_y_mm':[cy-25.5,cy+25.5],'original_upper_strap_slots_used_for_load':False,
                    'finished_strap_sku_selected':False,'pin_hole_dimensions_verified':False,
                    'wrist_section_reference_mm':[62,46],'wrist_reference_is_user_measurement':False},
        'manufacturing_blockers':['Original mount-screw envelope collision at two source seats not yet localized',
                                  'Previous STEP body failed roundtrip; no new manufacturing STEP exported',
                                  'Actual finished strap/pin fit, strength and retention require physical verification'],
        'print_release':False,'wear_release':False})
    (out/'w1-report.json').write_text(json.dumps(previous,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')


def launch():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--freecadcmd',required=True,type=Path)
    p.add_argument('--source',required=True,type=Path)
    p.add_argument('--out',required=True,type=Path)
    a=p.parse_args();out=a.out.resolve();out.mkdir(parents=True,exist_ok=False)
    request={'source':str(a.source.resolve(strict=True)),'out':str(out)}
    env=os.environ.copy();env['WF_W1_LUGS']=json.dumps(request)
    with (out/'build.log').open('x',encoding='utf-8') as log:
        r=subprocess.run([str(a.freecadcmd.resolve(strict=True)),str(Path(__file__).resolve())],input='',stdout=log,stderr=subprocess.STDOUT,
                         env=env,text=True,encoding='utf-8',errors='replace',timeout=600)
    result=json.loads((out/'w1-report.json').read_text(encoding='utf-8'))
    if r.returncode or result['status']!='ok':raise RuntimeError('Low lug study failed; inspect structured report')
    print(json.dumps(result,ensure_ascii=False))


if os.environ.get('WF_W1_LUGS'):
    if not os.environ.get('WF_W1_LUGS_STARTED'):
        os.environ['WF_W1_LUGS_STARTED']='1'
        req=json.loads(os.environ['WF_W1_LUGS'])
        try:build(req)
        except Exception:
            (Path(req['out'])/'w1-report.json').write_text(json.dumps({'status':'error','traceback':traceback.format_exc()},indent=2),encoding='utf-8')
            raise
elif __name__=='__main__':launch()
