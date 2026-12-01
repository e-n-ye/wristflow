"""从三角面内法线抽样薄壁，保留装配坐标与斜面交点。"""

from math import ceil, floor

import MeshPart
import numpy as np
from vtkmodules.util.numpy_support import numpy_to_vtk, numpy_to_vtkIdTypeArray
from vtkmodules.vtkCommonCore import reference, vtkPoints
from vtkmodules.vtkCommonDataModel import vtkCellArray, vtkGenericCell, vtkPolyData, vtkStaticCellLocator

SPACING = 0.75
MAX_THICKNESS = 1.20
BIN_SIZE = 1.0


def sample_triangle(triangle):
    a, b, c = triangle
    divisions = max(1, ceil(max(np.linalg.norm(b - a), np.linalg.norm(c - a),
                                np.linalg.norm(c - b)) / SPACING))
    u, v = (b - a) / divisions, (c - a) / divisions
    for i in range(divisions):
        for j in range(divisions - i):
            yield a + (i + 1 / 3) * u + (j + 1 / 3) * v
            if i + j + 1 < divisions:
                yield a + (i + 2 / 3) * u + (j + 2 / 3) * v


def scan(shape):
    mesh = MeshPart.meshFromShape(Shape=shape, LinearDeflection=0.006, AngularDeflection=0.10, Relative=False)
    vertices, facets = mesh.Topology
    xyz = np.array([list(vertex) for vertex in vertices])
    indices = np.array(facets, dtype=np.int64)
    triangles = xyz[indices]
    normals = np.cross(triangles[:, 1] - triangles[:, 0], triangles[:, 2] - triangles[:, 0])
    lengths = np.linalg.norm(normals, axis=1)
    assert np.all(lengths > 0)
    normals /= lengths[:, None]
    points = vtkPoints()
    points.SetData(numpy_to_vtk(xyz, deep=True))
    cells = vtkCellArray()
    cells.SetData(numpy_to_vtkIdTypeArray(np.arange(0, 3 * len(indices) + 1, 3, dtype=np.int64), deep=True),
                  numpy_to_vtkIdTypeArray(indices.ravel(), deep=True))
    surface = vtkPolyData()
    surface.SetPoints(points)
    surface.SetPolys(cells)
    locator = vtkStaticCellLocator()
    locator.SetDataSet(surface)
    locator.BuildLocator()

    t, sub_id, cell_id = reference(0.0), reference(0), reference(0)
    hit, pcoords, cell = [0.0] * 3, [0.0] * 3, vtkGenericCell()
    count, bins = 0, {}
    for triangle, normal in zip(triangles, normals):
        for sample in sample_triangle(triangle):
            count += 1
            start = sample - 0.0001 * normal
            end = sample - (MAX_THICKNESS + 0.0001) * normal
            if not locator.IntersectWithLine(start, end, 1e-7, t, hit, pcoords, sub_id, cell_id, cell):
                continue
            opposite = float(normals[int(cell_id)] @ normal)
            if opposite >= -0.05:
                continue
            thickness = float(t) * MAX_THICKNESS + 0.0001
            # 公称 0.80／1.20 的网格浮点尾差归入其公称区间。
            if thickness > MAX_THICKNESS + 1e-5:
                continue
            band = "<0.8" if thickness < 0.8 - 1e-5 else "0.8-1.2"
            alignment = "opposed" if opposite <= -0.5 else "oblique"
            center = (sample + hit) / 2
            grid = tuple(floor(a / BIN_SIZE) for a in center)
            data = bins.setdefault((band, alignment, grid), {"count": 0, "minimum_mm": float("inf")})
            data["count"] += 1
            if thickness < data["minimum_mm"]:
                data.update(minimum_mm=thickness,
                            surface_xyz_mm=[round(a, 4) for a in sample],
                            opposite_xyz_mm=[round(a, 4) for a in hit])
    return {
        "sample_count": count, "sample_spacing_mm": SPACING, "bin_size_mm": BIN_SIZE,
        "regions": [{"band_mm": band, "surface_alignment": alignment, "grid_xyz_mm": grid,
                     **data, "minimum_mm": round(data["minimum_mm"], 5)}
                    for (band, alignment, grid), data in sorted(bins.items())],
    }
