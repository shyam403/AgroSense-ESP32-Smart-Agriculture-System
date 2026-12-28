# KiCad Project

Status: **not yet drawn — complete specification provided instead.**

KiCad was not installed in the environment used to build this repository,
so no `.kicad_sch`, `.kicad_pcb` or Gerber files are included (fabricating
empty ones would be worse than none). Everything required to create the
project in KiCad 7/8 is ready:

- Net list, blocks and safety notes: `../schematic/schematic-specification.md`
- Pin mapping: `../pin-mapping.csv` · Connectors: `../connector-table.md`
- Parts: `../../bill-of-materials.csv`
- Board outline target: 100 × 70 mm, 2-layer FR-4, 4× M3 mounting holes

Drawing checklist (schematic → ERC → footprints → layout → DRC →
Gerber export) is at the end of the schematic specification. When Gerbers
are generated, commit them here together with the `.kicad_pro/.kicad_sch/
.kicad_pcb` sources and update `FINAL_TEST_REPORT.md`.
