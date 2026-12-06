"""Embed an already linked SWF; this tool neither parses AS/FIR nor emits VM instructions."""
from pathlib import Path
import struct
import sys
import zlib


# Decode the exact linker product and bound the uncompressed resource.
def canonical_swf(data):
    if len(data) < 8 or data[:3] not in (b"FWS", b"CWS"):
        raise ValueError("expected an FWS or CWS linker product")
    length = struct.unpack_from("<I", data, 4)[0]
    if not 14 <= length <= 1024 * 1024:
        raise ValueError("SWF resource is outside the uncompressed size limit")
    body = data[8:]
    if data.startswith(b"CWS"):
        stream = zlib.decompressobj()
        body = stream.decompress(body, length - 8 + 1)
        if not stream.eof or stream.unused_data or stream.unconsumed_tail:
            raise ValueError("expected one complete zlib stream")
    if len(body) != length - 8:
        raise ValueError("SWF length mismatch")
    return b"FWS" + data[3:8] + body


# Copy the complete linker product into a C resource for the native launcher.
# Explicit source/destination paths; reject a missing/oversized/wrong-container product.
def main():
    source, target = (Path(value) for value in sys.argv[1:])
    data = source.read_bytes()
    canonical_swf(data)
    rows = ['    ' + ', '.join('0x%02x' % value for value in data[index:index+12]) + ','
            for index in range(0, len(data), 12)]
    target.write_text('/* Generated from the linked AS -> FIR -> SWO -> SWF product. */\n'
                      'static const unsigned char ide_view_swf[] = {\n' + '\n'.join(rows) + '\n};\n')


if __name__ == '__main__':
    main()
