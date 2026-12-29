#!/usr/bin/env python3
"""A pretend MeshCore node for the Rockbox simulator, no radio needed.

Listens on localhost only. Lines typed on stdin arrive as channel messages.
Usage: fake_node.py [port] [starting clock, seconds since 1970]
"""
import select, socket, struct, sys, time

PORT = int(sys.argv[1]) if len(sys.argv) > 1 else 45115
NAME = b"Pocket"
CONTACTS = [(b"\xa1" * 32, 1, b"Alice"), (b"\xb2" * 32, 1, b"Bob"),
            (b"\xc3" * 32, 2, b"Hilltop Repeater")]
CHANNELS = [b"Public", b"#ipod"]
clock_offset = int(sys.argv[2]) - int(time.time()) if len(sys.argv) > 2 else 0
queue = []


def now():
    return int(time.time()) + clock_offset


def channel_msg(idx, text, hops=2):
    return struct.pack("<BbBBBBBI", 17, 26, 0, 0, idx, hops, 0, now()) + text[:165]


def direct_msg(key, text, hops=1):
    return struct.pack("<BbBB6sBBI", 16, -13, 0, 0, key[:6], hops, 0, now()) + text[:160]


queue += [channel_msg(0, b"Bob: New repeater is up, anyone hear it?"),
          channel_msg(1, b"Zed: 5.5G on flash, checking in", 4),
          direct_msg(CONTACTS[0][0], b"Heading up the ridge, back by 6")]


def serve(conn):
    global clock_offset
    buf = b""
    later = []  # (when, frame)
    stdin = [sys.stdin]

    def send(frame):
        assert len(frame) <= 176
        conn.sendall(b">" + struct.pack("<H", len(frame)) + frame)

    while True:
        ready, _, _ = select.select([conn] + stdin, [], [], 0.1)
        for item in [x for x in later if x[0] <= time.time()]:
            later.remove(item)
            send(item[1])
        if sys.stdin in ready:
            line = sys.stdin.readline()
            if not line:
                stdin = []
            elif line.strip():
                queue.append(channel_msg(0, line.strip().encode()))
                send(b"\x83")
        if conn not in ready:
            continue
        data = conn.recv(4096)
        if not data:
            return
        buf += data
        while len(buf) >= 3:
            assert buf[0:1] == b"<", buf
            n = struct.unpack("<H", buf[1:3])[0]
            if len(buf) < 3 + n:
                break
            f, buf = buf[3:3 + n], buf[3 + n:]
            c = f[0]
            if c != 10:
                print("iPod ->", c, f[1:], flush=True)
            if c == 22:
                send(bytes([13, 14, 50, 8]).ljust(82, b"\0"))
            elif c == 1:
                send((bytes([5, 1, 22, 22]) + b"\x99" * 32).ljust(58, b"\0") + NAME)
            elif c == 5:
                send(struct.pack("<BI", 9, now()))
            elif c == 6:
                clock_offset += struct.unpack("<I", f[1:5])[0] - now()
                send(b"\0")
            elif c == 31:
                name = CHANNELS[f[1]] if f[1] < len(CHANNELS) else b""
                send(bytes([18, f[1]]) + name.ljust(32, b"\0") + bytes(16))
            elif c == 4:
                send(struct.pack("<BI", 2, len(CONTACTS)))
                for key, kind, name in CONTACTS:
                    send((b"\x03" + key + bytes([kind])).ljust(100, b"\0")
                         + name.ljust(32, b"\0") + bytes(16))
                send(struct.pack("<BI", 4, 0))
            elif c == 10:
                send(queue.pop(0) if queue else b"\x0a")
            elif c == 3:
                send(b"\0")
            elif c == 2:
                ack = int(time.time() * 1000) & 0xffffffff
                send(struct.pack("<BBII", 6, 1, ack, 5000))
                later.append((time.time() + 2, struct.pack("<BII", 0x82, ack, 1900)))
            elif c == 7:
                send(b"\0")
            else:
                send(b"\x01\x01")


srv = socket.socket()
srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
srv.bind(("127.0.0.1", PORT))
srv.listen(1)
print("Fake node waiting on port", PORT, flush=True)
while True:
    conn, _ = srv.accept()
    print("iPod connected", flush=True)
    try:
        serve(conn)
    except (ConnectionError, BrokenPipeError):
        pass
    print("iPod disconnected", flush=True)
