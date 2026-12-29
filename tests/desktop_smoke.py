"""Opt-in: run under xvfb-run on Linux. Checks an actual Ruffle window, not just an exit code."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from core import get_adapter, play
from probe import probe

if __name__=='__main__':
    with tempfile.TemporaryDirectory() as tmp:
        tmp=Path(tmp); lib=tmp/'library';lib.mkdir();(lib/'test.swf').write_bytes(probe())
        spec=get_adapter('linux'); spec.update(library=lib,state=tmp/'state',player=Path(sys.argv[1]).resolve())
        deadline=time.monotonic()+20; seen=[]
        def check():
            if time.monotonic()>deadline: raise RuntimeError('Timed out before matching the rendered probe color')
            if seen: return False
            ids=subprocess.run(['xdotool','search','--onlyvisible','--name','Ruffle'],capture_output=True,text=True).stdout.splitlines()
            for wid in ids:
                # Sample the center, away from UI/title/letterboxing. No captures retained.
                pixel=subprocess.run(['import','-window',wid,'-gravity','center','-crop','1x1+0+0','-depth','8','rgb:-'],capture_output=True,timeout=4).stdout
                if len(pixel)==3 and all(abs(a-b)<=3 for a,b in zip(pixel,bytes.fromhex('16a67c'))):
                    seen.append(pixel.hex())
                    subprocess.run(['xdotool','windowfocus','--sync',wid,'key','ctrl+q'],check=True,timeout=4)
                    break
            return False
        play(spec,'test.swf',check)
        if not seen: raise SystemExit('No matching rendered frame')
        print('PASS Ruffle Desktop rendered original probe, center RGB',seen[-1],'; player quit normally and supervisor returned')
