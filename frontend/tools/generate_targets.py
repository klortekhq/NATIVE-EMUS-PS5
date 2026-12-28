"""Generate independent frontend routing from canonical targets plus explicit arcade overlays."""
import json
from pathlib import Path
root=Path(__file__).resolve().parents[2]
src=json.loads((root/'systems'/'targets.json').read_text(encoding='utf-8'))
rows=[{k:x[k] for k in ('id','name','core','status')} for x in src['targets']]
if not any(x['id']=='switch2' for x in rows):
    rows.append({'id':'switch2','name':'Nintendo Switch 2','core':'Mariachii / NX source candidate','status':'research'})
arcade=json.loads((root/'frontend/config/arcade_platforms.json').read_text(encoding='utf-8'))
rows.extend({k:x[k] for k in ('id','name','core','status')} for x in arcade)
assert len({x['id'] for x in rows})==len(rows)
hardware=set('n64 3ds gamecube wii wiiu saturn dreamcast ps1 ps2 ps3 psp vita xbox xbox360 switch switch2 naomi atomiswave model2 model3'.split())
mixed={'mame'}
extra={x['id']:x for x in arcade}
for row in rows:
    id=row['id']
    row['graphics']=extra[id]['render'] if id in extra else 'hardware' if id in hardware else 'mixed' if id in mixed else 'software'
    row['vulkan']='requires-device-test'
    row['execution']='metadata-only' if row['status']=='metadata-only' else 'requires-adapter-and-console-test'
(root/'frontend/generated/arcade_formats.inc').write_text(''.join('  {'+json.dumps(x['id'])+', '+json.dumps(x['format'])+'},\n' for x in arcade),encoding='utf-8')
(root/'frontend/config/engine_registry.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
# UTF-8 C++ strings use JSON escapes for qualified upstream IDs/names.
(root/'frontend/generated/targets.inc').write_text(''.join('  {'+', '.join(json.dumps(x[k],ensure_ascii=False) for k in ('id','name','core','status','graphics'))+'},\n' for x in rows),encoding='utf-8')
(root/'frontend/preview/targets.js').write_text('globalThis.SHELF_TARGETS = '+json.dumps(rows,ensure_ascii=False,separators=(',',':'))+';\n',encoding='utf-8')
