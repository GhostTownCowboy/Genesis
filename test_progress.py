import os,sqlite3,tempfile,importlib,unittest
from unittest.mock import patch
class Progress(unittest.TestCase):
 def test_reports(self):
    with tempfile.TemporaryDirectory() as tmp,patch.dict(os.environ,GENESIS_DB=tmp+'/db',OPEN_REGISTRATION='true'):
        import observatory.server as srv
        importlib.reload(srv)
        p=[4,200,2047,4294967295,4294967295,8388607,30,90,150,600,95,5,195]+[0]*12
        w=dict(id='00000003',tick=800000,population=200,food=2100,wood=1500,huts=50,births=205,met=1,peak=200,
               ideas=3,age=[8191,2,3,2,4,2,8,99,600],progress=p,peers=['00000002'],lore=[16],gifts=[100],lifespan=96)
        self.assertEqual(srv.store('a'*64,w.copy()),200)
        self.assertEqual(srv.store('b'*64,dict(w,id='00000001')),200)
        with sqlite3.connect(srv.db) as con:
            self.assertEqual(con.execute("SELECT COUNT(*),MIN(id),MAX(id) FROM pioneers").fetchone(),(100,w['id'],w['id']))
        for k,v in [(0,5),(1,50),(2,2048),(3,True),(5,8388608),(7,12),(9,80001),(10,101),(11,0)]:
            bad=p.copy();bad[k]=v
            self.assertEqual(srv.store('a'*64,dict(w,progress=bad)),400)
        for gifts in [[101],[True],[13],[]]:
            self.assertEqual(srv.store('a'*64,dict(w,gifts=gifts)),400)
