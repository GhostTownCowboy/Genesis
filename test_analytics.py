import importlib, os, tempfile, threading, unittest
from unittest.mock import patch
from urllib.request import urlopen

class Analytics(unittest.TestCase):
 def test_web_only(self):
    with tempfile.TemporaryDirectory() as tmp,patch.dict(os.environ,GENESIS_DB=tmp+'/db',GA4_MEASUREMENT_ID=''):
        from observatory import server
        importlib.reload(server)
        with server.LimitedServer(('127.0.0.1',0),server.Handler) as srv:
            threading.Thread(target=srv.serve_forever,daemon=True).start()
            def get(route):
                with urlopen('http://127.0.0.1:'+str(srv.server_port)+route,timeout=5) as r:
                    return r.read(),r.headers['Content-Security-Policy']
            try:
                html,csp=get('/?utm_source=reddit')
                self.assertIn(b'https://ko-fi.com/ghosttowncowboy',html)
                self.assertNotIn(b'googletagmanager',html)
                self.assertNotIn('google',csp)
                os.environ['GA4_MEASUREMENT_ID']="G-FAKE123456';alert(1)"
                self.assertNotIn(b'usagePanel',get('/')[0])
                os.environ['GA4_MEASUREMENT_ID']='G-FAKE123456'
                for route in ['/','/screenshots','/guide','/achievements?world=509EE113']:
                    html,csp=get(route)
                    self.assertEqual(html.count(b'G-FAKE123456'),1)
                    self.assertIn('www.googletagmanager.com',csp)
                for route in ['/stats.json','/install','/install?ref=test']:
                    html,csp=get(route)
                    self.assertNotIn(b'G-FAKE123456',html)
                    self.assertNotIn('google',csp)
            finally:srv.shutdown()
