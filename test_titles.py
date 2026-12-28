"""Exercise the actual CYD and dashboard title selectors on identical seeds."""
from pathlib import Path
import subprocess, tempfile, unittest

class Titles(unittest.TestCase):
 def test_parity(self):
    cpp=r"""
#include "src/personality.h"
#include <random>
#include <cstdio>
#include <cassert>
void emit(uint32_t seed){
 printf("%08X",unsigned(seed));
 for(int j=0;j<11;j++)printf("|%d",sim::bias(seed,j));
 printf("|%s\n",sim::epithet(seed));
}
int main(){
 for(auto s:{0x509ee113u,0x6ee7caedu,0x2cbf4529u,0u,0xffffffffu})emit(s);
 std::mt19937 rng(12);
 int count[11]={};
 for(int n=0;n<1000000;n++){
  auto s=rng();
  int a=sim::signatureAxis(s);
  assert(a>=0&&a<11);
  count[a]++;
  if(n<8192)emit(s);
 }
 for(int n:count)assert(n>=88000&&n<=94000);
}
"""
    with tempfile.TemporaryDirectory() as d:
        exe=d+'/titles'
        subprocess.run(['g++','-O2','-std=c++11','-I.','-x','c++','-','-o',exe],input=cpp,text=True,check=True)
        rows=subprocess.check_output([exe],text=True)
    self.assertEqual([r.split('|')[-1] for r in rows.splitlines()[:3]],['The Industrious','The Fierce','The Stalwart'])
    html=Path('docs/index.html').read_text()
    js=html[html.index('const axes='):html.index('const inventions=')]+html[html.index('function personality('):html.index('function person(')]
    js+=r"""
for(const row of require('fs').readFileSync(0,'utf8').trim().split(/\r?\n/)){
 const id=row.split('|')[0], p=personality(id);
 if([id,...p.traits,p.title].join('|')!==row||Math.max(...p.traits)!==p.traits[titles.indexOf(p.title)])throw Error(row);
}
"""
    subprocess.run(['node','-e',js],input=rows,text=True,check=True)
