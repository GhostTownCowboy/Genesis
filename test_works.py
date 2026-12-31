"""Check identical landmark unlocks across firmware, dashboard and awards."""
import json, subprocess, tempfile, unittest
from pathlib import Path
from observatory import awards

class GreatWorks(unittest.TestCase):
 def test_parity(self):
    html=Path('docs/index.html').read_text()
    rows=json.loads(html.split('const works11=')[1].split(';')[0])
    header=Path('src/works.h').read_text()
    for i,row in enumerate(rows):
        self.assertEqual(tuple(row[:3]),awards.WORKS[i][:3])
        self.assertEqual(len(row[4]),64)
        self.assertIn('{'+','.join(json.dumps(v) for v in row)+'}',header)
    self.assertEqual(json.loads(html.split('const gates11=')[1].split(';')[0]),[list(g) for g in awards.GATES])
    with tempfile.TemporaryDirectory() as tmp:
        runner=tmp+'/skyline'
        subprocess.run(['g++','-I.','-std=c++11','-x','c++','-','-o',runner],input=b"""
#include <cstdio>
#include <cassert>
#include "src/works.h"
int main(){
 for(unsigned seed=0xFEDCBA00;seed<0xFEDCBA08;seed++){
  sim::World w={};w.start(seed);
  w.tech.since[3]=360;
  for(int k=0;k<100;k++)w.unlock(k);
  assert(!works::Plan(w).total());
  w.tech.era=4;
  for(unsigned i=0;i<8;i++)for(int before=1;before>=0;before--){
   w.tick=(360+works::gates[i].years*360-before)*10;
   sim::World old=w;
   works::Plan plan(w);
   assert(plan.total()==i+1-before);
   assert(!memcmp(&old,&w,sizeof w));
   printf("%u %u",seed,w.tick);
   for(unsigned j=0;j<8;j++)if(plan.done(j))printf(" %u",plan.id(j));
   puts("");
  }
 }
}""",check=True)
        cases=[]
        for line in subprocess.check_output([runner]).decode().splitlines():
            seed,tick,*expected=map(int,line.split())
            world=dict(id='%08X'%seed,tick=tick,age=[8191],progress=[4,200,2047,2**32-1,2**32-1,2**23-1,30,60,90,360])
            self.assertEqual(awards.great_works(world),expected)
            cases.append([world,len(expected)])
        world['progress'][3:6]=[0,0,0]
        self.assertFalse(awards.great_works(world))
        cases[-1][1]=0
        script=html[html.index('const inventions='):html.index('function showProgress(')]
        subprocess.run(['node','-e',script+"""
function add(parent,tag,textContent){let e={textContent,children:[],getContext:()=>null}; parent.children.push(e);return e}
for(const [w,expected] of JSON.parse(require('fs').readFileSync(0))){
 const root={children:[]};showWorks(root,w);
 require('assert').ok(root.children[0].children[0].textContent.includes(' '+expected+'/8'))
}"""],input=json.dumps(cases).encode(),check=True)
