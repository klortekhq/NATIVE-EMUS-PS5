"""Import user-owned TeknoParrot XML profile metadata only. Never run executables."""
import argparse, json, re, hashlib, xml.etree.ElementTree as ET
from pathlib import Path
BOARDS={
 'taito type x':'taitotypex','taito type x2':'taitotypex','taito type x3':'taitotypex',
 'sega lindbergh':'lindbergh','lindbergh':'lindbergh','sega ringedge':'ringedge',
 'sega ringedge 2':'ringedge','sega ringwide':'ringedge','sega nu':'seganu','sega alls':'seganu',
 'raw thrills':'rawthrills','konami pc':'konamipc','sega triforce':'triforce',
 'sega chihiro':'chihiro','namco system 246':'system246','namco system 256':'system246',
 'namco system 357':'system357','namco system 369':'system357'}
FIELDS={'gamename','name','title','system','platform','board','gameprofile','description','genre','releaseyear','developer','publisher','inputtype','controltype','controller'}
def norm(s):return ' '.join(s.casefold().split())
def parse_profile(path):
 # Bound allocation before XML parsing, including large user-supplied files.
 with path.open('rb') as stream:raw=stream.read(1024*1024+1)
 # Expat accepts UTF-16 as well as UTF-8. Normalize NUL padding for the
 # declaration guard so alternate encodings cannot hide a DTD/entity.
 if len(raw)>1024*1024 or re.search(br'<!\s*(DOCTYPE|ENTITY)',raw.replace(b'\x00',b''),re.I):raise ValueError('unsafe XML')
 root=ET.fromstring(raw);f={}
 for elem in root.iter():
  key=elem.tag.rsplit('}',1)[-1].casefold()
  if key in FIELDS and elem.text and key not in f:
   f[key]=' '.join(elem.text.split())[:512]
 name=f.get('gamename') or f.get('title') or f.get('name') or path.stem
 board=f.get('board') or f.get('system') or f.get('platform') or ''
 system=BOARDS.get(norm(board),'teknoparrot')
 # Even an identifiable native board profile is not a ROM or native executable.
 return {'id':hashlib.sha256(raw).hexdigest()[:32],'name':name,'board':board,'target':system,
         'state':'metadata-only','input':f.get('inputtype') or f.get('controltype') or f.get('controller',''),
         'metadata':{k:v for k,v in f.items() if k in ('description','genre','releaseyear','developer','publisher')}}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('directory',type=Path);p.add_argument('output',type=Path);a=p.parse_args()
 records=[];errors=[];seen=set()
 for path in sorted(a.directory.glob('*.xml')):
  if path.is_symlink() or not path.is_file():continue
  try:
   rec=parse_profile(path)
   if rec['id'] not in seen:records.append(rec);seen.add(rec['id'])
  except (OSError,ValueError,ET.ParseError) as e:errors.append(str(e))
 with a.output.open('x',encoding='utf-8') as f:json.dump({'profiles':records,'errors':errors},f,ensure_ascii=False,indent=2)
 print(f'{len(records)} profiles; {len(errors)} rejected; no executable imported')
if __name__=='__main__':main()
