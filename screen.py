"""Small Linux menu backend: SDL2 owns just the menu display, Cairo draws at 640x480.
Game launch releases video before the player starts. No uinput or event injection.
"""
import ctypes as C
import time

P=C.c_void_p; I=C.c_int; D=C.c_double; S=C.c_char_p; U=C.c_uint32

def fn(lib, name, result, *args):
    f=getattr(lib,name); f.argtypes=args; f.restype=result; return f


class Screen:
    def __init__(self, full):
        self.full=full; self.win=self.pad=self.surface=self.cr=self.image=None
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
        for name,signature in {'image_surface_create_for_data':(P,P,I,I,I,I),'surface_destroy':(None,P),
                'create':(P,P),'destroy':(None,P),'set_source_rgb':(None,P,D,D,D),'rectangle':(None,P,D,D,D,D),
                'fill':(None,P),'move_to':(None,P,D,D),'show_text':(None,P,S),'select_font_face':(None,P,S,I,I),
                'set_font_size':(None,P,D),'surface_flush':(None,P)}.items(): setattr(self,name,fn(self.c,'cairo_'+name,*signature))
        self.SetHint(b'SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS',b'1')
        if self.Init(0x2000)!=0: raise RuntimeError(self.error())
        self.buf=C.create_string_buffer(640*480*4); self.ev=(C.c_uint64*8)(); self.buttons=set(); self.axes=[0]*6
        self.image=self.image_surface_create_for_data(self.buf,1,640,480,640*4); self.cr=self.create(self.image)
        self.surface=self.CreateRGBSurfaceFrom(self.buf,640,480,32,640*4,0xff0000,0xff00,0xff,0)
        self.prev=set(); self.open()

    def error(self): return (self.GetError() or b'SDL2 error').decode(errors='replace')

    def open(self):
        if self.InitSubSystem(0x20)!=0: raise RuntimeError(self.error())
        self.win=self.CreateWindow(b'Gamesboom Flash',0x2fff0000,0x2fff0000,640,480,0x1001 if self.full else 4)
        if not self.win or not self.surface: raise RuntimeError(self.error())
        self.prev=set(self.poll())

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

    def color(self, rgb): self.set_source_rgb(self.cr,*[int(rgb[n:n+2],16)/255 for n in (0,2,4)])
    def box(self,x,y,w,h,rgb): self.color(rgb); self.rectangle(self.cr,x,y,w,h); self.fill(self.cr)
    def text(self,x,y,value,size=21,color='ebeff6'):
        self.color(color); self.select_font_face(self.cr,b'Noto Sans CJK SC' if any(ord(c)>127 for c in str(value)) else b'sans-serif',0,0); self.set_font_size(self.cr,size)
        self.move_to(self.cr,x,y); self.show_text(self.cr,str(value).encode('utf8',errors='replace'))
    def flip(self):
        self.surface_flush(self.image); dest=self.GetWindowSurface(self.win)
        if not dest or self.UpperBlitScaled(self.surface,None,dest,None)!=0 or self.UpdateWindowSurface(self.win)!=0:
            raise RuntimeError(self.error())
