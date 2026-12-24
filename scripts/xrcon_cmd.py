#!/usr/bin/env python3
"""Send console commands to a running Xash3D/PrimeXT instance over XRCON.

The engine must be started with XRCON enabled, for example:

    ./primext_run -game primext -log -dev 1 -windowed \
        +xrcon_enable 1 +xrcon_address 127.0.0.1:27000 +map env_cubemap

Usage:
    python3 scripts/xrcon_cmd.py "setpos -16 16 -100" "setang 0 270 0"
    python3 scripts/xrcon_cmd.py --read 1.5 "exit"
    python3 scripts/xrcon_cmd.py --host 127.0.0.1 --port 27000 "cmd"

Prints console output (PRNT frames) received while connected.
Stdlib only (socket, struct, sys, time).
"""

import argparse
import socket
import struct
import sys
import time

XRCON_VERSION = 0x000000D4
HEADER_SIZE = 12
PRNT_HEADER_SIZE = 28  # channel_id(4) + padding(20) + RGBA(4)
MAX_FRAME = 4096


def build_cmnd(command: str) -> bytes:
    payload = command.encode("utf-8", "replace") + b"\x00"
    length = HEADER_SIZE + len(payload)
    header = b"CMND" + struct.pack(">IHH", XRCON_VERSION, length, 0)
    return header + payload


def parse_frames(buffer: bytearray, out):
    """Extract complete XRCON frames; returns number of bytes consumed."""
    consumed = 0
    while len(buffer) - consumed >= HEADER_SIZE:
        start = consumed
        frame_type = bytes(buffer[start:start + 4])
        # header layout: type(4) version(4) length(2) handle(2)
        version, length, _handle = struct.unpack(">IHH", buffer[start + 4:start + 12])
        if length < HEADER_SIZE or length > MAX_FRAME:
            del buffer[:start + HEADER_SIZE]
            consumed = 0
            continue
        if len(buffer) - start < length:
            break
        body = bytes(buffer[start + HEADER_SIZE:start + length])
        consumed = start + length
        if frame_type == b"PRNT":
            text = body[PRNT_HEADER_SIZE:]
            out.append(text.decode("utf-8", "replace").rstrip("\x00"))
        elif frame_type in (b"CHAN", b"AINF", b"ADON"):
            pass
        else:
            out.append("[xrcon] frame %r v=0x%08x len=%d" % (frame_type, version, length))
    if consumed:
        del buffer[:consumed]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("commands", nargs="*", help="console commands to execute in order")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=27000)
    parser.add_argument("--timeout", type=float, default=3.0, help="connect timeout in seconds")
    parser.add_argument("--read", type=float, default=0.4, help="seconds to wait for output after each command")
    parser.add_argument("--quiet", action="store_true", help="do not print console output")
    parser.add_argument("--source", default="", help="extra console command prefix (e.g. 'rcon_password x; rcon')")
    args = parser.parse_args()

    if not args.commands:
        print(__doc__)
        return 2

    try:
        sock = socket.create_connection((args.host, args.port), timeout=args.timeout)
    except OSError as exc:
        print("xrcon: cannot connect to %s:%d: %s" % (args.host, args.port, exc), file=sys.stderr)
        return 1

    sock.setblocking(False)
    buffer = bytearray()
    output = []
    try:
        for command in args.commands:
            full = command if not args.source else "%s; %s" % (args.source, command)
            sock.sendall(build_cmnd(full))
            deadline = time.time() + max(args.read, 0.05)
            while time.time() < deadline:
                try:
                    data = sock.recv(8192)
                except BlockingIOError:
                    time.sleep(0.02)
                    continue
                if not data:
                    break
                buffer.extend(data)
                parse_frames(buffer, output)
            # short flush for commands which exit the engine and close the socket
            if "exit" in command or "quit" in command:
                time.sleep(0.1)
    finally:
        sock.close()

    if not args.quiet:
        for chunk in output:
            sys.stdout.write(chunk)
        sys.stdout.flush()
    return 0


if __name__ == "__main__":
    sys.exit(main())
