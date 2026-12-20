"""Inspect PE/COFF/ELF section names of a binary (MinGW-friendly).

COFF stores section names longer than 8 characters as "/<offset>" pointing
into the COFF string table, so this helper resolves them.
"""

import struct
import sys


def coff_sections(data):
    pe_offset = struct.unpack_from("<I", data, 0x3C)[0]
    is_object = data[pe_offset:pe_offset + 4] != b"PE\0\0"

    if is_object:
        coff = 0
    else:
        coff = pe_offset + 4

    num_sections = struct.unpack_from("<H", data, coff + 2)[0]
    size_opt = struct.unpack_from("<H", data, coff + 16)[0]
    ptr_symtab = struct.unpack_from("<I", data, coff + 8)[0]
    num_symbols = struct.unpack_from("<I", data, coff + 12)[0]
    base = coff + 20 + size_opt

    # COFF string table: 4-byte length followed by strings; it sits right
    # after the symbol table. Long section names are offsets from the start
    # of this table (the 4-byte length field included).
    strtab = b""
    strtab_off = ptr_symtab + num_symbols * 18
    if strtab_off + 4 <= len(data):
        strtab_len = struct.unpack_from("<I", data, strtab_off)[0]
        strtab = data[strtab_off:strtab_off + strtab_len]

    def resolve(name):
        if name.startswith(b"/"):
            try:
                idx = int(name[1:])
            except ValueError:
                return name.decode(errors="replace")
            end = strtab.find(b"\0", idx)
            return strtab[idx:end].decode(errors="replace")
        return name.decode(errors="replace")

    sections = []
    for i in range(num_sections):
        off = base + i * 40
        raw = data[off:off + 8].rstrip(b"\0")
        sections.append(resolve(raw))
    return sections


def elf_sections(data):
    is64 = data[4] == 2
    if is64:
        e_shoff = struct.unpack_from("<Q", data, 0x28)[0]
        e_shentsize = struct.unpack_from("<H", data, 0x3A)[0]
        e_shnum = struct.unpack_from("<H", data, 0x3C)[0]
        e_shstrndx = struct.unpack_from("<H", data, 0x3E)[0]
        off = e_shoff + e_shstrndx * e_shentsize
        sh_offset = struct.unpack_from("<Q", data, off + 0x18)[0]
        sh_size = struct.unpack_from("<Q", data, off + 0x20)[0]
        strtab = data[sh_offset:sh_offset + sh_size]
        names = []
        for i in range(e_shnum):
            off = e_shoff + i * e_shentsize
            name_idx = struct.unpack_from("<I", data, off)[0]
            end = strtab.find(b"\0", name_idx)
            names.append(strtab[name_idx:end].decode(errors="replace"))
        return names
    raise RuntimeError("32-bit ELF not supported")


def sections(path):
    with open(path, "rb") as f:
        data = f.read()
    if data[:4] == b"\x7fELF":
        return elf_sections(data)
    return coff_sections(data)


if __name__ == "__main__":
    for path in sys.argv[1:]:
        print(f"== {path}")
        for name in sections(path):
            if name:
                print(f"  {name}")
