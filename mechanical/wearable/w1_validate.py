"""Reopen W1, check geometric limits and STEP round trip without saving input."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import traceback


def check(req):
    import FreeCAD as App
    import Part
    out=Path(req['out'])
    doc=App.openDocument(str(out/'WristFlow_W1_REVIEW.FCStd'))
    body,lid=doc.RearHousing.Shape,doc.RearCover.Shape
    cell=doc.BatteryBody.Shape
    package=doc.BatteryPackageAllocation.Shape
    tests=[]
    def test(name,value,passed):
        tests.append({'name':name,'value':value,'pass':bool(passed)})
    for name in ['RearHousing','RearCover','BatteryBody','CorePCB','ScreenPCB']:
        s=doc.getObject(name).Shape
        test(name+'_single_valid_solid',{'valid':s.isValid(),'solids':len(s.Solids)},s.isValid() and len(s.Solids)==1)
    for a,b,label in [(body,lid,'body_cover'),(body,package,'body_package'),(lid,package,'cover_package')]:
        volume=a.common(b).Volume
        test(label+'_intersection_mm3',volume,volume<.001)
    print('W1 saved solids and package clearances checked',flush=True)
    mount_contacts=[]
    axes=[(-42.13692,2.47623),(-19.76156,2.47623),(-46.32661,32.78569),(-15.57187,32.78569)]
    for i in range(1,5):
        s=doc.getObject('MountScrew'+str(i)).Shape
        x,y=axes[i-1]
        witness=Part.makeCylinder(1.8,.02,App.Vector(x,y,-5.562653))
        bearing=witness.common(body).Volume
        volume=s.common(body).Volume
        mount_contacts.append({'screw':i,'body_above_head_witness_volume_mm3':bearing,'body_overlap_mm3':volume})
        test('mount_screw'+str(i)+'_head_bearing_candidate',mount_contacts[-1],bearing>.005 and volume<.01)
    print('W1 nominal screw bearing witnesses checked',flush=True)
    imported=Part.Shape()
    imported.read(str(out/'W1-structure-review.step'))
    expected=body.Volume+lid.Volume
    relative=abs(imported.Volume-expected)/expected
    test('step_roundtrip',{'valid':imported.isValid(),'solids':len(imported.Solids),'relative_volume_error':relative},imported.isValid() and len(imported.Solids)==2 and relative<1e-6)
    print('W1 STEP roundtrip checked',flush=True)
    shifted=cell.copy()
    shifted.translate(App.Vector(15,0,0))
    collision=shifted.common(body).Volume
    test('battery_intrusion_negative_control_mm3',collision,collision>1)
    diagnostic={
        'package_to_cover_inner_plane_gap_mm':package.BoundBox.ZMin-(lid.BoundBox.ZMin+1.8),
        'cell_to_provisional_antenna_strip_intersection_mm3':cell.common(doc.AntennaReservation.Shape).Volume,
        'glass_to_cover_mm':doc.GlassIllustration.Shape.BoundBox.ZMax-lid.BoundBox.ZMin,
        'mount_contact_limits':'Nominal head-envelope bearing geometry only; actual axis fit, material strength, screw threads and clamping not verified',
        'body_volume_mm3':body.Volume,'cover_volume_mm3':lid.Volume
    }
    App.closeDocument(doc.Name)
    report={'status':'ok' if all(t['pass'] for t in tests) else 'failed','tests':tests,'diagnostic':diagnostic,
            'input_model_saved':False,'hardware_operated':False,'print_release':False}
    (out/'native-validation.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')


def launch():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--freecadcmd',required=True,type=Path)
    p.add_argument('--out',required=True,type=Path)
    a=p.parse_args()
    out=a.out.resolve(strict=True)
    if (out/'native-validation.json').exists():
        raise FileExistsError('Preserve existing validation')
    env=os.environ.copy()
    env['WF_W1_VALIDATE']=str(out)
    with (out/'validation.log').open('x',encoding='utf-8') as log:
        proc=subprocess.run([str(a.freecadcmd.resolve(strict=True)),str(Path(__file__).resolve())],input='',stdout=log,stderr=subprocess.STDOUT,
                            env=env,text=True,encoding='utf-8',errors='replace',timeout=600)
    report=json.loads((out/'native-validation.json').read_text(encoding='utf-8'))
    if proc.returncode or report['status']!='ok':
        raise RuntimeError('W1 validation failed; inspect native-validation.json')
    print(json.dumps(report))


if os.environ.get('WF_W1_VALIDATE'):
    if not os.environ.get('WF_W1_VALIDATION_STARTED'):
        os.environ['WF_W1_VALIDATION_STARTED']='1'
        out=Path(os.environ['WF_W1_VALIDATE'])
        try:
            check({'out':str(out)})
        except Exception:
            (out/'native-validation.json').write_text(json.dumps({'status':'error','traceback':traceback.format_exc()},indent=2),encoding='utf-8')
            raise
elif __name__=='__main__':
    launch()
