import os,unittest,tempfile,importlib
from unittest.mock import patch
class Site(unittest.TestCase):
 def test_links(self):
    with tempfile.TemporaryDirectory() as tmp,patch.dict(os.environ,GENESIS_DB=tmp+'/worlds.db',GENESIS_REPO='Owner/Project',CYD_AMAZON_URL=''):
        import observatory.server as srv
        importlib.reload(srv)
        html=srv.home_page().decode()
        self.assertIn('github.com/Owner/Project/releases/latest',html)
        self.assertNotIn('Amazon Associate',html)
        for url in ['https://link.amazon.example.org/x','http://link.amazon/x','javascript:bad','https://amazon.com.example.org/x','https://amzn.to@bad.org/x','http://amzn.to/foo']:
            os.environ['CYD_AMAZON_URL']=url
            self.assertNotIn(b'Amazon Associate',srv.home_page())
        os.environ['CYD_AMAZON_URL']='https://www.amazon.com/dp/example?tag=example&ref=x'
        html=srv.home_page().decode()
        self.assertIn('tag=example&amp;ref=x',html)
        self.assertIn('As an Amazon Associate',html)
        os.environ['CYD_AMAZON_URL']='https://link.amazon/example'
        self.assertIn(b'href="https://link.amazon/example"',srv.home_page())
