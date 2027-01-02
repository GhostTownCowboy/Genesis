"""Publish a matched pair from this workflow run. Never replace a release or tag."""
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
from unittest.mock import patch

from observatory import factory
from release import VERSION, BUILD

STABLE = 'v' + VERSION
BETA = 'v' + factory.WIDE
TAGS = (BETA, STABLE)  # Keep the stable OTA switch until last.


def require(ok, message):
    if not ok:
        raise ValueError(message)


def notes():
    classic = Path('RELEASE.txt').read_text(encoding='utf-8')
    wide = Path('WIDE.md').read_text(encoding='utf-8')
    def section(text, start, end):
        before, found, rest = text.partition('\n' + start + '\n')
        body, done, _ = rest.partition('\n' + end + '\n')
        require(found and done and body.strip(), 'Check release notes section '+start)
        return body.strip()
    result = {
        STABLE: (section(classic,'Title','Description'),
                 section(classic,'Description','Maintainer steps')),
        BETA: (section(wide,'## Suggested title','## Suggested release description'),
               section(wide,'## Suggested release description','## First test'))
    }
    for tag,(title,_) in result.items():
        require(tag in title.split(), 'Update title for '+tag)
    return result


def validate(root):
    require(re.fullmatch(r'v\d+\.\d+\.\d+', STABLE) and
            re.fullmatch(re.escape(STABLE)+r'-wide\.\d+', BETA), 'Version mismatch')
    paths = {tag:root/('Genesis-'+tag+'-Publish') for tag in TAGS}
    expected = {STABLE:{'catalog.json','Genesis-'+STABLE+'-factory.bin','genesis.meta','genesis-ota.bin'},
                BETA:{'Genesis-wide.bin','wide.json'}}
    for tag,path in paths.items():
        require(path.is_dir(), 'Missing '+str(path)+' (check GENESIS_SIGNING_KEY for Classic)')
        require({p.name for p in path.iterdir()} == expected[tag], 'Unexpected files for '+tag)
        require(all(p.is_file() and not p.is_symlink() for p in path.iterdir()), 'Invalid bundle')
    # Reuse the actual installer checks with strictly local file reads.
    for tag,fetch in [(STABLE,factory.fetch),(BETA,factory.fetch_wide)]:
        def read(url,limit):
            data=(paths[tag]/url.rsplit('/',1)[1]).read_bytes()
            require(len(data)<=limit,'Oversize asset')
            return data
        with patch.object(factory,'download',read):
            version,_,image=fetch()
        require('v'+version==tag,'Wrong installer version')
        if tag==STABLE:
            app=(paths[tag]/'genesis-ota.bin').read_bytes()
            meta=(paths[tag]/'genesis.meta').read_bytes()
            header=struct.pack('<8sII16s32s',b'GEN3CYD1',BUILD,len(app),VERSION.encode(),hashlib.sha256(app).digest())
            require(image[65536:]==app and len(meta)==320 and meta[:64]==header and any(meta[64:]),
                    'OTA metadata, build number or application mismatch')
    return paths


def plan(releases,refs):
    pending=[]
    for tag in TAGS:
        beta=tag==BETA
        existing=next((r for r in releases if r['tag_name']==tag),None)
        if existing:
            require(not existing['draft'] and existing['prerelease']==beta,
                    'Inspect existing draft or incorrect release channel for '+tag)
            print('Keeping published release',tag)
            continue
        require('refs/tags/'+tag not in refs,'Existing tag without release: '+tag)
        for r in releases:
            if r['draft'] or r['prerelease']!=beta:continue
            pattern=r'v(\d+)\.(\d+)\.(\d+)'+(r'-wide\.(\d+)' if beta else '')
            match=re.fullmatch(pattern,r['tag_name'])
            if match:
                require(tuple(map(int,match.groups())) < tuple(map(int,re.findall(r'\d+',tag))),
                        'Refusing to publish an older version: '+tag)
        pending.append(tag)
    return pending


def gh(*args):
    return subprocess.check_output(['gh',*args],text=True).strip()


def run(root,live):
    require(os.environ['GITHUB_REF']=='refs/heads/main','Select main')
    sha=os.environ['GITHUB_SHA']
    paths=validate(root)
    titles=notes()
    releases=[json.loads(line) for line in gh('api','--paginate','repos/{owner}/{repo}/releases?per_page=100',
                 '--jq','.[] | {tag_name, draft, prerelease} | @json').splitlines()]
    refs=gh('api','repos/{owner}/{repo}/git/matching-refs/tags/v','--jq','.[].ref').splitlines()
    pending=plan(releases,refs)
    print('Publish' if live else 'Dry run',pending or 'nothing pending',sha)
    if not live:return
    for tag in pending:
        require(gh('api','repos/{owner}/{repo}/git/ref/heads/main','--jq','.object.sha')==sha,
                'main changed. Run again on the latest commit.')
        title,body=titles[tag]
        flags=['--prerelease','--latest=false'] if tag==BETA else ['--latest']
        assets=sorted(str(p) for p in paths[tag].iterdir())
        print(gh('release','create',tag,'--target',sha,'--title',title,'--notes',body,*flags,*assets))


if __name__=='__main__':
    run(Path('bundles'),os.getenv('PUBLISH')=='true')
