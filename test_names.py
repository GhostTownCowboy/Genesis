import importlib,os,json,subprocess,tempfile,unittest
from unittest.mock import patch

class Places(unittest.TestCase):
 def test_names(self):
  with tempfile.TemporaryDirectory() as tmp,patch.dict(os.environ,GENESIS_DB=tmp+'/test.db',OPEN_REGISTRATION='true'):
   import observatory.server as s
   importlib.reload(s)
   cpp=r"""
#include "src/world.h"
#include <cstdio>
#include <cassert>
int main(){
 static_assert(sizeof(sim::Snapshot)==9056,"changed ABI");
 for(unsigned id=1;id<=100000;id++)puts(places::Name(id,true).text);
 sim::Snapshot a={};a.world.start(42);a.magic=0x474e0700;a.serial=1;
 a.world.nameMark=places::edition;a.world.tech.compact=1;
 for(unsigned i=0;i<24;i++){a.world.meet(500+i,0);if(i%2)a.world.markPeer(500+i);}
 a.check=sim::checksum(a);sim::packSmall(a);assert(sim::unpackSmall(a));
 assert(a.world.named());
 for(unsigned i=0;i<24;i++)assert(a.world.namedPeer(i)==bool(i%2));
}
"""
   subprocess.run(['g++','-std=c++11','-I.','-x','c++','-','-o',tmp+'/n'],input=cpp,text=True,check=True)
   actual=subprocess.check_output([tmp+'/n'],text=True).splitlines()
   self.assertEqual(actual,[s.place(i) for i in range(1,100001)])
   print('Unique places',len(set(actual)),'max length',max(map(len,actual)),flush=True)
   self.assertFalse(set(actual)&set(s.names))
   self.assertLessEqual(max(map(len,actual)),16)
   self.assertEqual(len(set(actual)),8192)
   rows=[dict(id=x,name=s.names[int(x,16)%8]) for x in '6655141A C7DFB712 F570BB82 509EE113 2D662CB3'.split()]
   s.distinguish(rows)
   self.assertEqual(rows[3]['name'],'Oakhollow')
   self.assertEqual(len(set(r['name'] for r in rows)),5)
   w=dict(id='00000003',tick=1000,population=13,food=120,wood=30,huts=4,births=1,met=0,peak=13,ideas=1)
   for uid,edition,expected in [('00000003',0,'Oakhollow'),('00000004',1,s.place(4))]:
    for marker in [edition,1-edition]:
     self.assertEqual(s.store('a'*64,dict(w,id=uid,naming=marker)),200)
     with s.sqlite3.connect(s.db) as con:
      self.assertEqual(json.loads(con.execute('select body from worlds where id=?',(uid,)).fetchone()[0])['name'],expected)
   self.assertEqual(s.store('a'*64,dict(w,naming=True)),400)
