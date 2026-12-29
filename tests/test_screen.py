import ctypes as C
import os
from pathlib import Path
import sys
import unittest
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from screen import Screen, fn, I, P

@unittest.skipUnless(os.environ.get('SDL_VIDEODRIVER')=='dummy','set SDL_VIDEODRIVER=dummy for software display test')
class Menu(unittest.TestCase):
    def test_virtual_controller_and_video_handoff(self):
        u=Screen(False);self.addCleanup(u.close)
        attach=fn(u.s,'SDL_JoystickAttachVirtual',I,I,I,I,I);idx=attach(1,6,16,1);self.assertGreaterEqual(idx,0)
        joystick=fn(u.s,'SDL_JoystickOpen',P,I)(idx); self.assertTrue(joystick)
        setbutton=fn(u.s,'SDL_JoystickSetVirtualButton',I,P,I,C.c_uint8);setaxis=fn(u.s,'SDL_JoystickSetVirtualAxis',I,P,I,C.c_int16)
        try:
            u.poll();self.assertTrue(u.pad);setaxis(joystick,0,20000);setbutton(joystick,0,1);self.assertIn('ok',u.poll());self.assertEqual(u.axes[0],20000)
            u.box(0,0,640,480,'101a2a');u.text(24,42,'Controller / 手柄');u.flip();u.hide();self.assertTrue(u.pad)
            setbutton(joystick,4,1);setbutton(joystick,6,1);u.poll();self.assertTrue({4,6}<=u.buttons)
            monitor=u.stop_monitor(True);self.assertFalse(monitor())
            import time;time.sleep(.73);self.assertTrue(monitor());u.open();u.flip()
        finally:
            fn(u.s,'SDL_JoystickClose',None,P)(joystick);fn(u.s,'SDL_JoystickDetachVirtual',I,I)(idx)
        self.assertTrue(u.stop_monitor(True)())
