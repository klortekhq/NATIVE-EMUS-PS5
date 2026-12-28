"""Run a prepared PS5 QA request through an explicitly configured local adapter.

The adapter is an explicit user-configured local mechanism. This does not discover
addresses, install a title, send payloads, change firmware, or reboot a console.
One launch only. A timeout is a BLOCKED result, never an automatic retry.
"""
import argparse,json,subprocess,time,sys,re
from pathlib import Path
from console_qa import review
def run(cfg,staging,report,execute=False,timeout=180):
 manifest=json.loads((staging/'run-manifest.json').read_text())
 run_id=manifest['run_id']
 if not re.fullmatch(r'qa-[0-9a-f]{32}',run_id):raise ValueError('invalid QA run id')
 exe=Path(cfg['adapter'])
 if not exe.is_absolute() or not exe.is_file():raise ValueError('explicit authorized local adapter executable required')
 title=cfg['qa_title_id']
 if not re.fullmatch(r'[A-Z]{4}[0-9]{5}',title) or title==cfg.get('production_title_id'):raise ValueError('separate QA title required')
 if cfg.get('expected_qa_eboot_sha256')!=manifest['expected_qa_eboot_sha256']:raise ValueError('QA title/build hash mismatch')
 if report.exists():raise ValueError('new report output required')
 # Adapter contract: verify QA title identity/hash first, stage only request
 # and run directory, launch distinct QA title, then collect this run's result.
 calls=[
 [str(exe),'verify-qa-title',title,manifest['expected_qa_eboot_sha256']],
 [str(exe),'stage-qa',str(staging.resolve()),run_id],
 [str(exe),'launch-qa',title,run_id],
 [str(exe),'collect-qa',run_id,str(report.resolve())]]
 if not execute:return {'status':'DRY_RUN','actions':['verify QA title','stage isolated fixture/request','launch once','collect report'],'run_id':run_id}
 if not 30<=timeout<=900:raise ValueError('timeout out of range')
 for cmd in calls[:3]:
  try:
   subprocess.run(cmd,check=True,timeout=30,shell=False)
  except (subprocess.CalledProcessError,subprocess.TimeoutExpired):
   return {'status':'BLOCKED','reason':'adapter failed or timed out; no retry','action':cmd[1]}
 deadline=time.monotonic()+timeout
 while time.monotonic()<deadline:
  try:
   result=subprocess.run(calls[3],check=False,timeout=10,shell=False)
   if result.returncode==0 and report.is_file():
    # The device report grows while tests execute; incomplete reports are
    # not accepted or overwritten by us. Adapter must publish final copy only.
    return review(manifest,report)
   if result.returncode not in (0,10):return {'status':'BLOCKED','reason':'adapter collection error; no retry'}
  except subprocess.TimeoutExpired:return {'status':'BLOCKED','reason':'collection timed out; no retry'}
  time.sleep(5)
 return {'status':'BLOCKED','reason':'physical QA did not return a complete report; inspect console manually'}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('config',type=Path);p.add_argument('staging',type=Path);p.add_argument('report',type=Path);p.add_argument('--execute',action='store_true');p.add_argument('--timeout',type=int,default=180);a=p.parse_args()
 r=run(json.loads(a.config.read_text()),a.staging,a.report,a.execute,a.timeout);print(json.dumps(r,indent=2));sys.exit(1 if r.get('status')=='BLOCKED' or r.get('result')=='BLOCKED' else 0)
if __name__=='__main__':main()
