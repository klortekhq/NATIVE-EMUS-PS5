import sys,tempfile,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parents[1]/'tools'))
from import_library import scan
class ImportTests(unittest.TestCase):
 def test_candidate_files(self):
  with tempfile.TemporaryDirectory() as d:
   r=Path(d);(r/'a.iso').touch();(r/'a.cue').touch();(r/'b.chd').touch();(r/'b.ppm').touch()
   (r/'updates').mkdir();(r/'updates'/'update.iso').touch()
   items,err,trunc=scan({'ps1':d})
   self.assertEqual(len(items),2);self.assertFalse(err);self.assertFalse(trunc);self.assertTrue(any(x[-1].endswith('b.ppm') for x in items))
   self.assertEqual(items,scan({'ps1':d})[0])
   self.assertTrue(scan({'ps1':d},1)[2])
 def test_unknown(self):
  self.assertTrue(scan({'unknown':'/bad'})[1])
if __name__=='__main__':unittest.main()
