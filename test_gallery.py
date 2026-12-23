import http.client
import importlib
import os
from pathlib import Path
import tempfile
import threading
import unittest
from unittest.mock import patch

class Gallery(unittest.TestCase):
    def test_routes(self):
        with tempfile.TemporaryDirectory() as tmp, patch.dict(os.environ,GENESIS_DB=tmp+'/db'):
            import observatory.server as srv
            importlib.reload(srv)
            with srv.LimitedServer(('127.0.0.1',0),srv.Handler) as server:
                threading.Thread(target=server.serve_forever,daemon=True).start()
                def fetch(path,status=200,mime='text/html'):
                    client=http.client.HTTPConnection(*server.server_address,timeout=5)
                    try:
                        client.request('GET',path)
                        res=client.getresponse()
                        self.assertEqual(res.status,status,path)
                        if status==200:self.assertEqual(res.headers.get_content_type(),mime)
                        return res.read()
                    finally:client.close()
                try:
                    self.assertIn(b'href="/screenshots"',fetch('/'))
                    page=fetch('/screenshots')
                    self.assertEqual(page,fetch('/screenshots/?utm_source=instagram'))
                    self.assertIn(b'Inside Oakhollow',page)
                    assets=list(Path('docs/screenshots').glob('*.png'))
                    self.assertEqual(len(assets),22)
                    for img in assets:
                        self.assertEqual(fetch('/screenshots/'+img.name,200,'image/png'),img.read_bytes())
                    for path in ['/screenshots/99.png','/screenshots/../server.py','/screenshots/index.html','/screenshots/%2e%2e%2fserver.py']:
                        fetch(path,404)
                finally:server.shutdown()
