"""Render W1 with FreeCAD's native GUI; no input automation or device work."""
import argparse
import json
from pathlib import Path
import subprocess


def render(req):
    import FreeCAD as App
    import FreeCADGui as Gui
    out=Path(req['out'])
    report=json.loads((out/'w1-report.json').read_text(encoding='utf-8'))
    if report['status']!='ok':
        raise ValueError('Successful structured build required before visual review')
    doc=App.openDocument(str(out/report['model_file']))
    for obj in doc.Objects:
        if obj.ViewObject:
            obj.ViewObject.Visibility=False
    colours={
        'RearHousing':(.37,.46,.53),'RearCover':(.29,.35,.40),
        'CorePCB':(.08,.19,.19),'ScreenPCB':(.10,.27,.24),
        'BatteryBody':(.91,.60,.18),'Insulation':(.76,.50,.20),
        'GlassIllustration':(.025,.035,.042),
        'CN3Reference':(.18,.20,.22),'ModuleReference':(.16,.17,.18),
        'StrapIllustrationUpper':(.18,.23,.27),'StrapIllustrationLower':(.18,.23,.27)
    }
    for name,rgb in colours.items():
        o=doc.getObject(name)
        o.ViewObject.ShapeColor=rgb
        o.ViewObject.LineColor=(.18,.21,.24)
        o.ViewObject.DisplayMode='Flat Lines' if name in ['BatteryBody','CorePCB','ScreenPCB'] else 'Shaded'
    for i in [0,2,3,4,5]:
        o=doc.getObject('Source'+str(i))
        o.ViewObject.ShapeColor=(.37,.46,.53) if i==0 else (.49,.56,.59)
        o.ViewObject.LineColor=(.18,.22,.25)
    for obj in doc.Fasteners.Group:
        obj.ViewObject.ShapeColor=(.66,.69,.72)
        obj.ViewObject.LineColor=(.23,.25,.27)
        obj.ViewObject.DisplayMode='Shaded'
    for obj in doc.Hardware.Group:
        if obj.Name.startswith('SilverSpacer'):
            obj.ViewObject.ShapeColor=(.68,.71,.73)
    doc.BatteryPackageAllocation.ViewObject.ShapeColor=(1.0,.35,.15)
    doc.BatteryPackageAllocation.ViewObject.Transparency=85
    doc.AntennaReservation.ViewObject.ShapeColor=(.88,.22,.20)
    doc.AntennaReservation.ViewObject.Transparency=88
    doc.AudioStudyZone.ViewObject.ShapeColor=(.25,.50,.80)
    doc.AudioStudyZone.ViewObject.Transparency=80
    if doc.getObject('WristReferenceOnly'):
        doc.WristReferenceOnly.ViewObject.ShapeColor=(.75,.61,.51)
        doc.WristReferenceOnly.ViewObject.Transparency=70
        doc.WristReferenceOnly.ViewObject.DisplayMode='Shaded'
    view=Gui.activeDocument().activeView()
    if hasattr(view,'setAnimationEnabled'):
        view.setAnimationEnabled(False)
    view.setCameraType('Orthographic')
    cameras={}
    def visible(names):
        for obj in doc.Objects:
            if obj.ViewObject and obj.TypeId not in ['App::DocumentObjectGroup','Spreadsheet::Sheet']:
                obj.ViewObject.Visibility=obj.Name in names
    closed={'Source0','Source2','Source3','Source4','Source5','RearHousing','RearCover','GlassIllustration'}
    closed.update(obj.Name for obj in doc.Fasteners.Group if obj.Name.startswith('ClosureScrew'))
    closed.update(obj.Name for obj in doc.Fasteners.Group if obj.Name.startswith('SpringBar'))
    straps={'StrapIllustrationUpper','StrapIllustrationLower'}
    def capture(name):
        view.fitAll()
        Gui.updateGui()
        view.saveImage(str(out/name),1800,1400,'White')
        cameras[name]=list(view.getViewDirection())
    visible(closed|straps)
    view.viewAxonometric()
    capture('w1-whole-watch.png')
    visible(closed)
    capture('w1-closed-iso.png')
    view.viewRight()
    capture('w1-side.png')
    if doc.getObject('WristReferenceOnly'):
        visible(closed|straps|{'WristReferenceOnly'})
        capture('w1-wrist-profile.png')
        visible(closed)
    view.viewBottom()
    capture('w1-closed-rear.png')
    opened=closed-{'RearCover'}
    opened.update(o.Name for o in doc.Hardware.Group)
    opened.update(o.Name for o in doc.Fasteners.Group if o.Name.startswith('MountScrew'))
    opened.difference_update(o.Name for o in doc.Fasteners.Group if o.Name.startswith('ClosureScrew'))
    visible(opened)
    view.viewBottom()
    capture('w1-open-plan.png')
    view.setCameraOrientation(App.Rotation(App.Vector(0,0,-1),App.Vector(1,-1,1)).Q)
    capture('w1-open-iso.png')
    visible((opened-{'BatteryBody','Insulation','CN3Reference','ModuleReference','CorePCB','ScreenPCB'})|{'BatteryPackageAllocation'})
    doc.BatteryPackageAllocation.ViewObject.Visibility=False
    capture('w1-tray-and-mounts.png')
    # Saved default provides the product silhouette; all internal objects
    # remain separately selectable in the native tree.
    visible(closed|straps)
    view.viewAxonometric()
    view.fitAll()
    Gui.updateGui()
    presentation=out/'WristFlow_W1_REVIEW_PRESENTATION.FCStd'
    doc.saveAs(str(presentation))
    geometry_matches=all(abs(doc.getObject(name).Shape.Volume-data['volume_mm3'])<1e-5 for name,data in report['shape_checks'].items())
    if not geometry_matches:
        raise ValueError('Presentation geometry differs from build report')
    (out/'visual-report.json').write_text(json.dumps({'status':'ok','images':list(cameras),
        'camera_view_directions':cameras,'saved_default':'closed with illustrative straps',
        'presentation_file':presentation.name,'presentation_geometry_volumes_match_build':geometry_matches,
        'native_gui_rendered':True,'print_release':False},indent=2)+'\n',encoding='utf-8')
    App.closeDocument(doc.Name)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--freecad',required=True,type=Path)
    p.add_argument('--out',required=True,type=Path)
    a=p.parse_args()
    out=a.out.resolve(strict=True)
    macro=out/'RenderW1.FCMacro'
    if macro.exists() or (out/'visual-report.json').exists():
        raise FileExistsError('Preserve earlier render output')
    macro.write_text('from pathlib import Path\nimport traceback\nimport FreeCADGui as Gui\n'
        'try: from PySide import QtCore\nexcept ImportError: from PySide6 import QtCore\n'
        'Gui.getMainWindow().hide()\n'
        'try:\n    ns={"__name__":"native_w1_render"}\n'
        '    p=Path('+repr(str(Path(__file__).resolve()))+')\n'
        '    exec(compile(p.read_text(encoding="utf-8"),str(p),"exec"),ns)\n'
        '    ns["render"]('+repr({'out':str(out)})+')\n'
        'except Exception:\n    Path('+repr(str(out/'render-error.txt'))+').write_text(traceback.format_exc(),encoding="utf-8")\n'
        'finally:\n    QtCore.QTimer.singleShot(0,QtCore.QCoreApplication.quit)\n',encoding='utf-8')
    opts={}
    if hasattr(subprocess,'STARTUPINFO'):
        startup=subprocess.STARTUPINFO()
        startup.dwFlags=subprocess.STARTF_USESHOWWINDOW
        startup.wShowWindow=0
        opts['startupinfo']=startup
    with (out/'render.log').open('x',encoding='utf-8') as log:
        proc=subprocess.run([str(a.freecad.resolve(strict=True)),'-u',str(out/'render-user.cfg'),str(macro)],
                            stdout=log,stderr=subprocess.STDOUT,text=True,encoding='utf-8',errors='replace',timeout=240,**opts)
    report=json.loads((out/'visual-report.json').read_text(encoding='utf-8')) if (out/'visual-report.json').exists() else {}
    if proc.returncode or report.get('status')!='ok' or not all((out/name).stat().st_size>1000 for name in report['images']):
        raise RuntimeError('Native render failed; inspect log/error')
    print(json.dumps(report))


if __name__=='__main__':
    main()
