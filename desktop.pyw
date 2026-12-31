#!/usr/bin/env python3
"""Gamesboom Flash desktop frontend (Windows / macOS / Linux).

Pure Standard Library + Tk Canvas: one token-driven UI, no extra packages.
Ruffle Desktop renders gameplay and owns input; this app only manages library,
per-game controls/turbo, file backups and launch supervision.
"""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import sys
import threading
import time
import tkinter as tk
from tkinter import filedialog
from tkinter import font as tkfont

from core import (BUTTONS, KEYS, MODES, game_dir, game_path, get_adapter,
                  load_profile, play, profile, read_json, write_json)
from saves import backup, restore, snapshots
import ui_kit as K
import motion as M
import i18n

APP_NAME='Gamesboom Flash'
FONT_FAMILY=('Segoe UI' if sys.platform=='win32' else 'Helvetica Neue' if sys.platform=='darwin' else 'Noto Sans CJK SC')
TURBO_BUTTONS=BUTTONS[:3]
KEY_LABEL={'space':'Space','return':'Enter','up':'↑','down':'↓','left':'←','right':'→'}


def key_label(k): return KEY_LABEL.get(k,k.upper())
def mode_label(lang,m): return i18n.translate(lang,'controls.mode.'+m)
def size_label(n):
    if n<1024: return f'{n} B'
    if n<1024*1024: return f'{n/1024:.1f} KB'
    return f'{n/1024/1024:.1f} MB'
def hx(c): return '#%02x%02x%02x'%tuple(c[:3])


def find_ruffle():
    override=os.environ.get('GAMESBOOM_RUFFLE') or os.environ.get('JJF_PLAYER')
    cands=[]
    if override: cands.append(Path(override))
    which=shutil.which('ruffle')
    if which: cands.append(Path(which))
    if sys.platform=='win32':
        for env in ('LOCALAPPDATA','PROGRAMFILES','PROGRAMFILES(X86)'):
            base=os.environ.get(env)
            if base:
                cands += [Path(base)/'Programs'/'Ruffle'/'ruffle.exe',Path(base)/'Ruffle'/'ruffle.exe']
        cands.append(Path.home()/'Downloads'/'ruffle.exe')
    elif sys.platform=='darwin':
        cands += [Path('/Applications/Ruffle.app/Contents/MacOS/ruffle'),Path.home()/'Applications'/'Ruffle.app'/'Contents'/'MacOS'/'ruffle']
    else:
        cands += [Path.home()/'.local'/'bin'/'ruffle',Path('/usr/bin/ruffle'),Path('/usr/local/bin/ruffle')]
    for p in cands:
        if p.is_file() and os.access(str(p),os.X_OK): return p.resolve()
    return None


class DesktopUI:
    def __init__(self,root,demo=False,spec_override=None):
        self.root=root; self.demo=demo
        root.title(APP_NAME); root.configure(bg=hx(K.BG))
        if not demo:
            root.geometry('1000x720'); root.minsize(760,560)
        self.canvas=tk.Canvas(root,bg=hx(K.BG),highlightthickness=0)
        self.canvas.pack(fill='both',expand=True)
        self.s=1.0; self.ox=0; self.oy=0
        self.hits=[]; self.images={}; self.fonts={}
        self.lang='zh'; self.page='home'; self.idx=0
        self.message=''; self.tone='muted'
        self.library=[]; self.row=0; self.rel=None; self.profile=None
        self.picks=[]; self.chosen=None; self.dialog_kind='exit'
        self.error_text=''; self.loading_pct=35
        self.active=False; self.stop_event=threading.Event(); self.closing=False
        self.result=[]
        self.anim_page=None; self.anim_active=False; self.anim_job=None
        self.anim_dy=0.0; self.anim_scale=1.0; self.anim_start=0.0
        self.motion_reduced=M.reduced_motion()
        self.player=None; self.library_dir=None; self.settings=None; self.base_state=None
        self.spec=spec_override
        if not demo: self._load_spec()
        self.canvas.bind('<Configure>',lambda e:self.render())
        self.canvas.bind('<Button-1>',self._click)
        root.bind('<Up>',lambda e:self._key('up'))
        root.bind('<Down>',lambda e:self._key('down'))
        root.bind('<Left>',lambda e:self._key('left'))
        root.bind('<Right>',lambda e:self._key('right'))
        root.bind('<Return>',lambda e:self._key('ok'))
        root.bind('<space>',lambda e:self._key('ok'))
        root.bind('<Escape>',lambda e:self._key('back'))
        root.bind('<BackSpace>',lambda e:self._key('back'))
        root.protocol('WM_DELETE_WINDOW',self._close_window)
        self.reload_library()

    # ---------- setup / persistence ----------
    def _load_spec(self):
        target={'linux':'linux','win32':'windows','darwin':'macos'}.get(sys.platform)
        if not target: raise SystemExit('No adapter for '+sys.platform)
        bundled=list((Path(__file__).resolve().parent/'adapters').glob('*.json'))
        if len(bundled)==1: target=bundled[0].stem
        spec=get_adapter(target); self.spec=spec
        self.settings=spec['state']/'desktop.json'; self.base_state=spec['state']
        self.lang='zh' if os.environ.get('LANG','').startswith('zh') else 'en'
        try:
            if self.settings.is_file():
                cfg=read_json(self.settings)
                if 'zh' in cfg: self.lang='zh' if cfg['zh'] else 'en'
                for k in ('library','player'):
                    if k in cfg: spec[k]=Path(cfg[k]).resolve()
        except (ValueError,OSError,TypeError) as ex: self.message=str(ex); self.tone='danger'
        self.player=spec.get('player')
        if not self.player or not Path(self.player).is_file():
            found=find_ruffle()
            if found: spec['player']=found; self.player=found
        self.library_dir=spec.get('library')
        if not self.library_dir or not Path(self.library_dir).is_dir():
            default=Path.home()/'Gamesboom Flash Games'
            if default.is_dir(): spec['library']=default.resolve(); self.library_dir=default.resolve()
        self._update_state()

    def _update_state(self):
        if self.demo or not self.spec: return
        key=hashlib.sha256(os.fsencode(os.path.normcase(str(self.library_dir)))).hexdigest()
        self.spec['state']=self.base_state/'libraries'/key
        self._refresh_library()

    def persist(self):
        if self.demo or not self.settings: return
        try: write_json(self.settings,{'zh':self.lang=='zh','library':str(self.library_dir or ''),'player':str(self.player or '')})
        except OSError: pass

    def t(self,key,**fmt): return i18n.translate(self.lang,key,**fmt)

    def _refresh_library(self):
        root=Path(self.library_dir) if self.library_dir else None
        if root and root.is_dir():
            self.library=sorted((p.relative_to(root) for p in root.rglob('*') if p.is_file() and p.suffix.lower()=='.swf'),key=str)
        else: self.library=[]
        self.row=min(self.row,max(0,len(self.library)-1))

    def reload_library(self):
        self._refresh_library()
        if self.rel in self.library: self.row=self.library.index(self.rel)
        else: self.rel=None

    def _choose_library(self):
        d=filedialog.askdirectory(parent=self.root,title=self.t('common.select_your_swf_game_library'))
        if d:
            self.library_dir=Path(d).resolve(); self.spec['library']=self.library_dir
            self.rel=None; self._update_state(); self.persist()
            self.message=self.t('common.library_selected'); self.tone='accent'

    def _choose_player(self):
        d=filedialog.askopenfilename(parent=self.root,title=self.t('common.select_trusted_ruffle_executable'))
        if d:
            path=Path(d).resolve()
            if sys.platform=='darwin' and path.suffix.lower()=='.app': path=path/'Contents/MacOS/ruffle'
            self.player=path; self.spec['player']=path; self.persist()
            self.message=self.t('common.ruffle_player_selected'); self.tone='accent'

    def _load_game(self,rel):
        self.rel=rel
        self.profile=load_profile(game_dir(self.spec,game_path(Path(self.library_dir),rel)))

    def _save_profile(self):
        write_json(game_dir(self.spec,game_path(Path(self.library_dir),self.rel))/'profile.json',profile(self.profile))

    def _start_play(self):
        if self.active: return
        try:
            self._load_game(self.rel)
            rel=self.rel
        except (ValueError,OSError) as ex:
            self.error_text=str(ex); self.prev_page=self.page; self.page='error'; return
        self.active=True; self.stop_event.clear(); self.result=[]
        self.message=self.t('common.launching_game'); self.tone='muted'; self.loading_pct=28
        self.page='loading'; self.render(); self.root.update_idletasks()
        def work():
            try: play(self.spec,rel,self.stop_event.is_set)
            except Exception as ex: self.result.append(str(ex))
        t=threading.Thread(target=work,daemon=True); t.start()
        self._poll_thread(t)

    def _poll_thread(self,t):
        if t.is_alive():
            self.loading_pct=min(92,self.loading_pct+7)
            if self.page=='loading': self.render()
            self.root.after(120,lambda:self._poll_thread(t)); return
        self.active=False
        if self.result:
            self.error_text=self.result[0]; self.prev_page='game'; self.page='error'; self.message=''; self.tone='muted'
        else:
            self.page='game'; self.idx=0; self.message=self.t('common.returned_from_player'); self.tone='accent'
        if self.closing:
            self.root.destroy(); return
        self.render()

    # ---------- input ----------
    def _key(self,action):
        if self.page in ('confirm','gate','error'):
            self._move(action); return
        self._move(action)

    def _move(self,action):
        p=self.page
        if p=='home':
            if action=='up': self.idx=(self.idx-2)%4
            elif action=='down': self.idx=(self.idx+2)%4
            elif action=='left': self.idx=(self.idx+3)%4
            elif action=='right': self.idx=(self.idx+1)%4
            elif action=='ok':
                if self.idx==0: self.page='library'; self.idx=self.row; self.message=''
                elif self.idx==1: self._choose_player()
                elif self.idx==2: self._toggle_lang()
                elif self.idx==3: self._open_exit()
            elif action=='back': self._open_exit()
        elif p=='library':
            if action=='up': self.idx=max(0,self.idx-1); self.row=self.idx
            elif action=='down': self.idx=min(max(0,len(self.library)-1),self.idx+1); self.row=self.idx
            elif action=='ok' and self.library: self._open_game()
            elif action=='back': self.page='home'; self.idx=0; self.message=''
        elif p=='game':
            if action=='up': self.idx=max(0,self.idx-1)
            elif action=='down': self.idx=min(4,self.idx+1)
            elif action=='back': self.page='library'; self.idx=self.row
            elif action=='ok': self._game_action()
        elif p=='controls':
            if action=='back': self.page='game'; self.idx=1
            elif action in ('left','right','ok'):
                turbo=self.idx>=len(BUTTONS); name=BUTTONS[self.idx-len(BUTTONS) if turbo else self.idx]
                sub=self.profile['turbo' if turbo else 'bindings']; opts=MODES if turbo else list(KEYS)
                sub[name]=opts[(opts.index(sub[name])+(1 if action=='right' else -1))%len(opts)]
                self._save_profile(); self.message=self.t('common.saved_automatically'); self.tone='accent'
        elif p=='backups':
            if action=='back': self.page='game'; self.idx=3; self.message=''
            elif action=='up' and self.picks: self.idx=max(0,self.idx-1)
            elif action=='down' and self.picks: self.idx=min(len(self.picks)-1,self.idx+1)
            elif action=='ok' and self.picks:
                self.chosen=self.picks[self.idx]; self.idx=0; self.dialog_kind='restore'
                n=self.picks.index(self.chosen)+1; when=time.strftime('%Y-%m-%d  %H:%M',time.localtime(self.chosen.stat().st_mtime))
                self.confirm_label=self.t('backup.item_detail',n=n,when=when)
                self.page='confirm'; self.message=self.t('common.cancel_is_default'); self.tone='muted'
        elif p=='confirm':
            if action=='up': self.idx=0
            elif action=='down': self.idx=1
            elif action=='back' or (action=='ok' and self.idx==0):
                if self.dialog_kind=='restore': self.page='backups'; self.idx=0
                elif self.dialog_kind=='gate': self.page='game'; self.idx=0
                elif self.dialog_kind=='exit': self.page='home'; self.idx=3; self.message=''
                self.message=''; self.tone='muted'
            elif action=='ok' and self.idx==1: self._confirm_action()
        elif p=='gate':
            if action=='up': self.idx=0
            elif action=='down': self.idx=1
            elif action=='back': self.page='game'; self.idx=0
            elif action=='ok':
                if self.idx==0: self.page='game'; self.idx=0
                else: self._start_play()
        elif p=='error':
            if action in ('ok','back'):
                self.page=getattr(self,'prev_page','game'); self.idx=0; self.message=''; self.tone='muted'
        self.render()

    def _click(self,ev):
        if not self.s: return
        x=(ev.x-self.ox)/self.s; y=(ev.y-self.oy)/self.s
        for hx0,hy0,w,h,cb in reversed(self.hits):
            if hx0<=x<=hx0+w and hy0<=y<=hy0+h:
                cb(); return

    def _close_window(self):
        self._open_exit()

    def _open_exit(self):
        self.dialog_kind='exit'; self.idx=0; self.page='confirm'; self.message=''; self.tone='muted'; self.render()

    def _toggle_lang(self):
        self.lang='en' if self.lang=='zh' else 'zh'; self.persist(); self.message=''; self.render()

    def _open_game(self):
        if not self.library: return
        try:
            self._load_game(self.library[self.idx]); self.row=self.idx; self.page='game'; self.idx=0; self.message=''
        except (OSError,ValueError) as ex:
            self.error_text=str(ex); self.prev_page='library'; self.page='error'
        self.render()

    def _game_action(self):
        i=self.idx
        if i==0:
            if not self.player or not Path(self.player).is_file():
                self.error_text=self.t('common.ruffle_desktop_not_found_choose_the_play')
                self.prev_page='game'; self.page='error'; self.render(); return
            self.dialog_kind='gate'; self.idx=0; self.page='gate'; self.render(); return
        if i==1: self.page='controls'; self.idx=0; self.message=''; self.tone='muted'
        elif i==2:
            try:
                backup(game_dir(self.spec,game_path(Path(self.library_dir),self.rel)))
                self.message=self.t('common.backup_verified'); self.tone='accent'
            except (ValueError,OSError) as ex: self.error_text=str(ex); self.prev_page='game'; self.page='error'
        elif i==3:
            self.picks=snapshots(game_dir(self.spec,game_path(Path(self.library_dir),self.rel)))
            self.page='backups'; self.idx=0; self.message=self.t('common.choose_a_backup'); self.tone='muted'
        else: self.page='library'; self.idx=self.row
        self.render()

    def _confirm_action(self):
        if self.dialog_kind=='exit':
            if self.active:
                self.closing=True; self.stop_event.set()
            else:
                self.root.destroy()
        elif self.dialog_kind=='restore':
            try:
                restore(game_dir(self.spec,game_path(Path(self.library_dir),self.rel)),self.chosen)
                self.page='game'; self.idx=3; self.message=self.t('common.saves_restored'); self.tone='accent'
            except (ValueError,OSError) as ex:
                self.error_text=str(ex); self.prev_page='backups'; self.page='error'; self.message=''; self.tone='muted'
        self.render()

    # ---------- drawing helpers ----------
    def _T(self,x,y,text,size=14,color=None,bold=False,anchor='nw',maxw=None):
        text=str(text)
        key=(int(round(size)),bold)
        if key not in self.fonts:
            self.fonts[key]=tkfont.Font(family=FONT_FAMILY,size=-max(8,int(round(size*self.s))),weight='bold' if bold else 'normal')
        f=self.fonts[key]
        if maxw is not None:
            while text and f.measure(text)>maxw*self.s:
                text=text[:-2]+'…' if len(text)>2 else '…'
        px,py=self._P(x,y)
        self.canvas.create_text(px,py,text=text,anchor=anchor,font=f,fill=hx(color or K.TEXT))

    def _P(self,x,y):
        if self.anim_active:
            cx,cy=320.0,240.0
            x=cx+self.anim_scale*(x-cx); y=cy+self.anim_scale*(y-cy)+self.anim_dy
        return self.ox+x*self.s,self.oy+y*self.s

    def _R(self,x,y,w,h,r,fill,stroke=None,sw=1):
        r=max(0,min(r,w/2,h/2)); pts=[]
        import math
        corners=[(x+w-r,y+r,-90),(x+w-r,y+h-r,0),(x+r,y+h-r,90),(x+r,y+r,180)]
        for cx,cy,start in corners:
            for k in range(4):
                a=math.radians(start+k*90/3); pts.extend(self._P(cx+r*math.cos(a),cy+r*math.sin(a)))
        if len(pts)>=6:
            kw={'fill':hx(fill) if fill else '','outline':hx(stroke) if stroke else '','width':max(1,int(round(sw*self.s))),'joinstyle':'round'}
            self.canvas.create_polygon(pts,**kw)

    def _hit(self,x,y,w,h,cb): self.hits.append((x,y,w,h,cb))

    def _panel(self,x,y,w,h,fill=K.SURFACE,stroke=K.STROKE,r=K.R_CARD):
        self._R(x,y,w,h,r,fill,stroke)

    def _icon(self,name,x,y,size,alpha=1.0):
        p=K.ICON_DIR/(name+'.png')
        if not p.is_file(): return
        key=(name,size)
        if key not in self.images:
            try:
                img=tk.PhotoImage(file=str(p)); sub=max(1,int(round(618/size))); self.images[key]=img.subsample(sub)
            except Exception: return
        px,py=self._P(x,y); self.canvas.create_image(px,py,image=self.images[key],anchor='nw')

    def _pill(self,x,y,text,size=11,bg=K.SURFACE3,fg=K.TEXT2,pad=8,bold=True):
        w=tkfont.Font(family=FONT_FAMILY,size=-max(8,int(round(size*self.s))),weight='bold' if bold else 'normal').measure(str(text))/self.s+pad*2
        self._R(x,y,w,size+10,(size+10)/2,bg); self._T(x+pad,y+size+1,text,size,fg,bold); return w

    def _keycap(self,x,y,w,h,label,active=False,size=14):
        self._R(x,y,w,h,7,K.ACCENT if active else K.SURFACE3,K.ACCENT if active else K.STROKE,1)
        self._T(x+w/2,y+h/2,label,size,K.ACCENT_INK if active else K.TEXT,True,anchor='center')

    def _button(self,x,y,w,h,label,variant='secondary',focused=False,cb=None):
        if variant=='primary': fill,stroke,fg=K.ACCENT,K.ACCENT,K.ACCENT_INK
        elif variant=='danger': fill,stroke,fg=K.DANGER_BG,K.DANGER if focused else (94,48,58),K.DANGER
        elif variant=='warn': fill,stroke,fg=(54,42,24),K.WARN if focused else (92,72,38),K.WARN
        else: fill,stroke,fg=(K.SELECT if focused else K.SURFACE2),(K.ACCENT if focused else K.STROKE),(K.TEXT if focused else K.TEXT2)
        self._R(x,y,w,h,11,fill,stroke,1)
        self._T(x+w/2,y+h/2,label,14,fg,True,anchor='center')
        if cb: self._hit(x,y,w,h,cb)

    def _footer(self,hints):
        self.canvas.create_line(*self._P(0,434),*self._P(640,434),fill=hx(K.STROKE))
        x=20
        for key,label in hints:
            if not label: continue
            if key:
                self._T(x,443,key,11,K.ACCENT,True); x+=tkfont.Font(family=FONT_FAMILY,size=-max(8,int(round(11*self.s))),weight='bold').measure(key)/self.s+5
            self._T(x,443,label,14,K.TEXT2); x+=tkfont.Font(family=FONT_FAMILY,size=-max(8,int(round(14*self.s)))).measure(label)/self.s+16

    def _header(self,game=None):
        self._R(20,14,26,26,8,K.ACCENT)
        self._T(33,27,'G',23,K.ACCENT_INK,True,anchor='center')
        self._T(54,13,'Gamesboom',23,K.TEXT,True)
        gw=tkfont.Font(family=FONT_FAMILY,size=-max(8,int(round(23*self.s))),weight='bold').measure('Gamesboom')/self.s
        self._T(54+gw+6,13,'Flash',23,K.ACCENT,True)
        if game:
            label=str(game); maxw=210
            f=tkfont.Font(family=FONT_FAMILY,size=-max(8,int(round(14*self.s))))
            while f.measure(label)/self.s>maxw and len(label)>3: label=label[:-2]+'…'
            w=f.measure(label)/self.s+20
            self._R(620-w,14,w,28,14,K.SURFACE,K.STROKE)
            self._T(620-w+10,21,label,14,K.TEXT2)
        self.canvas.create_line(*self._P(0,55),*self._P(640,55),fill=hx(K.STROKE))

    def _heading(self,title,sub=None):
        self._T(20,68,title,23,K.TEXT,True)
        if sub: self._T(20,98,sub,14,K.MUTED,maxw=600)

    def _status(self):
        if not self.message: return
        col={'warn':K.WARN,'danger':K.DANGER,'accent':K.ACCENT,'muted':K.TEXT2}.get(self.tone,K.TEXT2)
        self.canvas.create_oval(*self._P(21,414),*self._P(27,420),fill=hx(col),outline='')
        self._T(34,406,self.message,14,col,maxw=586)

    def _fail(self,text):
        self.error_text=text

    # ---------- pages ----------
    def _anim_tick(self):
        self.anim_job=None
        if not self.canvas.winfo_exists(): return
        elapsed=time.monotonic()-self.anim_start
        p=min(1.0,elapsed/M.DURATION_NORMAL)
        e=M.ease_emphasized(p)
        self.anim_dy=16.0*(1.0-e); self.anim_scale=0.98+0.02*e
        if p>=1.0:
            self.anim_active=False; self.anim_dy=0.0; self.anim_scale=1.0; self.anim_page=self.page
            self.render(); return
        self.render()
        self.anim_job=self.root.after(16,self._anim_tick)

    def render(self):
        if not self.canvas.winfo_exists(): return
        if not self.anim_active and self.anim_page is None: self.anim_page=self.page
        elif not self.anim_active and not self.demo and not self.motion_reduced and self.anim_page!=self.page:
            self.anim_page=self.page; self.anim_start=time.monotonic(); self.anim_active=True
            self.anim_dy=16.0; self.anim_scale=0.98
            self.anim_job=self.root.after(16,self._anim_tick)
        w=max(1,self.canvas.winfo_width()); h=max(1,self.canvas.winfo_height())
        self.s=min(w/640.0,h/480.0); self.ox=(w-640*self.s)/2; self.oy=(h-480*self.s)/2
        self.hits=[]; self.canvas.delete('all')
        self.canvas.configure(bg=hx(K.BG))
        self.canvas.create_rectangle(0,0,w,h,fill=hx(K.BG),outline='')
        if self.page=='home': self.draw_home()
        elif self.page=='library': self.draw_library()
        elif self.page=='game': self.draw_game()
        elif self.page=='controls': self.draw_controls()
        elif self.page=='backups': self.draw_backups()
        elif self.page=='confirm': self.draw_dialog()
        elif self.page=='gate': self.draw_gate()
        elif self.page=='loading': self.draw_loading()
        elif self.page=='error': self.draw_error()
        else: self.draw_home()

    def draw_home(self):
        lang=self.lang
        self._header()
        self._heading(self.t('common.home'),self.t('common.desktop_choose_a_local_swf_library_ruffl'))
        rows=[
            (self.t('common.game_library'),self.t('home.library_count',count=len(self.library)) if self.library_dir else self.t('common.no_folder_selected'),'folder',self._open_library),
            (self.t('common.ruffle_player'),str(self.player) if self.player else self.t('common.not_found_click_to_choose'),'gamepad',self._choose_player),
            (self.t('common.language'),self.t('common.english'),'language',self._toggle_lang),
            (self.t('common.quit'),self.t('common.close_the_launcher'),'exit',self._open_exit),
        ]
        for i,(title,sub,ic,cb) in enumerate(rows):
            x=16+(i%2)*308; y=124+(i//2)*142; w=300; h=128; focused=i==self.idx
            self._R(x,y,w,h,16,K.SELECT if focused else K.SURFACE2,K.ACCENT if focused else K.STROKE,2 if focused else 1)
            self._R(x+18,y+18,44,44,13,K.SURFACE3,K.STROKE,1)
            self._icon(ic,x+27,y+27,26)
            self._T(x+76,y+26,title,18,K.TEXT if focused else K.TEXT2,True,maxw=206)
            # wrap subtitle
            words=str(sub); lines=[]; cur=''
            f=tkfont.Font(family=FONT_FAMILY,size=-max(8,int(round(14*self.s))))
            for ch in words:
                if f.measure(cur+ch)/self.s>264 and cur: lines.append(cur); cur=ch
                else: cur+=ch
            if cur: lines.append(cur)
            for k,line in enumerate(lines[:2]): self._T(x+18,y+78+k*19,line,14,K.MUTED)
            if focused: self.canvas.create_oval(*self._P(x+w-29,y+19),*self._P(x+w-19,y+29),fill=hx(K.ACCENT),outline='')
            self._hit(x,y,w,h,lambda n=i:self._home_open(n))
        self._status()
        self._footer([('A',self.t('common.open')),('←→↑↓',self.t('common.move')),('B',self.t('common.exit'))])

    def _home_open(self,n):
        self.idx=n; self._move('ok')

    def _open_library(self):
        self.page='library'; self.idx=self.row; self.message=''; self.tone='muted'; self.render()

    def draw_library(self):
        lang=self.lang
        self._header()
        self._heading(self.t('common.game_library'),self.t('library.count',count=len(self.library)))
        self._panel(16,124,364,268)
        if not self.library:
            self._T(198,244,self.t('common.no_swfs_in_this_folder'),14,K.MUTED,anchor='center')
            self._button(120,284,156,38,self.t('common.choose_library'),focused=True,cb=self._choose_library)
        visible=5; first=self.idx-(visible-1) if self.idx>=visible else 0
        for k in range(visible):
            i=first+k
            if i>=len(self.library): break
            rel=self.library[i]; ry=133+k*50; focused=i==self.idx
            self._R(24,ry,348,42,11,K.SELECT if focused else K.SURFACE2,K.ACCENT if focused else K.STROKE,2 if focused else 1)
            self._R(34,ry+9,24,24,7,K.ACCENT_INK if focused else K.SURFACE3,K.ACCENT if focused else K.STROKE,1)
            self.canvas.create_oval(*self._P(41,ry+16),*self._P(51,ry+26),fill=hx(K.ACCENT if focused else K.MUTED),outline='')
            self._T(68,ry+4,rel.name,14,K.TEXT if focused else K.TEXT2,True,maxw=228)
            self._T(68,ry+23,self.t('common.multi_file') if rel.parent!=Path('.') else self.t('common.single_file'),11,K.MUTED)
            if focused: self._T(350,ry+12,'›',18,K.ACCENT,True)
            self._hit(24,ry,348,42,lambda n=i:self._select_row(n))
        self._panel(392,124,232,268)
        if self.library:
            rel=self.library[self.idx]; path=Path(self.library_dir)/rel
            self._icon('gamepad',410,142,36)
            self._T(410,202,self.t('common.selected'),11,K.ACCENT2,True)
            self._T(410,222,rel.name,14,K.TEXT,True,maxw=196)
            self._T(410,246,rel.as_posix(),11,K.MUTED,maxw=196)
            sz=size_label(path.stat().st_size) if path.is_file() else '-'
            self._T(410,286,self.t('common.size')+sz,14,K.TEXT2)
            self._button(406,342,204,36,self.t('common.open_details'),'primary',True,cb=self._open_game)
        else:
            self._T(508,252,self.t('common.empty'),14,K.DIM,True)
        self._status()
        self._footer([('A',self.t('common.open_2')),('B',self.t('common.back'))])

    def _select_row(self,n):
        self.idx=n; self.row=n; self.render()

    def draw_game(self):
        lang=self.lang; rel=self.rel
        self._header()
        self._heading(self.t('common.game_details'),rel.name if rel else '')
        self._panel(16,124,304,268)
        self._icon('gamepad',34,142,44)
        self._T(34,200,rel.name if rel else 'game.swf',18,K.TEXT,True,maxw=268)
        self._T(34,228,self.t('common.multi_file_flash_game') if rel and rel.parent!=Path('.') else self.t('common.single_file_flash_game'),14,K.ACCENT2)
        path=Path(self.library_dir)/rel if rel else None
        if path and path.is_file(): self._T(34,254,self.t('common.file_size')+size_label(path.stat().st_size),14,K.TEXT2)
        self.canvas.create_line(*self._P(34,274),*self._P(302,274),fill=hx(K.STROKE))
        self._T(34,288,self.t('common.controls_turbo_saves_and_backups_belong'),14,K.MUTED,maxw=268)
        self._T(34,320,self.t('common.pointer_system_cursor_managed_by_player'),12,K.MUTED,maxw=268)
        self._T(34,344,self.t('common.exit_close_the_player_window_to_return'),12,K.MUTED,maxw=268)
        self._panel(336,124,288,268)
        rows=[(self.t('common.play_game'),self.t('common.pre_launch_check_then_open_ruffle'),self._game_action),
              (self.t('common.controls_turbo'),self.t('common.edit_bindings_and_turbo_for_this_game'),self._game_action),
              (self.t('common.back_up_saves'),self.t('common.copy_and_verify_save_files'),self._game_action),
              (self.t('common.restore_saves'),self.t('common.backs_up_current_saves_first'),self._game_action),
              (self.t('common.back_to_library'),'',self._game_action)]
        for i,(title,sub,cb) in enumerate(rows):
            y=134+i*50; focused=i==self.idx
            self._R(344,y,272,44,11,K.SELECT if focused else K.SURFACE2,K.ACCENT if focused else K.STROKE,2 if focused else 1)
            self._T(358,y+(11 if sub else 14),title,14,K.TEXT if focused else K.TEXT2,True,maxw=230)
            if sub: self._T(358,y+27,sub,11,K.MUTED,maxw=230)
            if focused: self._T(596,y+10,'›',18,K.ACCENT if i==0 else K.TEXT2,True)
            self._hit(344,y,272,44,lambda n=i:self._game_click(n))
        self._status()
        self._footer([('A',self.t('common.open_3')),('B',self.t('common.back_2'))])

    def _game_click(self,n):
        self.idx=n; self._game_action()

    def draw_controls(self):
        lang=self.lang; data=self.profile
        self._header(self.rel.name if self.rel else None)
        self._heading(self.t('common.controls_turbo'),self.t('common.changes_save_to_this_game_profile_immedi'))
        self._panel(16,124,344,268)
        self._T(32,138,self.t('common.key_bindings'),11,K.ACCENT2,True)
        names={'east':self.t('common.east_a'),'west':self.t('common.west_b'),'north':self.t('common.north_x'),
               'd-pad-up':self.t('common.d_pad_up'),'d-pad-down':self.t('common.d_pad_down'),
               'd-pad-left':self.t('common.d_pad_left'),'d-pad-right':self.t('common.d_pad_right')}
        for i,b in enumerate(BUTTONS):
            y=156+i*32; focused=self.idx==i
            self._R(24,y,328,28,8,K.SELECT if focused else K.SURFACE2,K.ACCENT if focused else K.STROKE,2 if focused else 1)
            self._T(34,y+6,names[b],14,K.TEXT if focused else K.TEXT2,focused)
            val=key_label(data['bindings'][b]); kw=max(44,self._measure(val,11)+16)
            self._keycap(342-kw,y+4,kw,20,val,focused,11)
            self._hit(24,y,328,28,lambda n=i:self._control_click(n))
        self._panel(372,124,252,268)
        self._T(388,138,self.t('common.turbo'),11,K.ACCENT2,True)
        for j,b in enumerate(TURBO_BUTTONS):
            i=len(BUTTONS)+j; y=170+j*66; focused=self.idx==i
            self._R(380,y,236,54,11,K.SELECT if focused else K.SURFACE2,K.ACCENT if focused else K.STROKE,2 if focused else 1)
            bn={'east':self.t('common.east_a_2'),'west':self.t('common.west_b_2'),'north':self.t('common.north_x_2')}[b]
            self._T(394,y+9,bn,14,K.TEXT if focused else K.TEXT2,True)
            self._T(394,y+28,self.t('common.hold_or_latch_turbo'),11,K.MUTED)
            m=data['turbo'][b]; ml=mode_label(lang,m); mw=self._measure(ml,11)+16
            self._R(604-mw,y+16,mw,21,10,K.ACCENT if m!='off' else K.SURFACE3)
            self._T(604-mw+8,y+21,ml,11,K.ACCENT_INK if m!='off' else K.MUTED,True)
            self._hit(380,y,236,54,lambda n=i:self._control_click(n))
        self._T(388,370,self.t('common.change_auto_save'),11,K.MUTED)
        self._status()
        self._footer([('← →',self.t('common.change')),('B',self.t('common.back_3'))])

    def _measure(self,text,size,bold=True):
        key=(int(round(size)),bold)
        if key not in self.fonts: self.fonts[key]=tkfont.Font(family=FONT_FAMILY,size=-max(8,int(round(size*self.s))),weight='bold' if bold else 'normal')
        return self.fonts[key].measure(str(text))/self.s

    def _control_click(self,n):
        self.idx=n; self.render()

    def draw_backups(self):
        lang=self.lang
        self._header(self.rel.name if self.rel else None)
        self._heading(self.t('common.restore_saves'),self.t('common.save_files_only_not_a_save_state'))
        self._panel(16,124,608,268)
        if not self.picks:
            self._T(320,266,self.t('common.no_backups_yet'),18,K.MUTED,anchor='center')
        else:
            visible=5; first=self.idx-(visible-1) if self.idx>=visible else 0
            for k in range(visible):
                i=first+k
                if i>=len(self.picks): break
                p=self.picks[i]; ry=134+k*50; focused=i==self.idx
                self._R(26,ry,588,42,11,K.SELECT if focused else K.SURFACE2,K.ACCENT if focused else K.STROKE,2 if focused else 1)
                label=self.t('backup.item',n=i+1)
                pw=self._measure(label,11,True)+16
                self._R(38,ry+10,pw,21,10,K.ACCENT if focused else K.SURFACE3)
                self._T(46,ry+15,label,11,K.ACCENT_INK if focused else K.TEXT2,True)
                when=time.strftime('%Y-%m-%d  %H:%M:%S',time.localtime(p.stat().st_mtime))
                self._T(148,ry+12,when,14,K.TEXT if focused else K.TEXT2,focused)
                if focused: self._T(588,ry+10,'A',14,K.ACCENT,True)
                self._hit(26,ry,588,42,lambda n=i:self._pick_backup(n))
        self._status()
        self._footer([('A',self.t('common.choose')),('B',self.t('common.back_3'))])

    def _pick_backup(self,n):
        self.idx=n; self._move('ok')

    def draw_dialog(self):
        # dim base page behind modal
        if self.dialog_kind=='gate': self.draw_gate_base()
        else: self.canvas.create_rectangle(0,0,self.canvas.winfo_width(),self.canvas.winfo_height(),fill=hx(K.BG),outline='')
        self._R(0,0,640,480,0,(2,4,8))
        # use a solid dark scrim
        self.canvas.create_rectangle(*self._P(0,0),*self._P(640,480),fill=hx(K.BG),outline='')
        restore=self.dialog_kind=='restore'; danger=self.dialog_kind in ('exit','error')
        mx,my,mw,mh=76,70,488,340
        self._R(mx,my,mw,mh,20,K.SURFACE,K.STROKE if restore else K.DANGER,2 if danger else 1)
        badge=K.WARN if restore else K.DANGER
        self._R(mx+24,my+22,40,40,12,K.SURFACE3 if restore else K.DANGER_BG)
        self._icon('restore' if restore else 'exit',mx+32,my+30,24)
        title=(self.t('common.restore_saves_2') if restore else self.t('common.exit_launcher'))
        eyebrow=(self.t('common.file_backup_not_a_save_state') if restore else self.t('common.destructive_action_confirm'))
        self._T(mx+78,my+24,title,23,K.TEXT,True)
        self._T(mx+78,my+55,eyebrow,11,badge,True)
        y=my+88
        if restore:
            lines=[self.t('common.current_saves_are_backed_up_first_the_ch')]
        else:
            lines=[self.t('common.the_current_game_will_close_and_return_t'),self.t('common.unsaved_game_progress_may_be_lost')]
        for line in lines:
            for sub in self._wrap(line,14,mw-48):
                self._T(mx+24,y,sub,14,K.TEXT2); y+=21
        if restore:
            self._R(mx+24,y+4,mw-48,44,10,K.SURFACE2,K.STROKE)
            self._T(mx+38,y+17,getattr(self,'confirm_label',''),14,K.TEXT2,maxw=mw-72); y+=56
        oy=max(y+14,my+192 if restore else my+180)
        opts=([self.t('common.cancel_back_to_backups'),self.t('common.restore_on_next_launch')] if restore else
              [self.t('common.cancel_keep_using'),self.t('common.exit_to_system')])
        for i,label in enumerate(opts):
            yy=oy+i*54; sel=i==self.idx; d=i==1
            self._R(mx+24,yy,mw-48,44,11,K.DANGER_BG if sel and d else K.SELECT if sel else K.SURFACE2,K.DANGER if sel and d else K.ACCENT if sel else K.STROKE,2 if sel else 1)
            self._T(mx+42,yy+14,label,14,K.DANGER if sel and d else K.TEXT if sel else K.TEXT2,sel,maxw=mw-108)
            if sel: self._T(mx+mw-48,yy+12,'A',14,K.DANGER if d else K.ACCENT,True)
            self._hit(mx+24,yy,mw-48,44,lambda n=i:self._dialog_click(n))
        self._T(mx+24,my+mh-24,self.t('common.a_confirm_b_cancel'),11,K.MUTED)

    def _dialog_click(self,n):
        self.idx=n; self._move('ok')

    def _wrap(self,text,size,maxw,bold=False):
        f=tkfont.Font(family=FONT_FAMILY,size=-max(8,int(round(size*self.s))),weight='bold' if bold else 'normal')
        lines=[]; cur=''
        for ch in str(text):
            if ch=='\n': lines.append(cur); cur=''; continue
            if f.measure(cur+ch)/self.s>maxw and cur: lines.append(cur); cur=ch
            else: cur+=ch
        if cur: lines.append(cur)
        return lines

    def draw_gate_base(self):
        self._header(self.rel.name if self.rel else None)
        self._heading(self.t('common.before_launch'),'')
        self._panel(16,124,608,268)

    def draw_gate(self):
        lang=self.lang
        self.canvas.create_rectangle(0,0,self.canvas.winfo_width(),self.canvas.winfo_height(),fill=hx(K.BG),outline='')
        self._header(self.rel.name if self.rel else None)
        self._heading(self.t('common.before_launch'),self.t('common.review_the_game_and_exit_method_before_l'))
        self._panel(16,124,608,268)
        self._icon('gamepad',42,150,48)
        self._T(104,154,self.rel.name if self.rel else 'game.swf',18,K.TEXT,True,maxw=500)
        self._T(104,188,self.t('common.mouse_uses_the_system_pointer_close_ruff'),14,K.MUTED,maxw=500)
        self._panel(40,244,560,58)
        b=self.profile['bindings'] if self.profile else {}
        summary='   '.join(f'{n}:{key_label(b.get(k,"space"))}' for n,k in [('A','east'),('B','west'),('X','north'),('↑','d-pad-up'),('↓','d-pad-down'),('←','d-pad-left'),('→','d-pad-right')])
        self._T(56,258,self.t('common.bindings')+':  '+summary,14,K.TEXT2,maxw=536)
        self._T(56,280,self.t('common.returns_to_this_launcher_when_the_player'),12,K.MUTED,maxw=536)
        self._button(40,326,250,42,self.t('common.cancel'),'secondary',self.idx==0,lambda:self._gate_click(0))
        self._button(310,326,290,42,self.t('common.start_game'),'primary',self.idx==1,lambda:self._gate_click(1))
        self._footer([('A',self.t('common.select')),('B',self.t('common.cancel'))])

    def _gate_click(self,n):
        self.idx=n; self._move('ok')

    def draw_loading(self):
        lang=self.lang
        self._header(self.rel.name if self.rel else None)
        self._heading(self.t('common.launching_game_2'),self.rel.name if self.rel else '')
        self._panel(16,124,608,268)
        self._icon('play',42,156,54)
        self._T(112,166,self.t('common.preparing_ruffle_player'),18,K.TEXT,True)
        self._T(112,196,self.t('common.large_games_may_take_a_moment_on_first_l'),14,K.MUTED)
        self._R(112,240,472,9,4,K.SURFACE3)
        self._R(112,240,max(9,472*self.loading_pct/100),9,4,K.ACCENT)
        self._T(112,278,self.t('common.do_not_close_the_launcher_or_power_off'),14,K.MUTED)
        self._footer([('',self.t('common.the_player_window_opens_automatically_wh'))])

    def draw_error(self):
        lang=self.lang
        self.canvas.create_rectangle(0,0,self.canvas.winfo_width(),self.canvas.winfo_height(),fill=hx(K.BG),outline='')
        mx,my,mw,mh=76,96,488,292
        self._R(mx,my,mw,mh,20,K.SURFACE,K.DANGER,2)
        self._R(mx+24,my+22,40,40,12,K.DANGER_BG)
        self._icon('exit',mx+32,my+30,24)
        self._T(mx+78,my+24,self.t('common.error'),23,K.TEXT,True)
        self._T(mx+78,my+55,self.t('common.error_2'),11,K.DANGER,True)
        y=my+86
        for sub in self._wrap(self.error_text or self.t('common.the_player_could_not_start_check_the_ruf'),14,mw-48)[:4]:
            self._T(mx+24,y,sub,14,K.TEXT2); y+=21
        self._button(mx+24,my+mh-74,mw-48,42,self.t('common.back'),'secondary',True,lambda:self._move('back'))
        self._footer([('A / B',self.t('common.close'))])

    # ---------- screenshot / demo support ----------
    def screenshot(self,page,outpath,lang='zh'):
        self.page=page; self.render(); self.root.update_idletasks(); self.root.update()
        self.canvas.postscript(file=outpath, colormode='color')
        return outpath


def main():
    ap=argparse.ArgumentParser(add_help=False)
    ap.add_argument('--screenshots')
    ap.add_argument('--size',default='1024x768')
    ap.add_argument('--lang',choices=('zh','en'),default='zh')
    args,unknown=ap.parse_known_args()
    root=tk.Tk()
    if args.screenshots:
        # Demo library and state for reproducible UI captures.
        demo=Path('/tmp/gamesboom-desktop-demo'); demo.mkdir(parents=True,exist_ok=True)
        for n in ['死神VS火影2.6.swf','街头霸王II.swf','乐高格斗忍者/main.swf','双人旋转赛车.swf','真人快打.swf']:
            p=demo/n; p.parent.mkdir(parents=True,exist_ok=True)
            if not p.exists(): p.write_bytes(b'FWS'+bytes(8)+b'0'*2048)
        if 'x' in args.size: root.geometry(args.size.replace('x','x'))
        app=DesktopUI(root,demo=True,spec_override={'library':demo,'state':Path('/tmp/gamesboom-desktop-demo-state'),'player':Path('/tmp/ruffle-demo')})
        app.lang=args.lang; app.library_dir=demo; app.player=Path('/tmp/ruffle-demo')
        app.library=sorted((p.relative_to(demo) for p in demo.rglob('*.swf')),key=str); app.spec['library']=demo
        app.rel=None; app.profile={'schema':1,'bindings':{'east':'space','west':'x','north':'z','d-pad-up':'up','d-pad-down':'down','d-pad-left':'left','d-pad-right':'right'},'turbo':{'east':'off','west':'hold','north':'toggle'}}
        out=Path(args.screenshots); out.mkdir(parents=True,exist_ok=True)
        root.update_idletasks(); root.update()
        # actual X window capture if ImageMagick import is available; otherwise postscript
        def snap(name):
            root.update_idletasks(); root.update()
            try:
                import subprocess
                wid=str(root.winfo_id())
                subprocess.run(['import','-window',wid,str(out/name)],check=True,timeout=8)
            except Exception:
                pass
        app.page='home'; app.idx=0; app.message=app.t('demo.ready_open_the_game_library'); app.tone='accent'; app.render(); snap('desktop-home-'+args.lang+'.png')
        app.page='library'; app.idx=0; app.message=''; app.tone='muted'; app.render(); snap('desktop-library-'+args.lang+'.png')
        app._load_game(app.library[0]); app.profile={'schema':1,'bindings':{'east':'space','west':'x','north':'z','d-pad-up':'up','d-pad-down':'down','d-pad-left':'left','d-pad-right':'right'},'turbo':{'east':'off','west':'hold','north':'toggle'}}; app.page='game'; app.idx=0; app.render(); snap('desktop-game-'+args.lang+'.png')
        app.page='controls'; app.idx=0; app.message=app.t('demo.saved_automatically'); app.tone='accent'; app.render(); snap('desktop-controls-'+args.lang+'.png')
        app.page='confirm'; app.dialog_kind='restore'; app.idx=0; app.confirm_label=app.t('demo.backup_01_2026_12_30_12_00'); app.render(); snap('desktop-restore-confirm-'+args.lang+'.png')
        app.page='gate'; app.dialog_kind='gate'; app.idx=1; app.render(); snap('desktop-before-launch-'+args.lang+'.png')
        app.page='loading'; app.loading_pct=68; app.render(); snap('desktop-loading-'+args.lang+'.png')
        app.error_text=app.t('demo.ruffle_player_unavailable_choose_the_exe'); app.page='error'; app.render(); snap('desktop-error-'+args.lang+'.png')
        root.destroy(); return
    app=DesktopUI(root)
    root.update_idletasks(); app.render()
    root.mainloop()


if __name__=='__main__':
    main()
