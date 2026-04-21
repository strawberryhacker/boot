import struct
import zlib

PHDR_MAX = 32
MAGIC = 0xf1a20000

def crc32(data: bytes) -> int:
    """Return standard CRC32 as used by zlib.crc32."""
    return zlib.crc32(data) & 0xFFFFFFFF

def wrap_elf(elf_filename: str, output_filename: str):
    with open(elf_filename, "rb") as f:
        elf_data = f.read()

    elf_size = len(elf_data)

    # ELF header CRC (first 52 bytes for 32-bit ELF header)
    hdr_crc = crc32(elf_data[:52])

    # Read ELF program header info
    e_phoff = struct.unpack_from("<I", elf_data, 28)[0]   # program header offset
    e_phentsize = struct.unpack_from("<H", elf_data, 42)[0] # program header entry size
    e_phnum = struct.unpack_from("<H", elf_data, 44)[0]     # number of program headers

    if e_phnum > PHDR_MAX:
        raise ValueError(f"ELF has {e_phnum} program headers, exceeds PHDR_MAX={PHDR_MAX}")

    phdr_crc = []
    pdata_crc = []

    for i in range(PHDR_MAX):
        offset = e_phoff + i * e_phentsize
        if i < e_phnum:
            phdr_bytes = elf_data[offset:offset+e_phentsize]
            phdr_crc.append(crc32(phdr_bytes))

            # Read program header fields
            p_type, p_offset, p_vaddr, p_paddr, p_filesz, p_memsz, p_flags, p_align = \
                struct.unpack_from("<IIIIIIII", phdr_bytes, 0)

            # Compute pdata_crc over bytes defined in ELF file
            pdata_crc.append(crc32(elf_data[p_offset:p_offset+p_filesz]))
        else:
            # Pad remaining entries with 0
            phdr_crc.append(0)
            pdata_crc.append(0)

    # Build wrapper
    wrapper = struct.pack("<II", MAGIC, elf_size)
    wrapper += struct.pack("<I", hdr_crc)
    wrapper += struct.pack("<" + "I"*PHDR_MAX, *phdr_crc)
    wrapper += struct.pack("<" + "I"*PHDR_MAX, *pdata_crc)

    # Compute wrapper CRC over everything above
    wrapper_crc = crc32(wrapper)
    wrapper += struct.pack("<I", wrapper_crc)

    # Write final wrapped ELF
    with open(output_filename, "wb") as f:
        f.write(wrapper)
        f.write(elf_data)

    print(f"Wrapped ELF written to {output_filename}")
    print(f"Wrapper size: {len(wrapper)} bytes")
    print(f"ELF size: {elf_size} bytes")
    print(f"Header CRC: {hdr_crc:08X}")
    print(f"Wrapper CRC: {wrapper_crc:08X}")


file = "data/main_app_strip_all"
wrap_elf(file + ".elf", file + ".srec")