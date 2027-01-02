import importlib, os, re, tempfile, threading, unittest
from unittest.mock import patch
from urllib.request import urlopen
from urllib.error import HTTPError

class Advertising(unittest.TestCase):
    def test_placements(self):
        with tempfile.TemporaryDirectory() as tmp, patch.dict(os.environ,
                GENESIS_DB=tmp+'/db', ADSENSE_PUBLISHER_ID='', ADSENSE_ENABLED='false',
                ADSENSE_SLOT_LEADERBOARD='123', ADSENSE_SLOT_GUIDE='456',
                ADSENSE_SLOT_SCREENSHOTS='789',GA4_MEASUREMENT_ID='G-FAKE123456'):
            from observatory import server
            importlib.reload(server)
            with server.LimitedServer(('127.0.0.1',0),server.Handler) as srv:
                threading.Thread(target=srv.serve_forever,daemon=True).start()
                def get(path):
                    with urlopen(f'http://127.0.0.1:{srv.server_port}'+path,timeout=4) as r:
                        return r.read().decode(),r.headers
                try:
                    self.assertNotIn('adsense',get('/')[0])
                    with self.assertRaises(HTTPError) as ex:get('/ads.txt')
                    self.assertEqual(ex.exception.code,404)
                    client='ca-pub-0123456789012345'
                    os.environ['ADSENSE_PUBLISHER_ID']=client
                    data,headers=get('/ads.txt')
                    self.assertEqual(data,'google.com, pub-0123456789012345, DIRECT, f08c47fec0942fa0\n')
                    self.assertTrue(headers['Content-Type'].startswith('text/plain'))
                    page=get('/')[0]
                    self.assertIn('google-adsense-account',page)
                    self.assertNotIn('adsbygoogle',page)
                    os.environ['ADSENSE_ENABLED']='true'
                    nonces=set()
                    for route,slot in [('/?a=b','123'),('/index.html','123'),('/guide','456'),
                            ('/guide/','456'),('/guide.html','456'),('/screenshots','789'),
                            ('/screenshots/','789'),('/screenshots.html','789')]:
                        page,headers=get(route)
                        self.assertEqual(page.count('data-ad-slot='),1)
                        self.assertIn(f'data-ad-slot="{slot}"',page)
                        self.assertIn('G-FAKE123456',page)
                        nonce=re.search("nonce-([^']+)",headers['Content-Security-Policy'])[1]
                        self.assertNotIn(nonce,nonces)
                        nonces.add(nonce)
                        self.assertEqual(page.count('<script'),page.count(f'<script nonce="{nonce}"'))
                    for path in ['/install','/museum','/achievements','/stats.json']:
                        page,headers=get(path)
                        self.assertNotIn('adsbygoogle',page)
                        self.assertNotIn(client,page)
                        self.assertNotIn('strict-dynamic',headers['Content-Security-Policy'])
                    os.environ['ADSENSE_SLOT_GUIDE']='456"'
                    self.assertNotIn('adsbygoogle',get('/guide')[0])
                    os.environ['ADSENSE_PUBLISHER_ID']=client+'<'
                    self.assertNotIn('adsense',get('/')[0])
                finally:srv.shutdown()
