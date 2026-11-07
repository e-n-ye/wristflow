"""Build a same-outline S1 envelope study, never a manufacturing model.

Run with ordinary Python and explicit FreeCADCmd/local source ZIP/new output.
Source mounting geometry remains reference-only: S1 deliberately replaces the
old cap/floor/posts. A native envelope check does not verify those new supports.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import traceback
from zipfile import ZipFile


def launch():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--freecadcmd',required=True,type=Path)
    parser.add_argument('--source-zip',required=True,type=Path)
    parser.add_argument('--out',required=True,type=Path)
    parser.add_argument('--spec',type=Path,default=Path(__file__).with_name('proposal-s1.json'))
    args=parser.parse_args()
    spec=args.spec.resolve(strict=True)
    cfg=json.loads(spec.read_text(encoding='utf-8'))
    source=args.source_zip.resolve(strict=True)
    if hashlib.sha256(source.read_bytes()).hexdigest()!=cfg['source_zip_sha256']:
        raise ValueError('Unrecognized source archive')
    out=args.out.resolve()
    out.mkdir(parents=True,exist_ok=False)
    request=out/'request-local.json'
    request.write_text(json.dumps({'source':str(source),'spec':str(spec),'out':str(out)},ensure_ascii=False),encoding='utf-8')
    env=os.environ.copy(); env['WF_S1_REQUEST']=str(request)
    with (out/'build.log').open('x',encoding='utf-8') as log:
        proc=subprocess.run([str(args.freecadcmd.resolve(strict=True)),str(Path(__file__).resolve())],
            input='',stdout=log,stderr=subprocess.STDOUT,text=True,encoding='utf-8',errors='replace',env=env,timeout=600)
    report=json.loads((out/'proposal-report.json').read_text(encoding='utf-8'))
    if proc.returncode or report.get('status')!='ok':
        raise RuntimeError('S1 build failed; inspect structured report/log')
    print(json.dumps(report,ensure_ascii=False))


def native_build(req):
    import FreeCAD as App
    import Mesh
    import Part
    cfg=json.loads(Path(req['spec']).read_text(encoding='utf-8'))
    out=Path(req['out'])
    if hashlib.sha256(Path(req['source']).read_bytes()).hexdigest()!=cfg['source_zip_sha256']:
        raise ValueError('Native source hash mismatch')
    study_id=cfg.get('study_id','S1')
    if not study_id.isalnum():
        raise ValueError('Study identifier must be alphanumeric')
    doc=App.newDocument('WristFlow_'+study_id+'_Conditional_Proposal')
    def feature(name,shape,note):
        obj=doc.addObject('PartDesign::Feature',name)
        obj.Shape=shape
        obj.addProperty('App::PropertyString','EvidenceNote'); obj.EvidenceNote=note
        return obj
    names=['外壳.stl','底部外壳.stl','V0.2黄山派-按钮其一.stl','V0.2黄山派-按钮其二.stl','上横杆.stl','下横杆.stl']
    source_dir=out/'private-source'; source_dir.mkdir()
    meshes={}
    with ZipFile(req['source']) as archive:
        for i,name in enumerate(names):
            path=source_dir/name; path.write_bytes(archive.read(name))
            mesh=Mesh.Mesh(str(path)); meshes[name]=mesh
            obj=doc.addObject('Mesh::Feature','SourceMesh'+str(i)); obj.Mesh=mesh
            obj.Label=name+' / source reference'
    cap=Part.Shape(); cap.makeShapeFromMesh(meshes['底部外壳.stl'].Topology,.02)
    cap=Part.makeSolid(cap).removeSplitter()
    # Use the source perimeter, not a wider box. At this section the source
    # has one outer wire plus holes, so choose by enclosed bounding area.
    wires=cap.slice(App.Vector(0,0,1),-4.1)
    contour=max(wires,key=lambda w:w.BoundBox.XLength*w.BoundBox.YLength)
    outer=Part.Face(contour)
    inner_wire=contour.makeOffset2D(-cfg['wall_proposal_mm'])
    if len(inner_wire.Wires)!=1:
        raise ValueError('Ambiguous inward offset')
    inner=Part.Face(inner_wire.Wires[0])
    # Source position is an unconfirmed installation datum. Formula keeps
    # measured board-to-glass thickness separate from that datum.
    front=cfg['pcb_rear_z_hypothesis_mm']-cfg['electronics_height_conservative_mm']-cfg['independent_support_allowance_mm']
    opening=front-cfg['battery_pack_allocation_mm'][2]-cfg['rear_clearance_mm']
    lid_z=opening-cfg['lid_thickness_proposal_mm']
    joint=-4.062653
    def at(face,z):
        result=face.copy(); result.translate(App.Vector(0,0,z-(-4.1))); return result
    full=at(outer,opening).extrude(App.Vector(0,0,joint-opening))
    void=at(inner,opening-.01).extrude(App.Vector(0,0,joint-opening+.02))
    housing=feature('RearEnvelope',full.cut(void),'Same source-derived contour; no mounting tabs/fasteners or wire paths yet; not a production housing')
    lid=feature('RearLidEnvelope',at(outer,lid_z).extrude(App.Vector(0,0,cfg['lid_thickness_proposal_mm'])),
        'Unperforated removable-cover envelope; no screw engagement or seal design')
    def box(name,size,centre):
        x,y=centre; w,l,h=size
        return feature(name,Part.makeBox(w,l,h,App.Vector(x-w/2,y-l/2,front-h)),
            'Reserved installation body envelope only; exact package/leads/attachment not qualified')
    battery=box('ProtectedBatteryAllocation',cfg['battery_pack_allocation_mm'],cfg['battery_centre_xy_mm'])
    battery.Label='Battery body allocation / full installed package unverified'
    speaker=box('SpeakerAllocation',cfg['speaker_allocation_mm'],cfg['speaker_centre_xy_mm'])
    d,h=cfg['motor_allocation_mm']; mx,my=cfg['motor_centre_xy_mm']
    motor=feature('MotorAllocation',Part.makeCylinder(d/2,h,App.Vector(mx,my,front-h)),
        'Existing motor with provisional dimensional allowance; adhesive/leads/retention unverified')
    cavity=at(inner,opening).extrude(App.Vector(0,0,joint-opening))
    antenna=Part.makeBox(35.111,10,40,App.Vector(cfg['case_centre_xy_mm'][0]-35.111/2,
        cfg['antenna_strip_y_start_mm_provisional'],cfg['pcb_rear_z_hypothesis_mm']-40))
    feature('AntennaReservation',antenna,'A0 provisional strip only; not official RF clearance')
    checks=[]
    for component in [battery,speaker,motor]:
        outside=component.Shape.cut(cavity).Volume
        checks.append({'check':'component_inside_rear_envelope','body':component.Name,'outside_mm3':outside,'pass':outside<.001})
        intrusion=component.Shape.common(antenna).Volume
        checks.append({'check':'provisional_antenna_strip','body':component.Name,'common_mm3':intrusion,'pass':intrusion<.001})
    for a,b in [(battery,speaker),(battery,motor),(speaker,motor)]:
        volume=a.Shape.common(b.Shape).Volume
        checks.append({'check':'body_pair','a':a.Name,'b':b.Name,'common_mm3':volume,'pass':volume<.001})
    shapes={o.Name:{'valid':o.Shape.isValid(),'solids':len(o.Shape.Solids)} for o in [housing,lid,battery,speaker,motor]}
    # Acoustic room is calculated only as unoccupied volume, not a designed
    # sealed rear chamber, enclosure tuning or proof of rated SPL.
    audio_rear_plane=front-cfg['speaker_allocation_mm'][2]-.3
    audio_region=Part.makeBox(36,12,audio_rear_plane-opening,
        App.Vector(cfg['case_centre_xy_mm'][0]-18,-.2,opening))
    audio_free=audio_region.common(cavity).cut(battery.Shape).cut(speaker.Shape).cut(motor.Shape)
    feature('AcousticVolumeStudy',audio_free,'Unoccupied lower-region volume, not a sealed designed 1cc chamber; ribs/fasteners/ports extra')
    # XY remains illustrative. Its front Z must use the same conditional
    # board datum as the thickness calculation, exposing the unresolved step
    # above the old frame instead of making the concept look thinner.
    glass_z=cfg['pcb_rear_z_hypothesis_mm']+cfg['glass_to_pcb_measured_mm']
    display=Part.makeBox(32.4,39.5,.12,App.Vector(cfg['case_centre_xy_mm'][0]-16.2,
        cfg['case_centre_xy_mm'][1]-19.75,glass_z-.12))
    feature('DisplayGraphicOnly',display,'Illustrative glass XY/thickness only; front Z follows conditional PCB datum plus measured 11.32mm. Seating/support unresolved')
    doc.recompute()
    model=out/('WristFlow_'+study_id+'_CONCEPT_NOT_FOR_PRINTING.FCStd')
    doc.saveAs(str(model))
    # STEP contains proposed envelope geometry only, never a print release.
    Part.export([housing,lid],str(out/'S1-envelope-only.step'))
    free_audio_volume=audio_free.Volume
    case_material_volume=housing.Shape.Volume+lid.Shape.Volume
    App.closeDocument(doc.Name)
    reopened=App.openDocument(str(model))
    reopened_ok=all(reopened.getObject(name).Shape.isValid() and len(reopened.getObject(name).Shape.Solids)==1 for name in shapes)
    model_glass_to_lid=reopened.DisplayGraphicOnly.Shape.BoundBox.ZMax-reopened.RearLidEnvelope.Shape.BoundBox.ZMin
    App.closeDocument(reopened.Name)
    thickness=cfg['glass_to_pcb_measured_mm']+cfg['electronics_height_conservative_mm']+cfg['independent_support_allowance_mm']+cfg['battery_pack_allocation_mm'][2]+cfg['rear_clearance_mm']+cfg['lid_thickness_proposal_mm']
    passed=all(c['pass'] for c in checks) and reopened_ok and all(s['valid'] and s['solids']==1 for s in shapes.values()) and abs(model_glass_to_lid-thickness)<1e-6
    report={'status':'ok' if passed else 'failed','scope':'Source-section rear envelope proposal, not assembly or manufacturing validation',
        'study_id':study_id,'model_file':model.name,
        'freecad_version':list(App.Version()),'shape_checks':shapes,'checks':checks,
        'modelled_envelope_checks_pass':all(c['pass'] for c in checks),
        'native_reopen_valid':reopened_ok,
        'rear_contour_bbox_xy_mm':[outer.BoundBox.XLength,outer.BoundBox.YLength],
        'source_front_bbox_xy_mm':[meshes['外壳.stl'].BoundBox.XLength,meshes['外壳.stl'].BoundBox.YLength],
        'conditional_glass_to_lid_mm':thickness,'model_glass_to_lid_mm':model_glass_to_lid,
        'glass_front_z_mm':glass_z,'battery_front_z_mm':front,'rear_lid_outer_z_mm':lid_z,
        'case_material_volume_mm3':case_material_volume,
        'conditional_local_2mm_height_total_mm':thickness-cfg['electronics_height_conservative_mm']+2.0,
        'local_2mm_is_verified':False,
        'conditional_local_2mm_and_measured_battery_total_mm':thickness-cfg['electronics_height_conservative_mm']+2.0-cfg['battery_pack_allocation_mm'][2]+cfg.get('existing_battery_measured_thickness_mm',cfg['battery_pack_allocation_mm'][2]),
        'battery_allocation_scope':cfg.get('battery_allocation_scope','Unqualified protected-pack allocation, not a supplier product size'),
        'free_lower_region_volume_mm3':free_audio_volume,'sealed_acoustic_chamber_verified':False,
        'battery_pack_product_qualified':False,'source_cap_mounts_retained':False,
        'mount_replacement_authorized_as_design_only':True,
        'reference_glass_above_original_frame_mm':cfg['pcb_rear_z_hypothesis_mm']+cfg['glass_to_pcb_measured_mm']-10.437347,
        'display_graphic_xy_is_measured':False,'glass_front_z_follows_conditional_datum':True,
        'source_front_reuse_or_seam_fit_verified':False,
        'mass_measured':False,'wear_verified':False,'print_release':False,'purchase_release':False,
        'remaining':['Physical board/glass seating Z and replacement support/fastener design',
            'Protected battery product, PCM thresholds and complete package',
            'Full cable/FPC/connector envelopes, retention and assembly paths',
            'Sealed acoustic chamber, electrical output limit and sound test',
            'RF clearance verification, strap fit/retention, mass, strength and normal-load thermal tests',
            'Normal-use battery current/energy and staged actual wear validation']}
    (out/'proposal-report.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')


if os.environ.get('WF_S1_REQUEST'):
    req=json.loads(Path(os.environ['WF_S1_REQUEST']).read_text(encoding='utf-8'))
    try:
        native_build(req)
    except Exception:
        (Path(req['out'])/'proposal-report.json').write_text(json.dumps({'status':'error','traceback':traceback.format_exc()},indent=2),encoding='utf-8')
        raise
elif __name__=='__main__':
    launch()
