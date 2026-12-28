"""Rebuild the existing sole upper-deck surface bake from exact older/new geometry, no additional support grid."""
import argparse,importlib.util,hashlib,re
from pathlib import Path
spec=importlib.util.spec_from_file_location('deck',Path(__file__).with_name('Rebuild-UpperDeckSupport.py'));base=importlib.util.module_from_spec(spec);spec.loader.exec_module(base)
import numpy as np
def sha(b):return hashlib.sha256(b).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('baseline_east',type=Path);p.add_argument('baseline_west',type=Path);p.add_argument('baseline_deck',type=Path);p.add_argument('candidate_east',type=Path);p.add_argument('--grid',type=Path,default=Path('src/CasinoStairGrid.inl'));p.add_argument('--write',action='store_true');a=p.parse_args()
 orig=[b.read_bytes() for b in [a.baseline_east,a.baseline_west,a.baseline_deck]];updated=[a.candidate_east.read_bytes(),*orig[1:]]
 assert tuple(map(sha,orig))==base.REPAIRED_FINISH_SHA
 assert sha(updated[0])=='6c722277b9bc8f5b30c5501d407a856588f2ea453581fb7ba220effd8f945dea'
 source=a.grid.read_text();before=base.old_grid(source)
 for eps in [5e-7,base.EPS,1e-6]:assert np.array_equal(base.bake(orig,eps),before),'baseline full source grid differs'
 after=base.bake(updated);removed=np.argwhere(before&~after);added=np.argwhere(after&~before)
 assert not len(removed);assert all(38.8739<=base.X0+base.STEP*(x+.5)<=39.4 and -6.22<=base.Z0+base.STEP*(z+.5)<=-6.16 for z,x in added)
 print('Exact existing deck:',before.sum(),'cells; actual changed geometry deck:',after.sum(),'removed:',len(removed),'added:',added.tolist())
 if a.write:
  m=re.search(r'inline constexpr unsigned deckRows\[\]=\{.*?\};\s*inline constexpr StairRun deckRuns\[\]=\{.*?\};',source,re.S);assert m
  s=source[:m.start()]+base.encode(after)+source[m.end():];assert np.array_equal(base.old_grid(s),after);a.grid.write_text(s)
if __name__=='__main__':main()
