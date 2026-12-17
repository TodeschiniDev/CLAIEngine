# Model requests (since 17/12/2026: the modeler is a subagent the engine Claude starts; `decisoes/colaboradores.md`)

Rules for every model: `docs/ART_GUIDE.md` (single source; design: `DESIGN_GUIDE.md`). This folder only holds the specs.

- One `REQ-NN.md` per request, written by the manager: what for, items (name, meters, pivot, variants, triangle limit), style, done-when, and the owner's yes for downloads (files + sources) and paid generation, if any. No state machine: the manager starts the modeler with the REQ; questions and the delivery come back in its report.
- Modeler: deliver to `inbox/REQ-NN/` (outside git), originals and the scripts that made them in `inbox/REQ-NN/fonte/` (to remake variations); run the vitrine before reporting (`engine\build\Release\vitrine.exe modelo <file>` / `ruas <folder>`); append `## Result` to the REQ (what, what differs and why, sources/licenses). Touch nothing else. Download only what the REQ lists as approved.
- Manager: check (vitrine photos, sizes in the game), then one line `Accepted dd/mm/aaaa` or a redo note and start it again.
- REQ-01..09 and ENG-01 use the old board format (states, Perguntas/Conferência): history; don't convert.
