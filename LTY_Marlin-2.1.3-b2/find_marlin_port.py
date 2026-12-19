# -*- coding: utf-8 -*-
import sys, time
import serial

ports = sys.argv[1:] or ["COM10", "COM5", "COM6"]
BAUD = 115200

def try_port(port):
    print(f"\n===== {port} =====")
    try:
        ser = serial.Serial()
        ser.port = port
        ser.baudrate = BAUD
        ser.timeout = 0.3
        ser.dsrdtr = False
        ser.rtscts = False
        ser.open()
        try:
            ser.dtr = False
            ser.rts = False
        except Exception:
            pass
    except Exception as e:
        print(f"open fail: {e}")
        return False

    time.sleep(0.5)
    # drain
    if ser.in_waiting:
        print("boot:", ser.read(ser.in_waiting).decode("utf-8", errors="replace"))

    for ending in ("\n", "\r\n"):
        cmd = "M115" + ending
        print(f"send M115 with {ending!r}")
        ser.reset_input_buffer()
        ser.write(cmd.encode("ascii"))
        ser.flush()
        time.sleep(1.2)
        data = b""
        t0 = time.time()
        while time.time() - t0 < 1.5:
            if ser.in_waiting:
                data += ser.read(ser.in_waiting)
            time.sleep(0.05)
        text = data.decode("utf-8", errors="replace")
        if text.strip():
            print("RESP:", text)
            ser.close()
            return True
        else:
            print("no response")
    ser.close()
    return False

ok = False
for p in ports:
    if try_port(p):
        print(f"FOUND working port: {p}")
        ok = True
        break
if not ok:
    print("No Marlin response on any tried port.")
