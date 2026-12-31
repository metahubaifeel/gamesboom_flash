"""Gamesboom Flash UI design tokens and reusable Cairo/SDL components.

Every page is built from these pieces. Coordinates are logical 640x480 units;
Screen scales the whole canvas to the real display.
"""
from pathlib import Path
import i18n

BG=(8,11,16); SURFACE=(17,22,31); SURFACE2=(24,31,43); SURFACE3=(32,41,56)
STROKE=(43,55,74); SELECT=(31,48,59); TEXT=(244,248,252); TEXT2=(186,197,212)
MUTED=(126,141,160); DIM=(73,87,105); ACCENT=(94,231,195); ACCENT2=(60,180,156)
ACCENT_INK=(7,34,30); BLUE=(124,171,255); WARN=(255,190,105); DANGER=(255,112,126)
DANGER_BG=(58,24,32)

# Type scale / spacing / radius / control heights
F_DISPLAY=34; F_TITLE=23; F_BODY=18; F_SMALL=14; F_TINY=11
S4,S8,S12,S16,S24,S32=4,8,12,16,24,32
LINE_BODY=1.45
R_SMALL,R_CARD,R_DIALOG,R_PILL=8,16,20,999
H_ROW=46; H_BUTTON=42; H_TOPBAR=56; H_FOOTER=46

ICON_DIR=Path(__file__).resolve().parent/'theme'/'ui'/'icons'
def t(lang,key,**fmt): return i18n.translate(lang,key,**fmt)

def panel(ui,x,y,w,h,r=R_CARD,fill=SURFACE,stroke=STROKE,border=1):
    ui.round_rect(x,y,w,h,r,fill,stroke=stroke,stroke_w=border)

def focus_panel(ui,x,y,w,h,selected=False,danger=False,r=R_CARD,pressed=False,disabled=False,loading=False):
    """States: default / focus-visible(selected) / active(pressed) / disabled / loading."""
    if disabled:
        fill=SURFACE2; stroke=STROKE; active=False
    elif pressed and selected:
        fill=(45,72,82) if not danger else (78,31,42); stroke=DANGER if danger else ACCENT; active=True
    elif selected:
        fill=DANGER_BG if danger else SELECT; stroke=DANGER if danger else ACCENT; active=True
    else:
        fill=SURFACE2; stroke=STROKE; active=False
    ui.round_rect(x,y,w,h,r,fill,stroke=stroke,stroke_w=2 if (active and not disabled) else 1)
    if loading:
        ui.circle(x+w-18,y+h/2,3,ACCENT)
        ui.circle(x+w-12,y+h/2,2,ACCENT2)

def pill(ui,x,y,text,size=F_TINY,bg=SURFACE3,fg=TEXT2,pad=8,bold=False):
    w=ui.text_w(text,size,bold)+pad*2
    h=size+10
    ui.round_rect(x,y,w,h,h/2,bg)
    ui.text(x+pad,y+size+1,text,size,fg,bold)
    return w

def keycap(ui,x,y,w,h,label,active=False,size=F_SMALL):
    fill=ACCENT if active else SURFACE3; ink=ACCENT_INK if active else TEXT
    ui.round_rect(x,y,w,h,7,fill,stroke=ACCENT if active else STROKE,stroke_w=1)
    tw=ui.text_w(label,size,True)
    ui.text(x+(w-tw)/2,y+h/2+size*0.35,label,size,ink,True)

def button(ui,x,y,w,h,label,variant='secondary',focused=False,disabled=False,pressed=False,loading=False,hover=False):
    if disabled or loading:
        fill=SURFACE2; stroke=STROKE; fg=DIM
    elif pressed:
        fill=ACCENT2 if variant=='primary' else SURFACE3; stroke=ACCENT; fg=ACCENT_INK if variant=='primary' else TEXT
    elif variant=='primary':
        fill=ACCENT; stroke=ACCENT; fg=ACCENT_INK
    elif variant=='danger':
        fill=DANGER_BG; stroke=DANGER if focused else (94,48,58); fg=DANGER
    elif variant=='warn':
        fill=(54,42,24); stroke=WARN if focused else (92,72,38); fg=WARN
    else:
        fill=SELECT if focused else SURFACE2; stroke=ACCENT if focused else STROKE; fg=TEXT if focused else TEXT2
    ui.round_rect(x,y,w,h,12 if h>=36 else 9,fill,stroke=stroke,stroke_w=2 if ((focused or hover or pressed) and variant!='primary' and not disabled) else 1)
    tw=ui.text_w(label,F_SMALL,True)
    ui.text(x+(w-tw)/2,y+(h+F_SMALL)/2-5,label,F_SMALL,fg,True)
    if loading:
        ui.circle(x+18,y+h/2,3,ACCENT)

def footer(ui,hints,y=434):
    ui.line(0,y,640,y,STROKE,1)
    x=20
    for key,label in hints:
        if not label: continue
        if key:
            kf=F_SMALL if len(key)>1 else F_SMALL
            ui.text(x,y+16,key,F_TINY,ACCENT,True); x+=ui.text_w(key,F_TINY,True)+4
        ui.text(x,y+16,label,F_SMALL,TEXT2); x+=ui.text_w(label,F_SMALL)+14
        if x>620: break

def header(ui,game=None):
    ui.round_rect(20,14,26,26,8,ACCENT)
    ui.text(20+(26-ui.text_w('G',F_TITLE,True))/2,34,'G',F_TITLE,ACCENT_INK,True)
    ui.text(54,34,'Gamesboom',F_TITLE,TEXT,True)
    ui.text(54+ui.text_w('Gamesboom',F_TITLE,True)+6,34,'Flash',F_TITLE,ACCENT,True)
    if game:
        text='…' if False else game
        maxw=220; label=text
        while ui.text_w(label,F_SMALL)>maxw-20 and len(label)>3: label=label[:-2]+'…'
        w=ui.text_w(label,F_SMALL)+20
        ui.round_rect(620-w,14,w,28,14,SURFACE,stroke=STROKE,stroke_w=1)
        ui.text(620-w+10,33,label,F_SMALL,TEXT2)
    ui.line(0,55,640,55,STROKE,1)

def heading(ui,title,subtitle=None):
    ui.text(20,90,title,F_TITLE,TEXT,True)
    if subtitle: ui.text(20,112,subtitle,F_SMALL,MUTED)

def status_line(ui,msg,tone='muted',y=406):
    if not msg: return
    col={'warn':WARN,'danger':DANGER,'accent':ACCENT,'muted':TEXT2}.get(tone,TEXT2)
    ui.circle(24,y+9,3,col)
    label=msg
    while ui.text_w(label,F_SMALL)>586 and len(label)>3: label=label[:-2]+'…'
    ui.text(34,y,label,F_SMALL,col)

def icon(ui,name,x,y,size,alpha=1.0):
    p=ICON_DIR/(name+'.png')
    if p.is_file(): return ui.image_png(p,x,y,size,size,alpha)
    return False

def wrap(ui,text,size,maxw,bold=False):
    lines=[]; cur=''
    for ch in text:
        if ch=='\n':
            lines.append(cur); cur=''; continue
        if ui.text_w(cur+ch,size,bold)>maxw and cur:
            lines.append(cur); cur=ch
        else: cur+=ch
    if cur: lines.append(cur)
    return lines

def paragraph(ui,x,y,text,size=F_SMALL,color=MUTED,maxw=300,lineh=20,bold=False,max_lines=3):
    for i,line in enumerate(wrap(ui,text,size,maxw,bold)[:max_lines]):
        ui.text(x,y+i*lineh,line,size,color,bold)

def progress(ui,x,y,w,h,pct,color=ACCENT):
    pct=max(0,min(100,pct)); ui.round_rect(x,y,w,h,h/2,SURFACE3)
    fw=w*pct/100
    if fw>0: ui.round_rect(x,y,max(fw,h),h,h/2,color)
    kx=max(x+h/2,min(x+w-h/2,x+fw))
    ui.circle(kx,y+h/2,h/2+3,BG); ui.circle(kx,y+h/2,h/2+1,TEXT)

def dial(ui,cx,cy,r,label,ax,ay,deadzone=0.2,active=True):
    ui.text(cx-ui.text_w(label,F_TINY)/2,cy-r-8,label,F_TINY,MUTED)
    ui.circle(cx,cy,r,SURFACE2,stroke=STROKE,stroke_w=2)
    if deadzone>0: ui.circle(cx,cy,r*deadzone,SURFACE3)
    ui.circle(cx,cy,1.5,ACCENT2)
    nx=max(-1,min(1,ax/32768.0)); ny=max(-1,min(1,ay/32768.0))
    ui.circle(cx+nx*r*0.72,cy+ny*r*0.72,5,ACCENT if active else MUTED)
    val='%d / %d'%(ax,ay)
    ui.text(cx-ui.text_w(val,F_TINY)/2,cy+r+16,val,F_TINY,TEXT2)

def scrim(ui,alpha=0.78):
    ui.box(0,0,640,480,(2,4,8),alpha)

def dialog(ui,kind,lang,title,lines,picked_label=None,options=None,selected=0):
    """Centered modal used for restore / exit / error confirmations."""
    scrim(ui)
    restore=kind=='restore'; danger=kind in ('exit','error')
    border=STROKE if restore else DANGER
    mx,my,mw,mh=76,70,488,340
    ui.round_rect(mx,my,mw,mh,R_DIALOG,SURFACE,stroke=border,stroke_w=2 if danger else 1)
    badge=WARN if restore else DANGER
    ui.round_rect(mx+24,my+22,40,40,12,SURFACE3 if restore else DANGER_BG)
    icon(ui,'restore' if restore else 'exit',mx+32,my+30,24)
    ui.text(mx+78,my+42,title,F_TITLE,TEXT,True)
    ui.text(mx+78,my+62,('文件备份 · 非即时存档' if lang=='zh' else 'FILE BACKUP · NOT A SAVE STATE') if restore else
            ('危险操作 · 需要确认' if lang=='zh' else 'DESTRUCTIVE ACTION · CONFIRM'),F_TINY,badge,True)
    y=my+88
    for line in lines:
        for sub in wrap(ui,line,F_SMALL,mw-48):
            ui.text(mx+24,y,sub,F_SMALL,TEXT2); y+=21
    if picked_label:
        ui.round_rect(mx+24,y+4,mw-48,44,10,SURFACE2,stroke=STROKE,stroke_w=1)
        ui.text(mx+38,y+31,picked_label,F_SMALL,TEXT2); y+=56
    oy=max(y+14,my+192 if restore else my+180)
    for i,label in enumerate(options or []):
        yy=oy+i*54; sel=i==selected; d=restore and i==1 or danger and i==1
        focus_panel(ui,mx+24,yy,mw-48,44,sel,d,11)
        ui.text(mx+42,yy+27,label,F_SMALL,DANGER if sel and d else TEXT if sel else TEXT2,sel)
        if sel: ui.text(mx+mw-48,yy+27,'A',F_SMALL,DANGER if d else ACCENT,True)
    ui.text(mx+24,my+mh-22,('A 确认    B 取消' if lang=='zh' else 'A  Confirm    B  Cancel'),F_TINY,MUTED)
