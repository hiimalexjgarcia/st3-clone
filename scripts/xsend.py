#!/usr/bin/env python3
import sys, time
from ctypes import *
from ctypes.util import find_library

X11 = CDLL(find_library('X11') or 'libX11.so.6')
XTST = CDLL(find_library('Xtst') or 'libXtst.so.6')

X11.XOpenDisplay.restype = c_void_p
X11.XOpenDisplay.argtypes = [c_char_p]
X11.XFlush.argtypes = [c_void_p]
X11.XCloseDisplay.argtypes = [c_void_p]
X11.XStringToKeysym.argtypes = [c_char_p]
X11.XStringToKeysym.restype = c_ulong
X11.XKeysymToKeycode.argtypes = [c_void_p, c_ulong]
X11.XKeysymToKeycode.restype = c_uint
X11.XDefaultRootWindow.argtypes = [c_void_p]
X11.XDefaultRootWindow.restype = c_ulong
X11.XSetInputFocus.argtypes = [c_void_p, c_ulong, c_int, c_ulong]
X11.XRaiseWindow.argtypes = [c_void_p, c_ulong]
X11.XQueryTree.argtypes = [c_void_p, c_ulong, POINTER(c_ulong), POINTER(c_ulong), POINTER(POINTER(c_ulong)), POINTER(c_uint)]
X11.XFetchName.argtypes = [c_void_p, c_ulong, POINTER(c_char_p)]
X11.XFree.argtypes = [c_void_p]
XTST.XTestFakeKeyEvent.argtypes = [c_void_p, c_uint, c_int, c_ulong]
XTST.XTestFakeKeyEvent.restype = c_int

KEYS = {
    'F1':'F1','F2':'F2','F3':'F3','F4':'F4','F5':'F5','F6':'F6','F7':'F7','F8':'F8','F9':'F9','F10':'F10','F11':'F11','F12':'F12',
    'ESC':'Escape','ESCAPE':'Escape','ENTER':'Return','RETURN':'Return','SPACE':'space','TAB':'Tab',
    'UP':'Up','DOWN':'Down','LEFT':'Left','RIGHT':'Right','HOME':'Home','END':'End','PGUP':'Prior','PGDN':'Next',
    'BACKSPACE':'BackSpace','DELETE':'Delete','INSERT':'Insert','MINUS':'minus','PLUS':'plus','EQUAL':'equal','PERIOD':'period',
}
for c in 'abcdefghijklmnopqrstuvwxyz0123456789':
    KEYS[c.upper()] = c
    KEYS[c] = c
MODS = {'SHIFT':'Shift_L','CTRL':'Control_L','CONTROL':'Control_L','ALT':'Alt_L'}

def open_display(display):
    d = X11.XOpenDisplay(display.encode() if display else None)
    if not d:
        raise SystemExit(f'cannot open display {display!r}')
    return d

def keycode(d, name):
    n = name.upper()
    sym_name = KEYS.get(name, KEYS.get(n, MODS.get(n, name)))
    ks = X11.XStringToKeysym(sym_name.encode())
    if ks == 0:
        raise SystemExit(f'unknown keysym for {name!r} ({sym_name!r})')
    kc = X11.XKeysymToKeycode(d, ks)
    if kc == 0:
        raise SystemExit(f'no keycode for {name!r} ({sym_name!r})')
    return kc

def window_name(d, w):
    name_ptr = c_char_p()
    if X11.XFetchName(d, w, byref(name_ptr)) != 0 and name_ptr:
        try:
            return name_ptr.value.decode('utf-8', 'ignore')
        finally:
            X11.XFree(name_ptr)
    return ''

def find_window(d, root, needle):
    needle = needle.lower()
    root_ret, parent_ret = c_ulong(), c_ulong()
    children = POINTER(c_ulong)()
    nchildren = c_uint()
    if X11.XQueryTree(d, root, byref(root_ret), byref(parent_ret), byref(children), byref(nchildren)) == 0:
        return 0
    try:
        for i in range(nchildren.value):
            w = children[i]
            nm = window_name(d, w).lower()
            if needle in nm:
                return w
            sub = find_window(d, w, needle)
            if sub:
                return sub
    finally:
        if children:
            X11.XFree(children)
    return 0

def focus_target(d, target='dosbox'):
    root = X11.XDefaultRootWindow(d)
    w = find_window(d, root, target)
    if w:
        X11.XRaiseWindow(d, w)
        X11.XSetInputFocus(d, w, 1, 0)  # RevertToPointerRoot=1
        X11.XFlush(d)
        time.sleep(0.05)
        return w
    X11.XSetInputFocus(d, root, 2, 0)
    X11.XFlush(d)
    return root

def send_combo(display, key, mods=(), delay=0.04, target='dosbox'):
    d = open_display(display)
    try:
        focus_target(d, target)
        mod_codes = [keycode(d, m.upper()) for m in mods]
        kc = keycode(d, key)
        for c in mod_codes:
            XTST.XTestFakeKeyEvent(d, c, 1, 0)
            X11.XFlush(d); time.sleep(delay)
        XTST.XTestFakeKeyEvent(d, kc, 1, 0)
        X11.XFlush(d); time.sleep(delay)
        XTST.XTestFakeKeyEvent(d, kc, 0, 0)
        X11.XFlush(d); time.sleep(delay)
        for c in reversed(mod_codes):
            XTST.XTestFakeKeyEvent(d, c, 0, 0)
            X11.XFlush(d); time.sleep(delay)
        X11.XFlush(d)
    finally:
        X11.XCloseDisplay(d)

if __name__ == '__main__':
    if len(sys.argv) < 3:
        print('usage: xsend.py DISPLAY KEY [MOD...]', file=sys.stderr)
        sys.exit(2)
    disp = sys.argv[1]
    key = sys.argv[2]
    mods = tuple(m for m in sys.argv[3:] if m)
    send_combo(disp, key, mods)
