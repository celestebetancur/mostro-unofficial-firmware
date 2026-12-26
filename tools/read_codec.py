"""Show how the audio chip's outputs are set, read from the chip itself. Reads only."""
import fcntl, os
bus = next(b for b in os.listdir("/sys/bus/i2c/devices") if b.endswith("-0018")).split("-")[0]
f = os.open("/dev/i2c-" + bus, os.O_RDWR); fcntl.ioctl(f, 0x0706, 0x18)
import ctypes as C
class D(C.Union): _fields_ = [("b", C.c_uint8), ("x", C.c_uint8 * 34)]
class A(C.Structure): _fields_ = [("rw", C.c_uint8), ("cmd", C.c_uint8), ("size", C.c_uint32), ("data", C.POINTER(D))]
def rd(r): d = D(); fcntl.ioctl(f, 0x0720, A(1, r, 2, C.pointer(d))); return d.b
N = {7:"datapath", 14:"headset", 37:"dac power/HPCOM", 38:"HP driver", 40:"HP stage", 41:"DAC switch", 42:"pop", 43:"L DAC vol", 44:"R DAC vol", 47:"DACL1>HPLOUT", 51:"HPLOUT level", 54:"DACL1>HPLCOM", 58:"HPLCOM level",
     64:"DACR1>HPROUT", 65:"HPROUT level", 71:"DACR1>HPRCOM", 72:"HPRCOM level", 82:"DACL1>LEFT_LOP/M", 85:"DACR1>LEFT_LOP/M", 86:"LEFT_LOP/M level", 89:"DACL1>RIGHT_LOP/M", 92:"DACR1>RIGHT_LOP/M", 93:"RIGHT_LOP/M level", 94:"power", 95:"short", 101:"clock"}
for r, n in N.items(): print(f"{r:3} {n:18} {rd(r):02x} {rd(r):08b}")
