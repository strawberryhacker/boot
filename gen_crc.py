import crcmod
import sys

def compute_crc_ccitt(file_path):
    # CRC-CCITT 16-bit, poly=0x1021, init=0xFFFF, rev=True, xorOut=0x0000
    crc16_func = crcmod.mkCrcFun(0x11021, initCrc=0xFFFF, rev=True, xorOut=0x0000)

    with open(file_path, 'rb') as f:
        data = f.read()

    crc = crc16_func(data) & 0xffff

    # Reverse the final 16-bit CRC if needed
    crc = ((crc & 0xFF) << 8) | ((crc >> 8) & 0xFF)
    return crc

if __name__ == "__main__":
    if len(sys.argv) != 2:
        print(f"Usage: python {sys.argv[0]} <file_path>")
        sys.exit(1)

    file_path = sys.argv[1]
    crc_result = compute_crc_ccitt(file_path)
    print(f"CRC-CCITT: 0x{crc_result:04X}")