#!/usr/bin/env python3
"""Gamesboom Flash launcher UI for SDL/Cairo handheld or desktop sessions.

Pages: home, library, game detail/actions, controls + turbo, controller test,
backups, restore/exit dialogs, launch gate, loading and error prompts.
All pages use ui_kit tokens and components; English / 中文 switch is immediate.
No global input setup; player is launched through core.prepare/play only.
"""
import argparse
import os
from contextlib import nullcontext
from pathlib import Path
import signal
import sys
import time

from core import (BUTTONS, KEYS, MODES, game_dir, game_path, get_adapter,
                  load_profile, play, profile, write_json)
from screen import Screen
from saves import backup, restore, snapshots
import ui_kit as K
import motion as M
import i18n

TURBO_BUTTONS=BUTTONS[:3]
KEY_LABEL={'space':'Space','return':'Enter','up':'↑','down':'↓','left':'←','right':'→'}
def key_label(k): return KEY_LABEL.get(k,k.upper())
def mode_label(lang,m):
    return K.t(lang,'controls.mode.'+m)
def size_label(n):
    if n<1024: return f'{n} B'
    if n<1024*1024: return f'{n/1024:.1f} KB'
    return f'{n/1024/1024:.1f} MB'


def is_pressed(st, idx):
    return (getattr(st, 'pressed_page', None)==st.page and
            getattr(st, 'pressed_idx', None)==idx and
            time.monotonic()-getattr(st, 'pressed_at', -9)<0.12)


def item_layer(ui, st, i, x, y, w, h):
    """Staggered entrance wrapper (transform + opacity only)."""
    m=getattr(st, 'motion', None)
    if not m or not m.enabled or not m.active: return nullcontext()
    a,dy,sc=m.item(i,time.monotonic())
    if a>=0.999 and dy<0.01 and abs(sc-1)<0.001: return nullcontext()
    return ui.layer(a, 0, dy, sc, x+w/2, y+h/2)


def shared_spec(st, old_page, old_idx, old_rel, new_page):
    """FLIP-style shared title: selected item stays put, then travels to the heading."""
    lang=st.lang
    text=None; sx=sy=ss=None; color=K.TEXT
    if old_page=='home':
        rows=home_rows(lang); i=old_idx%4; text=rows[i][0]
        sx=16+(i%2)*308+76; sy=124+(i//2)*142+34; ss=K.F_BODY
    elif old_page=='library' and old_rel is not None:
        lib=st.library; idx=min(old_idx,max(0,len(lib)-1))
        first=idx-(4 if idx>=5 else 0); k=idx-first; ry=133+k*50
        text=old_rel.name; sx=68; sy=ry+20; ss=K.F_SMALL
    elif old_page=='game':
        rows=game_rows(lang); i=old_idx%len(rows); text=rows[i][0]
        sx=358; sy=134+i*50+(27 if i==len(rows)-1 else 20); ss=K.F_SMALL
    elif old_page=='profile':
        i=old_idx%10
        if i<7:
            names=[K.t(lang,'shared.east_a'),K.t(lang,'shared.west_b'),K.t(lang,'shared.north_x'),
                   K.t(lang,'shared.d_pad_up'),K.t(lang,'shared.d_pad_down'),
                   K.t(lang,'shared.d_pad_left'),K.t(lang,'shared.d_pad_right')]
            text=names[i]; sx=34; sy=156+i*32+19
        else:
            j=i-7; bn=[K.t(lang,'shared.east_a_2'),K.t(lang,'shared.west_b_2'),K.t(lang,'shared.north_x_2')][j]
            text=bn; sx=394; sy=170+j*66+22
        ss=K.F_SMALL
    elif old_page=='backups':
        text=K.t(lang,'shared.restore_saves'); sx=20; sy=90; ss=K.F_TITLE
    elif old_page in ('test','gate','loading'):
        text={'test':K.t(lang,'shared.controller_test'),'gate':K.t(lang,'shared.before_launch'),'loading':K.t(lang,'shared.launching_game')}[old_page]
        sx=20; sy=90; ss=K.F_TITLE
    elif old_page=='confirm':
        text=K.t(lang,'shared.restore_saves_2') if st.confirm_kind=='restore' else K.t(lang,'shared.exit_launcher')
        sx=154; sy=112; ss=K.F_TITLE
    elif old_page=='error':
        text=K.t(lang,'shared.launch_failed'); sx=154; sy=140; ss=K.F_TITLE
    if not text: return None
    if new_page=='game' and getattr(st,'rel',None):
        tx,ty,ts=20,112,K.F_SMALL; text=st.rel.name
    elif new_page in ('home','library','game','profile','backups','test','gate','loading'):
        tx,ty,ts=20,90,K.F_TITLE
    elif new_page=='confirm':
        tx,ty,ts=154,112,K.F_TITLE
    elif new_page=='error':
        tx,ty,ts=154,140,K.F_TITLE
    else:
        return None
    return (text,sx,sy,ss,tx,ty,ts,color)


def draw_shared(ui, shared, eased, progress):
    if not shared: return
    text,sx,sy,ss,tx,ty,ts,color=shared
    alpha=1.0 if progress<0.65 else max(0.0,1.0-(progress-0.65)/0.22)
    if alpha<=0: return
    x=sx+(tx-sx)*eased; y=sy+(ty-sy)*eased
    ratio=ts/ss
    with ui.layer(alpha, x, y, ratio, 0, 0):
        ui.text(0,0,text,ss,color,True)


def home_rows(lang):
    return [
        (K.t(lang,'home.game_library'), K.t(lang,'home.choose_your_local_swf_folder_and_play'), 'folder'),
        (K.t(lang,'home.controller_test'), K.t(lang,'home.inspect_axes_buttons_and_triggers'), 'gamepad'),
        (K.t(lang,'home.language'), K.t(lang,'home.english'), 'language'),
        (K.t(lang,'home.exit_to_system'), K.t(lang,'home.close_the_launcher_safely'), 'exit'),
    ]

def game_rows(lang):
    return [
        (K.t(lang,'game.play_game'), K.t(lang,'game.run_the_exit_chord_check_then_launch_ruf'), True),
        (K.t(lang,'game.controls_turbo'), K.t(lang,'game.edit_bindings_and_turbo_for_this_game'), False),
        (K.t(lang,'game.back_up_saves'), K.t(lang,'game.copy_and_verify_current_save_files'), False),
        (K.t(lang,'game.restore_saves'), K.t(lang,'game.restore_a_file_backup_backs_up_first'), False),
        (K.t(lang,'game.back_to_library'), K.t(lang,'game.keep_settings_and_go_back'), False),
    ]


def draw_home(ui,st):
    lang=st.lang; rows=home_rows(lang)
    K.header(ui)
    K.heading(ui,K.t(lang,'home.home'),K.t(lang,'home.r36s_arkos_rocknix_no_command_line'))
    sel=st.idx
    for i,(title,sub,ic) in enumerate(rows):
        x=16+(i%2)*308; y=124+(i//2)*142; w=300; h=128
        focused=i==sel
        with item_layer(ui,st,i,x,y,w,h):
            K.focus_panel(ui,x,y,w,h,focused,False,K.R_CARD,pressed=is_pressed(st,i))
            ui.round_rect(x+18,y+18,44,44,13,K.SURFACE3,stroke=K.STROKE,stroke_w=1)
            K.icon(ui,ic,x+27,y+27,26)
            ui.text(x+76,y+34,title,K.F_BODY,K.TEXT if focused else K.TEXT2,True,max_width=206)
            K.paragraph(ui,x+18,y+78,sub,K.F_SMALL,K.MUTED,maxw=264,lineh=19,max_lines=2)
            if focused:
                ui.circle(x+w-24,y+24,5,K.ACCENT)
    K.status_line(ui,st.message,st.tone,y=404)
    K.footer(ui,[('A',K.t(lang,'home.open')),('B',K.t(lang,'home.exit')),('',K.t(lang,'home.d_pad_moves'))])


def draw_library(ui,st):
    lang=st.lang; lib=st.library; sel=st.idx
    K.header(ui)
    count=len(lib)
    K.heading(ui,K.t(lang,'library.game_library'),K.t(lang,'library.count',count=count))
    # left list
    K.panel(ui,16,124,364,268)
    visible=5; first=sel-(visible-1) if sel>=visible else 0
    if not lib:
        K.icon(ui,'folder',170,190,52,0.6)
        ui.text(20,286,K.t(lang,'library.no_swfs_found_in_this_folder'),K.F_SMALL,K.MUTED,align='center') if False else None
        msg=K.t(lang,'library.no_swfs_found_in_this_folder')
        ui.text(198-ui.text_w(msg,K.F_SMALL)/2,286,msg,K.F_SMALL,K.MUTED)
    for k in range(visible):
        i=first+k
        if i>=count: break
        rel=lib[i]; ry=133+k*50
        focused=i==sel
        with item_layer(ui,st,k,24,ry,348,42):
            K.focus_panel(ui,24,ry,348,42,focused,False,11,pressed=is_pressed(st,i))
            ui.round_rect(34,ry+9,24,24,7,K.SURFACE3 if not focused else K.ACCENT_INK,stroke=K.ACCENT if focused else K.STROKE,stroke_w=1)
            ui.circle(46,ry+21,5,K.ACCENT if focused else K.MUTED)
            ui.text(68,ry+20,rel.name,K.F_SMALL,K.TEXT if focused else K.TEXT2,True,max_width=230)
            sub=K.t(lang,'library.multi_file') if rel.parent!=Path('.') else K.t(lang,'library.single_file')
            ui.text(68,ry+36,sub,K.F_TINY,K.MUTED)
            if focused: ui.text(356,ry+27,'›',K.F_BODY,K.ACCENT,True)
    # right detail
    K.panel(ui,392,124,232,268)
    if count:
        rel=lib[sel]; path=st.root/rel
        K.icon(ui,'gamepad',410,142,36)
        ui.text(410,202,K.t(lang,'library.selected'),K.F_TINY,K.ACCENT2,True)
        ui.text(410,226,rel.name,K.F_SMALL,K.TEXT,True,max_width=196)
        K.paragraph(ui,410,250,rel.as_posix(),K.F_TINY,K.MUTED,maxw=196,lineh=16,max_lines=2)
        size=path.stat().st_size if path.is_file() else 0
        ui.text(410,312,K.t(lang,'library.size')+'  '+size_label(size),K.F_SMALL,K.TEXT2)
        ui.text(410,338,K.t(lang,'library.press_a_for_game_actions'),K.F_TINY,K.MUTED,max_width=196)
    else:
        ui.text(508-ui.text_w(K.t(lang,'library.empty'),K.F_SMALL)/2,254,K.t(lang,'library.empty'),K.F_SMALL,K.DIM,True)
    K.status_line(ui,st.message,st.tone,y=406)
    K.footer(ui,[('A',K.t(lang,'library.select')),('B',K.t(lang,'library.back'))])


def draw_game(ui,st):
    lang=st.lang; rel=st.rel; rows=game_rows(lang)
    K.header(ui)
    K.heading(ui,K.t(lang,'game.game_details'),rel.name if rel else '')
    K.panel(ui,16,124,304,268)
    K.icon(ui,'gamepad',34,142,44)
    ui.text(34,216,rel.name if rel else 'game.swf',K.F_BODY,K.TEXT,True,max_width=268)
    sub=K.t(lang,'game.multi_file_flash_game') if rel and rel.parent!=Path('.') else K.t(lang,'game.single_file_flash_game')
    ui.text(34,242,sub,K.F_SMALL,K.ACCENT2)
    path=st.root/rel if rel else None
    if path and path.is_file():
        ui.text(34,270,K.t(lang,'game.file_size')+'  '+size_label(path.stat().st_size),K.F_SMALL,K.TEXT2)
    ui.line(34,290,302,290,K.STROKE,1)
    K.paragraph(ui,34,312,K.t(lang,'game.controls_turbo_saves_and_backups_belong'),K.F_SMALL,K.MUTED,maxw=268,lineh=20,max_lines=2)
    K.icon(ui,'save',34,358,18)
    ui.text(60,372,K.t(lang,'game.isolated_state_folder_enabled'),K.F_TINY,K.MUTED)
    # actions
    K.panel(ui,336,124,288,268)
    for i,(title,sub,primary) in enumerate(rows):
        y=134+i*50; focused=i==st.idx
        with item_layer(ui,st,i,344,y,272,44):
            K.focus_panel(ui,344,y,272,44,focused,False,11,pressed=is_pressed(st,i))
            if i==len(rows)-1:
                ui.text(358,y+27,title,K.F_SMALL,K.TEXT2 if not focused else K.TEXT,True)
            else:
                ui.text(358,y+20,title,K.F_SMALL,K.TEXT if focused else K.TEXT2,True)
                ui.text(358,y+36,sub,K.F_TINY,K.MUTED)
            if focused: ui.text(596,y+27,'›',K.F_BODY,K.ACCENT if primary else K.TEXT2,True)
    K.status_line(ui,st.message,st.tone,y=406)
    K.footer(ui,[('A',K.t(lang,'game.open')),('B',K.t(lang,'game.back_to_library_2'))])


def draw_profile(ui,st):
    lang=st.lang; data=st.profile; idx=st.idx
    K.header(ui)
    K.heading(ui,K.t(lang,'controls.controls_turbo'),K.t(lang,'controls.changes_save_to_this_game_profile_immedi'))
    # bindings card
    K.panel(ui,16,124,344,268)
    ui.text(32,146,K.t(lang,'controls.key_bindings'),K.F_TINY,K.ACCENT2,True)
    for i,b in enumerate(BUTTONS):
        y=156+i*32; focused=idx==i
        with item_layer(ui,st,i,24,y,328,28):
            K.focus_panel(ui,24,y,328,28,focused,False,8,pressed=is_pressed(st,i))
            name={'east':K.t(lang,'controls.east_a'),'west':K.t(lang,'controls.west_b'),'north':K.t(lang,'controls.north_x'),
                  'd-pad-up':K.t(lang,'controls.d_pad_up'),'d-pad-down':K.t(lang,'controls.d_pad_down'),
                  'd-pad-left':K.t(lang,'controls.d_pad_left'),'d-pad-right':K.t(lang,'controls.d_pad_right')}[b]
            ui.text(34,y+19,name,K.F_SMALL,K.TEXT if focused else K.TEXT2,focused)
            val=key_label(data['bindings'][b])
            kw=max(44,ui.text_w(val,K.F_TINY,True)+16)
            K.keycap(ui,342-kw,y+4,kw,20,val,focused,size=K.F_TINY)
    # turbo card
    K.panel(ui,372,124,252,268)
    ui.text(388,146,K.t(lang,'controls.turbo'),K.F_TINY,K.ACCENT2,True)
    for j,b in enumerate(TURBO_BUTTONS):
        i=len(BUTTONS)+j; y=170+j*66; focused=idx==i
        with item_layer(ui,st,7+j,380,y,236,54):
            K.focus_panel(ui,380,y,236,54,focused,False,11,pressed=is_pressed(st,i))
            bn={'east':K.t(lang,'controls.east_a_2'),'west':K.t(lang,'controls.west_b_2'),'north':K.t(lang,'controls.north_x_2')}[b]
            ui.text(394,y+22,bn,K.F_SMALL,K.TEXT if focused else K.TEXT2,True)
            ui.text(394,y+42,K.t(lang,'controls.hold_or_latch_turbo'),K.F_TINY,K.MUTED)
            m=data['turbo'][b]
            K.pill(ui,556,y+16,mode_label(lang,m),K.F_TINY,K.ACCENT if m!='off' else K.SURFACE3,K.ACCENT_INK if m!='off' else K.MUTED)
    K.paragraph(ui,388,370,K.t(lang,'controls.change_auto_save'),K.F_TINY,K.MUTED,maxw=212,lineh=15,max_lines=2)
    K.status_line(ui,st.message,st.tone,y=406)
    K.footer(ui,[('← →',K.t(lang,'controls.change')),('B',K.t(lang,'controls.back'))])


def draw_test(ui,st):
    lang=st.lang; ui_axes=st.ui_axes; btn=st.buttons
    K.header(ui)
    K.heading(ui,K.t(lang,'test.controller_test'),K.t(lang,'test.live_axes_buttons_and_triggers'))
    K.panel(ui,16,124,300,180)
    K.dial(ui,90,202,42,K.t(lang,'test.left'),ui_axes[0],ui_axes[1],0.2,st.ui_pad)
    K.dial(ui,242,202,42,K.t(lang,'test.right'),ui_axes[2],ui_axes[3],0.2,st.ui_pad)
    K.panel(ui,16,316,300,76)
    ui.text(30,340,K.t(lang,'test.triggers'),K.F_TINY,K.ACCENT2,True)
    ui.text(30,368,'L2  %d      R2  %d'%(ui_axes[4],ui_axes[5]),K.F_SMALL,K.TEXT2)
    K.panel(ui,332,124,292,268)
    ui.text(348,146,K.t(lang,'test.buttons'),K.F_TINY,K.ACCENT2,True)
    names=['A','B','X','Y','L1','R1','L3','R3','Select','Start','Guide','Up','Down','Left','Right']
    for i,nm in enumerate(names):
        col=i%4; row=i//4; x=344+col*70; y=162+row*34
        on=i in btn
        ui.round_rect(x,y,64,26,8,K.SELECT if on else K.SURFACE2,stroke=K.ACCENT if on else K.STROKE,stroke_w=1)
        label=nm.upper() if len(nm)<=4 else nm[:5]
        ui.text(x+(64-ui.text_w(label,K.F_TINY,True))/2,y+17,label,K.F_TINY,K.ACCENT if on else K.TEXT2,on)
    K.status_line(ui,st.message,st.tone,y=406)
    K.footer(ui,[('B',K.t(lang,'test.back')),('',K.t(lang,'test.hold_east_guide_to_leave'))])


def draw_backups(ui,st):
    lang=st.lang; picks=st.picks; sel=st.idx
    K.header(ui)
    K.heading(ui,K.t(lang,'backup.restore_saves'),K.t(lang,'backup.save_files_only_not_a_save_state'))
    K.panel(ui,16,124,608,268)
    if not picks:
        ui.text(320-ui.text_w(K.t(lang,'backup.no_backups_yet'),K.F_BODY)/2,266,K.t(lang,'backup.no_backups_yet'),K.F_BODY,K.MUTED)
    else:
        visible=5; first=sel-(visible-1) if sel>=visible else 0
        for k in range(visible):
            i=first+k
            if i>=len(picks): break
            p=picks[i]; ry=134+k*50; focused=i==sel
            with item_layer(ui,st,k,26,ry,588,42):
                K.focus_panel(ui,26,ry,588,42,focused,False,11,pressed=is_pressed(st,i))
                when=time.strftime('%Y-%m-%d  %H:%M:%S',time.localtime(p.stat().st_mtime))
                label=K.t(lang,'backup.item',n=i+1)
                K.pill(ui,38,ry+10,label,K.F_TINY,K.ACCENT if focused else K.SURFACE3,K.ACCENT_INK if focused else K.TEXT2)
                ui.text(148,ry+27,when,K.F_SMALL,K.TEXT if focused else K.TEXT2,focused)
                if focused: ui.text(588,ry+27,'A',K.F_SMALL,K.ACCENT,True)
    K.status_line(ui,st.message,st.tone,y=406)
    K.footer(ui,[('A',K.t(lang,'backup.choose')),('B',K.t(lang,'backup.back'))])


def draw_confirm(ui,st):
    lang=st.lang
    if st.confirm_kind=='restore':
        K.dialog(ui,'restore',lang,K.t(lang,'dialog.restore_saves'),
                 [K.t(lang,'dialog.current_saves_are_backed_up_first_the_ch')],
                 picked_label=st.confirm_label,
                 options=[K.t(lang,'dialog.cancel_back_to_backups'),K.t(lang,'dialog.restore_on_next_launch')],selected=st.idx)
    else:
        K.dialog(ui,'exit',lang,K.t(lang,'dialog.exit_launcher'),
                 [K.t(lang,'dialog.checks_whether_a_game_is_still_running_b'),K.t(lang,'dialog.exiting_does_not_delete_games_or_saves')],
                 options=[K.t(lang,'dialog.cancel_keep_using'),K.t(lang,'dialog.exit_to_system')],selected=st.idx)


def draw_gate(ui,st):
    lang=st.lang
    K.header(ui,st.rel.name if st.rel else None)
    K.heading(ui,K.t(lang,'gate.before_launch'),K.t(lang,'gate.confirm_the_exit_chord_before_entering_t'))
    K.panel(ui,16,124,608,268)
    K.icon(ui,'gamepad',42,150,48)
    ui.text(104,180,K.t(lang,'gate.press_and_release_select_start_together'),K.F_BODY,K.TEXT,True,max_width=500)
    ui.text(104,208,K.t(lang,'gate.then_release_both_to_play_press_b_to_can'),K.F_SMALL,K.TEXT2)
    if st.seen:
        K.pill(ui,420,142,K.t(lang,'gate.chord_confirmed'),K.F_TINY,K.ACCENT,K.ACCENT_INK,pad=10)
    K.panel(ui,40,244,560,58)
    ui.text(56,268,K.t(lang,'gate.in_game_hold_select_start_for_about_0_7'),K.F_SMALL,K.MUTED)
    ui.text(56,290,K.t(lang,'gate.test_page_hold_east_1_s_guide_esc_to_ret'),K.F_SMALL,K.MUTED)
    ui.line(40,326,600,326,K.STROKE,1)
    bind=st.profile['bindings']
    ui.text(56,356,K.t(lang,'gate.bindings')+'   '+
            '   '.join(f'{n}:{key_label(bind[b])}' for n,b in
                      [(K.t(lang,'gate.e'),'east'),(K.t(lang,'gate.w'),'west'),(K.t(lang,'gate.n'),'north'),
                       (K.t(lang,'gate.text'),'d-pad-up'),(K.t(lang,'gate.text_2'),'d-pad-down'),(K.t(lang,'gate.text_3'),'d-pad-left'),(K.t(lang,'gate.text_4'),'d-pad-right')]),
            K.F_TINY,K.MUTED,max_width=536)
    K.status_line(ui,st.message,st.tone,y=406)
    K.footer(ui,[('B',K.t(lang,'gate.cancel')),('Select+Start',K.t(lang,'gate.release_to_start'))])


def draw_loading(ui,st):
    lang=st.lang
    K.header(ui,st.rel.name if st.rel else None)
    K.heading(ui,K.t(lang,'loading.launching_game'),st.rel.name if st.rel else '')
    K.panel(ui,16,124,608,268)
    K.icon(ui,'play',42,156,54)
    ui.text(112,186,K.t(lang,'loading.preparing_ruffle_player'),K.F_BODY,K.TEXT,True)
    ui.text(112,214,K.t(lang,'loading.large_games_may_need_30_60_s_on_first_lo'),K.F_SMALL,K.MUTED)
    K.progress(ui,112,254,472,9,st.loading_pct,K.ACCENT)
    K.paragraph(ui,112,292,K.t(lang,'loading.do_not_remove_the_card_or_power_off'),K.F_SMALL,K.MUTED,maxw=460,lineh=20,max_lines=2)
    K.footer(ui,[('',K.t(lang,'loading.the_game_opens_automatically_when_ready'))])


def draw_error(ui,st):
    lang=st.lang
    K.scrim(ui,0.78)
    ui.round_rect(76,96,488,288,20,K.SURFACE,stroke=K.DANGER,stroke_w=2)
    ui.round_rect(100,118,40,40,12,K.DANGER_BG)
    K.icon(ui,'exit',108,126,24)
    ui.text(154,140,K.t(lang,'error.launch_failed'),K.F_TITLE,K.TEXT,True)
    ui.text(154,162,K.t(lang,'error.error'),K.F_TINY,K.DANGER,True)
    K.paragraph(ui,100,194,st.error_text or K.t(lang,'error.the_player_could_not_start_check_the_ruf'),K.F_SMALL,K.TEXT2,maxw=440,lineh=21,max_lines=3)
    ui.round_rect(100,280,440,44,11,K.SURFACE2,stroke=K.STROKE,stroke_w=1)
    ui.text(118,307,K.t(lang,'error.a_back_to_game_b_back_to_library'),K.F_SMALL,K.TEXT2)
    ui.text(100,358,K.t(lang,'error.log_gamesboom_flash_data_games_id_sessio'),K.F_TINY,K.MUTED,max_width=440)


def _draw_page(ui,st):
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


def draw(ui,st):
    m=getattr(st,'motion',None); now=time.monotonic()
    # Detect a page change before clearing the buffer: the current buffer still
    # holds the last frame, which becomes the outgoing snapshot for the transform.
    if m and m.enabled:
        if m.page is None:
            m.snapshot_state(st.page,st.idx,st.rel)
        elif m.page!=st.page:
            shared=shared_spec(st,m.page,m.idx,m.rel,st.page)
            m.begin(ui,now,m.page,m.idx,m.rel,st.page,st.idx,st.rel,shared)
        elif m.active and now>=m.finished_at:
            m.finish(ui)
    ui.box(0,0,640,480,K.BG)
    if m and m.active and m.old_surface is not None:
        p=m.page_progress(now); e=M.ease_emphasized(p)
        # Exit: symmetric fade + translateY(-8) + scale(0.98)
        ui.draw_surface(m.old_surface, 1-e, 0, -8*e, 1-0.02*e, 320, 240)
        # Enter: fade + translateY(16 -> 0) + scale(0.98 -> 1)
        with ui.layer(e, 0, 16*(1-e), 0.98+0.02*e, 320, 240):
            _draw_page(ui,st)
        if m.shared and p<0.84:
            draw_shared(ui,m.shared,e,p)
        if now>=m.finished_at:
            m.finish(ui)
    else:
        _draw_page(ui,st)
    if m and m.enabled:
        m.snapshot_state(st.page,st.idx,st.rel)


class State:
    def __init__(self,spec,lang,root):
        self.spec=spec; self.root=Path(root); self.lang=lang; self.page='home'; self.idx=0
        self.gameidx=0; self.rel=None; self.library=[]; self.profile=None; self.picks=[]; self.chosen=None
        self.message=''; self.tone='muted'; self.seen=False; self.confirm_kind='exit'; self.confirm_label=''
        self.error_text=''; self.loading_pct=35; self.ui_axes=[0]*6; self.buttons=set(); self.ui_pad=False
        self.motion=None; self.pressed_page=None; self.pressed_idx=-1; self.pressed_at=-9
    def scan(self):
        self.library=sorted((p.relative_to(self.root) for p in self.root.rglob('*') if p.is_file() and p.suffix.lower()=='.swf'),key=str)
    def load(self,rel):
        self.rel=rel; self.profile=load_profile(game_dir(self.spec,game_path(self.root,rel)))


def run_live(spec,lang):
    ui=Screen(spec.get('exit')=='pad-chord'); st=State(spec,lang,spec['library'])
    st.motion=M.Motion()
    seen_lang=lang; st.scan(); st.idx=0
    missing_since=None; leave_since=None; stop_check=None
    try:
        while True:
            st.ui_axes=list(ui.axes); st.buttons=set(ui.buttons); st.ui_pad=bool(ui.pad)
            e=ui.edges(); chord={4,6}<=ui.buttons
            if 'ok' in e:
                st.pressed_page=st.page; st.pressed_idx=st.idx; st.pressed_at=time.monotonic()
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
                            st.message=K.t(st.lang,'status.no_mapped_sdl_controller_launch_blocked'); st.tone='warn'
                        else: st.page='gate' if spec.get('exit')=='pad-chord' else 'loading'; st.seen=False; st.loading_pct=25; st.message=''; st.tone='muted'
                    elif st.idx==1: st.page='profile'; st.idx=0; st.message=''; st.tone='muted'
                    elif st.idx==2:
                        try: backup(game_dir(spec,game_path(st.root,st.rel))); st.message=K.t(st.lang,'status.backup_verified'); st.tone='accent'
                        except (ValueError,OSError) as ex: st.message=str(ex); st.tone='danger'
                    elif st.idx==3:
                        st.picks=snapshots(game_dir(spec,game_path(st.root,st.rel))); st.page='backups'; st.idx=0; st.message=K.t(st.lang,'status.choose_a_backup')
                    else: st.page='library'; st.idx=st.gameidx
            elif st.page=='profile':
                if 'back' in e: st.page='game'; st.idx=1
                elif {'left','right','ok'}&e:
                    turbo=st.idx>=len(BUTTONS); name=BUTTONS[st.idx-len(BUTTONS) if turbo else st.idx]
                    sub=st.profile['turbo' if turbo else 'bindings']; options=MODES if turbo else list(KEYS)
                    step=-1 if 'left' in e else 1
                    sub[name]=options[(options.index(sub[name])+step)%len(options)]
                    write_json(game_dir(spec,game_path(st.root,st.rel))/'profile.json', profile(st.profile))
                    st.message=K.t(st.lang,'status.saved_automatically'); st.tone='accent'
            elif st.page=='backups':
                if 'back' in e: st.page='game'; st.idx=3
                elif 'up' in e and st.picks: st.idx=max(0,st.idx-1)
                elif 'down' in e and st.picks: st.idx=min(len(st.picks)-1,st.idx+1)
                elif 'ok' in e and st.picks:
                    st.chosen=st.picks[st.idx]; st.confirm_kind='restore'; st.idx=0
                    st.confirm_label=K.t(st.lang,'backup.item_detail',n=st.picks.index(st.chosen)+1,when=time.strftime('%Y-%m-%d %H:%M',time.localtime(st.chosen.stat().st_mtime)))
                    st.page='confirm'; st.message=K.t(st.lang,'status.cancel_is_default')
            elif st.page=='confirm':
                if 'back' in e or ('ok' in e and st.idx==0):
                    st.page='backups' if st.confirm_kind=='restore' else 'home'; st.idx=0 if st.confirm_kind=='restore' else 3; st.message=''
                elif 'up' in e: st.idx=0
                elif 'down' in e: st.idx=1
                elif 'ok' in e and st.idx==1:
                    if st.confirm_kind=='exit': break
                    try:
                        restore(game_dir(spec,game_path(st.root,st.rel)),st.chosen); st.message=K.t(st.lang,'status.saves_restored'); st.tone='accent'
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
    try: write_json(lang_file(spec),{'lang':i18n.normalize_lang(lang) or lang})
    except OSError: pass

def save_lang(spec,lang): persist_lang(spec,lang)

def load_lang(spec,default):
    try:
        import json
        d=json.loads(lang_file(spec).read_text())
        norm=i18n.normalize_lang(d.get('lang'))
        if norm: return 'zh' if norm=='zh-CN' else 'en'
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
            st.page='home'; st.idx=0; st.message=K.t(lang,'demo.ready_choose_an_option'); st.tone='accent'; shots.append(('home',st.page,st.idx,None))
            st.page='library'; st.idx=0; st.message=''; shots.append(('library',st.page,st.idx,None))
            st.load(st.library[0]); st.gameidx=0; st.page='game'; st.idx=0; st.message=''; st.tone='muted'
            shots.append(('game-detail',st.page,st.idx,None))
            st.profile={'schema':1,'bindings':{'east':'space','west':'x','north':'z','d-pad-up':'up','d-pad-down':'down','d-pad-left':'left','d-pad-right':'right'},
                        'turbo':{'east':'off','west':'hold','north':'toggle'}}
            st.page='profile'; st.idx=0; st.message=K.t(lang,'demo.saved_automatically'); st.tone='accent'
            shots.append(('controls',st.page,st.idx,None))
            st.page='test'; st.idx=0; st.message=K.t(lang,'demo.controller_connected'); st.tone='accent'
            shots.append(('controller-test',st.page,st.idx,None))
            from saves import _backup
            gd=game_dir(spec,game_path(st.root,st.rel))
            if not (gd/'saves').exists(): (gd/'saves').mkdir(parents=True,exist_ok=True)
            for i in range(3):
                d=gd/'backups'/f'backup-demo{i}'; d.mkdir(parents=True,exist_ok=True)
                if not (d/'manifest.json').exists(): (d/'manifest.json').write_text('{}')
                t_=time.time()-i*3600
                os.utime(d,(t_,t_))
            st.picks=snapshots(gd); st.page='backups'; st.idx=0; st.message=K.t(lang,'demo.choose_a_backup'); st.tone='muted'
            shots.append(('restore-list',st.page,st.idx,None))
            st.page='confirm'; st.confirm_kind='restore'; st.idx=0
            when=time.strftime('%Y-%m-%d  %H:%M',time.localtime(st.picks[0].stat().st_mtime))
            st.confirm_label=K.t(lang,'backup.item_detail',n=1,when=when)
            shots.append(('restore-confirm',st.page,st.idx,None))
            st.page='confirm'; st.confirm_kind='exit'; st.idx=0
            shots.append(('exit-confirm',st.page,st.idx,None))
            st.page='gate'; st.idx=0; st.seen=True; st.message=K.t(lang,'demo.chord_confirmed'); st.tone='accent'
            shots.append(('before-launch',st.page,st.idx,None))
            st.page='loading'; st.loading_pct=68; shots.append(('loading',st.page,st.idx,None))
            st.page='error'; st.error_text=K.t(lang,'demo.player_unavailable_check_the_ruffle_desk')
            shots.append(('error',st.page,st.idx,None))
            msgs={'home':(K.t(lang,'demo.ready_choose_an_option'),'accent'),
                  'library':('','muted'),'game':('','muted'),
                  'profile':(K.t(lang,'demo.saved_automatically'),'accent'),
                  'test':(K.t(lang,'demo.controller_connected'),'accent'),
                  'backups':(K.t(lang,'demo.choose_a_backup'),'muted'),
                  'confirm':(K.t(lang,'demo.cancel_is_default'),'muted'),
                  'gate':(K.t(lang,'demo.chord_confirmed'),'accent'),
                  'loading':('','muted'),'error':('','danger')}
            for name,page,idx,_ in shots:
                st.page=page; st.idx=idx
                msg,tone=msgs.get(page,('','muted'))
                if page=='confirm' and name=='exit-confirm': msg=K.t(lang,'demo.cancel_is_default')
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
