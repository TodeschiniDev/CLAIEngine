"""The editor with its panels, as the window shows it (photo has only the game). python tools/window_photo.py <pid> <out.png>
The pid: game_test.py status. Windows only; the window may be behind others. Coordinates of "edit point" are parts of the picture inside."""
import ctypes as c, sys
from ctypes import wintypes as w
from PIL import Image
u,g=c.windll.user32,c.windll.gdi32
u.SetProcessDpiAwarenessContext(c.c_void_p(-4))
for f in (u.GetWindowDC,g.CreateCompatibleDC,g.CreateCompatibleBitmap,g.SelectObject): f.restype=c.c_void_p
g.CreateCompatibleDC.argtypes=[c.c_void_p]; g.CreateCompatibleBitmap.argtypes=[c.c_void_p,c.c_int,c.c_int]; g.SelectObject.argtypes=[c.c_void_p]*2
u.PrintWindow.argtypes=[c.c_void_p,c.c_void_p,c.c_uint]; g.GetDIBits.argtypes=[c.c_void_p,c.c_void_p,c.c_uint,c.c_uint,c.c_void_p,c.c_void_p,c.c_uint]
pid=int(sys.argv[1]); best=[0,None]
@c.WINFUNCTYPE(c.c_bool,c.c_void_p,c.c_void_p)
def e(h,_):
    p=w.DWORD(); u.GetWindowThreadProcessId(c.c_void_p(h),c.byref(p))
    r=w.RECT(); u.GetWindowRect(c.c_void_p(h),c.byref(r)); a=(r.right-r.left)*(r.bottom-r.top)
    if p.value==pid and u.IsWindowVisible(c.c_void_p(h)) and a>best[0]: best[:]=[a,(h,r.right-r.left,r.bottom-r.top)]
    return True
u.EnumWindows(e,None); h,W,H=best[1]
dc=u.GetWindowDC(c.c_void_p(h)); m=g.CreateCompatibleDC(dc); b=g.CreateCompatibleBitmap(dc,W,H); g.SelectObject(m,b)
u.PrintWindow(h,m,2)
class B(c.Structure): _fields_=[('s',w.DWORD),('w',c.c_long),('h',c.c_long),('p',w.WORD),('b',w.WORD),('c',w.DWORD),('i',w.DWORD),('x',c.c_long),('y',c.c_long),('u',w.DWORD),('v',w.DWORD)]
bi=B(40,W,-H,1,32,0,0,0,0,0,0); buf=c.create_string_buffer(W*H*4); g.GetDIBits(m,b,0,H,buf,c.byref(bi),0)
im=Image.frombuffer('RGBA',(W,H),buf,'raw','BGRA',0,1).convert('RGB'); im.thumbnail((1300,1300)); im.save(sys.argv[2]); print(W,H)
