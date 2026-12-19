# -*- coding: utf-8 -*-
import sys, time, serial
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

ser = serial.Serial("COM10", 250000, timeout=0.3)
ser.dtr = True
ser.rts = True
time.sleep(2.0)

def recv(wait=1.0):
    buf, t0, last = "", time.time(), time.time()
    while time.time() - t0 < wait:
        if ser.in_waiting:
            buf += ser.read(ser.in_waiting).decode("utf-8", errors="replace")
            last = time.time()
        elif time.time() - last > 0.35 and time.time() - t0 > 0.5:
            break
        else:
            time.sleep(0.04)
    for ln in buf.splitlines():
        if ln.strip():
            print("<<<", ln, flush=True)
    return buf

def send(cmd, wait=2.0):
    print(">>>", cmd, flush=True)
    ser.write((cmd + "\n").encode("ascii"))
    ser.flush()
    return recv(wait)

recv(1.5)
send("M110 N0", 1)   # 清除行号校验状态
send("M753", 1)
send("M22", 1)
send("M21", 2)

# 删除旧空文件再写
send("M30 TEST.GCO", 2)
send("M28 TEST.GCO", 2)
for line in ["G21", "G90", "G4 P3000", "M117 TEST_OK"]:
    # 写入阶段不要带 N*，先确保 M110 已清状态
    print(">>> (file)", line, flush=True)
    ser.write((line + "\n").encode("ascii"))
    ser.flush()
    time.sleep(0.1)
    r = recv(0.5)
    if "Error" in r or "Resend" in r:
        send("M110 N0", 1)
        ser.write((line + "\n").encode("ascii"))
        ser.flush()
        recv(0.5)
send("M29", 2)
lst = send("M20", 3)

send("M751 D30 F20 Z1 P1", 2)
send("M752 C2", 2)
send("M23 TEST.GCO", 2)
send("M24", 2)

print("--- wait 50s for eject cycles ---", flush=True)
t_end = time.time() + 50
while time.time() < t_end:
    if ser.in_waiting:
        chunk = ser.read(ser.in_waiting).decode("utf-8", errors="replace")
        for ln in chunk.splitlines():
            if ln.strip():
                print("<<<", ln, flush=True)
    else:
        time.sleep(0.1)

send("M754", 2)
send("M753", 2)
ser.close()
print("Done.", flush=True)
