#!/usr/bin/env python3
"""Speak the MCP-patched Hatari's control socket.

The emulator in ~/Downloads/Hatari carries a small patch that opens a unix socket and
takes one plain-text command per line, replying with one line.  The MCP server that
normally sits in front of it is a convenience, not the interface: this is the interface,
and driving it directly is what tools/hatari/mcp-run.sh does.

Two things about the protocol that are not obvious and cost an afternoon each:

  * ONE CLIENT AT A TIME.  Connecting per command gets "ERR another client is already
    connected" because the previous connection has not been reaped yet.  Hold one
    connection open for the whole session, which is what this does.

  * `debug <cmd>` replies "OK <n>" and THEN n more lines.  Read them, or the next
    command's reply is one of the debugger's leftovers and everything after it is
    off by one.

Commands (see mcp_server.c for the full set):
    ping | status | quit | pause | resume | wait <frames>
    mouse abs <x> <y> | mouse rel <dx> <dy> | mouse home
    button left|right down|up|click|dbl
    key <scancode> down|up|tap [frames]
    shot <path.png>          debug <hatari debugger command>
    res <preset> | reset warm|cold | option <hatari command line>

Coordinates are ST pixels, so half of what a 640x400 screenshot shows.
"""
import os, re, socket, sys

def connect(path, timeout=300):
    s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    s.settimeout(timeout)
    s.connect(path)
    return s

def run(sock_path, commands, out=None, echo=True):
    """Send each command in order; return [(command, reply, extra_lines)]."""
    s = connect(sock_path)
    f = s.makefile("rwb")
    result = []
    for c in commands:
        c = c.strip()
        if not c or c.startswith("#"):
            continue
        if out is not None:                      # let a script say `shot $OUT/name.png`
            c = c.replace("$OUT", out)
        f.write((c + "\n").encode()); f.flush()
        reply = f.readline().decode().strip()
        extra = []
        m = re.match(r"^OK (\d+)$", reply)
        if m and c.startswith("debug"):          # see the note above
            extra = [f.readline().decode().rstrip() for _ in range(int(m.group(1)))]
        if echo:
            print("> %-40s %s" % (c, reply))
            for l in extra:
                print("    " + l)
        result.append((c, reply, extra))
        if c == "quit":
            break
    s.close()
    return result

def main():
    if len(sys.argv) < 2:
        sys.exit("usage: mcp.py <socket> [command ...]   (no commands = read them from stdin)")
    sock = sys.argv[1]
    cmds = sys.argv[2:] or sys.stdin.read().splitlines()
    run(sock, cmds, out=os.environ.get("OUT"))

if __name__ == "__main__":
    main()
