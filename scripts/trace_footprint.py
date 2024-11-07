import lzma
import sys
import struct

num_instructions_to_scan = 200000000
cache_line_size = 64

with lzma.open(sys.argv[1]) as f:
    i = 0
    seen_lines = set()

    while i < num_instructions_to_scan:
        buf = f.read(64*1000000) # Read 1,000,000 instructions from the file

        for instr in struct.iter_unpack("<QBBBBBBBBQQQQQQ", buf):
            addrs = tuple(instr[-6:])
            seen_lines.update([a // cache_line_size for a in addrs if a != 0])
        
            i += 1
            if i == num_instructions_to_scan:
                break

    print(sys.argv[1], len(seen_lines))

        
