import hashlib,re,ssl,unittest
from pathlib import Path

class ObservatoryTLS(unittest.TestCase):
    def test_roots(self):
        roots=Path("src/roots.h").read_text().split('R"CERT(')[1].split(')CERT"')[0]
        trust=ssl.SSLContext(ssl.PROTOCOL_TLS_CLIENT)
        trust.load_verify_locations(cadata=roots)
        blocks=re.findall("-----BEGIN CERTIFICATE-----.*?-----END CERTIFICATE-----",roots,re.S)
        pins={hashlib.sha256(ssl.PEM_cert_to_DER_cert(b)).hexdigest() for b in blocks}
        self.assertEqual(len(pins),4)
        self.assertIn("349dfa4058c5e263123b398ae795573c4e1313c83fe68f93556cd5e8031b3c7d",pins)
        self.assertIn("b085d70b964f191a73e4af0d54ae7a0e07aafdaf9b71dd0862138ab7325a24a2",pins)
        for name in ("network","device_setup"):
            code=Path("src/"+name+".h").read_text()
            self.assertIn("tls.setCACert(roots)",code)
            self.assertNotIn("setInsecure",code)
