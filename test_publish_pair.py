import os, json, tempfile, unittest, hashlib, subprocess
from pathlib import Path
from unittest.mock import patch
import publish_pair as pair
from release import sign

class Publishing(unittest.TestCase):
    def test_upgrade_guard(self):
        for tag in pair.TAGS:
            with self.assertRaises(ValueError):
                pair.plan([],['refs/tags/'+tag])
            with self.assertRaises(ValueError):
                pair.plan([dict(tag_name=tag,draft=True,prerelease=tag==pair.BETA)],[])
        with self.assertRaises(ValueError):
            pair.plan([dict(tag_name='v9999.0.0',draft=False,prerelease=False)],[])
        with self.assertRaises(ValueError):
            pair.plan([dict(tag_name=pair.BETA,draft=False,prerelease=False)],[])

    def test_pipeline(self):
        with tempfile.TemporaryDirectory() as tmp,patch.dict(os.environ,
                    GITHUB_REF='refs/heads/main',GITHUB_SHA='f'*40):
            root=Path(tmp)
            for tag in pair.TAGS:
                directory=root/('Genesis-'+tag+'-Publish')
                directory.mkdir()
                beta=tag==pair.BETA
                data=bytearray(66048)
                data[32768:32770]=b'\xaaP'
                for offset in (0 if beta else 4096,65536):
                    data[offset]=233
                    if beta:data[offset+12]=9
                entry=dict(name='Genesis',version=tag[1:],sha256=hashlib.sha256(data).hexdigest())
                if beta:
                    entry.update(file='Genesis-wide.bin',chip='ESP32-S3',board='waveshare-800x480-touch')
                    (directory/'wide.json').write_text(json.dumps(entry))
                else:
                    entry.update(file='Genesis-'+tag+'-factory.bin',chip='ESP32',board='ESP32-2432S028 universal')
                    (directory/'catalog.json').write_text(json.dumps([entry]))
                    app=bytes(data[65536:])
                    (directory/'genesis-ota.bin').write_bytes(app)
                    key=subprocess.check_output(['openssl','genrsa','2048'],stderr=subprocess.DEVNULL)
                    (directory/'genesis.meta').write_bytes(sign(key,app))
                    classic=directory
                (directory/entry['file']).write_bytes(data)
            published=[]
            fail=True
            def mock(*args):
                if args[0]=='api':
                    if '--paginate' in args:return '\n'.join(map(json.dumps,published))
                    if 'heads/main' in args[1]:return 'f'*40
                    return ''
                self.assertEqual(args[:2],('release','create'))
                tag=args[2]
                beta=tag==pair.BETA
                self.assertIn('--latest=false' if beta else '--latest',args)
                self.assertEqual('--prerelease' in args,beta)
                self.assertEqual(args[args.index('--target')+1],'f'*40)
                self.assertEqual(sum(str(root) in x for x in args),2 if beta else 4)
                if not beta and fail:raise OSError('Simulated outage')
                published.append(dict(tag_name=tag,draft=False,prerelease=beta))
                return tag
            with patch.object(pair,'gh',mock):
                pair.run(root,False)
                self.assertFalse(published)
                with self.assertRaises(OSError):pair.run(root,True)
                self.assertEqual(len(published),1)
                fail=False
                pair.run(root,True)
                pair.run(root,True)
                self.assertEqual([x['tag_name'] for x in published],list(pair.TAGS))
                published.clear()
                (classic/'genesis-ota.bin').write_bytes(b'wrong')
                with self.assertRaises(ValueError):pair.run(root,True)
                self.assertFalse(published)
                (classic/'genesis.meta').unlink()
                with self.assertRaises(ValueError):pair.run(root,True)
                self.assertFalse(published)
