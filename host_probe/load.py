"""This child handles only the known, freshly compiled probe DLL."""
import ctypes as C
from pathlib import Path
import struct
import sys

path = Path(sys.argv[1])
data = path.read_bytes()
if data[:2] == b"MZ":
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    machine = struct.unpack_from("<H", data, pe + 4)[0]
    print("PE=0x%04x" % machine, flush=True)
try:
    dll = C.CDLL(str(path))
except OSError as error:
    # WinError 193 indicates an image this running Python process cannot load.
    print("loader error=%s" % getattr(error, "winerror", error.errno))
    raise SystemExit(1)
if dll.fcstm_check_pointer_width() != C.sizeof(C.c_void_p):
    raise SystemExit("Pointer size mismatch")
print("loaded")
