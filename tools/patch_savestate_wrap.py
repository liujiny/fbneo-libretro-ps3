#!/usr/bin/env python3
"""Direct entry-point hook for RetroArch PS3 (Cell SDK) savestate calls.

Hooks .content_save_state and .content_load_state to branch directly to our zero-heap
streaming wrappers (.__wrap_content_save_state and .__wrap_content_load_state).
Runs purely on standard Python without external dependencies.
"""
import sys, struct
from pathlib import Path

def patch_elf(elf_path):
    elf_file = Path(elf_path)
    assert elf_file.is_file(), f"ELF file not found: {elf_path}"

    with elf_file.open('r+b') as f:
        data = f.read()
        magic, bits, endian = data[:4], data[4], data[5]
        assert magic == b'\x7fELF' and bits == 2 and endian == 2, "Not a 64-bit big-endian ELF"

        e_phoff, e_shoff = struct.unpack('>QQ', data[32:48])
        e_phentsize, e_phnum, e_shentsize, e_shnum, e_shstrndx = struct.unpack('>HHHHH', data[54:64])

        shdrs = []
        for i in range(e_shnum):
            off = e_shoff + i * e_shentsize
            sh_name, sh_type, sh_flags, sh_addr, sh_offset, sh_size, sh_link, sh_info, sh_addralign, sh_entsize = struct.unpack('>IIQQQQIIQQ', data[off:off+64])
            shdrs.append((sh_name, sh_type, sh_flags, sh_addr, sh_offset, sh_size, sh_link, sh_info, sh_addralign, sh_entsize))

        phdrs = []
        for i in range(e_phnum):
            off = e_phoff + i * e_phentsize
            p_type, p_flags, p_offset, p_vaddr, p_paddr, p_filesz, p_memsz, p_align = struct.unpack('>IIQQQQQQ', data[off:off+56])
            if p_type == 1: # PT_LOAD
                phdrs.append((p_offset, p_vaddr, p_filesz))

        def vaddr_to_file_offset(vaddr):
            for p_offset, p_vaddr, p_filesz in phdrs:
                if p_vaddr <= vaddr < p_vaddr + p_filesz:
                    return p_offset + (vaddr - p_vaddr)
            return None

        symtab = None
        strtab = None
        for sh in shdrs:
            if sh[1] == 2: # SHT_SYMTAB
                symtab = sh
                strtab = shdrs[sh[6]]
                break
        assert symtab and strtab, "Symbol table not found in ELF"

        sym_off = symtab[4]
        sym_size = symtab[5]
        sym_entsize = symtab[9] or 24
        num_syms = sym_size // sym_entsize

        str_off = strtab[4]
        str_data = data[str_off:str_off+strtab[5]]

        target_names = {
            '.content_save_state',
            '.__wrap_content_save_state',
            '.content_load_state',
            '.__wrap_content_load_state'
        }
        symbols = {}
        for i in range(num_syms):
            off = sym_off + i * sym_entsize
            st_name, st_info, st_other, st_shndx, st_value, st_size = struct.unpack('>IBBHQQ', data[off:off+24])
            if st_name < len(str_data):
                end = str_data.find(b'\x00', st_name)
                name = str_data[st_name:end].decode('latin1')
                if name in target_names:
                    symbols[name] = st_value

        assert '.content_save_state' in symbols, "Missing .content_save_state"
        assert '.__wrap_content_save_state' in symbols, "Missing .__wrap_content_save_state"
        assert '.content_load_state' in symbols, "Missing .content_load_state"
        assert '.__wrap_content_load_state' in symbols, "Missing .__wrap_content_load_state"

        def encode_b(src, dst):
            diff = dst - src
            assert -0x2000000 <= diff < 0x2000000, f"Branch out of range: {hex(diff)}"
            assert (diff & 3) == 0, f"Unaligned branch: {hex(diff)}"
            return struct.pack('>I', 0x48000000 | (diff & 0x03FFFFFC))

        insn_save = encode_b(symbols['.content_save_state'], symbols['.__wrap_content_save_state'])
        insn_load = encode_b(symbols['.content_load_state'], symbols['.__wrap_content_load_state'])

        off_save = vaddr_to_file_offset(symbols['.content_save_state'])
        off_load = vaddr_to_file_offset(symbols['.content_load_state'])
        assert off_save is not None, "Could not map .content_save_state to file offset"
        assert off_load is not None, "Could not map .content_load_state to file offset"

        f.seek(off_save)
        f.write(insn_save)
        f.seek(off_load)
        f.write(insn_load)

        print(f"[ELF PATCH] {elf_path}:")
        print(f"  .content_save_state (0x{symbols['.content_save_state']:x}) -> b 0x{symbols['.__wrap_content_save_state']:x} (insn: {insn_save.hex()})")
        print(f"  .content_load_state (0x{symbols['.content_load_state']:x}) -> b 0x{symbols['.__wrap_content_load_state']:x} (insn: {insn_load.hex()})")

if __name__ == '__main__':
    if len(sys.argv) < 2:
        print("Usage: patch_savestate_wrap.py <path_to_rel.elf>")
        sys.exit(1)
    patch_elf(sys.argv[1])
