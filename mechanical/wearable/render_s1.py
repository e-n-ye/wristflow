"""Render a conditional S1 proposal with an isolated FreeCAD GUI process."""
import argparse
import json
from pathlib import Path
import subprocess


def render(request):
    import FreeCAD as App
    import FreeCADGui as Gui
    out=Path(request['out'])
    build_report=json.loads((out/'proposal-report.json').read_text(encoding='utf-8'))
    if build_report.get('status')!='ok':
        raise ValueError('Build report must pass before rendering')
    doc=App.openDocument(str(out/build_report.get('model_file','WristFlow_S1_CONCEPT_NOT_FOR_PRINTING.FCStd')))
    for obj in doc.Objects:
        obj.ViewObject.Visibility=False
    for name in ['SourceMesh0','SourceMesh2','SourceMesh3','SourceMesh4','SourceMesh5',
                 'RearEnvelope','RearLidEnvelope','DisplayGraphicOnly']:
        obj=doc.getObject(name); obj.ViewObject.Visibility=True
        obj.ViewObject.ShapeColor=(.34,.38,.43)
        obj.ViewObject.LineColor=(.20,.23,.27)
    for name in ['RearEnvelope','RearLidEnvelope']:
        doc.getObject(name).ViewObject.DisplayMode='Shaded'
    for name in ['SourceMesh2','SourceMesh3']:
        doc.getObject(name).ViewObject.ShapeColor=(.73,.75,.78)
    doc.DisplayGraphicOnly.ViewObject.ShapeColor=(.025,.035,.045)
    view=Gui.activeDocument().activeView()
    if hasattr(view,'setAnimationEnabled'):
        view.setAnimationEnabled(False)
    view.setCameraType('Orthographic')
    cameras={}
    def capture(filename):
        view.fitAll(); Gui.updateGui()
        view.saveImage(str(out/filename),1600,1200,'White')
        cameras[filename]=list(view.getViewDirection())
    view.viewAxonometric(); view.fitAll(); Gui.updateGui()
    capture('s1-exterior.png')
    view.viewRight(); view.fitAll(); Gui.updateGui()
    capture('s1-side.png')
    doc.RearLidEnvelope.ViewObject.Visibility=False
    doc.RearEnvelope.ViewObject.Transparency=75
    for name,rgb in [('ProtectedBatteryAllocation',(1.0,.64,.12)),
                     ('SpeakerAllocation',(.18,.55,.85)),('MotorAllocation',(.62,.32,.82))]:
        obj=doc.getObject(name); obj.ViewObject.ShapeColor=rgb
        obj.ViewObject.Visibility=True
    view.viewBottom(); view.fitAll(); Gui.updateGui()
    capture('s1-layout.png')
    # Leave the saved source in a readable open-rear review view.
    view.setCameraOrientation(App.Rotation(App.Vector(0,0,-1),App.Vector(1,-1,1)).Q)
    view.fitAll(); Gui.updateGui()
    capture('s1-open.png')
    report={'status':'ok','gui_rendered':True,
        'images':['s1-exterior.png','s1-side.png','s1-layout.png','s1-open.png'],
        'camera_view_directions':cameras,
        'display_xy_is_styling_only':True,'glass_z_is_conditional':True,
        'print_release':False}
    (out/'visual-report.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    App.closeDocument(doc.Name)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--freecad',required=True,type=Path)
    parser.add_argument('--out',required=True,type=Path)
    args=parser.parse_args()
    out=args.out.resolve(strict=True)
    macro=out/'RenderS1.FCMacro'
    result=out/'visual-report.json'
    if macro.exists() or result.exists():
        raise FileExistsError('Preserve previous render; choose a fresh output')
    script=Path(__file__).resolve()
    macro.write_text(
        'from pathlib import Path\nimport traceback\nimport FreeCADGui as Gui\n'
        'try: from PySide import QtCore\nexcept ImportError: from PySide6 import QtCore\n'
        'Gui.getMainWindow().hide()\n'
        'try:\n    namespace={"__name__":"render_native"}\n'
        '    script=Path('+repr(str(script))+')\n'
        '    exec(compile(script.read_text(encoding="utf-8"),str(script),"exec"),namespace)\n'
        '    namespace["render"]('+repr({'out':str(out)})+')\n'
        'except Exception:\n    Path('+repr(str(out/'render-error.txt'))+
        ').write_text(traceback.format_exc(),encoding="utf-8")\n'
        'finally:\n    QtCore.QTimer.singleShot(0,QtCore.QCoreApplication.quit)\n',encoding='utf-8')
    opts={}
    if hasattr(subprocess,'STARTUPINFO'):
        startup=subprocess.STARTUPINFO(); startup.dwFlags=subprocess.STARTF_USESHOWWINDOW
        startup.wShowWindow=0; opts['startupinfo']=startup
    with (out/'render.log').open('x',encoding='utf-8') as log:
        proc=subprocess.run([str(args.freecad.resolve(strict=True)),'-u',str(out/'render-user.cfg'),str(macro)],
            stdout=log,stderr=subprocess.STDOUT,text=True,encoding='utf-8',errors='replace',timeout=180,**opts)
    data=json.loads(result.read_text(encoding='utf-8')) if result.exists() else {}
    if proc.returncode or data.get('status')!='ok' or not all((out/p).stat().st_size>1000 for p in data['images']):
        raise RuntimeError('Render failed; inspect render log/error')
    print(json.dumps(data))


if __name__=='__main__':
    main()
