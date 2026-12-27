import unittest, tempfile, subprocess, importlib, sqlite3, os
from unittest.mock import patch
from pathlib import Path
import test_achievements

class Beyond(unittest.TestCase):
 def test_storage(self):
    src=Path('src/main.cpp').read_text()
    reset=Path('src/keeper_reset.h').read_text()
    net=Path('src/network.h').read_text()
    body=(src[src.index('Snapshot live='):src.index('void archiveLog')]+
          src[src.index('constexpr size_t flashBytes='):src.index('String personById')]+
          net[net.index('struct RadioSettings'):net.index('String keeper')]+
          reset[:reset.index('bool archiveOnline')]+
          'bool archiveOnline(const Ticket&){return false;}\n'+reset[reset.index('void execute'):])
    with tempfile.TemporaryDirectory() as tmp:
        Path(tmp,'production.inc').write_text(body)
        subprocess.run(['g++','-I.','-I'+tmp,'-std=c++11','checks/storage9.cpp','-o',tmp+'/test'],check=True)
        subprocess.run([tmp+'/test'],check=True)
 def test_retirement(self):
    fixture=test_achievements.AchievementTests()
    fixture.setUp()
    with tempfile.TemporaryDirectory() as tmp,patch.dict(os.environ,GENESIS_DB=tmp+'/db',OPEN_REGISTRATION='true'):
        from observatory import server
        importlib.reload(server)
        w=dict(fixture.w,society=[0]*17,beyond=[1,0,120,2,8,4,5,13,125])
        uid=dict(id=w['id'])
        self.assertEqual(server.store('a'*64,w.copy()),200)
        self.assertEqual(server.store('a'*64,dict(w,beyond=[1,0,120,2,8,9,5,13,125])),400)
        self.assertEqual(server.archive('b'*64,uid),403)
        self.assertEqual(server.archive('a'*64,uid),200)
        with sqlite3.connect(tmp+'/db') as con:
            self.assertEqual(con.execute("select id from retired").fetchone()[0],w['id'])
            self.assertEqual(server.store('a'*64,dict(fixture.w,tick=w['tick']+1)),200)
            self.assertIsNone(con.execute("select id from retired").fetchone())
