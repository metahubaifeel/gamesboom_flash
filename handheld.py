import argparse
import os
from pathlib import Path
import sys
import time

from core import BUTTONS, KEYS, MODES, game_dir, game_path, get_adapter, load_profile, play, write_json
from screen import Screen
from saves import backup, restore, snapshots


def run(spec, lang):
    t=lambda en,zh: zh if lang=='zh' else en
    full=spec['exit']=='pad-chord'; ui=Screen(full)
    root=spec['library']; page='home'; idx=0; gameidx=0; message=''; rel=None; seen=False
    library=[]; profile=None; picks=[]; chosen=None; leave_since=None; missing_since=None
    try:
        while True:
            e=ui.edges(); chord={4,6}<=ui.buttons
            if 'close' in e: break
            if full and not ui.pad:
                if missing_since is None: missing_since=time.monotonic()
                if time.monotonic()-missing_since>6: break
                message=t('No mapped controller. Returning in six seconds.','没有可用手柄，六秒后返回系统。')
            elif missing_since is not None: message='';missing_since=None
            ui.box(0,0,640,480,'101a2a'); ui.box(0,0,640,6,'58dfbc')
            ui.text(24,38,'GAMESBOOM   /   FLASH',19,'58dfbc'); ui.text(24,75,spec['label'],23)
            if page=='home':
                rows=[t('Library','游戏库'),t('Test controller','测试摇杆与按键'),'English / 中文',t('Return to frontend','退出到系统')]
            elif page=='library': rows=library or [t('No SWFs in library','游戏库没有 SWF')]
            elif page=='game':
                rows=[t('Play','开始游戏'),t('Controls & turbo','按键与连发'),t('Back up saves','备份游戏进度'),t('Restore backup…','还原进度备份…'),t('Back','返回')]
                ui.text(24,110,rel.name,19,'c3cbd8')
            elif page=='backups':
                rows=[time.strftime('%Y-%m-%d  %H:%M:%S',time.localtime(p.stat().st_mtime))+'   '+p.name[-6:] for p in picks] or [t('No backups yet','还没有进度备份')]
            elif page=='confirm': rows=[t('Cancel','取消'),t('Back up current saves, then restore','备份当前进度，然后还原')]
            elif page=='profile':
                rows=[b+'    '+profile['bindings'][b] for b in BUTTONS]
                if spec['backend']=='classic' and (spec['base']/'native/turbo.so').is_file():
                    rows += ['Turbo · '+b+'    '+profile['turbo'][b] for b in BUTTONS[:3]]
            else: rows=[]
            if rows:
                idx=max(0,min(idx,len(rows)-1)); first=max(0,idx-4)
                for j,label in enumerate(rows[first:first+5], first):
                    y=128+(j-first)*49; selected=j==idx
                    ui.box(18,y,604,44,'29455a' if selected else '182739')
                    if selected: ui.box(18,y,5,44,'58dfbc')
                    ui.text(35,y+30,str(label),20)
                if 'up' in e: idx=max(0,idx-1)
                if 'down' in e: idx=min(len(rows)-1,idx+1)
            if page=='test':
                for n in range(2):
                    x=155+320*n; y=217; ax,ay=ui.axes[2*n:2*n+2]; ui.box(x-68,y-68,136,136,'243849')
                    ui.box(x-1,y-68,2,136,'416376'); ui.box(x-68,y-1,136,2,'416376')
                    ui.box(x+int(61*ax/32768)-5,y+int(61*ay/32768)-5,11,11,'58dfbc')
                    ui.text(x-87,312,('L' if n==0 else 'R')+'  %d / %d'%(ax,ay),16)
                names='South East West North Select Guide Start L3 R3 L1 R1 Up Down Left Right'.split()
                ui.text(24,355,' + '.join(names[i] for i in sorted(ui.buttons)) or t('No buttons held','没有按键按下'),18)
                ui.text(24,388,'L2: %d   R2: %d'%tuple(ui.axes[4:]),18)
                # Allow testing the East button; leave via Menu/Guide, Esc, or a chord.
                if 1 not in ui.buttons: leave_since=None
                elif leave_since is None: leave_since=time.monotonic()
                if ui.GetKeyboardState(None)[41] or 5 in ui.buttons or chord or (leave_since and time.monotonic()-leave_since>1):
                    page='home';idx=1;leave_since=None;ui.prev=set(ui.poll())
            elif page=='gate':
                ui.text(24,180,t('Exit test: press Select + Start together','退出测试：同时按下 Select + Start'),22)
                ui.text(24,225,t('Then release BOTH to play. B cancels.','然后松开两个键开始游戏。B 取消。'),19)
                ui.text(24,288,t('During play: hold both for 0.7 seconds.','游戏中同时按住 0.7 秒退出。'),19,'58dfbc')
                ui.text(24,340,'East / West / North:   '+'   /   '.join(profile['bindings'][b] for b in BUTTONS[:3]),17)
                ui.text(24,371,'D-pad:   '+'   /   '.join(profile['bindings'][b] for b in BUTTONS[3:]),17)
                if 'back' in e: page='game';idx=0
                elif chord: seen=True
                elif seen and ui.pad and not ({4,6}&ui.buttons): page='launch'
            elif page=='profile':
                if 'back' in e: page='game';idx=1
                elif {'left','right','ok'}&e:
                    turbo=idx>=len(BUTTONS); name=BUTTONS[idx-len(BUTTONS) if turbo else idx]
                    sub=profile['turbo' if turbo else 'bindings']; options=MODES if turbo else list(KEYS)
                    sub[name]=options[(options.index(sub[name])+(-1 if 'left' in e else 1))%len(options)]
                    write_json(game_dir(spec,game_path(root,rel))/'profile.json', profile)
            elif page in ('confirm','backups'):
                if 'back' in e or (page=='confirm' and 'ok' in e and idx==0): page='game';idx=3
                elif 'ok' in e and page=='backups' and picks: chosen=picks[idx];page='confirm';idx=0
                elif 'ok' in e and page=='confirm' and idx==1:
                    try: restore(game_dir(spec,game_path(root,rel)),chosen);message=t('Restored','已还原进度')
                    except (ValueError,OSError) as ex: message=str(ex)
                    page='game';idx=3
            elif 'back' in e:
                if page=='home': break
                page,idx=('library',gameidx) if page=='game' else ('home',0)
            elif 'ok' in e:
                if page=='home':
                    if idx==3: break
                    if idx==2: lang='en' if lang=='zh' else 'zh';message=''
                    elif idx==1: page='test'
                    else:
                        library=sorted((p.relative_to(root) for p in root.rglob('*') if p.is_file() and p.suffix.lower()=='.swf'),key=str)
                        page='library';idx=0
                elif page=='library' and library:
                    rel=library[idx];gameidx=idx
                    try: profile=load_profile(game_dir(spec,game_path(root,rel)));page='game';idx=0;message=''
                    except (OSError,ValueError) as ex: message=str(ex)
                elif page=='game':
                    if idx==0:
                        if full and not ui.pad: message=t('No mapped SDL controller; launch blocked','没有已映射的 SDL 手柄，不启动游戏')
                        else: page='gate' if full else 'launch';seen=False;message=''
                    elif idx==1: page='profile';idx=0
                    elif idx==2:
                        try: backup(game_dir(spec,game_path(root,rel)));message=t('Backup verified','备份已校验')
                        except (ValueError,OSError) as ex: message=str(ex)
                    elif idx==3: picks=snapshots(game_dir(spec,game_path(root,rel)));page='backups';idx=0
                    else: page='library';idx=gameidx
            if page=='launch':
                ui.hide()
                try: play(spec,rel,ui.stop_monitor(full))
                except (ValueError,OSError) as ex: message=str(ex)
                finally: ui.open()
                page='game';idx=0
            hint=t('D-pad: move   South: open   East: back','十字键移动   下方键确定   右侧键返回')
            if page=='profile': hint=t('Left/right: change & save   East: back','左右更改并保存   右侧键返回')
            if page=='test': hint=t('Leave: hold East 1s / Guide / Esc','离开：长按右侧键 1 秒 / 菜单键 / Esc')
            if page=='test' and not ui.pad: hint=t('No mapped gamepad · Esc to return','未检测到已映射手柄 · Esc 返回')
            ui.text(22,421,message[:65],15,'ffbd7a');ui.text(22,458,hint,17,'b8c6d3');ui.flip();time.sleep(.035)
    finally: ui.close()

if __name__=='__main__':
    ap=argparse.ArgumentParser();ap.add_argument('adapter');ap.add_argument('--lang',choices=('en','zh'),default='zh' if os.environ.get('LANG','').startswith('zh') else 'en'); args=ap.parse_args()
    import signal
    def finish(signum, frame): raise SystemExit(128+signum)
    signal.signal(signal.SIGTERM,finish)
    try: run(get_adapter(args.adapter),args.lang)
    except (OSError,ValueError,RuntimeError) as exc: sys.exit('Gamesboom Flash: '+str(exc))
