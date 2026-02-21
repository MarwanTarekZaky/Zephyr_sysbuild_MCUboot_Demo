
#!/usr/bin/env python3
import argparse, socket, struct, os
CAN_ISOTP = 6
AF_CAN = 29

def open_isotp(iface, rx_id, tx_id):
    s = socket.socket(socket.PF_CAN, socket.SOCK_DGRAM, CAN_ISOTP)
    import fcntl
    ifr = struct.pack('16sH14s', iface.encode('ascii'), 0, b'\x00'*14)
    SIOCGIFINDEX = 0x8933
    res = fcntl.ioctl(s.fileno(), SIOCGIFINDEX, ifr)
    ifidx = struct.unpack('16sH14s', res)[1]
    addr = struct.pack('=HiII', AF_CAN, ifidx, rx_id, tx_id)
    s.bind(addr)
    s.settimeout(2.0)
    return s

def txrx(s, req, expect=None):
    s.send(req)
    r = s.recv(4096)
    if expect is not None and (len(r)==0 or r[0]!=expect):
        raise RuntimeError(f"Unexpected resp: {r[:2].hex()}")
    return r

if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('--iface', required=True)
    ap.add_argument('--tx', type=lambda x:int(x,0), required=True)
    ap.add_argument('--rx', type=lambda x:int(x,0), required=True)
    ap.add_argument('--file', required=True)
    args = ap.parse_args()
    size = os.path.getsize(args.file)
    with open(args.file, 'rb') as f, open_isotp(args.iface, args.rx, args.tx) as s:
        print('session:', txrx(s, bytes([0x10, 0x02]), 0x50).hex())
        print('requestDownload:', txrx(s, bytes([0x34,0x00,(size>>24)&0xFF,(size>>16)&0xFF,(size>>8)&0xFF,size&0xFF]), 0x74).hex())
        blk=1
        while True:
            chunk = f.read(512)
            if not chunk: break
            r = txrx(s, bytes([0x36, blk & 0xFF]) + chunk, 0x76)
            blk += 1
        print('transferExit:', txrx(s, bytes([0x37,0x00]), 0x77).hex())
