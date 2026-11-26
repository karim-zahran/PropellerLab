"""Loft the C++ section exports into millimetre STEP solids. Requires CadQuery 2.7."""
import argparse
import csv
from collections import defaultdict
from pathlib import Path

import cadquery as cq
from OCP.BRepOffsetAPI import BRepOffsetAPI_ThruSections


def profile_wire(points):
    """Split the closed section at the nose to preserve the sharp trailing edge."""
    vectors = [cq.Vector(*p) for p in points]
    vectors[-1] = vectors[0]
    nose = (len(vectors) - 1) // 2
    parameters = [i/nose for i in range(nose + 1)]
    return cq.Wire.assembleEdges([
        cq.Edge.makeSpline(vectors[:nose + 1], parameters=parameters),
        cq.Edge.makeSpline(vectors[nose:], parameters=parameters),
    ])


def propeller(path):
    sections = defaultdict(list)
    with path.open(newline="") as stream:
        for row in csv.DictReader(stream):
            sections[int(row["section"])].append(tuple(float(row[k]) for k in ("x_mm", "y_mm", "z_mm")))

    profiles = list(sections.values())
    tip, = profiles.pop()
    root = profiles[0]
    # Two visual root sections connect the first aerodynamic station to the hub.
    adapters = [[(x, width*y, height*z) for _, y, z in root]
                for x, width, height in [(7.0, .55, .45), (14.0, .74, .76)]]
    loft = BRepOffsetAPI_ThruSections(True, True, 1e-6)
    loft.CheckCompatibility(False)
    for profile in adapters + profiles:
        loft.AddWire(profile_wire(profile).wrapped)
    loft.AddVertex(cq.Vertex.makeVertex(*tip).wrapped)
    loft.Build()
    if not loft.IsDone():
        raise ValueError(f"Could not loft {path.name}")
    blade = cq.Shape.cast(loft.Shape())
    hub = (cq.Workplane("XY", origin=(0, 0, -5)).circle(11).circle(2.5)
           .extrude(10).edges("%CIRCLE").chamfer(.5).val())
    rotor = hub.fuse(blade, blade.rotate((0,0,0), (0,0,1), 180)).clean()
    solids = rotor.Solids()
    if len(solids) != 1 or not solids[0].isValid():
        raise ValueError(f"Expected one valid solid for {path.name}")
    return solids[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sections", type=Path, default=Path("output"))
    parser.add_argument("--out", type=Path, default=Path("cad"))
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    for name in ("Narrow", "Reference", "Wide"):
        solid = propeller(args.sections / f"{name}_sections.csv")
        path = args.out / f"Propeller_{name}.step"
        cq.exporters.export(solid, str(path))
        print(path)
        if name == 'Reference':
            cq.exporters.export(solid, str(args.out / 'Propeller_Reference.stl'),
                                tolerance=0.08, angularTolerance=0.10)


if __name__ == "__main__":
    main()
