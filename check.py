import ctypes as C, json, sys
class Cell(C.Union):
    _fields_ = [('i',C.c_longlong),('d',C.c_double)]
class Program(C.Structure):
    _fields_ = [('size',C.c_size_t),('columns',C.c_size_t),('kinds',C.c_char_p),('floating',C.c_int),
               ('reset',C.CFUNCTYPE(C.c_int,C.c_void_p)),('step',C.CFUNCTYPE(C.c_int,C.c_void_p,C.POINTER(Cell),C.POINTER(Cell))),
               ('error',C.c_void_p)]
def check(f, distinguishing=False):
    lib=C.CDLL(f)
    lib.program_info.restype=C.POINTER(Program)
    p=lib.program_info().contents
    assert p.columns==3 and p.kinds==b'iii'
    memory=C.create_string_buffer(p.size)
    assert p.reset(memory)==1
    value=Cell()
    cells=(Cell*3)()
    checksum=0
    for i in range(8192):
        cells[0].i=((i>>3)^(i>>5))&1
        cells[1].i=(i^value.i)&1
        cells[2].i=1 if i%64==0 else 0 if i%64==7 else -1
        if distinguishing and i == 0:
            cells[0].i, cells[1].i, cells[2].i = 1, 1, -1
        assert p.step(memory,cells,C.byref(value))==1
        checksum=(checksum*257+value.i)&((1<<64)-1)
    assert checksum
    return str(checksum)
if __name__=='__main__':
    results=[check(f) for f in sys.argv[1:]]
    assert len(set(results))==1
    print(json.dumps({'libraries':len(results),'per_library_steps':8192,'digest':results[0]}))
