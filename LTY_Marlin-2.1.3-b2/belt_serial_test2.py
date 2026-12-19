# -*- coding: utf-8 -*-
import sys, time, serial, serial.tools.list_ports
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

print("ports:", flush=True)
for p in serial.tools.list_ports.comports():
    print(" ", p.device, p.description, p.hwid, flush=True)

PORT = "COM10"
for i in range(8):
    try:
        ser = serial.Serial(PORT, 250000, timeout=0.5)
        ser.dtr = True
        ser.rts = True
        print(f"opened {PORT}", flush=True)
        break
    except Exception as e:
        print(f"retry {i+1}: {e}", flush=True)
        time.sleep(2)
else:
    raise SystemExit("cannot open")

print("wait boot 5s...", flush=True)
time.sleep(5.0)
# drain
t0 = time.time()
while time.time() - t0 < 2:
    if ser.in_waiting:
        print(ser.read(ser.in_waiting).decode("utf-8", errors="replace"), end="", flush=True)
    time.sleep(0.05)
print("\n--- cmds ---", flush=True)

def recv(wait=2.0):
    buf, t0, last = "", time.time(), time.time()
    while time.time() - t0 < wait:
        if ser.in_waiting:
            buf += ser.read(ser.in_waiting).decode("utf-8", errors="replace")
            last = time.time()
        elif time.time() - last > 0.5 and time.time() - t0 > 0.8:
            break
        else:
            time.sleep(0.05)
    for ln in buf.splitlines():
        if ln.strip():
            print("<<<", ln, flush=True)
    return buf

def send(cmd, wait=2.0):
    print(">>>", cmd, flush=True)
    ser.write((cmd + "\n").encode("ascii"))
    ser.flush()
    return recv(wait)

# 新固件刚启动通常不需要行号
r = send("M115", 3)
if "FIRMWARE" not in r and "ok" not in r.lower():
    print("no response, try with CR", flush=True)
    ser.write(b"M115\r\n"); ser.flush(); recv(3)

send("M753", 2)
send("M21", 2)
send("M20", 3)
send("M751 D30 F20 Z1 P1", 2)
send("M752 C2", 2)

# 若 TEST.GCO 已存在直接打；否则写一个
lst = send("M20", 3)
if "TEST.GCO" not in lst.upper():
    send("M28 TEST.GCO", 2)
    for line in ["G21", "G90", "G4 P3000"]:
        print(">>> (file)", line, flush=True)
        ser.write((line + "\n").encode("ascii")); ser.flush(); time.sleep(0.1); recv(0.5)
    send("M29", 2)
    send("M20", 3)

send("M23 TEST.GCO", 2)
send("M24", 2)

print("--- wait 60s ---", flush=True)
t_end = time.time() + 60
while time.time() < t_end:
    if ser.in_waiting:
        for ln in ser.read(ser.in_waiting).decode("utf-8", errors="replace").splitlines():
            if ln.strip():
                print("<<<", ln, flush=True)
    else:
        time.sleep(0.1)

send("M754", 3)
send("M753", 2)
ser.close()
print("Done.", flush=True)
