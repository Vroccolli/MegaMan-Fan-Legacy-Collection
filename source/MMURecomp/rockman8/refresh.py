"""Incrementally regenerate affected functions in a previous 3.13b translation."""
from pathlib import Path
import re, subprocess, sys
root=Path(__file__).resolve().parents[1]
exe,build=map(Path,sys.argv[1:3])
gen=build/'gen'
decls=gen/'recomp_decls.h'
known=set(re.findall(r'void f_([a-f0-9]+)[(]',decls.read_text()))
extra_file=gen/'recomp_extra.c'
if extra_file.exists():
    known.update(re.findall(r'void f_([a-f0-9]+)[(]',extra_file.read_text()))
pending=set(sys.argv[3:])
updated={}
while pending:
    subprocess.run([sys.executable,root/'tools/recomp/rockman8.py',exe,build/'partial',
                    '--files','1','--only',','.join(sorted(pending))],check=True)
    text=(build/'partial/recomp_000.c').read_text()
    for func in re.findall(r'(?ms)^void f_[a-f0-9]+[(]Cpu[*] c[)] \{(?:[^\n]*\}|.*?^})',text):
        updated[func.split('(')[0][7:]]=func
    assert pending<=updated.keys()
    pending=set(re.findall(r'\bf_([a-f0-9]+)[(]',text))-known-updated.keys()
for file in [*gen.glob('recomp_[0-9]*.c'),extra_file]:
    if not file.exists():continue
    src=file.read_text()
    new=re.sub(r'(?ms)^void f_([a-f0-9]+)[(]Cpu[*] c[)] \{(?:[^\n]*\}|.*?^})',lambda m:updated.get(m[1],m[0]),src)
    if new!=src:file.write_text(new)
extra=sorted(updated.keys()-known)
if extra:
    with (gen/'recomp_extra.c').open('a') as f:
        f.write('#include "recomp_decls.h"\n#include "recomp/cpu_inline.h"\n')
        for fn in extra:f.write('void f_'+fn+'(Cpu* c);\n')
        for fn in extra:f.write(updated[fn]+'\n')
    for file in gen.glob('recomp_[0-9]*.c'):
        s=file.read_text()
        if any('f_'+fn+'(' in s for fn in extra):
            file.write_text('#include "recomp_decls.h"\n'+''.join('void f_'+fn+'(Cpu* c);\n' for fn in extra)+s)

# Indirect calls use the same sorted address map as a clean translation.
if extra_file.exists():
    table=gen/'recomp_table.c'
    src=table.read_text()
    head,rest=src.split('const RtFunc rt_functions[] = {\n')
    entries,tail=rest.split('};\n',1)
    addresses=set(re.findall(r', f_([a-f0-9]+)\}',entries))
    added=set(re.findall(r'^void f_([a-f0-9]+)\(Cpu\* c\) \{',extra_file.read_text(),re.M))-addresses
    if added:
        head+=''.join('void f_'+fn+'(Cpu* c);\n' for fn in sorted(added))
        lines=entries.splitlines()+['  {0x'+fn+'u, f_'+fn+'},' for fn in added]
        lines.sort(key=lambda s:int(s.split('0x')[1].split('u')[0],16))
        tail=re.sub(r'rt_function_count = \d+;',f'rt_function_count = {len(lines)};',tail)
        table.write_text(head+'const RtFunc rt_functions[] = {\n'+'\n'.join(lines)+'\n};\n'+tail)
