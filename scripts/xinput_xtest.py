#!/usr/bin/env python3
"""Drive an X11 session with XTest from a shell without $DISPLAY (no xdotool needed).

Used to click through and verify GUI applications on this machine when the agent
shell has no graphical environment attached. Complements `import`/`xwd` (screen
capture) and vision analysis (reading the UI back).

Layout handling: a character is typed with Shift only when the keycode's
unshifted keysym differs (checked via XkbKeycodeToKeysym), so "/" and "_" work on
a German layout instead of producing "7" and "-".

Examples
    # click the Tools menu of a window at +2433+151 (30,130 inside the window)
    xinput_xtest.py click 2463 281

    # type an absolute path into the focused widget
    xinput_xtest.py type "/home/user/maps/c1a0.bsp"

    # modifier combos and navigation keys
    xinput_xtest.py key ctrl+a Return Down Right

    # scroll wheel (buttons 4/5)
    xinput_xtest.py scroll down 3

Environment
    DISPLAY is used when set; otherwise the session display is guessed from
    /tmp/.X11-unix/X<N>. XAUTHORITY must point at the session cookie
    (usually /run/user/<uid>/gdm/Xauthority on this host), e.g.
        export DISPLAY=:0 XAUTHORITY=/run/user/1000/gdm/Xauthority
"""
import argparse
import ctypes
import glob
import os
import sys
import time

x11 = ctypes.cdll.LoadLibrary("libX11.so.6")
xtst = ctypes.cdll.LoadLibrary("libXtst.so.6")

x11.XOpenDisplay.restype = ctypes.c_void_p
x11.XOpenDisplay.argtypes = [ctypes.c_char_p]
x11.XStringToKeysym.restype = ctypes.c_ulong
x11.XStringToKeysym.argtypes = [ctypes.c_char_p]
x11.XKeysymToKeycode.restype = ctypes.c_ubyte
x11.XKeysymToKeycode.argtypes = [ctypes.c_void_p, ctypes.c_ulong]
x11.XkbKeycodeToKeysym.restype = ctypes.c_ulong
x11.XkbKeycodeToKeysym.argtypes = [ctypes.c_void_p, ctypes.c_uint, ctypes.c_int, ctypes.c_int]
x11.XFlush.argtypes = [ctypes.c_void_p]
x11.XCloseDisplay.argtypes = [ctypes.c_void_p]
xtst.XTestFakeKeyEvent.argtypes = [ctypes.c_void_p, ctypes.c_uint, ctypes.c_int, ctypes.c_ulong]
xtst.XTestFakeButtonEvent.argtypes = [ctypes.c_void_p, ctypes.c_uint, ctypes.c_int, ctypes.c_ulong]
xtst.XTestFakeMotionEvent.argtypes = [
    ctypes.c_void_p, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_ulong]

SPECIAL_KEYSYMS = {
    "/": "slash",
    "_": "underscore",
    ".": "period",
    "-": "minus",
    ":": "colon",
    " ": "space",
    "\\": "backslash",
}

MODIFIERS = {
    "ctrl": "Control_L",
    "shift": "Shift_L",
    "alt": "Alt_L",
    "super": "Super_L",
}

SCROLL_BUTTONS = {"up": 4, "down": 5}


def guess_display() -> str:
    if os.environ.get("DISPLAY"):
        return os.environ["DISPLAY"]

    sockets = sorted(glob.glob("/tmp/.X11-unix/X*"))

    if not sockets:
        raise SystemExit("no DISPLAY set and no X11 socket found")

    return ":" + os.path.basename(sockets[0])[1:]


def open_display(name: str) -> int:
    display = x11.XOpenDisplay(name.encode())

    if not display:
        raise SystemExit(f"cannot open display {name} (check XAUTHORITY)")

    return display


def keycode_of(display: int, keysym: int) -> int:
    keycode = x11.XKeysymToKeycode(display, keysym)

    if not keycode:
        raise SystemExit(f"no keycode for keysym 0x{keysym:x}")

    return keycode


def tap(display: int, keycode: int, shift: bool = False) -> None:
    shift_code = keycode_of(display, x11.XStringToKeysym(b"Shift_L")) if shift else 0

    if shift:
        xtst.XTestFakeKeyEvent(display, shift_code, True, 0)

    xtst.XTestFakeKeyEvent(display, keycode, True, 0)
    xtst.XTestFakeKeyEvent(display, keycode, False, 0)

    if shift:
        xtst.XTestFakeKeyEvent(display, shift_code, False, 0)

    x11.XFlush(display)
    time.sleep(0.012)


def click(display: int, x: int, y: int, button: int = 1) -> None:
    xtst.XTestFakeMotionEvent(display, -1, x, y, 0)
    x11.XFlush(display)
    time.sleep(0.15)
    xtst.XTestFakeButtonEvent(display, button, True, 0)
    x11.XFlush(display)
    time.sleep(0.05)
    xtst.XTestFakeButtonEvent(display, button, False, 0)
    x11.XFlush(display)
    time.sleep(0.15)


def type_text(display: int, text: str) -> None:
    for char in text:
        keysym = x11.XStringToKeysym(SPECIAL_KEYSYMS.get(char, char).encode())
        keycode = keycode_of(display, keysym)
        unshifted = x11.XkbKeycodeToKeysym(display, keycode, 0, 0)
        tap(display, keycode, shift=unshifted != keysym)


def press_combo(display: int, combo: str) -> None:
    parts = combo.split("+")
    mod_codes = []

    for part in parts[:-1]:
        if part not in MODIFIERS:
            raise SystemExit(f"unknown modifier: {part}")

        mod_codes.append(keycode_of(display, x11.XStringToKeysym(MODIFIERS[part].encode())))

    for code in mod_codes:
        xtst.XTestFakeKeyEvent(display, code, True, 0)

    x11.XFlush(display)
    tap(display, keycode_of(display, x11.XStringToKeysym(parts[-1].encode())))

    for code in reversed(mod_codes):
        xtst.XTestFakeKeyEvent(display, code, False, 0)

    x11.XFlush(display)
    time.sleep(0.1)


def parse_arguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Drive an X11 session with XTest from a shell without $DISPLAY (no xdotool needed).")
    parser.add_argument("--display", default=None, help="X display, default: $DISPLAY or :N from the socket")

    subparsers = parser.add_subparsers(dest="action", required=True)

    click_parser = subparsers.add_parser("click", help="move the pointer and click")
    click_parser.add_argument("x", type=int)
    click_parser.add_argument("y", type=int)
    click_parser.add_argument("button", nargs="?", type=int, default=1)

    move_parser = subparsers.add_parser("move", help="move the pointer without clicking")
    move_parser.add_argument("x", type=int)
    move_parser.add_argument("y", type=int)

    type_parser = subparsers.add_parser("type", help="type text into the focused widget")
    type_parser.add_argument("text")

    mousehold_parser = subparsers.add_parser("mousehold",
                                             help="hold a mouse button for N milliseconds, optional drag")
    mousehold_parser.add_argument("x", type=int)
    mousehold_parser.add_argument("y", type=int)
    mousehold_parser.add_argument("milliseconds", nargs="?", type=int, default=500)
    mousehold_parser.add_argument("--dx", type=int, default=0, help="horizontal drag distance")
    mousehold_parser.add_argument("--dy", type=int, default=0, help="vertical drag distance")
    mousehold_parser.add_argument("--button", type=int, default=1)

    hold_parser = subparsers.add_parser("hold", help="press and hold a key for N milliseconds")
    hold_parser.add_argument("name")
    hold_parser.add_argument("milliseconds", nargs="?", type=int, default=1000)

    key_parser = subparsers.add_parser("key", help="press key combos, e.g. ctrl+a Return Down")
    key_parser.add_argument("combos", nargs="+")

    scroll_parser = subparsers.add_parser("scroll", help="scroll the wheel at the current position")
    scroll_parser.add_argument("direction", choices=sorted(SCROLL_BUTTONS))
    scroll_parser.add_argument("amount", nargs="?", type=int, default=3)

    return parser.parse_args()


def main() -> int:
    arguments = parse_arguments()
    display = open_display(arguments.display or guess_display())

    try:
        if arguments.action == "click":
            click(display, arguments.x, arguments.y, arguments.button)
        elif arguments.action == "move":
            xtst.XTestFakeMotionEvent(display, -1, arguments.x, arguments.y, 0)
            x11.XFlush(display)
        elif arguments.action == "type":
            type_text(display, arguments.text)
        elif arguments.action == "mousehold":
            xtst.XTestFakeMotionEvent(display, -1, arguments.x, arguments.y, 0)
            x11.XFlush(display)
            xtst.XTestFakeButtonEvent(display, arguments.button, True, 0)
            x11.XFlush(display)
            time.sleep(0.15)
            if arguments.dx or arguments.dy:
                steps = 10
                for step in range(1, steps + 1):
                    xtst.XTestFakeMotionEvent(display, -1,
                                              arguments.x + arguments.dx * step // steps,
                                              arguments.y + arguments.dy * step // steps, 0)
                    x11.XFlush(display)
                    time.sleep(0.02)
            remaining = max(0, arguments.milliseconds) / 1000.0 - 0.15
            if remaining > 0:
                time.sleep(remaining)
            xtst.XTestFakeButtonEvent(display, arguments.button, False, 0)
            x11.XFlush(display)
        elif arguments.action == "hold":
            keysym = x11.XStringToKeysym(arguments.name.encode())
            if not keysym:
                raise SystemExit(f"unknown keysym: {arguments.name}")

            keycode = keycode_of(display, keysym)
            xtst.XTestFakeKeyEvent(display, keycode, True, 0)
            x11.XFlush(display)
            time.sleep(max(0, arguments.milliseconds) / 1000.0)
            xtst.XTestFakeKeyEvent(display, keycode, False, 0)
            x11.XFlush(display)
        elif arguments.action == "key":
            for combo in arguments.combos:
                press_combo(display, combo)
                time.sleep(0.12)
        elif arguments.action == "scroll":
            button = SCROLL_BUTTONS[arguments.direction]

            for _ in range(arguments.amount):
                xtst.XTestFakeButtonEvent(display, button, True, 0)
                xtst.XTestFakeButtonEvent(display, button, False, 0)
                x11.XFlush(display)
                time.sleep(0.05)
    finally:
        x11.XCloseDisplay(display)

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
