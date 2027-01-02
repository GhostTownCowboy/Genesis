import importlib, os, tempfile, threading, unittest
from http.client import HTTPConnection
from unittest.mock import patch

class HeadTests(unittest.TestCase):
    def test_headers_and_verification(self):
        with tempfile.TemporaryDirectory() as tmp, patch.dict(os.environ,
                GENESIS_DB=tmp+'/db', ADSENSE_PUBLISHER_ID='ca-pub-0123456789012345',
                ADSENSE_ENABLED='false', GA4_MEASUREMENT_ID='',
                GENESIS_PUBLIC_URL='https://observatory.idchq.com'):
            from observatory import server
            importlib.reload(server)
            with server.LimitedServer(('127.0.0.1',0),server.Handler) as srv:
                threading.Thread(target=srv.serve_forever,daemon=True).start()
                def fetch(method,path):
                    con=HTTPConnection('127.0.0.1',srv.server_port,timeout=5)
                    try:
                        con.request(method,path,headers={'Host':'idchq.com'})
                        r=con.getresponse()
                        return r.status,dict(r.getheaders()),r.read()
                    finally:con.close()
                try:
                    for path in ['/','/index.html','/ads.txt','/robots.txt','/sitemap.xml',
                                 '/install','/guide','/museum','/screenshots','/achievements','/missing']:
                        status,h,body=fetch('GET',path)
                        code,headers,empty=fetch('HEAD',path)
                        self.assertEqual(status,404 if path=='/missing' else 200)
                        self.assertEqual((code,empty),(status,b''))
                        for key in ['Content-Type','Content-Length','Content-Security-Policy','Cache-Control']:
                            self.assertEqual(h[key],headers[key])
                        self.assertEqual(int(headers['Content-Length']),len(body))
                        if 'text/html' in h['Content-Type']:
                            self.assertEqual(body.count(b'<head>'),1)
                            head=body.split(b'<head>')[1].split(b'</head>')[0]
                            self.assertIn(b'<title>',head)
                            self.assertIn(b'https://observatory.idchq.com/',head)
                            if path in ['/','/index.html']:
                                self.assertIn(b'name="google-adsense-account" content="ca-pub-0123456789012345"',head)
                            self.assertNotIn(b'adsbygoogle',body)
                finally:srv.shutdown()
