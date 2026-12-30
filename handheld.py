#!/usr/bin/env python3
"""Gamesboom Flash launcher UI for SDL/Cairo handheld or desktop sessions.

Pages: home, library, game detail/actions, controls + turbo, controller test,
backups, restore/exit dialogs, launch gate, loading and error prompts.
All pages use ui_kit tokens and components; English / 中文 switch is immediate.
No global input setup; player is launched through core.prepare/play only.
"""
import argparse
import os
from pathlib import Path
import signal
import sys
import time

from core import (BUTTONS, KEYS, MODES, game_dir, game_path, get_adapter,
                  load_profile, play, profile, write_json)
from screen import Screen
from saves import backup, restore, snapshots
import ui_kit as K

TURBO_BUTTONS=BUTTONS[:3]
KEY_LABEL={'space':'Space','return':'Enter','up':'↑','down':'↓','left':'←','right':'→'}
def key_label(k): return KEY_LABEL.get(k,k.upper())
def mode_label(lang,m):
    return m if lang=='en' else {'off':'关闭','hold':'按住','toggle':'点按'}[m]
def size_label(n):
    if n<1024: return f'{n} B'
    if n<1024*1024: return f'{n/1024:.1f} KB'
    return f'{n/1024/1024:.1f} MB'


def home_rows(lang):
    return [
        (K.t(lang,'游戏库','Game Library'), K.t(lang,'选择本地 SWF 文件夹并打开游戏','Choose your local SWF folder and play'), 'folder'),
        (K.t(lang,'手柄测试','Controller Test'), K.t(lang,'查看摇杆轴值、按键和扳机','Inspect axes, buttons and triggers'), 'gamepad'),
        (K.t(lang,'语言 / Language','Language / 语言'), K.t(lang,'中文','English'), 'language'),
        (K.t(lang,'退出到系统','Exit to System'), K.t(lang,'安全关闭启动器','Close the launcher safely'), 'exit'),
    ]

def game_rows(lang):
    return [
        (K.t(lang,'开始游戏','Play Game'), K.t(lang,'先做退出键检查，再启动 Ruffle','Run the exit-chord check, then launch Ruffle'), True),
        (K.t(lang,'按键与连发','Controls & Turbo'), K.t(lang,'修改本游戏的按键和连发模式','Edit bindings and turbo for this game'), False),
        (K.t(lang,'备份进度','Back Up Saves'), K.t(lang,'复制并校验当前存档文件','Copy and verify current save files'), False),
        (K.t(lang,'还原进度','Restore Saves'), K.t(lang,'从文件备份还原（先自动备份）','Restore a file backup (backs up first)'), False),
        (K.t(lang,'返回游戏库','Back to Library'), K.t(lang,'保留当前配置并返回','Keep settings and go back'), False),
    ]


def draw_home(ui,st):
    lang=st.lang; rows=home_rows(lang)
    K.header(ui)
    K.heading(ui,K.t(lang,'主菜单','Home'),K.t(lang,'R36S · ArkOS / ROCKNIX · 无需命令行','R36S · ArkOS / ROCKNIX · no command line'))
    sel=st.idx
    for i,(title,sub,ic) in enumerate(rows):
        x=16+(i%2)*308; y=124+(i//2)*142; w=300; h=128
        focused=i==sel
        K.focus_panel(ui,x,y,w,h,focused,False,K.R_CARD)
        ui.round_rect(x+18,y+18,44,44,13,K.SURFACE3,stroke=K.STROKE,stroke_w=1)
        K.icon(ui,ic,x+27,y+27,26)
        ui.text(x+76,y+34,title,K.F_BODY,K.TEXT if focused else K.TEXT2,True,max_width=206)
        K.paragraph(ui,x+18,y+78,sub,K.F_SMALL,K.MUTED,maxw=264,lineh=19,max_lines=2)
        if focused:
            ui.circle(x+w-24,y+24,5,K.ACCENT)
    K.status_line(ui,st.message,st.tone,y=404)
    K.footer(ui,[('A',K.t(lang,'打开','Open')),('B',K.t(lang,'退出','Exit')),('',K.t(lang,'方向键移动','D-pad moves'))])


def draw_library(ui,st):
    lang=st.lang; lib=st.library; sel=st.idx
    K.header(ui)
    count=len(lib)
    K.heading(ui,K.t(lang,'游戏库','Game Library'),K.t(lang,f'{count} 个本地 SWF 游戏',f'{count} local SWF games'))
    # left list
    K.panel(ui,16,124,364,268)
    visible=5; first=sel-(visible-1) if sel>=visible else 0
    if not lib:
        K.icon(ui,'folder',170,190,52,0.6)
        ui.text(20,286,K.t(lang,'这个文件夹里还没有 SWF','No SWFs found in this folder'),K.F_SMALL,K.MUTED,align='center') if False else None
        msg=K.t(lang,'这个文件夹里还没有 SWF','No SWFs found in this folder')
        ui.text(198-ui.text_w(msg,K.F_SMALL)/2,286,msg,K.F_SMALL,K.MUTED)
    for k in range(visible):
        i=first+k
        if i>=count: break
        rel=lib[i]; ry=133+k*50
        focused=i==sel
        K.focus_panel(ui,24,ry,348,42,focused,False,11)
        ui.round_rect(34,ry+9,24,24,7,K.SURFACE3 if not focused else K.ACCENT_INK,stroke=K.ACCENT if focused else K.STROKE,stroke_w=1)
        ui.circle(46,ry+21,5,K.ACCENT if focused else K.MUTED)
        ui.text(68,ry+20,rel.name,K.F_SMALL,K.TEXT if focused else K.TEXT2,True,max_width=230)
        sub=K.t(lang,'多文件游戏','Multi-file') if rel.parent!=Path('.') else K.t(lang,'单文件','Single file')
        ui.text(68,ry+36,sub,K.F_TINY,K.MUTED)
        if focused: ui.text(356,ry+27,'›',K.F_BODY,K.ACCENT,True)
    # right detail
    K.panel(ui,392,124,232,268)
    if count:
        rel=lib[sel]; path=st.root/rel
        K.icon(ui,'gamepad',410,142,36)
        ui.text(410,202,K.t(lang,'当前选择','SELECTED'),K.F_TINY,K.ACCENT2,True)
        ui.text(410,226,rel.name,K.F_SMALL,K.TEXT,True,max_width=196)
        K.paragraph(ui,410,250,rel.as_posix(),K.F_TINY,K.MUTED,maxw=196,lineh=16,max_lines=2)
        size=path.stat().st_size if path.is_file() else 0
        ui.text(410,312,K.t(lang,'大小','Size')+'  '+size_label(size),K.F_SMALL,K.TEXT2)
        ui.text(410,338,K.t(lang,'按 A 打开游戏详情','Press A for game actions'),K.F_TINY,K.MUTED,max_width=196)
    else:
        ui.text(508-ui.text_w(K.t(lang,'空','EMPTY'),K.F_SMALL)/2,254,K.t(lang,'空','EMPTY'),K.F_SMALL,K.DIM,True)
    K.status_line(ui,st.message,st.tone,y=406)
    K.footer(ui,[('A',K.t(lang,'选择','Select')),('B',K.t(lang,'返回','Back'))])


def draw_game(ui,st):
    lang=st.lang; rel=st.rel; rows=game_rows(lang)
    K.header(ui)
    K.heading(ui,K.t(lang,'游戏详情','Game Details'),rel.name if rel else '')
    K.panel(ui,16,124,304,268)
    K.icon(ui,'gamepad',34,142,44)
    ui.text(34,216,rel.name if rel else 'game.swf',K.F_BODY,K.TEXT,True,max_width=268)
    sub=K.t(lang,'多文件 Flash 游戏','Multi-file Flash game') if rel and rel.parent!=Path('.') else K.t(lang,'单文件 Flash 游戏','Single-file Flash game')
    ui.text(34,242,sub,K.F_SMALL,K.ACCENT2)
    path=st.root/rel if rel else None
    if path and path.is_file():
        ui.text(34,270,K.t(lang,'文件大小','File size')+'  '+size_label(path.stat().st_size),K.F_SMALL,K.TEXT2)
    ui.line(34,290,302,290,K.STROKE,1)
    K.paragraph(ui,34,312,K.t(lang,'按键、连发、存档与进度备份只属于这款游戏。','Controls, turbo, saves and backups belong to this game only.'),K.F_SMALL,K.MUTED,maxw=268,lineh=20,max_lines=2)
    K.icon(ui,'save',34,358,18)
    ui.text(60,372,K.t(lang,'独立状态目录已启用','Isolated state folder enabled'),K.F_TINY,K.MUTED)
    # actions
    K.panel(ui,336,124,288,268)
    for i,(title,sub,primary) in enumerate(rows):
        y=134+i*50; focused=i==st.idx
        K.focus_panel(ui,344,y,272,44,focused,False,11)
        if i==len(rows)-1:
            ui.text(358,y+27,title,K.F_SMALL,K.TEXT2 if not focused else K.TEXT,True)
        else:
            ui.text(358,y+20,title,K.F_SMALL,K.TEXT if focused else K.TEXT2,True)
            ui.text(358,y+36,sub,K.F_TINY,K.MUTED)
        if focused: ui.text(596,y+27,'›',K.F_BODY,K.ACCENT if primary else K.TEXT2,True)
    K.status_line(ui,st.message,st.tone,y=406)
    K.footer(ui,[('A',K.t(lang,'确定','Open')),('B',K.t(lang,'返回游戏库','Back to library'))])


def draw_profile(ui,st):
    lang=st.lang; data=st.profile; idx=st.idx
    K.header(ui)
    K.heading(ui,K.t(lang,'按键与连发','Controls & Turbo'),K.t(lang,'修改立即保存到本游戏配置','Changes save to this game profile immediately'))
    # bindings card
    K.panel(ui,16,124,344,268)
    ui.text(32,146,K.t(lang,'按键映射','KEY BINDINGS'),K.F_TINY,K.ACCENT2,True)
    for i,b in enumerate(BUTTONS):
        y=158+i*32; focused=idx==i
        K.focus_panel(ui,24,y,328,28,focused,False,8)
        name={'east':K.t(lang,'东键 · A','East · A'),'west':K.t(lang,'西键 · B','West · B'),'north':K.t(lang,'北键 · X','North · X'),
              'd-pad-up':K.t(lang,'十字键 ↑','D-pad Up'),'d-pad-down':K.t(lang,'十字键 ↓','D-pad Down'),
              'd-pad-left':K.t(lang,'十字键 ←','D-pad Left'),'d-pad-right':K.t(lang,'十字键 →','D-pad Right')}[b]
        ui.text(36,y+19,name,K.F_SMALL,K.TEXT if focused else K.TEXT2,focused)
        val=key_label(data['bindings'][b])
        kw=max(44,ui.text_w(val,K.F_TINY,True)+16)
        K.keycap(ui,338-kw,y+2,kw,24,val,focused,size=K.F_TINY)
    # turbo card
    K.panel(ui,372,124,252,268)
    ui.text(388,146,K.t(lang,'连发模式','TURBO'),K.F_TINY,K.ACCENT2,True)
    for j,b in enumerate(TURBO_BUTTONS):
        i=len(BUTTONS)+j; y=170+j*66; focused=idx==i
        K.focus_panel(ui,380,y,236,54,focused,False,11)
        bn={'east':K.t(lang,'东键 A','East A'),'west':K.t(lang,'西键 B','West B'),'north':K.t(lang,'北键 X','North X')}[b]
        ui.text(394,y+22,bn,K.F_SMALL,K.TEXT if focused else K.TEXT2,True)
        ui.text(394,y+42,K.t(lang,'按住或点按连发','Hold or latch turbo'),K.F_TINY,K.MUTED)
        m=data['turbo'][b]
        K.pill(ui,556,y+16,mode_label(lang,m),K.F_TINY,K.ACCENT if m!='off' else K.SURFACE3,K.ACCENT_INK if m!='off' else K.MUTED)
    K.paragraph(ui,388,370,K.t(lang,'← → 切换，自动保存','← → change · auto-save'),K.F_TINY,K.MUTED,maxw=212,lineh=15,max_lines=2)
    K.status_line(ui,st.message,st.tone,y=406)
    K.footer(ui,[('← →',K.t(lang,'更改','Change')),('B',K.t(lang,'返回详情','Back'))])


def draw_test(ui,st):
    lang=st.lang; ui_axes=st.ui_axes; btn=st.buttons
    K.header(ui)
    K.heading(ui,K.t(lang,'手柄测试','Controller Test'),K.t(lang,'实时轴值、按键与扳机','Live axes, buttons and triggers'))
    K.panel(ui,16,124,300,180)
    K.dial(ui,90,202,42,K.t(lang,'左摇杆','LEFT'),ui_axes[0],ui_axes[1],0.2,st.ui_pad)
    K.dial(ui,242,202,42,K.t(lang,'右摇杆','RIGHT'),ui_axes[2],ui_axes[3],0.2,st.ui_pad)
    K.panel(ui,16,316,300,76)
    ui.text(30,340,K.t(lang,'扳机','TRIGGERS'),K.F_TINY,K.ACCENT2,True)
    ui.text(30,368,'L2  %d      R2  %d'%(ui_axes[4],ui_axes[5]),K.F_SMALL,K.TEXT2)
    K.panel(ui,332,124,292,268)
    ui.text(348,146,K.t(lang,'按键','BUTTONS'),K.F_TINY,K.ACCENT2,True)
    names=['A','B','X','Y','L1','R1','L3','R3','Select','Start','Guide','Up','Down','Left','Right']
    for i,nm in enumerate(names):
        col=i%4; row=i//4; x=344+col*70; y=162+row*34
        on=i in btn
        ui.round_rect(x,y,64,26,8,K.SELECT if on else K.SURFACE2,stroke=K.ACCENT if on else K.STROKE,stroke_w=1)
        label=nm.upper() if len(nm)<=4 else nm[:5]
        ui.text(x+(64-ui.text_w(label,K.F_TINY,True))/2,y+17,label,K.F_TINY,K.ACCENT if on else K.TEXT2,on)
    K.status_line(ui,st.message,st.tone,y=406)
    K.footer(ui,[('B',K.t(lang,'返回','Back')),('',K.t(lang,'长按东键/Guide 也可返回','Hold East / Guide to leave'))])


def draw_backups(ui,st):
    lang=st.lang; picks=st.picks; sel=st.idx
    K.header(ui)
    K.heading(ui,K.t(lang,'还原进度','Restore Saves'),K.t(lang,'仅还原存档文件 · 不是即时存档','Save files only · not a save state'))
    K.panel(ui,16,124,608,268)
    if not picks:
        ui.text(320-ui.text_w(K.t(lang,'还没有进度备份','No backups yet'),K.F_BODY)/2,266,K.t(lang,'还没有进度备份','No backups yet'),K.F_BODY,K.MUTED)
    else:
        visible=5; first=sel-(visible-1) if sel>=visible else 0
        for k in range(visible):
            i=first+k
            if i>=len(picks): break
            p=picks[i]; ry=134+k*50; focused=i==sel
            K.focus_panel(ui,26,ry,588,42,focused,False,11)
            when=time.strftime('%Y-%m-%d  %H:%M:%S',time.localtime(p.stat().st_mtime))
            label=K.t(lang,f'备份 {i+1:02d}',f'Backup {i+1:02d}')
            K.pill(ui,38,ry+10,label,K.F_TINY,K.ACCENT if focused else K.SURFACE3,K.ACCENT_INK if focused else K.TEXT2)
            ui.text(148,ry+27,when,K.F_SMALL,K.TEXT if focused else K.TEXT2,focused)
            if focused: ui.text(588,ry+27,'A',K.F_SMALL,K.ACCENT,True)
    K.status_line(ui,st.message,st.tone,y=406)
    K.footer(ui,[('A',K.t(lang,'选择备份','Choose')),('B',K.t(lang,'返回详情','Back'))])


def draw_confirm(ui,st):
    lang=st.lang
    if st.confirm_kind=='restore':
        K.dialog(ui,'restore',lang,K.t(lang,'还原进度？','Restore saves?'),
                 [K.t(lang,'当前进度会先自动备份，所选备份将在下次启动游戏时生效。','Current saves are backed up first. The chosen backup applies on the next launch.')],
                 picked_label=st.confirm_label,
                 options=[K.t(lang,'取消，返回备份列表','Cancel, back to backups'),K.t(lang,'确认还原（下次启动生效）','Restore on next launch')],selected=st.idx)
    else:
        K.dialog(ui,'exit',lang,K.t(lang,'退出启动器？','Exit launcher?'),
                 [K.t(lang,'返回系统前会检查游戏是否仍在运行。','Checks whether a game is still running before returning.'),K.t(lang,'退出不会删除游戏或存档。','Exiting does not delete games or saves.')],
                 options=[K.t(lang,'取消，继续使用','Cancel, keep using'),K.t(lang,'退出到系统','Exit to system')],selected=st.idx)


def draw_gate(ui,st):
    lang=st.lang
    K.header(ui,st.rel.name if st.rel else None)
    K.heading(ui,K.t(lang,'启动前检查','Before Launch'),K.t(lang,'确认退出组合键，避免进入游戏后无法退出','Confirm the exit chord before entering the game'))
    K.panel(ui,16,124,608,268)
    K.icon(ui,'gamepad',42,150,48)
    ui.text(104,180,K.t(lang,'同时按下并松开 Select + Start','Press and release Select + Start together'),K.F_BODY,K.TEXT,True,max_width=500)
    ui.text(104,208,K.t(lang,'然后松开两个键开始游戏；按 B 取消。','Then release both to play. Press B to cancel.'),K.F_SMALL,K.TEXT2)
    if st.seen:
        K.pill(ui,420,142,K.t(lang,'组合键已确认','CHORD CONFIRMED'),K.F_TINY,K.ACCENT,K.ACCENT_INK,pad=10)
    K.panel(ui,40,244,560,58)
    ui.text(56,268,K.t(lang,'游戏中：同时按住 Select + Start 约 0.7 秒退出','In game: hold Select + Start for about 0.7 s to exit'),K.F_SMALL,K.MUTED)
    ui.text(56,290,K.t(lang,'测试页：长按东键 1 秒 / Guide / Esc 返回','Test page: hold East 1 s / Guide / Esc to return'),K.F_SMALL,K.MUTED)
    ui.line(40,326,600,326,K.STROKE,1)
    bind=st.profile['bindings']
    ui.text(56,356,K.t(lang,'按键预览','Bindings')+'   '+
            '   '.join(f'{n}:{key_label(bind[b])}' for n,b in
                      [(K.t(lang,'东','E'),'east'),(K.t(lang,'西','W'),'west'),(K.t(lang,'北','N'),'north'),
                       (K.t(lang,'↑','↑'),'d-pad-up'),(K.t(lang,'↓','↓'),'d-pad-down'),(K.t(lang,'←','←'),'d-pad-left'),(K.t(lang,'→','→'),'d-pad-right')]),
            K.F_TINY,K.MUTED,max_width=536)
    K.status_line(ui,st.message,st.tone,y=406)
    K.footer(ui,[('B',K.t(lang,'取消','Cancel')),('Select+Start',K.t(lang,'松开后开始','Release to start'))])


def draw_loading(ui,st):
    lang=st.lang
    K.header(ui,st.rel.name if st.rel else None)
    K.heading(ui,K.t(lang,'正在启动游戏','Launching Game'),st.rel.name if st.rel else '')
    K.panel(ui,16,124,608,268)
    K.icon(ui,'play',42,156,54)
    ui.text(112,186,K.t(lang,'正在准备 Ruffle 播放器…','Preparing Ruffle player…'),K.F_BODY,K.TEXT,True)
    ui.text(112,214,K.t(lang,'大游戏首次加载可能需要 30–60 秒','Large games may need 30–60 s on first load'),K.F_SMALL,K.MUTED)
    K.progress(ui,112,254,472,9,st.loading_pct,K.ACCENT)
    K.paragraph(ui,112,292,K.t(lang,'请不要拔卡或强制关机。','Do not remove the card or power off.'),K.F_SMALL,K.MUTED,maxw=460,lineh=20,max_lines=2)
    K.footer(ui,[('',K.t(lang,'启动完成后自动进入游戏','The game opens automatically when ready'))])


def draw_error(ui,st):
    lang=st.lang
    K.scrim(ui,0.78)
    ui.round_rect(76,96,488,288,20,K.SURFACE,stroke=K.DANGER,stroke_w=2)
    ui.round_rect(100,118,40,40,12,K.DANGER_BG)
    K.icon(ui,'exit',108,126,24)
    ui.text(154,140,K.t(lang,'启动失败','Launch Failed'),K.F_TITLE,K.TEXT,True)
    ui.text(154,162,K.t(lang,'错误提示','ERROR'),K.F_TINY,K.DANGER,True)
    K.paragraph(ui,100,194,st.error_text or K.t(lang,'播放器无法启动，请检查 Ruffle 路径或日志。','The player could not start. Check the Ruffle path or logs.'),K.F_SMALL,K.TEXT2,maxw=440,lineh=21,max_lines=3)
    ui.round_rect(100,280,440,44,11,K.SURFACE2,stroke=K.STROKE,stroke_w=1)
    ui.text(118,307,K.t(lang,'A 返回游戏详情    B 返回游戏库','A  Back to game    B  Back to library'),K.F_SMALL,K.TEXT2)
    ui.text(100,358,K.t(lang,'日志位置：gamesboom_flash-data/games/<id>/session.log','Log: gamesboom_flash-data/games/<id>/session.log'),K.F_TINY,K.MUTED,max_width=440)


def draw(ui,st):
    ui.box(0,0,640,480,K.BG)
    page=st.page
    if page=='home': draw_home(ui,st)
    elif page=='library': draw_library(ui,st)
    elif page=='game': draw_game(ui,st)
    elif page=='profile': draw_profile(ui,st)
    elif page=='test': draw_test(ui,st)
    elif page=='backups': draw_backups(ui,st)
    elif page=='confirm': draw_confirm(ui,st)
    elif page=='gate': draw_gate(ui,st)
    elif page=='loading': draw_loading(ui,st)
    elif page=='error': draw_error(ui,st)
    else: draw_home(ui,st)


class State:
    def __init__(self,spec,lang,root):
        self.spec=spec; self.root=Path(root); self.lang=lang; self.page='home'; self.idx=0
        self.gameidx=0; self.rel=None; self.library=[]; self.profile=None; self.picks=[]; self.chosen=None
        self.message=''; self.tone='muted'; self.seen=False; self.confirm_kind='exit'; self.confirm_label=''
        self.error_text=''; self.loading_pct=35; self.ui_axes=[0]*6; self.buttons=set(); self.ui_pad=False
    def scan(self):
        self.library=sorted((p.relative_to(self.root) for p in self.root.rglob('*') if p.is_file() and p.suffix.lower()=='.swf'),key=str)
    def load(self,rel):
        self.rel=rel; self.profile=load_profile(game_dir(self.spec,game_path(self.root,rel)))


def run_live(spec,lang):
    ui=Screen(spec.get('exit')=='pad-chord'); st=State(spec,lang,spec['library'])
    seen_lang=lang; st.scan(); st.idx=0
    missing_since=None; leave_since=None; stop_check=None
    try:
        while True:
            st.ui_axes=list(ui.axes); st.buttons=set(ui.buttons); st.ui_pad=bool(ui.pad)
            e=ui.edges(); chord={4,6}<=ui.buttons
            if 'close' in e: break
            if st.page=='test':
                if 1 not in ui.buttons: leave_since=None
                elif leave_since is None: leave_since=time.monotonic()
                if ui.GetKeyboardState(None)[41] or 5 in ui.buttons or chord or (leave_since and time.monotonic()-leave_since>1):
                    st.page='home'; st.idx=1; leave_since=None; ui.prev=set(ui.poll())
            elif st.page=='home':
                if 'up' in e: st.idx=(st.idx-2)%4
                if 'down' in e: st.idx=(st.idx+2)%4
                if 'left' in e: st.idx=(st.idx+3)%4
                if 'right' in e: st.idx=(st.idx+1)%4
                if 'back' in e or 'close' in e: break
                if 'ok' in e:
                    if st.idx==0:
                        st.scan(); st.page='library'; st.idx=min(st.gameidx,max(0,len(st.library)-1)); st.message=''
                    elif st.idx==1: st.page='test'; st.idx=0; ui.prev=set(ui.poll())
                    elif st.idx==2:
                        st.lang='en' if st.lang=='zh' else 'zh'
                        persist_lang(spec,st.lang); st.message=''
                    elif st.idx==3:
                        st.page='confirm'; st.confirm_kind='exit'; st.idx=0
            elif st.page=='library':
                if st.library:
                    if 'up' in e: st.idx=max(0,st.idx-1)
                    if 'down' in e: st.idx=min(len(st.library)-1,st.idx+1)
                if 'back' in e: st.page='home'; st.idx=0
                elif 'ok' in e and st.library:
                    try:
                        st.load(st.library[st.idx]); st.gameidx=st.idx; st.page='game'; st.idx=0; st.message=''
                    except (OSError,ValueError) as ex: st.message=str(ex); st.tone='danger'
            elif st.page=='game':
                if 'up' in e: st.idx=max(0,st.idx-1)
                if 'down' in e: st.idx=min(4,st.idx+1)
                if 'back' in e: st.page='library'; st.idx=st.gameidx
                elif 'ok' in e:
                    if st.idx==0:
                        if spec.get('exit')=='pad-chord' and not ui.pad:
                            st.message=K.t(st.lang,'没有已映射的 SDL 手柄，不启动游戏','No mapped SDL controller; launch blocked'); st.tone='warn'
                        else: st.page='gate' if spec.get('exit')=='pad-chord' else 'loading'; st.seen=False; st.loading_pct=25; st.message=''; st.tone='muted'
                    elif st.idx==1: st.page='profile'; st.idx=0; st.message=''; st.tone='muted'
                    elif st.idx==2:
                        try: backup(game_dir(spec,game_path(st.root,st.rel))); st.message=K.t(st.lang,'备份已校验','Backup verified'); st.tone='accent'
                        except (ValueError,OSError) as ex: st.message=str(ex); st.tone='danger'
                    elif st.idx==3:
                        st.picks=snapshots(game_dir(spec,game_path(st.root,st.rel))); st.page='backups'; st.idx=0; st.message=K.t(st.lang,'选择要还原的备份','Choose a backup')
                    else: st.page='library'; st.idx=st.gameidx
            elif st.page=='profile':
                if 'back' in e: st.page='game'; st.idx=1
                elif {'left','right','ok'}&e:
                    turbo=st.idx>=len(BUTTONS); name=BUTTONS[st.idx-len(BUTTONS) if turbo else st.idx]
                    sub=st.profile['turbo' if turbo else 'bindings']; options=MODES if turbo else list(KEYS)
                    step=-1 if 'left' in e else 1
                    sub[name]=options[(options.index(sub[name])+step)%len(options)]
                    write_json(game_dir(spec,game_path(st.root,st.rel))/'profile.json', profile(st.profile))
                    st.message=K.t(st.lang,'已自动保存','Saved automatically'); st.tone='accent'
            elif st.page=='backups':
                if 'back' in e: st.page='game'; st.idx=3
                elif 'up' in e and st.picks: st.idx=max(0,st.idx-1)
                elif 'down' in e and st.picks: st.idx=min(len(st.picks)-1,st.idx+1)
                elif 'ok' in e and st.picks:
                    st.chosen=st.picks[st.idx]; st.confirm_kind='restore'; st.idx=0
                    st.confirm_label=K.t(st.lang,f'备份 {st.picks.index(st.chosen)+1:02d}  ·  '+time.strftime('%Y-%m-%d %H:%M',time.localtime(st.chosen.stat().st_mtime)),
                                         f'Backup {st.picks.index(st.chosen)+1:02d}  ·  '+time.strftime('%Y-%m-%d %H:%M',time.localtime(st.chosen.stat().st_mtime)))
                    st.page='confirm'; st.message=K.t(st.lang,'默认取消，防止误操作','Cancel is default')
            elif st.page=='confirm':
                if 'back' in e or ('ok' in e and st.idx==0):
                    st.page='backups' if st.confirm_kind=='restore' else 'home'; st.idx=0 if st.confirm_kind=='restore' else 3; st.message=''
                elif 'up' in e: st.idx=0
                elif 'down' in e: st.idx=1
                elif 'ok' in e and st.idx==1:
                    if st.confirm_kind=='exit': break
                    try:
                        restore(game_dir(spec,game_path(st.root,st.rel)),st.chosen); st.message=K.t(st.lang,'已还原进度','Saves restored'); st.tone='accent'
                        st.page='game'; st.idx=3
                    except (ValueError,OSError) as ex:
                        st.error_text=str(ex); st.page='error'; st.tone='danger'
            elif st.page=='gate':
                if 'back' in e: st.page='game'; st.idx=0
                elif chord: st.seen=True
                elif st.seen and ui.pad and not ({4,6}&ui.buttons):
                    st.page='loading'; st.loading_pct=35; st.message=''
            elif st.page=='loading':
                st.loading_pct=min(95,st.loading_pct+8)
                draw(ui,st); ui.flip(); time.sleep(.04)
                if st.loading_pct>=75:
                    ui.hide(); st.message=''
                    try:
                        play(spec,st.rel,ui.stop_monitor(spec.get('exit')=='pad-chord'))
                    except (ValueError,OSError) as ex:
                        st.error_text=str(ex); st.page='error'; st.tone='danger'
                    else:
                        st.page='game'; st.idx=0
                    ui.open(); ui.prev=set(ui.poll())
                continue
            elif st.page=='error':
                if 'back' in e: st.page='library'; st.idx=st.gameidx; st.tone='muted'; st.message=''
                elif 'ok' in e: st.page='game'; st.idx=0; st.tone='muted'; st.message=''
            draw(ui,st); ui.flip(); time.sleep(.035)
    finally:
        save_lang(spec,st.lang)
        ui.close()


def lang_file(spec): return Path(spec['state'])/'ui-language.json'

def persist_lang(spec,lang):
    try: write_json(lang_file(spec),{'lang':lang})
    except OSError: pass

def save_lang(spec,lang): persist_lang(spec,lang)

def load_lang(spec,default):
    try:
        import json
        d=json.loads(lang_file(spec).read_text())
        if d.get('lang') in ('zh','en'): return d['lang']
    except Exception: pass
    return default


def screenshots(spec,outdir,width,height):
    """Render real pages through the same draw() path into PNG files."""
    outdir=Path(outdir); outdir.mkdir(parents=True,exist_ok=True)
    ui=Screen(False,width,height)
    try:
        # Demo data only for the screenshot command; no game files needed.
        demo=Path('/tmp/gamesboom-demo-library'); demo.mkdir(parents=True,exist_ok=True)
        spec=dict(spec); spec['library']=demo; spec['state']=Path('/tmp/gamesboom-shot-state')
        names=['死神VS火影2.6.swf','街头霸王II.swf','乐高格斗忍者/main.swf','双人旋转赛车.swf','真人快打.swf']
        for n in names:
            p=demo/n; p.parent.mkdir(parents=True,exist_ok=True)
            if not p.exists(): p.write_bytes(b'FWS'+bytes(8)+b'0'*2048)
        for lang in ('zh','en'):
            st=State(spec,lang,demo); st.scan()
            st.profile={'schema':1,'bindings':{'east':'space','west':'x','north':'z','d-pad-up':'up','d-pad-down':'down','d-pad-left':'left','d-pad-right':'right'},
                        'turbo':{'east':'off','west':'hold','north':'toggle'}}
            st.ui_axes=[-9000,12000,16000,-7000,128,0]; st.buttons={0,4,12}; st.ui_pad=True
            # page renders
            shots=[]
            st.page='home'; st.idx=0; st.message=K.t(lang,'准备就绪 · 选择即可开始','Ready · choose an option'); st.tone='accent'; shots.append(('home',st.page,st.idx,None))
            st.page='library'; st.idx=0; st.message=''; shots.append(('library',st.page,st.idx,None))
            st.load(st.library[0]); st.gameidx=0; st.page='game'; st.idx=0; st.message=''; st.tone='muted'
            shots.append(('game-detail',st.page,st.idx,None))
            st.profile={'schema':1,'bindings':{'east':'space','west':'x','north':'z','d-pad-up':'up','d-pad-down':'down','d-pad-left':'left','d-pad-right':'right'},
                        'turbo':{'east':'off','west':'hold','north':'toggle'}}
            st.page='profile'; st.idx=0; st.message=K.t(lang,'已自动保存','Saved automatically'); st.tone='accent'
            shots.append(('controls',st.page,st.idx,None))
            st.page='test'; st.idx=0; st.message=K.t(lang,'手柄已连接','Controller connected'); st.tone='accent'
            shots.append(('controller-test',st.page,st.idx,None))
            from saves import _backup
            gd=game_dir(spec,game_path(st.root,st.rel))
            if not (gd/'saves').exists(): (gd/'saves').mkdir(parents=True,exist_ok=True)
            for i in range(3):
                d=gd/'backups'/f'backup-demo{i}'; d.mkdir(parents=True,exist_ok=True)
                if not (d/'manifest.json').exists(): (d/'manifest.json').write_text('{}')
                t_=time.time()-i*3600
                os.utime(d,(t_,t_))
            st.picks=snapshots(gd); st.page='backups'; st.idx=0; st.message=K.t(lang,'选择要还原的备份','Choose a backup'); st.tone='muted'
            shots.append(('restore-list',st.page,st.idx,None))
            st.page='confirm'; st.confirm_kind='restore'; st.idx=0
            when=time.strftime('%Y-%m-%d  %H:%M',time.localtime(st.picks[0].stat().st_mtime))
            st.confirm_label=K.t(lang,f'备份 01  ·  {when}',f'Backup 01  ·  {when}')
            shots.append(('restore-confirm',st.page,st.idx,None))
            st.page='confirm'; st.confirm_kind='exit'; st.idx=0
            shots.append(('exit-confirm',st.page,st.idx,None))
            st.page='gate'; st.idx=0; st.seen=True; st.message=K.t(lang,'组合键已确认','Chord confirmed'); st.tone='accent'
            shots.append(('before-launch',st.page,st.idx,None))
            st.page='loading'; st.loading_pct=68; shots.append(('loading',st.page,st.idx,None))
            st.page='error'; st.error_text=K.t(lang,'播放器不可用：请检查 Ruffle Desktop 路径或在设置里重新选择。','Player unavailable: check the Ruffle Desktop path and choose it again.')
            shots.append(('error',st.page,st.idx,None))
            msgs={'home':(K.t(lang,'准备就绪 · 选择即可开始','Ready · choose an option'),'accent'),
                  'library':('','muted'),'game':('','muted'),
                  'profile':(K.t(lang,'已自动保存','Saved automatically'),'accent'),
                  'test':(K.t(lang,'手柄已连接','Controller connected'),'accent'),
                  'backups':(K.t(lang,'选择要还原的备份','Choose a backup'),'muted'),
                  'confirm':(K.t(lang,'默认取消，防止误操作','Cancel is default'),'muted'),
                  'gate':(K.t(lang,'组合键已确认','Chord confirmed'),'accent'),
                  'loading':('','muted'),'error':('','danger')}
            for name,page,idx,_ in shots:
                st.page=page; st.idx=idx
                msg,tone=msgs.get(page,('','muted'))
                if page=='confirm' and name=='exit-confirm': msg=K.t(lang,'默认取消，防止误操作','Cancel is default')
                st.message=msg; st.tone=tone
                draw(ui,st)
                ui.save_png(outdir/f'{name}-{lang}.png')
    finally:
        ui.close()


if __name__=='__main__':
    ap=argparse.ArgumentParser();ap.add_argument('adapter',nargs='?',default='arkos4clone');ap.add_argument('--lang',choices=('en','zh'),default='zh' if os.environ.get('LANG','').startswith('zh') else 'en')
    ap.add_argument('--screenshots',metavar='DIR');ap.add_argument('--size',default='640x480')
    args=ap.parse_args()
    import signal
    def finish(signum, frame): raise SystemExit(128+signum)
    signal.signal(signal.SIGTERM,finish)
    try:
        spec=get_adapter(args.adapter)
        lang=load_lang(spec,args.lang)
        if args.screenshots:
            w,h=(int(v) for v in args.size.lower().split('x'))
            screenshots(spec,args.screenshots,w,h)
        else:
            run_live(spec,lang)
    except (OSError,ValueError,RuntimeError) as exc:
        sys.exit('Gamesboom Flash: '+str(exc))
