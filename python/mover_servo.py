"""Prueba del servo sin Node-RED.
Uso:  python3 mover_servo.py         -> barrido continuo (Ctrl+C para parar)
      python3 mover_servo.py 120     -> va a 120° y termina
Requiere: sudo apt install python3-serial  (y parar Node-RED: node-red-stop)
"""
import sys
import time
import serial

PUERTO = "/dev/ttyUSB1"   # ajusta: ls /dev/ttyUSB* /dev/ttyACM*
BAUDIOS = 115200
PIN = 9

def mover(ser, grados):
    ser.write(f"M {PIN} {grados}\n".encode())

def main():
    ser = serial.Serial(PUERTO, BAUDIOS, timeout=1)
    time.sleep(2)  # el Arduino se reinicia al abrir el puerto
    ser.write(b"?\n")
    print("Arduino responde:", ser.readline().decode().strip())

    if len(sys.argv) > 1:
        g = max(0, min(180, int(sys.argv[1])))
        mover(ser, g)
        print(f"Servo a {g}°")
        time.sleep(1)
        ser.close()
        return

    try:
        while True:
            for g in list(range(30, 151, 5)) + list(range(150, 29, -5)):
                mover(ser, g)
                time.sleep(0.05)
    except KeyboardInterrupt:
        mover(ser, 90)
        time.sleep(0.5)
        print("\nFin")
    finally:
        ser.close()

if __name__ == "__main__":
    main()
