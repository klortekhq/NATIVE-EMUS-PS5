"""Build a native PS5 application-root exFAT image with a verified MkPFS executable.

Do not package a PIE as eboot.bin. This tool cannot sign or validate console
execution; the expected eboot digest must come from the trusted native build.
"""
import argparse,hashlib,json,os,re,struct,subprocess,tempfile
from pathlib import Path
SELF_MAGIC=b'\x4f\x15\x3d\x1d'
def sha(path):
 h=hashlib.sha256()
 with path.open('rb') as f:
  for b in iter(lambda:f.read(1024*1024),b''):h.update(b)
 return h.hexdigest()
def validate_app(root,expected):
 if root.is_symlink() or not root.is_dir():raise ValueError('app root missing or symlink')
 for p in root.rglob('*'):
  if p.is_symlink() or not (p.is_file() or p.is_dir()):raise ValueError('not a regular app tree')
  if any(ch in p.name for ch in '<>:"/\\|?*') or p.name.endswith((' ','.')):raise ValueError('invalid exFAT path')
  if p.name.lower() in {'prod.keys','title.keys','console.keys'}:raise ValueError('private keys must not be embedded')
 eboot=root/'eboot.bin';param=root/'sce_sys'/'param.json'
 if not eboot.is_file() or not param.is_file():raise ValueError('requires eboot.bin and sce_sys/param.json at application root')
 with eboot.open('rb') as f:header=f.read(4)
 if header!=SELF_MAGIC:raise ValueError('native SELF header required; ELF/PIE is not installable')
 if not re.fullmatch(r'[0-9a-fA-F]{64}',expected) or sha(eboot)!=expected.lower():raise ValueError('eboot digest mismatch')
 p=json.loads(param.read_text(encoding='utf-8-sig'));title=p.get('titleId')
 if not isinstance(title,str) or not re.fullmatch(r'[A-Z]{4}[0-9]{5}',title):raise ValueError('explicit valid PS5 titleId required')
 return title
def verify_boot(path):
 with path.open('rb') as f:h=f.read(512)
 if len(h)!=512 or h[3:11]!=b'EXFAT   ' or h[510:512]!=b'\x55\xaa':raise ValueError('not a raw exFAT volume')
 sector,shift=h[108],h[109]
 if not 9<=sector<=12 or shift>16 or (1<<(sector+shift))!=65536:raise ValueError('64 KiB cluster size required')
 length=struct.unpack_from('<Q',h,72)[0]*(1<<sector)
 if not length or length!=path.stat().st_size:raise ValueError('exFAT volume length mismatch')
def pack(root,output,builder,expected,expected_builder):
 title=validate_app(root,expected)
 if output.suffix.lower()!='.exfat' or output.exists() or output.is_symlink():raise ValueError('new .exfat output required')
 if output.resolve().is_relative_to(root.resolve()):raise ValueError('output must be outside application root')
 if not builder.is_file() or sha(builder)!=expected_builder.lower():raise ValueError('unverified packaging tool')
 output.parent.mkdir(parents=True,exist_ok=True)
 with tempfile.TemporaryDirectory(prefix='.native-exfat-',dir=output.parent) as tmp:
  img=Path(tmp)/'candidate.exfat'
  subprocess.run([str(builder.resolve()),'pack','exfat','--cluster-size','65536','--no-progress',str(root.resolve()),str(img)],check=True)
  verify_boot(img)
  subprocess.run([str(builder.resolve()),'verify',str(img),'--source-dir',str(root.resolve()),'--format','exfat'],check=True)
  # Exclusive publication: another process cannot be overwritten.
  with output.open('xb') as dest,img.open('rb') as src:
   try:
    for block in iter(lambda:src.read(1024*1024),b''):dest.write(block)
    dest.flush();os.fsync(dest.fileno())
   except BaseException:
    dest.close();output.unlink();raise
  if sha(output)!=sha(img):output.unlink();raise ValueError('published image checksum mismatch')
 return {'title_id':title,'sha256':sha(output),'bytes':output.stat().st_size,'cluster_bytes':65536,'status':'verified-image-not-console-tested'}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('app_root',type=Path);p.add_argument('output',type=Path);p.add_argument('--builder',type=Path,required=True);p.add_argument('--builder-sha256',required=True);p.add_argument('--eboot-sha256',required=True);a=p.parse_args()
 print(json.dumps(pack(a.app_root,a.output,a.builder,a.eboot_sha256,a.builder_sha256)))
if __name__=='__main__':main()
