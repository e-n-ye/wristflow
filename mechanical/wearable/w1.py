"""FreeCAD W1 wearable enclosure review. Explicit local archive, fresh output.

The source cap is windowed to retain its peripheral mounts; the new rear wall,
carrier, closure and cover form separate native shapes. No physical work or
manufacturing release is performed. Edit JSON then rebuild in a fresh folder.
"""
import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import subprocess
import traceback
from zipfile import ZipFile


def launch():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--freecadcmd', required=True, type=Path)
    parser.add_argument('--source-zip', required=True, type=Path)
    parser.add_argument('--out', required=True, type=Path)
    args = parser.parse_args()
    spec = Path(__file__).with_name('w1.json').resolve()
    cfg = json.loads(spec.read_text(encoding='utf-8'))
    source = args.source_zip.resolve(strict=True)
    if hashlib.sha256(source.read_bytes()).hexdigest() != cfg['source_zip_sha256']:
        raise ValueError('Source archive hash mismatch')
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=False)
    request = out / 'request-local.json'
    request.write_text(json.dumps({'source': str(source), 'spec': str(spec), 'out': str(out)}, ensure_ascii=False), encoding='utf-8')
    env = os.environ.copy()
    env['WF_W1_REQUEST'] = str(request)
    with (out / 'build.log').open('x', encoding='utf-8') as log:
        proc = subprocess.run([str(args.freecadcmd.resolve(strict=True)), str(Path(__file__).resolve())],
                              input='', stdout=log, stderr=subprocess.STDOUT, env=env,
                              text=True, encoding='utf-8', errors='replace', timeout=900)
    report = json.loads((out / 'w1-report.json').read_text(encoding='utf-8'))
    if proc.returncode or report.get('status') != 'ok':
        raise RuntimeError('W1 failed; inspect build.log and w1-report.json')
    print(json.dumps(report, ensure_ascii=False))


def build(req):
    import FreeCAD as App
    import Mesh
    import Part
    cfg = json.loads(Path(req['spec']).read_text(encoding='utf-8'))
    d = cfg['dimensions_mm']
    out = Path(req['out'])
    if hashlib.sha256(Path(req['source']).read_bytes()).hexdigest() != cfg['source_zip_sha256']:
        raise ValueError('Native source archive mismatch')
    ref = json.loads(Path(__file__).with_name('parameters.json').read_text(encoding='utf-8'))
    cx, cy = -30.94926, 20.70537
    core_z = d['screen_rear_z_candidate'] - d['core_thickness_reference'] - d['board_gap_measured']
    glass_z = core_z + d['glass_to_core_rear_measured']
    tray_front = core_z - d['electronics_height_measured_difference'] - d['electronics_to_tray_proposal']
    tray_back = tray_front - d['tray_thickness_proposal']
    cell_front = tray_back - d['insulation_proposal']
    cell_back = cell_front - d['battery_full_package_allocation_z']
    lid_inner = cell_back - d['closed_lid_battery_gap_proposal']
    lid_back = lid_inner - d['lid_thickness_proposal']
    doc = App.newDocument('WristFlow_W1_Review')
    doc.Label = 'WristFlow W1 / 现硬件穿戴结构草案'
    groups = {}
    for name, label in [('Structure', '01 外壳与可拆后盖'), ('Hardware', '02 原板屏与电池占位'),
                        ('Fasteners', '03 紧固件提案'), ('References', '04 接口与待核空间'),
                        ('Appearance', '05 显示与表带示意')]:
        g = doc.addObject('App::DocumentObjectGroup', name)
        g.Label = label
        groups[name] = g
    def feat(name, shape, label, note, group='Structure'):
        obj = doc.addObject('Part::Feature', name)
        obj.Shape = shape
        obj.Label = label
        obj.addProperty('App::PropertyString', 'EvidenceNote', 'Evidence')
        obj.EvidenceNote = note
        groups[group].addObject(obj)
        return obj
    def box(w, l, h, x, y, z):
        return Part.makeBox(w, l, h, App.Vector(x-w/2, y-l/2, z))
    def cylinder(r, h, x, y, z):
        return Part.makeCylinder(r, h, App.Vector(x, y, z))
    def rounded_wire(w, l, r, x, y, z):
        # Analytic perimeter, clockwise from lower straight edge.
        pts = [(x-w/2+r,y-l/2),(x+w/2-r,y-l/2),(x+w/2,y-l/2+r),
               (x+w/2,y+l/2-r),(x+w/2-r,y+l/2),(x-w/2+r,y+l/2),
               (x-w/2,y+l/2-r),(x-w/2,y-l/2+r)]
        edges=[]
        for i in range(0,8,2):
            a,b,c = pts[i],pts[(i+1)%8],pts[(i+2)%8]
            edges.append(Part.makeLine(App.Vector(*a,z),App.Vector(*b,z)))
            centre=[(x+w/2-r,y-l/2+r),(x+w/2-r,y+l/2-r),
                    (x-w/2+r,y+l/2-r),(x-w/2+r,y-l/2+r)][i//2]
            midangle=[-45,45,135,225][i//2]
            mid=App.Vector(centre[0]+r*math.cos(math.radians(midangle)),centre[1]+r*math.sin(math.radians(midangle)),z)
            edges.append(Part.Arc(App.Vector(*b,z),mid,App.Vector(*c,z)).toShape())
        return Part.Wire(edges)
    def rounded(w,l,r,h,x,y,z):
        return Part.Face(rounded_wire(w,l,r,x,y,z)).extrude(App.Vector(0,0,h))
    # Source meshes remain private, original coordinates retained.
    names=['外壳.stl','底部外壳.stl','V0.2黄山派-按钮其一.stl','V0.2黄山派-按钮其二.stl','上横杆.stl','下横杆.stl']
    meshes={}
    source_dir=out/'private-source'
    source_dir.mkdir()
    with ZipFile(req['source']) as archive:
        for i,name in enumerate(names):
            p=source_dir/name
            p.write_bytes(archive.read(name))
            mesh=Mesh.Mesh(str(p))
            meshes[name]=mesh
            obj=doc.addObject('Mesh::Feature','Source'+str(i))
            obj.Mesh=mesh
            obj.Label=name+' / 原接口参照'
            groups['References'].addObject(obj)
    cap=Part.Shape()
    cap.makeShapeFromMesh(meshes['底部外壳.stl'].Topology,.02)
    cap=Part.makeSolid(cap).removeSplitter()
    print('W1 source cap converted',flush=True)
    if not cap.isValid():
        raise ValueError('Source cap conversion invalid')
    contour=max(cap.slice(App.Vector(0,0,1),-4.1),key=lambda w:w.BoundBox.XLength*w.BoundBox.YLength)
    def perimeter(z, ix=0, iy=0):
        m=App.Matrix()
        m.A11=(contour.BoundBox.XLength-2*ix)/contour.BoundBox.XLength
        m.A22=(contour.BoundBox.YLength-2*iy)/contour.BoundBox.YLength
        m.A14=cx*(1-m.A11)
        m.A24=cy*(1-m.A22)
        m.A34=z+4.1
        return contour.transformGeometry(m)
    upper_z=-4.5
    taper_z=lid_inner+3.4
    outer_wires=[perimeter(upper_z),perimeter(taper_z),perimeter(lid_inner,d['rear_edge_inset_x_proposal'],d['rear_edge_inset_y_proposal'])]
    outer=Part.makeLoft(outer_wires,True,True)
    inner_wires=[]
    for w in outer_wires:
        offset=w.makeOffset2D(-d['wall_proposal'])
        if len(offset.Wires)!=1:
            raise ValueError('Ambiguous interior contour')
        inner_wires.append(offset.Wires[0])
    interior=Part.makeLoft(inner_wires,True,True)
    walls=outer.cut(interior)
    print('W1 contour walls created',flush=True)
    window=box(24.0,38.0,12.0,cx,23.5,-7.0)
    mounting=cap.cut(window)
    # Plate connects to the retained peripheral floor/rails, not to ICs.
    tray=rounded(29.6,36.0,1.6,d['tray_thickness_proposal'],cx,d['battery_centre_y_proposal'],tray_back)
    # Small service slots at the ends are outside the cell allocation.
    for yy in [5.2,42.5]:
        mounting=mounting.cut(box(8.0,1.2,6.0,cx,yy,-6.0))
    # Low side locators: support/retention is completed by the closed rear lid.
    locators=[]
    for sx in [-1,1]:
        x=cx+sx*11.65
        locators.append(box(1.0,34.0,3.0,x,d['battery_centre_y_proposal'],tray_back-3.0))
    for yy in [d['battery_centre_y_proposal']-18.2,d['battery_centre_y_proposal']+18.2]:
        locators.append(box(20.0,1.0,3.0,cx,yy,tray_back-3.0))
    body=mounting.fuse(walls).fuse(tray)
    for s in locators:
        body=body.fuse(s)
    # Four closure bosses, placed outside the reserved cell and source mount axes.
    closure=[]
    for sx in [-1,1]:
        for yy in [d['closure_boss_y1_proposal'],d['closure_boss_y2_proposal']]:
            x=cx+sx*d['closure_boss_x_offset_proposal']
            closure.append((x,yy))
            boss=cylinder(d['closure_boss_radius_proposal'],-5.35-lid_inner,x,yy,lid_inner)
            web=box(4.2,2.0,-5.35-lid_inner,cx+sx*17.0,yy,lid_inner)
            body=body.fuse(boss).fuse(web.common(outer))
    # Low rear bevel follows source contour; flat contact face is smaller.
    rear_outer=perimeter(lid_inner,d['rear_edge_inset_x_proposal'],d['rear_edge_inset_y_proposal'])
    rear_bottom=perimeter(lid_back,d['rear_edge_inset_x_proposal']+.6,d['rear_edge_inset_y_proposal']+.6)
    lid=Part.makeLoft([rear_bottom,rear_outer],True,True)
    lip_inset=d['wall_proposal']+d['lid_radial_fit_proposal']
    lip_outer=perimeter(lid_inner,d['rear_edge_inset_x_proposal']+lip_inset,d['rear_edge_inset_y_proposal']+lip_inset)
    lip_inner=perimeter(lid_inner,d['rear_edge_inset_x_proposal']+lip_inset+.8,d['rear_edge_inset_y_proposal']+lip_inset+.8)
    lip=Part.Face(lip_outer).cut(Part.Face(lip_inner)).extrude(App.Vector(0,0,d['lid_locating_lip_height_proposal']))
    # The long-axis cell approaches the rounded antenna-end corners. Interrupt
    # the locating lip there instead of letting the lip press on the package.
    lip=lip.cut(box(d['battery_full_package_allocation_x']+.8,d['battery_full_package_allocation_y']+.8,
                    d['lid_locating_lip_height_proposal']+.1,cx,d['battery_centre_y_proposal'],lid_inner))
    lid=lid.fuse(lip)
    screws=[]
    for i,(x,y) in enumerate(closure):
        body=body.cut(cylinder(d['closure_pilot_radius_proposal'],d['closure_pilot_depth_proposal'],x,y,lid_inner-.001))
        lid=lid.cut(cylinder(d['closure_boss_radius_proposal']+.3,d['lid_locating_lip_height_proposal']+.02,x,y,lid_inner))
        lid=lid.cut(cylinder(d['closure_clearance_radius_proposal'],d['lid_thickness_proposal']+2,x,y,lid_back-.01))
        lid=lid.cut(Part.makeCone(d['closure_countersink_radius_proposal'],d['closure_clearance_radius_proposal'],.9,App.Vector(x,y,lid_back-.001)))
        screw=cylinder(.95,d['closure_screw_length_proposal']-.9,x,y,lid_back+.9).fuse(Part.makeCone(2.0,.95,.9,App.Vector(x,y,lid_back+.02)))
        screws.append(feat('ClosureScrew'+str(i+1),screw,'M2×6 后盖螺钉 / 提案','Nominal unthreaded envelope; screw specification and printed-thread engagement need qualification','Fasteners'))
    # Retained cap holes require long-tool access from the open rear.
    source_axes=[(-42.13692,2.47623),(-19.76156,2.47623),(-46.32661,32.78569),(-15.57187,32.78569)]
    tool_paths=[]
    for i,(x,y) in enumerate(source_axes):
        # Tool passage ends below the original head bearing plane. Keep the
        # ring above the1.8mm head and its source floor contact intact.
        access=cylinder(2.0,-6.662653-lid_inner,x,y,lid_inner)
        body=body.cut(access)
        # Source cap holes are preserved; illustrative head below original floor.
        head=cylinder(1.8,1.1,x,y,-6.662653)
        shaft=cylinder(.95,9.0,x,y,-5.562653)
        body=body.cut(head)
        feat('MountScrew'+str(i+1),head.fuse(shaft),'原接口 M2×9 / 参考','Source listing only; actual head and engagement into silver spacer not confirmed','Fasteners')
        tool_paths.append(feat('DriverPath'+str(i+1),access,'原安装孔工具路径 / 待核','Nominal 4mm-diameter tool corridor, not a selected screwdriver','References'))
    # Wire tunnel to the battery lead end, with no cut through the support plate.
    wire_slot=box(3.0,7.0,3.0,cx+13.8,39.0,tray_back-3.0)
    body=body.cut(wire_slot).removeSplitter()
    lid=lid.removeSplitter()
    print('W1 housing, tray and closure created',flush=True)
    body_obj=feat('RearHousing',body,'后壳主体 / 托架与固定座','Retains source peripheral mounts, windows original floor; integrated tray transfers load to housing. Source attachment/load path still requires V1.1 fit check')
    lid_obj=feat('RearCover',lid,'可拆后盖 / 闭盖限位','Four screws and locating lip; closed cover limits cell rearward travel with proposed0.5mm space. No seal/waterproof claim')
    cell_x,c_y=cx,d['battery_centre_y_proposal']
    battery=feat('BatteryBody',box(d['battery_body_upper_x'],d['battery_body_upper_y'],d['battery_body_upper_z'],cell_x,c_y,cell_front-d['battery_body_upper_z']),
                 '500mAh 电池本体上限 21×34×10','Current cell measured8.92mm; vendor body upper10mm used here; source package/lead options remain unqualified','Hardware')
    allocation=feat('BatteryPackageAllocation',box(d['battery_full_package_allocation_x'],d['battery_full_package_allocation_y'],d['battery_full_package_allocation_z'],cell_x,c_y,cell_back),
                    '完整电池暂留 22×35×10.6 / 非供货尺寸','Design reservation, not verified product package; positive clearance must be checked with actual leads and cell','References')
    feat('Insulation',box(21.2,34.2,d['insulation_proposal'],cell_x,c_y,cell_front),'绝缘片 / 材料与厚度提案','No insulation rating or full protection qualification','Hardware')
    # Reconstruct the official outline without scaling, as in the A0 reference.
    tx,ty=ref['parameters']['RigidFitTX'][0],ref['parameters']['RigidFitTY'][0]
    edges=[]
    for cmd in ref['board_reference']['outline']:
        if cmd[0]=='M':
            start=App.Vector(cmd[1]*.0254+tx,cmd[2]*.0254+ty,0)
            continue
        end=App.Vector(cmd[-2]*.0254+tx,cmd[-1]*.0254+ty,0)
        if cmd[0]=='L':edges.append(Part.makeLine(start,end))
        else:
            a=math.radians(cmd[1]); dv=end-start
            cc=(start+end)*.5+App.Vector(-dv.y,dv.x,0)*(1/(2*math.tan(a/2)))
            v=start-cc
            mid=cc+App.Vector(v.x*math.cos(a/2)-v.y*math.sin(a/2),v.x*math.sin(a/2)+v.y*math.cos(a/2),0)
            edges.append(Part.Arc(start,mid,end).toShape())
        start=end
    face=Part.Face(Part.Wire(edges))
    for hx,hy in ref['board_reference']['screen_mounts_mm']:
        face=face.cut(Part.Face(Part.Wire([Part.makeCircle(1.25,App.Vector(hx+tx,hy+ty,0))])))
    def board_at(z,h,name,label):
        f=face.copy();f.translate(App.Vector(0,0,z))
        return feat(name,f.extrude(App.Vector(0,0,h)),label,'Official V1.2 outline only, not the actual V1.1 outline/components','Hardware')
    core=board_at(core_z,d['core_thickness_reference'],'CorePCB','主板 / V1.2外廓参照')
    screen=board_at(d['screen_rear_z_candidate'],1.0000234,'ScreenPCB','屏幕板 / V1.2外廓参照')
    for i,(hx,hy) in enumerate(ref['board_reference']['screen_mounts_mm']):
        x,y=hx+tx,hy+ty
        feat('SilverSpacer'+str(i+1),cylinder(2.175,d['board_gap_measured'],x,y,core_z+d['core_thickness_reference']),
             '原银色板间支柱 / 保留','Existing4.84mm clear gap retained; axis mismatch to official reference and source mounts not erased','Hardware')
    # CN3 conservative reference at its recorded footprint; no other body
    # gets to use a filled4.78mm layer as physical component geometry.
    cn3=feat('CN3Reference',box(19.05,3.0,4.78,-31.2045,8.49196,core_z-4.78),
             'CN3／跳帽参考包络 / 待实测','Silkscreen XY with global4.78mm height is a conservative local reference, not complete pin/cap geometry','Hardware')
    module=feat('ModuleReference',box(18.0,27.9,2.0,cx,27.39,core_z-2.0),
                '中央模组 / 2mm仅旧目测','Visual reference only; not a measured full component map','Hardware')
    antenna=feat('AntennaReservation',box(35.111,10.0,40.0,cx,d['antenna_y_start_provisional']+5,core_z-40),
                 '暂定天线保留带 / 非正式RF标准','Battery intersects this old provisional band. Disclosure and later same-configuration RF comparison required','References')
    # Styling-only glass fills the illustrative front stack. Its front Z is
    # tied to the same candidate/measurement used in the thickness report.
    graphic_h=glass_z-10.237347
    glass=feat('GlassIllustration',rounded(d['display_graphic_x_illustration'],d['display_graphic_y_illustration'],3.6,graphic_h,cx,cy,glass_z-graphic_h),
               '玻璃显示外观 / XY与厚度示意','Front Z follows measured board stack plus candidate mounting plane. XY/stack shape are not physical glass dimensions','Appearance')
    # Separate rear viewing zones for still-unselected speaker and motor.
    audio=feat('AudioStudyZone',box(29.0,18.0,4.0,cx,17.0,lid_inner+.2),
               '声振空间研究 / 尚无选定器件','Overlaps central cell area; is a diagnostic volume, not an installed speaker/motor or qualified cavity','References')
    # Simple strap surfaces communicate the whole-watch silhouette only.
    for sign,label in [(-1,'下'),(1,'上')]:
        y0=cy+sign*24.0
        levels=[(y0,2.0),(y0+sign*9.0,-4.0),(y0+sign*23.0,-10.0),(y0+sign*44.0,-10.0)]
        wires=[]
        for yy,zz in levels:
            pts=[App.Vector(cx-11,yy,zz),App.Vector(cx+11,yy,zz),App.Vector(cx+11,yy,zz-1.8),App.Vector(cx-11,yy,zz-1.8)]
            wires.append(Part.makePolygon(pts+[pts[0]]))
        feat('StrapIllustration'+('Upper' if sign==1 else 'Lower'),Part.makeLoft(wires,True,False),label+'表带 / 仅外观示意','Not a verified band connector, wrist fit or selected size group','Appearance')
    # Dimensions remain readable in the saved model; rebuild required after edits.
    sheet=doc.addObject('Spreadsheet::Sheet','Dimensions')
    sheet.Label='尺寸与依据 / 修改JSON后重建'
    for row,(key,value) in enumerate(d.items(),1):
        sheet.set('A'+str(row),key);sheet.set('B'+str(row),str(value))
    sheet.setColumnWidth('A',340);sheet.setColumnWidth('B',110)
    checks=[]
    def check_pair(a,b):
        v=a.Shape.common(b.Shape).Volume
        checks.append({'a':a.Name,'b':b.Name,'common_mm3':v,'pass':v<.001})
    for a,b in [(body_obj,lid_obj),(body_obj,battery),(lid_obj,battery),(body_obj,allocation),(lid_obj,allocation),(battery,cn3),(body_obj,core),(body_obj,screen)]:
        check_pair(a,b)
    # Closure shafts have intended engagement in the body, so don't classify
    # those intersections as collision failures.
    shapes={o.Name:{'valid':o.Shape.isValid(),'solids':len(o.Shape.Solids),'volume_mm3':o.Shape.Volume} for o in [body_obj,lid_obj,battery,core,screen]}
    doc.recompute()
    print('W1 reference components created, saving',flush=True)
    model=out/'WristFlow_W1_REVIEW.FCStd'
    doc.saveAs(str(model))
    Part.makeCompound([body_obj.Shape,lid_obj.Shape]).exportStep(str(out/'W1-structure-review.step'))
    App.closeDocument(doc.Name)
    reopened=App.openDocument(str(model))
    reopened_valid=all(reopened.getObject(name).Shape.isValid() for name in shapes)
    App.closeDocument(reopened.Name)
    required=all(s['valid'] and s['solids']==1 for s in shapes.values()) and reopened_valid and all(c['pass'] for c in checks)
    report={'status':'ok' if required else 'failed','model_file':model.name,'freecad_version':list(App.Version()),
            'scope':'W1 structural draft, not manufacturing or physical assembly release',
            'shape_checks':shapes,'collision_checks':checks,'native_reopen_valid':reopened_valid,
            'source_front_xy_mm':[meshes['外壳.stl'].BoundBox.XLength,meshes['外壳.stl'].BoundBox.YLength],
            'glass_to_cover_outer_mm':glass_z-lid_back,'core_rear_z_candidate_mm':core_z,'glass_front_z_candidate_mm':glass_z,
            'tray_front_z_mm':tray_front,'cell_front_z_mm':cell_front,'lid_inner_z_mm':lid_inner,'lid_outer_z_mm':lid_back,
            'battery_orientation':'21mm across X,34mm along Y; full-package design reservation22x35x10.6',
            'source_peripheral_cap_mounts_retained':True,'original_cap_full_floor_retained':False,
            'board_gap_retained_mm':d['board_gap_measured'],'battery_current_height_mm':d['battery_current_measured_z'],
            'closure_screw_count':4,'source_mount_screw_count':4,
            'warnings':['Battery overlaps provisional antenna band; no official RF limit or actual RF acceptance',
                        'Source-cap-to-PCB fastening/contact and M2x9 engagement require actual V1.1 fit',
                        'Full battery package/lead reservation is provisional; user23-24mm is an estimate',
                        'Glass XY/thickness and straps are styling references, not measured interfaces',
                        'No speaker/motor placement selected; audio diagnostic volume overlaps cell',
                        'FPC, full mating plugs, tool geometry, strength, mass and wear require physical closure'],
            'print_release':False,'wear_release':False,'hardware_operated':False}
    (out/'w1-report.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')


if os.environ.get('WF_W1_REQUEST'):
    if os.environ.get('WF_W1_STARTED'):
        print('W1 native script already invoked in this process; preserve its first result',flush=True)
    else:
        os.environ['WF_W1_STARTED']='1'
        req=json.loads(Path(os.environ['WF_W1_REQUEST']).read_text(encoding='utf-8'))
        try:
            build(req)
        except Exception:
            (Path(req['out'])/'w1-report.json').write_text(json.dumps({'status':'error','traceback':traceback.format_exc()},indent=2),encoding='utf-8')
            raise
elif __name__=='__main__':
    launch()
