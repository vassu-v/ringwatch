# Case model source

The case is scripted CAD, not clicked together in a normal CAD program.
These are the source files for it (Partdown text files).

The STEP files and the print STL in `cad/` were exported from this source.
`body.part.txt`, `face.part.txt`, `lid_bat.part.txt` and `lid_esp.part.txt`
are the four printed parts. The other `.part.txt` files are the parts that
sit inside (board, battery, ring, strap, switch, button, screws, pads),
modelled so the fit could be checked. The `.mesh.txt`, `.test.txt` and
`.stress.txt` files are saved mesh and strength estimate output, nothing
has been physically tested.

No regenerate command is documented yet. If you change a part here, the
STEP and STL in `cad/` need to be exported again to match.
