#!/usr/bin/env python3
"""nxfix.py IN.s OUT.s: convert clang i386-darwin assembly to the OPENSTEP 4.2 assembler dialect.

- Maps modern section directives to the old named sections.
- Removes directives the old assembler does not know.
- Sends calls to functions that the file does not define through NeXT PIC symbol stubs
  (lazy binding through dyld), as NeXT cc does.
"""
import re
import sys

SECTIONS = {
    "__TEXT,__text": ".text",
    "__TEXT,__cstring": ".cstring",
    "__TEXT,__literal4": ".literal4",
    "__TEXT,__literal8": ".literal8",
    "__TEXT,__literal16": ".const",
    "__TEXT,__const": ".const",
    "__DATA,__data": ".data",
    "__DATA,__const": ".const_data",
    "__DATA,__bss": ".data",
    "__DATA,__common": ".data",
    "__IMPORT,__pointers": ".non_lazy_symbol_pointer",
    "__DATA,__nl_symbol_ptr": ".non_lazy_symbol_pointer",
    "__DATA,__la_symbol_ptr": ".lazy_symbol_pointer",
    "__DATA,__mod_init_func": ".mod_init_func",
}
DROP = re.compile(r"^\s*\.(build_version|subsections_via_symbols|data_region|end_data_region|"
                  r"alt_entry|macosx_version_min|cfi_\w+|addrsig|addrsig_sym|loh|ident|file|loc)\b")
LABEL = re.compile(r"^([A-Za-z_.$L][\w.$]*):")
CALL = re.compile(r"^(\s*)call[l]?\s+(_[\w$.]+)\s*$")
SETEXPR = re.compile(r"^\s*([A-Za-z_.$][\w.$]*)\s*=\s*(\S+)\s*$")
JMP_TAIL = re.compile(r"^(\s*)jmp[l]?\s+(_[\w$.]+)\s*$")


def section(line):
    m = re.match(r"^\s*\.section\s+([^,\s]+,[^,\s]+)", line)
    if not m:
        return None
    name = m.group(1)
    if name not in SECTIONS:
        raise SystemExit(f"nxfix: unknown section {name}")
    return "\t" + SECTIONS[name]


def strip_comment(line):
    # clang comments start with '##'. Strings do not contain '##' in practice, but check.
    if "##" in line and '"' not in line.split("##")[0][-1:] and line.count('"') % 2 == 0:
        i = line.find("##")
        if line[:i].count('"') % 2 == 0:
            line = line[:i].rstrip()
    return line


def split_long(l):
    """Split .ascii/.asciz/.byte/.long/.short lines that the old assembler finds too long."""
    if len(l) < 200:
        return [l]
    m = re.match(r"^(\s*)\.(ascii|asciz)\s+\"(.*)\"\s*$", l)
    if m:
        body, toks, i = m.group(3), [], 0
        while i < len(body):
            if body[i] == "\\":
                j = i + 2
                if body[i + 1] in "01234567":
                    while j < len(body) and j < i + 4 and body[j] in "01234567":
                        j += 1
                toks.append(body[i:j]); i = j
            else:
                toks.append(body[i]); i += 1
        res = [f'\t.ascii "{"".join(toks[k:k + 60])}"' for k in range(0, len(toks), 60)]
        if m.group(2) == "asciz":
            res.append("\t.byte 0")
        return res
    m = re.match(r"^(\s*)\.(byte|short|long)\s+(.*)$", l)
    if m:
        items = [x.strip() for x in m.group(3).split(",")]
        return [f"\t.{m.group(2)} " + ",".join(items[k:k + 16]) for k in range(0, len(items), 16)]
    return [l]


def main(src, dst):
    lines = [strip_comment(l.rstrip("\n")) for l in open(src)]
    defined = set()
    for l in lines:
        m = LABEL.match(l.strip())
        if m:
            defined.add(m.group(1))
    # The old assembler cannot use a symbol set from a forward difference ("Ltmp0 = A-B").
    # Substitute the expression at each use and drop the assignment.
    setexpr = {}
    for l in lines:
        m = SETEXPR.match(l)
        if m:
            setexpr[m.group(1)] = m.group(2)
    if setexpr:
        tok = re.compile(r"[A-Za-z_.$][\w.$]*")
        lines = [l for l in lines if not SETEXPR.match(l)]
        lines = [tok.sub(lambda m: setexpr.get(m.group(0), m.group(0)), l) for l in lines]
    out = []
    externs = []
    cur = ".text"
    for l in lines:
        if not l.strip() or DROP.match(l):
            continue
        s = section(l)
        if s:
            cur = s.strip()
            out.append(s)
            continue
        if re.match(r"^\s*\.(text|data|const|cstring)\s*$", l):
            cur = l.strip()
        m = re.match(r"^\s*\.p2align\s+(\d+)(?:\s*,\s*(0x[0-9a-fA-F]+|\d+))?", l)
        if m:
            # The old assembler pads with zero bytes; code that falls through padding needs NOPs.
            fill = "0x90" if cur == ".text" else m.group(2)
            out.append(f"\t.align {m.group(1)}" + (f",{fill}" if fill and fill not in ("0x0", "0") else ""))
            continue
        m = re.match(r"^\s*\.zerofill\s+([^,]+),([^,]+),([^,]+),\s*(\d+)(?:\s*,\s*(\d+))?", l)
        if m:
            sym, size, al = m.group(3).strip(), m.group(4), m.group(5) or "0"
            out += ["\t.data", f"\t.align {al}", f"{sym}:", f"\t.space {size}"]
            continue
        # Common symbols (-fcommon): the old assembler takes no alignment operand.
        m = re.match(r"^(\s*)\.comm\s+([^,\s]+)\s*,\s*(\d+)\s*,\s*\d+\s*$", l)
        if m:
            out.append(f"\t.comm {m.group(2)},{m.group(3)}")
            continue
        m = re.match(r"^(\s*)\.quad\s+(.+)$", l)
        if m:
            v = m.group(2).strip()
            if re.fullmatch(r"-?(0x[0-9a-fA-F]+|\d+)", v):
                n = int(v, 0) & 0xFFFFFFFFFFFFFFFF
                out.append(f"\t.long {n & 0xFFFFFFFF}, {n >> 32}")
            else:
                out.append(f"\t.long {v}, 0")
            continue
        l = re.sub(r"^(\s*)\.weak_definition\s+(\S+)", r"\1.globl \2", l)
        l = re.sub(r"^(\s*)rep\s+(bsf[lw]?)\b", r"\1\2", l)  # tzcnt encoding; plain bsf on a Pentium
        l = re.sub(r"^(\s*)ud2\s*$", r"\1.byte 0x0f,0x0b", l)
        l = l.replace("$UNIX2003", "")
        # 64-bit x87 integer loads/stores: the old assembler spells them fildq/fistpq.
        l = re.sub(r"^(\s*)fildll\b", r"\1fildq", l)
        l = re.sub(r"^(\s*)fistpll\b", r"\1fistpq", l)
        # NeXT libcc names the 64-bit helpers with one underscore less than clang expects.
        l = re.sub(r"\b___(u?divdi3|u?moddi3|ashldi3|ashrdi3|lshrdi3|muldi3|negdi2|u?cmpdi2|"
                   r"fixu?n?s?[ds]fdi|floatdi[ds]f)\b", r"__\1", l)
        l = re.sub(r"\bcalll\b", "call", l)
        l = re.sub(r"\bretl\b", "ret", l)
        l = re.sub(r"\bjmpl\b", "jmp", l)
        m = CALL.match(l) or JMP_TAIL.match(l)
        if m and m.group(2) not in defined:
            sym = m.group(2)
            if sym not in externs:
                externs.append(sym)
            l = l.replace(sym, f"L{sym}$stub")
        out.append(l)
    for i, sym in enumerate(externs):
        b = f"LPC${i}"
        out += [
            ".picsymbol_stub",
            f"L{sym}$stub:",
            f"\t.indirect_symbol {sym}",
            f"\tcall {b}",
            f"{b}:\tpopl %eax",
            f"\tmovl L{sym}$lazy_ptr-{b}(%eax),%edx",
            "\tjmp %edx",
            f"L{sym}$stub_binder:",
            f"\tlea L{sym}$lazy_ptr-{b}(%eax),%eax",
            "\tpushl %eax",
            "\tjmp dyld_stub_binding_helper",
            ".lazy_symbol_pointer",
            f"L{sym}$lazy_ptr:",
            f"\t.indirect_symbol {sym}",
            f"\t.long L{sym}$stub_binder",
        ]
    out = [x for l in out for x in split_long(l)]
    open(dst, "w").write("\n".join(out) + "\n")


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
