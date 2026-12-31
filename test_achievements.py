import json,sqlite3,tempfile,unittest,os,importlib
from pathlib import Path
from unittest.mock import patch
from observatory import awards

class AchievementTests(unittest.TestCase):
 def setUp(self):
    self.w=dict(id='509EE113',tick=388600,population=150,peak=150,births=168,food=1700,wood=3400,huts=38,ideas=3,met=1,
                age=[8191,67,143,107,22,45,39,0,38860],peers=['6EE7CAED'],lore=[16],gifts=[0],
                progress=[3,150,255,0,0,0,10,20,30,0,0,150]+[0]*13)
 def test_catalog(self):
    rows=awards.evaluate(self.w)
    self.assertEqual(len(rows),260)
    self.assertEqual(len(set(r['title'] for r in rows)),260)
    self.assertEqual(len(set(r['key'] for r in rows)),260)
    self.assertEqual(len(set(r['category'] for r in rows)),11)
    self.assertTrue(all(0<=r['value']<=r['target'] for r in rows))
    js=Path('docs/index.html').read_text()
    self.assertEqual(awards.ORDER,json.loads(js.split('order7=')[1].split(',\n')[0]))
    self.w['progress'][3:6]=[2**32-1,2**32-1,2**23-1]
    wins={r['key'] for r in awards.evaluate(self.w) if r['value']==r['target']}
    self.assertTrue({'story1','turnip','event39','ideas100','years100','met1','field9'}<=wins)
    self.assertFalse({'cropgift','years200','met2'}&wins)
    self.assertNotIn('years108',wins)
    self.w['tick']=108*3600
    self.assertTrue(any(r['key']=='years108' and r['value']==108 for r in awards.evaluate(self.w)))
 def test_migration_and_ownership(self):
    with tempfile.TemporaryDirectory() as tmp,patch.dict(os.environ,GENESIS_DB=tmp+'/db',OPEN_REGISTRATION='true'):
        db=tmp+'/db'
        from observatory import server
        importlib.reload(server)
        self.assertEqual(server.store('a'*64,self.w.copy()),200)
        uid=self.w['id']
        with sqlite3.connect(db) as con:
            con.execute('DROP TABLE achievements')
        importlib.reload(server)
        def read():
            with sqlite3.connect(db) as con:
                return {r['key']:(r['seen'],r['tick']) for r in awards.gallery(con,uid)['items'] if 'seen' in r}
        before=read()
        self.assertIn('food1500',before)
        self.assertIn('event39',before)
        self.assertEqual(server.store('b'*64,dict(self.w,wood=5000)),409)
        self.assertEqual(server.store('a'*64,dict(self.w,tick=388601,wood=5000)),200)
        self.assertEqual(server.store('a'*64,dict(self.w,tick=388600,food=2500)),409)
        self.assertEqual(server.store('a'*64,dict(self.w,tick=388602,food=0,age=[0]*9,lore=[0])),200)
        importlib.reload(server)
        after=read()
        self.assertEqual({key:after[key] for key in before},before)
        self.assertEqual(after['wood4000'][1],388601)
        self.assertNotIn('food2000',after)
 def test_story_direction(self):
    w=dict(self.w,lore=[113],gifts=[1])
    wins={r['key'] for r in awards.evaluate(w) if r['value']==r['target']}
    self.assertTrue({'story7','cropgift','gift1'}<=wins)
    self.assertFalse({'story1','turnip'}&wins)
