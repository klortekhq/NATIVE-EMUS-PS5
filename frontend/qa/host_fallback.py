"""Offline GNU/Linux host compiler regression fallback when CMake is unavailable."""
from pathlib import Path
import tempfile,subprocess,concurrent.futures,shutil,json,sys
ROOT=Path(__file__).resolve().parents[2]
def main():
 if not shutil.which('g++') or not shutil.which('ar'):raise SystemExit('g++ and ar required')
 with tempfile.TemporaryDirectory(prefix='native-emu-host-') as tmp:
  b=Path(tmp);flags=['g++','-std=c++20','-O1','-pthread','-I'+str(ROOT/'runtime/include'),'-I'+str(ROOT/'runtime/src/ps5'),'-I'+str(ROOT/'corehost/include'),'-I'+str(ROOT/'frontend/include')]
  def cmd(args):return subprocess.run(args,cwd=ROOT,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=180)
  common=list((ROOT/'runtime/src/common').glob('*.cpp'))
  cores=list((ROOT/'corehost/src').glob('*.cpp'))
  def archive(name,files):
   objs=[]
   for i,src in enumerate(files):
    o=b/f'{name}-{i}.o';p=cmd(flags+['-c',str(src),'-o',str(o)])
    if p.returncode:raise RuntimeError(p.stdout)
    objs.append(str(o))
   lib=b/f'lib{name}.a';p=cmd(['ar','rcs',str(lib),*objs])
   if p.returncode:raise RuntimeError(p.stdout)
   return str(lib)
  rt=archive('runtime-common',common);core=archive('corehost',cores)
  tests=[]
  for p in sorted((ROOT/'runtime/tests').glob('*.cpp')):
   extra=[]
   for prefix,src in [('audio_ps5','audio'),('input_ps5','input'),('memory_ps5','memory'),('log_host','log'),('tls_policy_host','tls'),('vfs_host','vfs'),('diagnostics_host','diagnostics')]:
    if p.stem.startswith(prefix):extra=[str(ROOT/f'runtime/src/ps5/{src}.cpp')];break
   tests.append((p.stem,[str(p),*extra,rt]))
  for p in sorted((ROOT/'corehost/tests').glob('*_test.cpp')):tests.append((p.stem,[str(p),core,rt]))
  tests.append(('shelf_test',[str(ROOT/'frontend/tests/shelf_test.cpp'),str(ROOT/'frontend/src/model.cpp'),str(ROOT/'frontend/src/render.cpp')]))
  def run(item):
   name,args=item;exe=b/name
   try:
    x=cmd(flags+args+['-o',str(exe)])
    if x.returncode:return {'test':name,'status':'COMPILE_FAIL','output':x.stdout[-3000:]}
    x=cmd([str(exe)]);return {'test':name,'status':'PASS' if x.returncode==0 else 'FAIL','output':x.stdout[-3000:]}
   except subprocess.TimeoutExpired:return {'test':name,'status':'TIMEOUT'}
  with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
   results=list(pool.map(run,tests))
  print(json.dumps(results,indent=2));sys.exit(0 if all(x['status']=='PASS' for x in results) else 1)
if __name__=='__main__':main()
