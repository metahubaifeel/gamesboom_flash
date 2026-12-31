"""SDL2 window + Cairo canvas for the Gamesboom Flash launcher UI.

SDL owns the window and input; Cairo draws the 640x480 logical layout scaled
to the display (640x480 or 1024x768).  No global input configuration, uinput
or event injection.
"""
import ctypes as C
import time

P=C.c_void_p; I=C.c_int; D=C.c_double; S=C.c_char_p; U=C.c_uint32

class TextExt(C.Structure):
    _fields_=[('x_bearing',D),('y_bearing',D),('width',D),('height',D),('x_advance',D),('y_advance',D)]

def fn(lib, name, result, *args):
    f=getattr(lib,name); f.argtypes=args; f.restype=result; return f


class _Layer:
    """Context manager: draw into an offscreen group, then composite transform+opacity."""
    def __init__(self,ui,alpha,dx,dy,scale,cx,cy):
        self.ui=ui; self.alpha=alpha; self.dx=dx; self.dy=dy; self.scale=scale; self.cx=cx; self.cy=cy
        self.fast=alpha>=0.999 and abs(dx)<0.01 and abs(dy)<0.01 and abs(scale-1.0)<0.001
    def __enter__(self):
        if not self.fast: self.ui.push_group(self.ui.cr)
        return self
    def __exit__(self,exc_type,exc,tb):
        if self.fast: return False
        ui=self.ui; ui.pop_group_to_source(ui.cr)
        ui.save(ui.cr)
        if abs(self.scale-1.0)>=0.001:
            ui.translate(ui.cr,self.cx+self.dx,self.cy+self.dy); ui.scale(ui.cr,self.scale,self.scale); ui.translate(ui.cr,-self.cx,-self.cy)
        elif self.dx or self.dy:
            ui.translate(ui.cr,self.dx,self.dy)
        ui.paint_with_alpha(ui.cr,max(0.0,min(1.0,self.alpha)))
        ui.restore(ui.cr)
        return False


class Screen:
    def __init__(self, full, width=640, height=480):
        self.full=full; self.width=width; self.height=height
        self.sx=width/640.0; self.sy=height/480.0
        self.win=self.pad=self.surface=self.cr=self.image=None
        self.s=C.CDLL('libSDL2-2.0.so.0'); self.c=C.CDLL('libcairo.so.2')
        defs={
            'Init':(I,U),'InitSubSystem':(I,U),'QuitSubSystem':(None,U),'Quit':(None,), 'GetError':(S,),
            'CreateWindow':(P,S,I,I,I,I,U),'DestroyWindow':(None,P),'GetWindowSurface':(P,P),
            'UpdateWindowSurface':(I,P),'CreateRGBSurfaceFrom':(P,P,I,I,I,I,U,U,U,U),'FreeSurface':(None,P),
            'UpperBlitScaled':(I,P,P,P,P),'PollEvent':(I,P),'GetKeyboardState':(C.POINTER(C.c_uint8),P),
            'NumJoysticks':(I,), 'IsGameController':(I,I),'GameControllerOpen':(P,I),'GameControllerClose':(None,P),
            'GameControllerGetAttached':(I,P),'GameControllerGetButton':(C.c_uint8,P,I),
            'GameControllerGetAxis':(C.c_int16,P,I),'SetHint':(I,S,S)}
        for name,signature in defs.items(): setattr(self,name,fn(self.s,'SDL_'+name,*signature))
        cdefs={
            'image_surface_create_for_data':(P,P,I,I,I,I),'surface_destroy':(None,P),
            'surface_write_to_png':(I,P,S),'image_surface_create_from_png':(P,S),
            'create':(P,P),'destroy':(None,P),'set_source_rgb':(None,P,D,D,D),
            'set_source_rgba':(None,P,D,D,D,D),'rectangle':(None,P,D,D,D,D),'fill':(None,P),
            'fill_preserve':(None,P),'stroke':(None,P),'set_line_width':(None,P,D),
            'move_to':(None,P,D,D),'line_to':(None,P,D,D),'new_path':(None,P),'close_path':(None,P),
            'arc':(None,P,D,D,D,D,D),'scale':(None,P,D,D),'save':(None,P),'restore':(None,P),
            'clip':(None,P),'paint':(None,P),'paint_with_alpha':(None,P,D),'translate':(None,P,D,D),'set_source_surface':(None,P,P,D,D),'image_surface_get_width':(I,P),'image_surface_get_height':(I,P),
            'show_text':(None,P,S),'select_font_face':(None,P,S,I,I),'set_font_size':(None,P,D),
            'text_extents':(None,P,S,C.POINTER(TextExt)),'surface_flush':(None,P),
            'push_group':(None,P),'pop_group':(P,P),'pop_group_to_source':(None,P),
            'paint':(None,P),'paint_with_alpha':(None,P,D),
            'image_surface_create':(P,I,I,I),'set_operator':(None,P,I)}
        for name,signature in cdefs.items(): setattr(self,name,fn(self.c,'cairo_'+name,*signature))
        self.SetHint(b'SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS',b'1')
        if self.Init(0x2000)!=0: raise RuntimeError(self.error())
        self.buf=C.create_string_buffer(width*height*4); self.ev=(C.c_uint64*8)(); self.buttons=set(); self.axes=[0]*6
        self.image=self.image_surface_create_for_data(self.buf,1,width,height,width*4)
        self.cr=self.create(self.image); self.scale(self.cr,self.sx,self.sy)
        self.surface=self.CreateRGBSurfaceFrom(self.buf,width,height,32,width*4,0xff0000,0xff00,0xff,0)
        self.prev=set(); self.open()

    def error(self): return (self.GetError() or b'SDL2 error').decode(errors='replace')

    def open(self):
        if self.InitSubSystem(0x20)!=0: raise RuntimeError(self.error())
        self.win=self.CreateWindow(b'Gamesboom Flash',0x2fff0000,0x2fff0000,self.width,self.height,0x1001 if self.full else 4)
        if not self.win or not self.surface: raise RuntimeError(self.error())
        self.prev=set(); self.prev=set(self.poll())

    def hide(self):
        if self.win: self.DestroyWindow(self.win); self.win=None; self.QuitSubSystem(0x20)

    def close(self):
        self.hide()
        if self.pad: self.GameControllerClose(self.pad)
        self.FreeSurface(self.surface); self.destroy(self.cr); self.surface_destroy(self.image); self.Quit()

    def poll(self, reconnect=True):
        closed=False
        while self.PollEvent(self.ev):
            if (self.ev[0]&0xffffffff)==0x100: closed=True
        if self.pad and not self.GameControllerGetAttached(self.pad): self.GameControllerClose(self.pad); self.pad=None
        if not self.pad and reconnect:
            for i in range(self.NumJoysticks()):
                if self.IsGameController(i): self.pad=self.GameControllerOpen(i)
                if self.pad: break
        self.buttons={i for i in range(15) if self.pad and self.GameControllerGetButton(self.pad,i)}
        self.axes=[self.GameControllerGetAxis(self.pad,i) if self.pad else 0 for i in range(6)]
        keys=self.GetKeyboardState(None); result=set()
        for i,action in [(40,'ok'),(41,'back'),(82,'up'),(81,'down'),(80,'left'),(79,'right')]:
            if keys[i]: result.add(action)
        for i,action in [(0,'ok'),(1,'back'),(11,'up'),(12,'down'),(13,'left'),(14,'right')]:
            if i in self.buttons: result.add(action)
        for axis,neg,pos in [(0,'left','right'),(1,'up','down')]:
            if self.axes[axis]<-18000: result.add(neg)
            if self.axes[axis]>18000: result.add(pos)
        if closed: result.add('close')
        return result

    def edges(self):
        now=self.poll(); out=now-self.prev; self.prev=now; return out

    def stop_monitor(self, require_pad):
        since=[None]
        def check():
            self.poll(False)
            if not self.pad: return require_pad
            if not {4,6}<=self.buttons: since[0]=None; return False
            now=time.monotonic()
            if since[0] is None: since[0]=now
            return now-since[0]>=.7
        return check

    # --- drawing primitives (logical 640x480 coordinates) ---
    def rgb(self, color, alpha=1.0):
        if isinstance(color,str):
            r=int(color[0:2],16); g=int(color[2:4],16); b=int(color[4:6],16)
        else: r,g,b=color[:3]
        self.set_source_rgba(self.cr,r/255.0,g/255.0,b/255.0,alpha)

    def font(self, value, size=21, bold=False):
        self.select_font_face(self.cr,b'Noto Sans CJK SC' if any(ord(c)>127 for c in str(value)) else b'sans',0,1 if bold else 0)
        self.set_font_size(self.cr,size)

    def text_w(self, value, size=21, bold=False):
        self.font(value,size,bold); ext=TextExt(); self.text_extents(self.cr,str(value).encode('utf8'),C.byref(ext)); return ext.x_advance

    def box(self,x,y,w,h,rgb,alpha=1.0):
        self.rgb(rgb,alpha); self.rectangle(self.cr,x,y,w,h); self.fill(self.cr)

    def round_rect(self,x,y,w,h,r,rgb,alpha=1.0,stroke=None,stroke_w=1):
        r=max(0,min(r,w/2,h/2)); self.new_path(self.cr)
        self.arc(self.cr,x+r,y+r,r,3.141592653589793,4.71238898038469)
        self.arc(self.cr,x+w-r,y+r,r,4.71238898038469,6.283185307179586)
        self.arc(self.cr,x+w-r,y+h-r,r,0,1.5707963267948966)
        self.arc(self.cr,x+r,y+h-r,r,1.5707963267948966,3.141592653589793)
        self.close_path(self.cr)
        if stroke is not None:
            self.rgb(stroke); self.set_line_width(self.cr,stroke_w); self.fill_preserve(self.cr); self.stroke(self.cr)
            if rgb is not None:
                # redraw fill inside border so stroke stays crisp
                self.new_path(self.cr)
                self.arc(self.cr,x+r+1,y+r+1,max(0,r-1),3.141592653589793,4.71238898038469)
                self.arc(self.cr,x+w-r-1,y+r+1,max(0,r-1),4.71238898038469,6.283185307179586)
                self.arc(self.cr,x+w-r-1,y+h-r-1,max(0,r-1),0,1.5707963267948966)
                self.arc(self.cr,x+r+1,y+h-r-1,max(0,r-1),1.5707963267948966,3.141592653589793)
                self.close_path(self.cr); self.rgb(rgb,alpha); self.fill(self.cr)
        else:
            self.rgb(rgb,alpha); self.fill(self.cr)

    def fill_round(self,x,y,w,h,r,rgb,alpha=1.0):
        self.round_rect(x,y,w,h,r,rgb,alpha)

    def line(self,x1,y1,x2,y2,rgb,width=1,alpha=1.0):
        self.rgb(rgb,alpha); self.set_line_width(self.cr,width); self.new_path(self.cr); self.move_to(self.cr,x1,y1); self.line_to(self.cr,x2,y2); self.stroke(self.cr)

    def circle(self,cx,cy,r,rgb,alpha=1.0,stroke=None,stroke_w=1):
        self.new_path(self.cr); self.arc(self.cr,cx,cy,r,0,6.283185307179586)
        if stroke is not None:
            self.rgb(stroke); self.set_line_width(self.cr,stroke_w); self.fill_preserve(self.cr); self.stroke(self.cr)
            if rgb is not None: self.new_path(self.cr); self.arc(self.cr,cx,cy,max(0,r-stroke_w),0,6.283185307179586); self.rgb(rgb,alpha); self.fill(self.cr)
        else:
            self.rgb(rgb,alpha); self.fill(self.cr)

    def clip_round(self,x,y,w,h,r):
        r=max(0,min(r,w/2,h/2)); self.new_path(self.cr)
        self.arc(self.cr,x+r,y+r,r,3.141592653589793,4.71238898038469)
        self.arc(self.cr,x+w-r,y+r,r,4.71238898038469,6.283185307179586)
        self.arc(self.cr,x+w-r,y+h-r,r,0,1.5707963267948966)
        self.arc(self.cr,x+r,y+h-r,r,1.5707963267948966,3.141592653589793)
        self.close_path(self.cr); self.clip(self.cr)

    def unclip(self): self.restore(self.cr)
    def save(self): self.save(self.cr)
    def restore(self): self.restore(self.cr)

    # --- compositing helpers for transform/opacity-only motion ---
    def snapshot(self):
        """Return an independent copy of the current frame (Cairo image surface)."""
        self.surface_flush(self.image)
        surf=self.image_surface_create(0,self.width,self.height)
        cr=self.create(surf)
        self.set_source_surface(cr,self.image,0,0)
        self.paint(cr)
        self.destroy(cr)
        return surf

    def free_surface(self,surf):
        if surf: self.surface_destroy(surf)

    def draw_surface(self,surf,alpha=1.0,dx=0.0,dy=0.0,scale=1.0,cx=320.0,cy=240.0):
        if not surf or alpha<=0: return
        self.save(self.cr)
        if scale!=1.0:
            self.translate(self.cr,cx+dx,cy+dy); self.scale(self.cr,scale,scale); self.translate(self.cr,-cx,-cy)
        elif dx or dy:
            self.translate(self.cr,dx,dy)
        self.set_source_surface(self.cr,surf,0,0)
        self.paint_with_alpha(self.cr,max(0.0,min(1.0,alpha)))
        self.restore(self.cr)

    def layer(self, alpha=1.0, dx=0.0, dy=0.0, scale=1.0, cx=320.0, cy=240.0):
        return _Layer(self,alpha,dx,dy,scale,cx,cy)

    def image_png(self,path,x,y,w,h,alpha=1.0):
        surf=self.image_surface_create_from_png(str(path).encode())
        if not surf: return False
        self._imgs=getattr(self,'_imgs',[]); self._imgs.append(surf)
        sw=self.image_surface_get_width(surf); sh=self.image_surface_get_height(surf)
        if sw<1 or sh<1: return False
        self.save(self.cr)
        self.new_path(self.cr); self.rectangle(self.cr,x,y,w,h); self.clip(self.cr)
        self.translate(self.cr,x,y); self.scale(self.cr,w/sw,h/sh)
        self.set_source_surface(self.cr,surf,0,0)
        self.paint_with_alpha(self.cr,alpha)
        self.restore(self.cr); return True

    def text(self,x,y,value,size=21,color='ebeff6',bold=False,alpha=1.0,align='left',max_width=None):
        value=str(value)
        if max_width is not None:
            while value and self.text_w(value,size,bold)>max_width:
                value=value[:-2]+'…' if len(value)>2 else '…'
        if align!='left':
            w=self.text_w(value,size,bold)
            x = x-w if align=='right' else x-w/2
        self.select_font_face(self.cr,b'Noto Sans CJK SC' if any(ord(c)>127 for c in value) else b'sans',0,1 if bold else 0)
        self.set_font_size(self.cr,size); self.rgb(color,alpha)
        self.move_to(self.cr,x,y); self.show_text(self.cr,value.encode('utf8',errors='replace'))

    def text_clip(self,x,y,value,size,color,bold=False,max_width=200,align='left'):
        return self.text(x,y,value,size,color,bold,1.0,align,max_width)

    def flip(self):
        self.surface_flush(self.image); dest=self.GetWindowSurface(self.win)
        if not dest or self.UpperBlitScaled(self.surface,None,dest,None)!=0 or self.UpdateWindowSurface(self.win)!=0:
            raise RuntimeError(self.error())

    def save_png(self,path):
        self.surface_flush(self.image)
        rc=self.surface_write_to_png(self.image,str(path).encode('utf8'))
        if rc!=0: raise RuntimeError('cairo write png failed: %d'%rc)
