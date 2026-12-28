"""Regenerate the frontend registry from canonical targets (Switch 2 is a research-only overlay)."""
import json
from pathlib import Path
root=Path(__file__).resolve().parents[2]
src=json.loads((root/'systems'/'targets.json').read_text(encoding='utf-8'))
rows=[{k:x[k] for k in ('id','name','core','status')} for x in src['targets']]
if not any(x['id']=='switch2' for x in rows):
    rows.append({'id':'switch2','name':'Nintendo Switch 2','core':'Mariachii / NX source candidate','status':'research'})
assert len({x['id'] for x in rows})==len(rows)
# UTF-8 C++ strings use JSON escapes for qualified upstream IDs/names.
(root/'frontend/generated/targets.inc').write_text(''.join('  {'+', '.join(json.dumps(x[k],ensure_ascii=False) for k in ('id','name','core','status'))+'},\n' for x in rows),encoding='utf-8')
(root/'frontend/preview/targets.js').write_text('globalThis.SHELF_TARGETS = '+json.dumps(rows,ensure_ascii=False,separators=(',',':'))+';\n',encoding='utf-8')
