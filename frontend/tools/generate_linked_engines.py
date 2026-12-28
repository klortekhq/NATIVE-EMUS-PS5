"""Generate typed, prefixed ABI registrations from corehost's existing implementation."""
import argparse,re
from pathlib import Path
def generate(source,engines):
 body=source.split('extern "C" {',1)[1].split('}',1)[0].strip()
 syms=re.findall(r'\b(retro_[a-z0-9_]+)\s*\(',body)
 if len(syms)!=20 or len(set(syms))!=20:raise ValueError('unexpected upstream corehost ABI')
 fn=source.split('return {',1)[1].split('};',1)[0].strip()
 if re.findall(r'\bretro_[a-z0-9_]+\b',fn)!=syms:raise ValueError('ABI order mismatch')
 out=['#include "shelf/multi_core.hpp"','namespace shelf {']
 seen=set();rows=[]
 for prefix,systems in engines:
  if not re.fullmatch(r'[a-z][a-z0-9_]*',prefix):raise ValueError('invalid engine prefix')
  def rewrite(value):return re.sub(r'\bretro_[a-z0-9_]+\b',lambda m:'ne_'+prefix+'_'+m.group(),value)
  out.append('extern "C" {\n'+rewrite(body)+'\n}')
  out.append('static corehost::lr::StaticApi api_'+prefix+'() noexcept { return {\n'+rewrite(fn)+'\n}; }')
  for sid in systems:
   if not re.fullmatch(r'[a-z0-9_]+',sid) or sid in seen:raise ValueError('invalid or duplicate system')
   seen.add(sid);rows.append('  {"'+sid+'", api_'+prefix+'(), false},')
 if not rows:raise ValueError('empty engine list')
 out+=['std::span<const LinkedEngine> linked_engines() noexcept {',' static const LinkedEngine engines[]={',*rows,' }; return engines;','}','}']
 return '\n'.join(out)+'\n'
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('source',type=Path);p.add_argument('output',type=Path);p.add_argument('engine',nargs='+',help='prefix:system,system');a=p.parse_args()
 engines=[(v.split(':',1)[0],v.split(':',1)[1].split(',')) for v in a.engine]
 a.output.write_text(generate(a.source.read_text(),engines))
if __name__=='__main__':main()
