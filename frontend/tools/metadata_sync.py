"""Local catalogue enrichment: ScreenScraper authenticated API + Wikidata CC0 descriptions.

No ROM reads, no private paths or credentials in the cache, no publishing. Provider
credentials are supplied by the owner (never borrowed from another application).
"""
import argparse, csv, io, json, os, re, time, unicodedata, urllib.request, urllib.parse, urllib.error
from pathlib import Path
KEY=re.compile(r'^[a-z0-9_]+:[A-Za-z0-9_.-]{1,96}$')
LOCALE=re.compile(r'^[a-zA-Z0-9-]{2,24}$')
SAFE_ID=re.compile(r'^[A-Za-z0-9_.-]{1,96}$')
MAX_JSON=8*1024*1024
MAX_ART=12*1024*1024
SS='https://api.screenscraper.fr/api2/'
WD='https://www.wikidata.org/w/api.php'
class RateLimited(Exception):pass
class NoRedirect(urllib.request.HTTPRedirectHandler):
 def redirect_request(self,*a,**kw):return None
def clean_text(s,maxlen=12000):
 return ' '.join(s.split())[:maxlen] if isinstance(s,str) else ''
def normalize(s):
 # Remove only recognized region and dump descriptors, not arbitrary title qualifiers.
 s=re.sub(r'\s*\((?:world|usa|europe|japan|jpn|eur|us|en|es|fr|de|it|rev [0-9a-z]+)(?:[, ]+(?:en|es|fr|de|it|jp|usa|europe|japan))*\)\s*',' ',s,flags=re.I)
 return ''.join(c for c in unicodedata.normalize('NFKC',s).casefold() if c.isalnum())
def langs(seq,lang_field='langue'):
 if isinstance(seq,dict):seq=[{lang_field:k.split('_')[-1],'text':v} for k,v in seq.items()]
 return {x[lang_field].lower():clean_text(x['text']) for x in seq if isinstance(x,dict) and isinstance(x.get(lang_field),str) and LOCALE.fullmatch(x[lang_field]) and clean_text(x.get('text'))} if isinstance(seq,list) else {}
def fallback(values,locale):
 for k in (locale.lower(),locale.lower().split('-')[0],'en'):
  if values.get(k):return values[k],k
 return next(((v,k) for k,v in sorted(values.items()) if v),('',''))
def atomic_json(path,obj):
 tmp=path.with_name(path.name+'.partial')
 with tmp.open('w',encoding='utf-8') as f:json.dump(obj,f,ensure_ascii=False,indent=2)
 os.replace(tmp,path)
def read_catalog(path):
 with path.open(encoding='utf-8-sig',newline='') as f:
  for row in csv.reader(f,delimiter='\t',quoting=csv.QUOTE_NONE):
   if len(row) not in (4,5) or row[0].startswith('#'):continue
   system,id,title,local=row[:4];key=system+':'+id
   if KEY.fullmatch(key) and title and local:yield key,system,title,local,row[4] if len(row)==5 else ''
class HTTP:
 def __init__(self,interval=2):self.last=0;self.interval=max(1,interval);self.opener=urllib.request.build_opener(NoRedirect())
 def get(self,url,maxbytes,params=None):
  if params:url+=('&' if '?' in url else '?')+urllib.parse.urlencode(params)
  host=urllib.parse.urlsplit(url)
  if host.scheme!='https' or host.hostname not in {'api.screenscraper.fr','www.screenscraper.fr','www.wikidata.org','thumbnails.libretro.com'} or host.username or host.password or host.port not in (None,443):raise ValueError('provider host not allowed')
  time.sleep(max(0,self.interval-(time.monotonic()-self.last)))
  self.last=time.monotonic()
  try:
   with self.opener.open(urllib.request.Request(url,headers={'User-Agent':'NATIVE-EMUS-PS5-Library/1.0 (local owner tool)'}),timeout=25) as r:
    b=r.read(maxbytes+1)
    if len(b)>maxbytes:raise ValueError('response too large')
    return b
  except urllib.error.HTTPError as e:
   if e.code in (401,403,429,430,503):raise RateLimited(f'provider HTTP {e.code}; stopped, retry later') from None
   if e.code==404:return b''
   raise ValueError(f'provider HTTP {e.code}') from None
  except (urllib.error.URLError,TimeoutError):raise ValueError('provider network failure') from None
 def json(self,url,params): 
  b=self.get(url,MAX_JSON,params)
  return json.loads(b) if b else {}
def ss_credentials():
 names={'devid':'SCREENSCRAPER_DEV_ID','devpassword':'SCREENSCRAPER_DEV_PASSWORD','ssid':'SCREENSCRAPER_USER','sspassword':'SCREENSCRAPER_PASSWORD'}
 p={k:os.environ.get(v,'') for k,v in names.items()}
 if not all(p.values()):return None
 return {**p,'softname':'NATIVE-EMUS-PS5','output':'json'}
def ss_match(data,title,system_id):
 jeu=data.get('response',{}).get('jeu')
 if not isinstance(jeu,dict):return None
 sys=jeu.get('systeme',{})
 if not isinstance(sys,dict) or str(sys.get('id'))!=str(system_id):return None
 names=jeu.get('noms',[])
 if isinstance(names,dict):names=[{'region':k.split('_')[-1],'text':v} for k,v in names.items()]
 if not isinstance(names,list):return None
 aliases=[clean_text(x.get('text'),512) for x in names if isinstance(x,dict)]
 if normalize(title) not in {normalize(x) for x in aliases if x}:return None
 port_id=str(jeu.get('id',''))
 if not port_id.isdigit():return None
 titles={x.get('region','wor'):clean_text(x.get('text'),512) for x in names if isinstance(x,dict) and isinstance(x.get('region','wor'),str) and clean_text(x.get('text'),512)}
 media=jeu.get('medias',[])
 if not isinstance(media,list):media=[]
 boxes=[x for x in media if isinstance(x,dict) and x.get('type')=='box-2D' and isinstance(x.get('url'),str)]
 return {'provider':'screenscraper','provider_id':port_id,'titles_by_region':titles,'description':langs(jeu.get('synopsis',[])), 'artwork':'','artwork_kind':'','status':'matched'},boxes
def safe_art_url(url):
 p=urllib.parse.urlsplit(url)
 return p.scheme=='https' and p.hostname in {'api.screenscraper.fr','www.screenscraper.fr'} and not p.username and not p.password and p.port in (None,443)
def art_order(media,region):
 priorities=(region,'wor','eu','us','jp')
 return sorted(media,key=lambda x:priorities.index(x.get('region')) if x.get('region') in priorities else len(priorities))
def save_art(raw,key,cache):
 # Bounded raster files only; invalid images never become catalogue covers.
 if not raw:return '', ''
 try:from PIL import Image,ImageOps
 except ImportError:
  if len(raw)<24 or raw[:8]!=b'\x89PNG\r\n\x1a\n' or raw[12:16]!=b'IHDR':return '', ''
  import struct
  w,h=struct.unpack('>II',raw[16:24])
  if not w or not h or w*h>16_000_000:return '', ''
  out=cache/'art';out.mkdir(exist_ok=True);target=out/(key.replace(':','-')+'.png')
  tmp=target.with_name(target.name+'.partial');tmp.write_bytes(raw);os.replace(tmp,target)
  return 'art/'+target.name,''
 Image.MAX_IMAGE_PIXELS=16_000_000
 try:
  with Image.open(io.BytesIO(raw)) as im:
   if im.format not in ('PNG','JPEG','WEBP') or im.width*im.height>16_000_000:return '', ''
   im=ImageOps.exif_transpose(im).convert('RGB');im.thumbnail((384,576))
   out=cache/'art';out.mkdir(exist_ok=True);name=key.replace(':','-')
   jpeg=out/(name+'.jpg');ppm=out/(name+'.ppm')
   for target,fmt in [(jpeg,'JPEG'),(ppm,'PPM')]:
    tmp=target.with_name(target.name+'.partial');im.save(tmp,format=fmt);os.replace(tmp,target)
   return 'art/'+jpeg.name,'art/'+ppm.name
 except (OSError,ValueError,Image.DecompressionBombError):return '', ''
def fetch_box(http,boxes,key,cache,region):
 for entry in art_order(boxes,region):
  url=entry['url']
  if not safe_art_url(url):continue
  art,native=save_art(http.get(url,MAX_ART),key,cache)
  if art:return art,native
 return '',''
def libretro_box(http,playlist,title,key,cache):
 if not playlist or not isinstance(playlist,str) or len(playlist)>120:return '', ''
 # Exact playlist and release title; no fuzzy cross-platform matches.
 name=re.sub(r'[&*/:`<>?\\|]','_',title)
 if not name or len(name)>240:return '', ''
 url='https://thumbnails.libretro.com/'+urllib.parse.quote(playlist,safe='')+'/Named_Boxarts/'+urllib.parse.quote(name+'.png',safe='')
 return save_art(http.get(url,MAX_ART),key,cache)
def claim_ids(entity,p):
 return {x.get('mainsnak',{}).get('datavalue',{}).get('value',{}).get('id') for x in entity.get('claims',{}).get(p,[]) if isinstance(x.get('mainsnak',{}).get('datavalue',{}).get('value'),dict)}
def wd_platform(http,label):
 result=http.json(WD,{'action':'wbsearchentities','search':label,'language':'en','type':'item','limit':12,'format':'json'})
 matches={x['id'] for x in result.get('search',[]) if re.fullmatch(r'Q[0-9]+',str(x.get('id',''))) and normalize(x.get('label',''))==normalize(label)}
 return sorted(matches) if len(matches)==1 else []
def wd_match(http,title,platform_ids):
 # No person or unrelated title may be matched. Platform QIDs are explicit
 # owner-maintained mappings and the exact localized label/alias must match.
 if not platform_ids:return None
 data=http.json(WD,{'action':'wbsearchentities','search':title,'language':'en','type':'item','limit':12,'format':'json'})
 ids=[x['id'] for x in data.get('search',[]) if re.fullmatch(r'Q[0-9]+',str(x.get('id','')))]
 if not ids:return None
 entities=http.json(WD,{'action':'wbgetentities','ids':'|'.join(ids),'props':'labels|descriptions|aliases|claims','format':'json'}).get('entities',{})
 candidates=[]
 for q,e in entities.items():
  if not re.fullmatch(r'Q[0-9]+',q) or 'Q7889' not in claim_ids(e,'P31') or not set(platform_ids)&claim_ids(e,'P400'):continue
  labels={k:clean_text(v.get('value'),512) for k,v in e.get('labels',{}).items() if LOCALE.fullmatch(k) and isinstance(v,dict)}
  aliases=[v.get('value','') for group in e.get('aliases',{}).values() for v in group if isinstance(v,dict)]
  if normalize(title) not in {normalize(x) for x in list(labels.values())+aliases if isinstance(x,str)}:continue
  d={k:clean_text(v.get('value'),12000) for k,v in e.get('descriptions',{}).items() if LOCALE.fullmatch(k) and isinstance(v,dict) and clean_text(v.get('value'))}
  candidates.append({'provider':'wikidata','provider_id':q,'titles':labels,'description':d,'artwork':'','artwork_kind':'','status':'matched','license':'CC0'})
 return candidates[0] if len(candidates)==1 else None
def sync(catalog,cache,mapping,limit,region,http,offline=False):
 cache.mkdir(parents=True,exist_ok=True)
 dest=cache/'metadata.json';db=json.loads(dest.read_text(encoding='utf-8')) if dest.exists() else {'version':1,'games':{}}
 if db.get('version')!=1 or not isinstance(db.get('games'),dict):raise ValueError('unknown metadata cache format')
 creds=ss_credentials();attempts=matches=0;blocked='';games=db['games'];platforms={}
 if not offline:
  for key,system,title,local,_ in read_catalog(catalog):
   if key in games and (games[key].get('status')=='matched' or games[key].get('retry_after',0)>time.time()):continue
   profile=mapping.get(system,{})
   if not isinstance(profile,dict):continue
   ssid=profile.get('screenscraper');wd=profile.get('wikidata',[])
   if not ((creds and isinstance(ssid,int)) or wd or profile.get('wikidata_platform') or profile.get('libretro')):continue
   if attempts>=limit:break
   attempts+=1
   try:
    record=None
    if creds and isinstance(ssid,int):
     data=http.json(SS+'jeuInfos.php',{**creds,'systemeid':ssid,'romtype':'rom','romnom':local.replace(chr(92),'/').rsplit('/',1)[-1]})
     match=ss_match(data,title,ssid)
     if match:
      record,boxes=match
      record['artwork'],record['native_artwork']=fetch_box(http,boxes,key,cache,region)
      if record['artwork']:record.update({'artwork_kind':'front-cover','artwork_provider':'screenscraper'})
    if record is None:
     if not wd and profile.get('wikidata_platform'):
      if system not in platforms:platforms[system]=wd_platform(http,profile['wikidata_platform'])
      wd=platforms[system]
     if isinstance(wd,list) and wd:record=wd_match(http,title,wd)
    if (not record or not record.get('artwork')) and profile.get('libretro'):
     art,native=libretro_box(http,profile['libretro'],title,key,cache)
     if art:
      if record is None:record={'provider':'libretro-thumbnails','provider_id':'','description':{},'status':'matched'}
      record.update({'artwork':art,'native_artwork':native,'artwork_kind':'front-cover-or-arcade-flyer','artwork_provider':'libretro-thumbnails'})
    if record:
     games[key]=record;matches+=1;atomic_json(dest,db)
    else:games[key]={'status':'no-exact-match','retry_after':int(time.time())+7*86400}
   except RateLimited as e:blocked=str(e);break
   except (ValueError,OSError) as e:
    # Do not log request URL or any provider credentials.
    blocked='provider request failed; stopped for this run';break
 if not offline:atomic_json(dest,db)
 return db,{'attempted':attempts,'matched':matches,'cached':len(games),'blocked':blocked,'screenscraper_configured':bool(creds)}
def export_native(catalog,cache,db,locale,ps5_root):
 # Export locally generated TSV files. Existing catalog/ROMs are untouched.
 out=cache/'library-enriched.tsv';meta=cache/'metadata.tsv'
 with out.with_suffix('.partial').open('w',encoding='utf-8',newline='') as f,meta.with_suffix('.partial').open('w',encoding='utf-8',newline='') as m:
  for key,system,title,path,cover in read_catalog(catalog):
   d=db['games'].get(key,{})
   newcover=d.get('native_artwork','')
   if re.fullmatch(r'art/[a-z0-9_-]+-[A-Za-z0-9_.-]+\.ppm',newcover) and (cache/newcover).is_file():cover=ps5_root.rstrip('/')+'/'+newcover
   f.write('\t'.join((system,key.split(':',1)[1],title,path,cover))+'\n')
   for lang,desc in d.get('description',{}).items():
    if LOCALE.fullmatch(lang) and isinstance(desc,str):
     m.write('\t'.join((system,key.split(':',1)[1],lang,clean_text(desc)))+'\n')
 os.replace(out.with_suffix('.partial'),out);os.replace(meta.with_suffix('.partial'),meta)
 (cache/'language.txt').write_text(locale+'\n',encoding='utf-8')
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('catalog',type=Path);p.add_argument('cache',type=Path);p.add_argument('--mapping',type=Path,default=Path(__file__).resolve().parents[1]/'config'/'metadata_mapping.json');p.add_argument('--limit',type=int,default=20);p.add_argument('--region',default='eu');p.add_argument('--locale',default='es');p.add_argument('--ps5-root',default='/data/NATIVE-EMUS-PS5/metadata');p.add_argument('--offline',action='store_true');a=p.parse_args()
 if not 1<=a.limit<=200 or not LOCALE.fullmatch(a.locale):p.error('limit 1..200 and valid locale required')
 mapping=json.loads(a.mapping.read_text(encoding='utf-8'));db,stats=sync(a.catalog,a.cache,mapping,a.limit,a.region,HTTP(),a.offline)
 export_native(a.catalog,a.cache,db,a.locale,a.ps5_root);print(json.dumps(stats))
if __name__=='__main__':main()
