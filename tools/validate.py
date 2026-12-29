"""Validate schema v1 adapters and evidence before packing or accepting a PR."""
import json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]

def check(ok,msg):
    if not ok: raise ValueError(msg)

def main():
    ids=set()
    for p in (ROOT/'adapters').glob('*.json'):
        a=json.loads(p.read_text()); required={'id','label','backend','frontend','renderer','exit','player','arch','status','library','state'}
        check(required<=a.keys() and p.stem==a['id'],'adapter fields/id: '+p.name); ids.add(p.stem)
        check(a['status']=='candidate','Stable promotion requires a reviewed release policy')
        check((a['backend'],a['exit']) in [('classic','pad-chord'),('desktop','window-or-pad')],'unknown contract')
        check(a['package'] in (('ports-arm64',) if a['backend']=='classic' else ('desktop-sh','desktop-command','desktop-pythonw')), 'unknown package family')
        if a['backend']=='classic':
            import re
            check(all(re.fullmatch('[0-9a-f]{64}',a[k]) for k in ('digest','multi_digest')),'classic binary digests')
    for r in json.loads((ROOT/'compat/results.json').read_text()):
        check(r['adapter'] in ids and all(r.get(k) for k in ('device','system','frontend','runtime','renderer','checked','proof')),'incomplete evidence')
        check(r['evidence'] in ('build-only','offscreen','hardware','external-install') and isinstance(r['not_checked'],list),'invalid evidence')
        check(r['result'] in ('candidate','partial','failed','passed'),'unknown result')
        check(r['result']!='passed' or (r['evidence']=='external-install' and not r['not_checked']),'cannot promote partial results')
    print('OK: adapters and compatibility evidence')
if __name__=='__main__': main()
