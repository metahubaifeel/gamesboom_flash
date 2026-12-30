"""Portable desktop frontend; only Ruffle handles gameplay input."""
import os
import shutil
import sys
import threading
import tkinter as tk
from tkinter import ttk, filedialog, messagebox
from pathlib import Path
from core import (BUTTONS, KEYS, game_dir, game_path, get_adapter, load_profile,
                  play, profile, read_json, write_json)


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


def main():
    target={'linux':'linux','win32':'windows','darwin':'macos'}.get(sys.platform)
    if not target: raise SystemExit('No adapter for '+sys.platform)
    bundled=list((Path(__file__).resolve().parent/'adapters').glob('*.json'))
    if len(bundled)==1: target=bundled[0].stem
    spec=get_adapter(target); settings=spec['state']/'desktop.json'; base_state=spec['state']
    root=tk.Tk(); root.title('Gamesboom Flash'); root.geometry('720x480'); root.minsize(580,430)
    cn=tk.BooleanVar(value=os.environ.get('LANG','').startswith('zh')); movie=[None]; active=[False]; closing=[False]; result=[]
    stop=threading.Event(); status=tk.StringVar(); hint=tk.StringVar()
    def tr(en,zh): return zh if cn.get() else en
    def problem(ex): messagebox.showerror('Gamesboom Flash',str(ex),parent=root)
    try:
        if settings.is_file():
            cfg=read_json(settings); cn.set(cfg.get('zh',cn.get()))
            for k in ('library','player'):
                if k in cfg: spec[k]=Path(cfg[k]).resolve()
    except (ValueError,OSError,TypeError) as ex: problem(ex)
    if not spec.get('player') or not Path(spec['player']).is_file():
        found=find_ruffle()
        if found: spec['player']=found
    if not spec.get('library') or not Path(spec['library']).is_dir():
        default=Path.home()/'Gamesboom Flash Games'
        if default.is_dir(): spec['library']=default.resolve()
    def persist(): write_json(settings,{'zh':cn.get(),'library':str(spec['library']),'player':str(spec['player'])})
    def update_state():
        import hashlib
        key=hashlib.sha256(os.fsencode(os.path.normcase(str(spec['library'])))).hexdigest()
        spec['state']=base_state/'libraries'/key
    update_state()
    frame=ttk.Frame(root,padding=20);frame.pack(fill='both',expand=True)
    ttk.Label(frame,text='GAMESBOOM  /  FLASH',font=('TkDefaultFont',19,'bold')).pack(anchor='w')
    ttk.Label(frame,textvariable=hint,wraplength=590).pack(anchor='w',pady=8)
    bar=ttk.Frame(frame);bar.pack(fill='x'); buttons=[]
    def add(fn,en,zh):
        b=ttk.Button(bar,command=fn);b.pack(side='left',padx=(0,5));buttons.append((b,en,zh))
    titles=tk.Listbox(frame,exportselection=False,height=8);titles.pack(fill='both',expand=True,pady=8)
    def refresh():
        titles.delete(0,'end'); movie[0]=None; lib=spec['library']
        if lib.is_dir():
            for p in sorted(lib.rglob('*')):
                if p.suffix.lower()=='.swf' and p.is_file(): titles.insert('end',p.relative_to(lib).as_posix())
        if titles.size(): titles.selection_set(0)
        labels();status.set(str(lib))
    def library():
        d=filedialog.askdirectory(parent=root,title=tr('Select your SWF library','选择自己的 SWF 游戏库'))
        if d: spec['library']=Path(d).resolve();update_state();persist();refresh()
    def player():
        d=filedialog.askopenfilename(parent=root,title=tr('Select trusted Ruffle executable','选择可信的 Ruffle 可执行文件'))
        if d:
            path=Path(d).resolve()
            if sys.platform=='darwin' and path.suffix.lower()=='.app': path=path/'Contents/MacOS/ruffle'
            spec['player']=path;persist();status.set(str(path))
    def selected():
        sel=titles.curselection()
        if not sel: raise ValueError(tr('Choose a library and select a game first.','先选择游戏库，再选游戏。'))
        return game_path(spec['library'],titles.get(sel[0]))
    def edit():
        try: m=selected(); folder=game_dir(spec,m); data=load_profile(folder)
        except (ValueError,OSError) as ex: return problem(ex)
        w=tk.Toplevel(root);w.title(m.name);w.transient(root);w.grab_set(); values={}
        for i,k in enumerate(BUTTONS):
            ttk.Label(w,text=k).grid(row=i,column=0,padx=15,pady=4,sticky='w')
            values[k]=tk.StringVar(value=data['bindings'][k]);ttk.Combobox(w,textvariable=values[k],values=list(KEYS),state='readonly').grid(row=i,column=1,padx=12)
        def save():
            data['bindings']={k:v.get() for k,v in values.items()};write_json(folder/'profile.json',profile(data));w.destroy()
        ttk.Button(w,text=tr('Save game settings','保存本游戏设置'),command=save).grid(row=len(BUTTONS),columnspan=2,pady=9)
    def launch():
        if active[0]: return
        try: m=selected(); p=load_profile(game_dir(spec,m)); rel=m.relative_to(spec['library'])
        except (ValueError,OSError) as ex: return problem(ex)
        lines='   ·   '.join(k+' → '+p['bindings'][k] for k in BUTTONS)
        if not messagebox.askokcancel(m.name,lines+'\n\n'+tr('Mouse: use the system pointer. Exit: close the player window.','鼠标使用系统指针；退出请关闭播放器窗口。'),parent=root): return
        active[0]=True;stop.clear();result.clear();labels();status.set(m.name)
        def work():
            try: play(spec,rel,stop.is_set)
            except Exception as ex: result.append(str(ex))
        thread=threading.Thread(target=work);thread.start()
        def poll():
            if thread.is_alive(): root.after(100,poll);return
            active[0]=False;labels();status.set(tr('Returned from player','已返回启动器'))
            if result: problem(result[0])
            if closing[0]: root.destroy()
        poll()
    def request_stop():
        if active[0] and messagebox.askyesno('Gamesboom Flash',tr('Stop the player? Unsaved progress may be lost.','停止播放器？游戏尚未保存的进度可能丢失。'),parent=root): stop.set();return True
        return False
    def close():
        if not active[0]: root.destroy()
        elif request_stop(): closing[0]=True
    def language(): cn.set(not cn.get());persist();labels()
    add(library,'Library…','选游戏库');add(player,'Player…','选播放器');add(edit,'Controls','按键');add(language,'中文 / EN','中文 / EN')
    playbtn=ttk.Button(frame,command=launch);playbtn.pack(fill='x');stopbtn=ttk.Button(frame,command=request_stop);stopbtn.pack(fill='x',pady=3)
    ttk.Label(frame,textvariable=status,wraplength=620).pack(anchor='w')
    def labels():
        if not Path(spec['library']).is_dir():
            hint.set(tr('1) Install Python 3 + Ruffle Desktop  2) Choose your SWF folder  3) Double-click a game','① 选游戏库 ② 确认 Ruffle 播放器（自动检测）③ 双击游戏开始'))
        elif not Path(spec['player']).is_file():
            hint.set(tr('Choose Ruffle Desktop executable (ruffle.exe / Ruffle.app / ruffle). No games included.','已找到游戏库；请点“选播放器”选择 Ruffle Desktop 可执行文件。'))
        else:
            hint.set(tr('Ready: select a game and click Play. Mouse uses the system pointer; close the player window to exit.','已就绪：选游戏点“开始游戏”。鼠标使用系统指针，关闭播放器窗口退出。'))
        for b,en,zh in buttons: b.configure(text=tr(en,zh),state='disabled' if active[0] else 'normal')
        playbtn.configure(text=tr('Play','开始游戏'),state='disabled' if active[0] else 'normal');stopbtn.configure(text=tr('Stop unresponsive player','停止无响应的播放器'),state='normal' if active[0] else 'disabled')
    titles.bind('<Double-Button-1>',lambda _:launch());titles.bind('<Return>',lambda _:launch());root.protocol('WM_DELETE_WINDOW',close);refresh();status.set(str(spec['library']) if Path(spec['library']).is_dir() else tr('Choose library','请选择游戏库'));root.mainloop()

if __name__=='__main__': main()
