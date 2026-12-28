# STL Exports

STL files are generated locally from the parametric source — they are not
committed in this revision because OpenSCAD was unavailable in the build
environment:

```bash
cd hardware/enclosure
openscad -o stl/enclosure.stl openscad/agrosense_enclosure.scad
openscad -o stl/lid.stl -Dpart='"lid"' openscad/agrosense_enclosure.scad
```

Dimensions, materials and water-resistance caveats: `../dimensions.md`.
