"""Read-only inventory -> TSV for native shelf. No downloads, merging or ROM mutation."""
from pathlib import Path
import argparse, hashlib, json, os
EXTENSIONS={
 'nes':'nes fds unf unif', 'snes':'sfc smc fig bs', 'gb':'gb gbc', 'gbc':'gb gbc','gba':'gba',
 'n64':'n64 v64 z64','gamecube':'iso gcm rvz ciso gcz wbfs wia wad','wii':'iso gcm rvz ciso gcz wbfs wia wad',
 'dreamcast':'chd gdi cdi cue zip 7z','saturn':'chd cue iso m3u ccd','gamegear':'gg','mastersystem':'sms',
 'megadrive':'md gen smd bin','ps1':'chd cue iso img pbp ecm mds m3u','ps2':'chd iso cso zso cue',
 'psp':'chd cso iso pbp','ps3':'iso pkg','xbox':'iso cci chd cso xiso','xbox360':'iso god stfs',
 'switch':'nx nup nsp xci','switch2':'nx nup','mame':'zip 7z chd'
}
def scan(roots, max_entries=100000):
    entries=[]; visited=set(); errors=[]; truncated=False
    for system, raw_root in roots.items():
        if system not in EXTENSIONS: errors.append(f'{system}: unsupported scanner profile');continue
        root=Path(raw_root)
        if not root.is_dir(): errors.append(f'{system}: source unavailable');continue
        for parent,dirs,names in os.walk(root,followlinks=False,onerror=lambda e:errors.append(str(e))):
            depth=len(Path(parent).relative_to(root).parts)
            excluded={'bios','firmware','system','saves','savedata','cache','updates','dlc','patches','ps3_game','ps3_update','exefs','romfs','psp_game','video_ts','.trash','.git'}
            dirs[:]=sorted(d for d in dirs if depth<5 and not Path(parent,d).is_symlink() and d.lower() not in excluded)
            names.sort()
            siblings={x.casefold() for x in names}
            for name in names:
                try:
                    p=Path(parent,name)
                    if p.is_symlink() or not p.is_file():continue
                    suffix=p.suffix.lower().lstrip('.')
                    if suffix not in EXTENSIONS[system].split():continue
                    # Disc tracks that have a same-stem CUE/GDI are not another game.
                    if suffix in {'bin','img','iso'} and any((p.stem+ext).casefold() in siblings for ext in ('.cue','.gdi','.ccd')):continue
                    relative=p.relative_to(root).as_posix()
                    stable=hashlib.sha256((system+'\0'+relative).encode('utf-8')).hexdigest()[:32]
                    if (system,stable) in visited:continue
                    title=p.stem
                    if any(c in str(p) or c in title for c in ('\t','\n','\r')):continue
                    visited.add((system,stable))
                    cover=next((str(a) for a in (p.with_suffix('.ppm'),p.parent/(p.stem+'.cover.ppm')) if a.is_file()),'')
                    entries.append((system,stable,title,str(p),cover))
                    if len(entries)>=max_entries:truncated=True;return entries,errors,truncated
                except OSError as e:errors.append(str(e))
    return entries,errors,truncated
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('roots',type=Path,help='JSON mapping canonical system IDs to local roots')
    parser.add_argument('output',type=Path);parser.add_argument('--limit',type=int,default=100000)
    args=parser.parse_args()
    if not 1<=args.limit<=100000:parser.error('limit must be 1..100000')
    roots=json.loads(args.roots.read_text(encoding='utf-8-sig'))
    if not isinstance(roots,dict) or not all(isinstance(k,str) and isinstance(v,str) for k,v in roots.items()):parser.error('expected system -> directory mapping')
    entries,errors,truncated=scan(roots,args.limit)
    with args.output.open('x',encoding='utf-8',newline='') as f:
        f.write('# candidate paths only; no runtime validation\n')
        for record in entries:f.write('\t'.join(record)+'\n')
    print(json.dumps({'entries':len(entries),'errors':errors[:20],'error_count':len(errors),'truncated':truncated},ensure_ascii=False))
if __name__=='__main__':main()
