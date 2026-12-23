"""The tightening step must not stop at a false standstill.

This layout of 17 triangles on a circle once looked like an optimum of radius 1.4338. At one
point two different pieces can close the gap, and the step insisted on both. With the escape
attempts it has to reach the true optimum of that arrangement, 1.4342309.
"""
import ctypes, json, os, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
lib = ctypes.CDLL(f"{ROOT}/build/libcover.so"); lib.cover_descend_more.restype = ctypes.c_double
d = json.load(open(f"{ROOT}/tests/data/stuck_17_triangles.json")); n = d["n"]
def polish(escapes):
    x = (ctypes.c_double * (3 * n))(*d["x"])
    return lib.cover_descend_more(d["shape"], d["container"], n, ctypes.c_double(d["size"]), x, 0, ctypes.c_double(9), escapes)
plain, more = polish(0), polish(40); ok = 1.43423 < more < 1.434232
print(f"17 triangles on a circle: plain step {plain:.7f}, with escapes {more:.7f}  {'ok' if ok else 'FAIL'}"); sys.exit(not ok)
