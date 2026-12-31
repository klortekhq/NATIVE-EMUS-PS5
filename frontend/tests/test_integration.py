import json,sys,tempfile,unittest,subprocess,shutil,struct,os
import xml.etree.ElementTree as ET
from pathlib import Path
from unittest.mock import patch
ROOT=Path(__file__).parents[2]
sys.path.insert(0,str(ROOT/'frontend/tools'))
from isolate_core import isolate
from generate_linked_engines import generate
from metadata_sync import ss_match,wd_match,normalize,fallback,sync,export_native,RateLimited
from import_arcade_profiles import parse_profile
from package_exfat import validate_app,verify_boot,sha,SELF_MAGIC
class IntegrationTests(unittest.TestCase):
 def test_metadata(self):
  data={'response':{'jeu':{'systeme':{'id':1},'id':'8','noms':[{'region':'wor','text':'Space Hero'}],
      'synopsis':[{'langue':'es','text':'Descripción'},{'langue':'ja','text':'日本語'},{'langue':'en','text':'Description'}],
      'medias':[{'type':'box-2D','region':'eu','url':'https://api.screenscraper.fr/image'}]}}}
  m,boxes=ss_match(data,'Space Hero (Europe)',1)
  self.assertEqual(len(boxes),1);self.assertEqual(m['description']['ja'],'日本語')
  self.assertEqual(fallback(m['description'],'es-MX'),('Descripción','es'))
  self.assertIsNone(ss_match(data,'Another game',1));self.assertIsNone(ss_match(data,'Space Hero',2))
  self.assertEqual(normalize('Space Hero (Europe)'),'spacehero')
  with tempfile.TemporaryDirectory() as d:
   r=Path(d);cat=r/'catalog.tsv';cat.write_text('megadrive\tabc\tSpace Hero (Europe)\t/local/test.md\t\n',encoding='utf-8')
   class Fake:
    def json(self,*a):return data
    def get(self,*a):return b''
   with patch.dict(os.environ,{'SCREENSCRAPER_DEV_ID':'d','SCREENSCRAPER_DEV_PASSWORD':'secret','SCREENSCRAPER_USER':'u','SCREENSCRAPER_PASSWORD':'secret'}):
    db,stats=sync(cat,r/'cache',{'megadrive':{'screenscraper':1}},20,'eu',Fake())
    self.assertEqual(stats['matched'],1);self.assertNotIn('secret',json.dumps(db))
    export_native(cat,r/'cache',db,'es','/data/meta')
    self.assertIn('日本語',(r/'cache'/'metadata.tsv').read_text(encoding='utf-8'))
    class Stop:
     def json(self,*a):raise RateLimited('rate')
    db2,stats2=sync(cat,r/'cache',{'megadrive':{'screenscraper':1}},20,'eu',Stop())
    self.assertEqual(stats2['attempted'],0)
 def test_profile_nonexecution(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d)/'q.xml';p.write_text('<Profile><GameName>Fixture</GameName><System>Sega RingEdge</System><Executable>evil.exe</Executable></Profile>')
   r=parse_profile(p);self.assertEqual(r['target'],'ringedge');self.assertEqual(r['state'],'metadata-only');self.assertNotIn('evil.exe',json.dumps(r))
   p.write_text('<!DOCTYPE x [<!ENTITY e "evil">]><x>&e;</x>')
   with self.assertRaises(ValueError):parse_profile(p)
 def test_profile_encoded_declarations_and_size(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d)/'q.xml'
   xml='<!DOCTYPE x [<!ENTITY e "expanded">]><Profile><GameName>&e;</GameName></Profile>'
   for encoding in ('utf-8','utf-16','utf-16-be','utf-32'):
    p.write_bytes(xml.encode(encoding))
    with self.subTest(encoding=encoding),self.assertRaises(ValueError):parse_profile(p)
   p.write_bytes('<Profile><GameName>Original fixture</GameName></Profile>'.encode('utf-16'))
   self.assertEqual(parse_profile(p)['name'],'Original fixture')
   p.write_bytes(b' '*(1024*1024+1))
   with self.assertRaises(ValueError):parse_profile(p)
 def test_profile_invalid_xml_and_entity_only(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d)/'q.xml'
   # Exercise ENTITY independently of DOCTYPE so either branch must reject.
   for encoding in ('utf-8','utf-16','utf-16-be','utf-32'):
    p.write_bytes('<!ENTITY e "value"><Profile/>'.encode(encoding))
    with self.subTest(encoding=encoding),self.assertRaises(ValueError):parse_profile(p)
   for invalid in (b'',b'<Profile>',b'<Profile><GameName></Profile>'):
    p.write_bytes(invalid)
    with self.subTest(invalid=invalid),self.assertRaises(ET.ParseError):parse_profile(p)
 def test_raw_image_guards(self):
  with tempfile.TemporaryDirectory() as d:
   r=Path(d);(r/'sce_sys').mkdir();(r/'sce_sys'/'param.json').write_text('{"titleId":"BREW12345"}')
   e=r/'eboot.bin';e.write_bytes(b'\x7fELF'+b'x'*64)
   with self.assertRaises(ValueError):validate_app(r,sha(e))
   e.write_bytes(SELF_MAGIC+b'x'*64)
   self.assertEqual(validate_app(r,sha(e)),'BREW12345')
   p=r/'v.exfat';header=bytearray(512);header[3:11]=b'EXFAT   ';header[510:512]=b'\x55\xaa';header[108]=9;header[109]=7;struct.pack_into('<Q',header,72,1);p.write_bytes(header);verify_boot(p)
   header[109]=6;p.write_bytes(header)
   with self.assertRaises(ValueError):verify_boot(p)
 @unittest.skipUnless(all(shutil.which(x) for x in ('cc','ar','nm','objcopy','ranlib')),'ELF host tools unavailable')
 def test_two_isolated_cores(self):
  with tempfile.TemporaryDirectory() as d:
   r=Path(d);outputs=[]
   for name,value in [('a',17),('b',31)]:
    folder=r/name;folder.mkdir()
    (folder/'core.c').write_text('extern int helper(void); int retro_run(void){return helper();}')
    (folder/'helper.c').write_text(f'int helper(void){{return {value};}}')
    subprocess.run(['cc','-c',str(folder/'core.c'),'-o',str(folder/'core.o')],check=True)
    subprocess.run(['cc','-c',str(folder/'helper.c'),'-o',str(folder/'helper.o')],check=True)
    subprocess.run(['ar','rcs',str(folder/'core.a'),str(folder/'core.o')],check=True)
    outputs+=isolate(name,[folder/'core.a',folder/'helper.o'],r/('isolated-'+name),required=['retro_run'])
   (r/'main.c').write_text('int ne_a_retro_run(void); int ne_b_retro_run(void); int main(){return !(ne_a_retro_run()==17&&ne_b_retro_run()==31);}')
   subprocess.run(['cc',str(r/'main.c'),*[str(p) for p in outputs],'-o',str(r/'test')],check=True)
   subprocess.run([str(r/'test')],check=True)
 def test_registry(self):
  targets=json.loads((ROOT/'frontend/config/engine_registry.json').read_text())
  self.assertEqual(len({t['id'] for t in targets}),len(targets));self.assertGreaterEqual(len(targets),73)
  self.assertTrue(all(t['vulkan']=='requires-device-test' for t in targets))
  self.assertEqual(next(t for t in targets if t['id']=='teknoparrot')['execution'],'metadata-only')
if __name__=='__main__':unittest.main()
