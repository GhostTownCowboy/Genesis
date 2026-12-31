"""Build the actual report constructor and submit its output to the server."""
from pathlib import Path
import os, tempfile, unittest, subprocess, importlib, json
from unittest.mock import patch
class Kin(unittest.TestCase):
 def test_report(self):
    with tempfile.TemporaryDirectory() as tmp,patch.dict(os.environ,GENESIS_DB=tmp+'/db',OPEN_REGISTRATION='true'):
        import observatory.server as srv
        importlib.reload(srv)
        source=Path('src/network.h').read_text()
        block=source[source.index(' char payload['):source.index(' WiFiClientSecure tls;',source.index(' char payload['))]
        from release import VERSION
        runner='''#include "checks/mock_string.h"
#include "src/beyond.h"
beyond::Record journey={};
using namespace sim;
int main(){
 World w={};w.start(0x509ee113);w.age.discoveries=8191;w.registry.customs=63;
 for(int i=1;i<=24;i++)w.visit(i,3,8191,7);
 for(unsigned i=0;i<24;i++)w.gift[i]=13;
 w.age.hero=1;w.age.heroWins=3;w.age.trips=w.age.wins=3;
 w.people[0].health=0;w.remember(w.people[0],1);
 for(auto &f:journey.finds)f={1,3,0,0};
 String keeper="ABCDEFGHIJKLMNOPQRSTUVWX";
 '''+block+'''
 puts(report.c_str());
}'''
        runner='#define GEN_VERSION "'+VERSION+'"\n'+runner
        exe=tmp+'/report'
        subprocess.run(['g++','-std=c++11','-x','c++','-','-o',exe],input=runner.encode(),check=True)
        wire=subprocess.check_output([exe]).strip()
        self.assertLessEqual(len(wire),1536)
        doc=json.loads(wire)
        self.assertEqual(doc['firmware'],VERSION)
        for bad in (None,42,'1.2','1.2.3<script>'):
            self.assertEqual(srv.store('a'*64,dict(doc,firmware=bad)),400)
        self.assertEqual(len(doc['museum']),6)
        self.assertEqual(doc['kin'][10],1)
        self.assertEqual(srv.store('a'*64,doc),200)
