import importlib,os,threading,unittest,tempfile,json,re
from urllib.request import urlopen
from unittest.mock import patch
from xml.etree import ElementTree as xml
import test_achievements
class Museum(unittest.TestCase):
 def test_artifacts(self):
    with tempfile.TemporaryDirectory() as d,patch.dict(os.environ,GENESIS_DB=d+'/db',OPEN_REGISTRATION='true'):
        from observatory import server
        importlib.reload(server)
        a=test_achievements.AchievementTests();a.setUp()
        w=dict(a.w,society=[0]*17,beyond=[0,0,0,0,1,0,1,19,10])
        for bad in [[[0,1,1,2,4]],[[6,10,1,0,0]],[[2,1,3,0,0]]*2,[[0,3,99999,0,0]],[[0,4,1,0,3]]]:
            self.assertEqual(server.store('a'*64,dict(w,museum=bad)),400)
        records=[[0,11,0,0,0],[5,300,1,23000,120]]
        self.assertEqual(server.store('a'*64,dict(w,museum=records)),200)
        self.assertEqual(server.store('b'*64,dict(w,museum=[])),409)
        with server.LimitedServer(('127.0.0.1',0),server.Handler) as srv:
            threading.Thread(target=srv.serve_forever,daemon=True).start()
            try:
                def get(route):
                    with urlopen('http://127.0.0.1:'+str(srv.server_port)+route,timeout=5) as r:return r.read()
                self.assertEqual(json.loads(get('/stats.json'))['worlds'][0]['museum'],records)
                self.assertIn(b'sitemap.xml',get('/robots.txt'))
                links=xml.fromstring(get('/sitemap.xml'))
                self.assertEqual(len(links),6)
                self.assertTrue(get('/genesis-card.png').startswith(b'\x89PNG'))
                for page in server.PAGES:
                    html=get(page+'?world=12345678').decode()
                    self.assertIn('rel="canonical" href="'+server.origin()+page+'"',html)
                    self.assertIn('property="og:image"',html)
                    self.assertEqual(json.loads(re.search('type="application/ld.json">(.*?)</script>',html)[1])['url'],server.origin()+page)
            finally:srv.shutdown()
