import sys,tempfile,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parents[1]/'qa'))
from console_qa import nes_fixture,review,RUNTIME,PROTOCOL
class ConsoleQA(unittest.TestCase):
 def test_original_fixture(self):
  r=nes_fixture();self.assertEqual(len(r),16+16384+8192);self.assertEqual(r[:4],b'NES\x1a')
 def test_review_gate(self):
  man={'run_id':'qa-test','expected_qa_eboot_sha256':'a'*64,'required_runtime':sorted(RUNTIME),'fixtures':{}}
  start='META\trun_id\tqa-test\t\nMETA\trequested_build_sha256\t'+'a'*64+'\t\nMETA\tprotocol\t'+PROTOCOL+'\t\n'
  with tempfile.TemporaryDirectory() as d:
   p=Path(d)/'result.tsv';p.write_text(start)
   self.assertEqual(review(man,p)['result'],'BLOCKED')
   p.write_text(start+''.join('TEST\t'+k+'\tPASS\t\n' for k in sorted(RUNTIME))+'META\tcomplete\tPASS\t\n')
   r=review(man,p);self.assertEqual(r['result'],'SMOKE_PASS');self.assertFalse(r['auto_enable_production'])
   man['fixtures']={'nes':{}};self.assertEqual(review(man,p)['result'],'BLOCKED')
if __name__=='__main__':unittest.main()
