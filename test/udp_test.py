#!/usr/bin/env python3
"""Send test UDP packets to Avatar Hand ESP32.

Usage:
    python3 udp_test.py                     # discover via mDNS
    python3 udp_test.py 192.168.1.42        # direct IP
    python3 udp_test.py 192.168.1.42 wave   # run wave pattern
"""

import socket
import struct
import sys
import time

PORT = 8266
MAGIC = 0xAA

def build_packet(seq, thumb, index, middle, ring, pinky, wrist):
    """Build a 9-byte UDP packet: magic, seq, 6 channels, checksum."""
    header = bytes([MAGIC, seq & 0xFF, thumb, index, middle, ring, pinky, wrist])
    checksum = 0
    for b in header:
        checksum ^= b
    return header + bytes([checksum])

def resolve_mdns():
    """Try to find avatar-hand via mDNS."""
    try:
        from zeroconf import Zeroconf, ServiceBrowser
        import threading

        result = {"ip": None}
        found = threading.Event()

        class Listener:
            def add_service(self, zc, type_, name):
                info = zc.get_service_info(type_, name)
                if info and info.parsed_addresses():
                    result["ip"] = info.parsed_addresses()[0]
                    found.set()
            def remove_service(self, *args): pass
            def update_service(self, *args): pass

        zc = Zeroconf()
        ServiceBrowser(zc, "_avatar._udp.local.", Listener())
        print("Scanning mDNS for _avatar._udp.local ...", end="", flush=True)
        found.wait(timeout=5)
        zc.close()

        if result["ip"]:
            print(f" found: {result['ip']}")
            return result["ip"]
        else:
            print(" not found")
            return None
    except ImportError:
        print("zeroconf not installed — pass IP as argument or: pip3 install zeroconf")
        return None

def test_open_close(sock, addr):
    """Cycle all fingers open -> closed -> open."""
    print("\n--- Open/Close cycle ---")
    seq = 0
    for label, val in [("open", 0), ("closed", 255), ("open", 0)]:
        pkt = build_packet(seq, val, val, val, val, val, 128)
        sock.sendto(pkt, addr)
        seq += 1
        print(f"  {label}: all fingers = {val}, wrist = 128")
        time.sleep(2)

def test_individual(sock, addr):
    """Move each finger individually."""
    print("\n--- Individual finger test ---")
    names = ["thumb", "index", "middle", "ring", "pinky"]
    seq = 0
    for i, name in enumerate(names):
        vals = [0, 0, 0, 0, 0]
        vals[i] = 255
        pkt = build_packet(seq, *vals, 128)
        sock.sendto(pkt, addr)
        seq += 1
        print(f"  {name} closed")
        time.sleep(1.5)
        pkt = build_packet(seq, 0, 0, 0, 0, 0, 128)
        sock.sendto(pkt, addr)
        seq += 1
        time.sleep(0.5)

def test_wave(sock, addr):
    """Sinusoidal wave pattern across fingers at 30 Hz."""
    import math
    print("\n--- Wave pattern (10s, Ctrl+C to stop) ---")
    seq = 0
    start = time.time()
    try:
        while time.time() - start < 10:
            t = time.time() - start
            vals = []
            for i in range(5):
                phase = i * 0.4
                v = int((math.sin(t * 3 - phase) + 1) / 2 * 255)
                vals.append(v)
            pkt = build_packet(seq, *vals, 128)
            sock.sendto(pkt, addr)
            seq += 1
            time.sleep(1 / 30)
    except KeyboardInterrupt:
        pass
    pkt = build_packet(seq, 0, 0, 0, 0, 0, 128)
    sock.sendto(pkt, addr)
    print("  done")

def test_stream(sock, addr):
    """Stream at 60 Hz with incrementing values to test throughput."""
    print("\n--- 60 Hz stream test (5s) ---")
    seq = 0
    start = time.time()
    count = 0
    while time.time() - start < 5:
        v = int((time.time() - start) / 5 * 255)
        pkt = build_packet(seq, v, v, v, v, v, 128)
        sock.sendto(pkt, addr)
        seq += 1
        count += 1
        time.sleep(1 / 60)
    elapsed = time.time() - start
    print(f"  Sent {count} packets in {elapsed:.1f}s ({count/elapsed:.0f} Hz)")
    pkt = build_packet(seq, 0, 0, 0, 0, 0, 128)
    sock.sendto(pkt, addr)

def main():
    ip = None
    pattern = "all"

    if len(sys.argv) >= 2:
        ip = sys.argv[1]
    if len(sys.argv) >= 3:
        pattern = sys.argv[2]

    if not ip:
        ip = resolve_mdns()
    if not ip:
        print("Usage: python3 udp_test.py <ip> [wave|stream|all]")
        sys.exit(1)

    addr = (ip, PORT)
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    print(f"Target: {ip}:{PORT}")

    if pattern == "wave":
        test_wave(sock, addr)
    elif pattern == "stream":
        test_stream(sock, addr)
    else:
        test_open_close(sock, addr)
        test_individual(sock, addr)
        test_stream(sock, addr)

    sock.close()
    print("\nDone.")

if __name__ == "__main__":
    main()
