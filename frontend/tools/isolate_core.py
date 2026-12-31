"""Namespace a native static libretro archive and its exact support objects.

Every globally defined core symbol is renamed, including private helpers that
would otherwise resolve to another core. Undefined SDK/libc imports stay intact.
Never mutate originals. Linker and required ABI symbol checks are mandatory.
"""
import argparse,re,subprocess
from pathlib import Path
REQUIRED='retro_set_environment retro_set_video_refresh retro_set_audio_sample retro_set_audio_sample_batch retro_set_input_poll retro_set_input_state retro_init retro_deinit retro_get_system_info retro_set_controller_port_device retro_load_game retro_unload_game retro_get_system_av_info retro_run retro_reset retro_serialize_size retro_serialize retro_unserialize retro_get_memory_data retro_get_memory_size'.split()
def defined(path,nm='nm'):
 output=subprocess.check_output([nm,'-P','-g','--defined-only',str(path)],text=True)
 result=set()
 for line in output.splitlines():
  f=line.split()
  if len(f)<3 or len(f[1])!=1 or f[1] not in 'ABCDGIRSTVWu':continue
  name=f[0]
  if not re.fullmatch(r'[A-Za-z_.$][A-Za-z0-9_.$]*',name):raise ValueError('unsupported symbol '+name)
  if name.startswith('__gnu_lto'):raise ValueError('LTO objects unsupported')
  result.add(name)
 return result
def isolate(prefix,inputs,dest,nm='nm',objcopy='objcopy',ranlib='ranlib',required=REQUIRED):
 if not re.fullmatch(r'[a-z][a-z0-9_]{0,30}',prefix):raise ValueError('invalid prefix')
 if not inputs or len({x.name for x in inputs})!=len(inputs):raise ValueError('missing or duplicate input basenames')
 if dest.exists():raise ValueError('fresh output required')
 if any(not x.is_file() for x in inputs):raise ValueError('missing input')
 symbols=set().union(*(defined(p,nm) for p in inputs))
 if not set(required)<=symbols:raise ValueError('missing libretro exports: '+str(sorted(set(required)-symbols)))
 # No runtime startup/linker symbols should be defined by an engine input.
 if {'_start','main','_init','_fini','_GLOBAL_OFFSET_TABLE_'}&symbols:raise ValueError('unexpected executable/runtime symbols')
 dest.mkdir(parents=True)
 mapping=dest/'symbols.map';mapping.write_text(''.join(f'{s} ne_{prefix}_{s}\n' for s in sorted(symbols)),encoding='ascii')
 outputs=[]
 for x in inputs:
  out=dest/x.name
  subprocess.run([objcopy,'--redefine-syms='+str(mapping),str(x),str(out)],check=True)
  if out.suffix=='.a':subprocess.run([ranlib,str(out)],check=True)
  outputs.append(out)
 result=set().union(*(defined(p,nm) for p in outputs))
 expected={f'ne_{prefix}_{s}' for s in symbols}
 if expected!=result:raise ValueError('isolated symbol verification failed')
 return outputs
def main():
 ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('prefix');ap.add_argument('dest',type=Path);ap.add_argument('inputs',type=Path,nargs='+');ap.add_argument('--nm',default='nm');ap.add_argument('--objcopy',default='objcopy');ap.add_argument('--ranlib',default='ranlib');a=ap.parse_args()
 print(f'Isolated {len(isolate(a.prefix,a.inputs,a.dest,a.nm,a.objcopy,a.ranlib))} core and support objects')
if __name__=='__main__':main()
