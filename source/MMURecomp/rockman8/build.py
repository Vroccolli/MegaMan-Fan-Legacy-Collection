"""Build the Rockman 8 FC ARM64 test with devkitPro and MMURecomp."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import os, subprocess, sys, hashlib, re

root=Path(__file__).resolve().parent
rt=root.parent/'recomp'
out=Path(sys.argv[1]).resolve()
gen=out/'gen'
sdk=Path('C:/devkitPro')
tools=sdk/'tools/bin'
nx=sdk/'libnx'
prefix=str(sdk/'devkitA64/bin/aarch64-none-elf-')
os.environ.update(TEMP=str(out),TMP=str(out),TMPDIR=str(out))
os.environ['DEVKITPRO']=sdk.as_posix()
def run(args):
    subprocess.run([str(s) for s in args],check=True,cwd=out)

flags=['-march=armv8-a+crc+crypto','-mtune=cortex-a57','-mtp=soft','-ftls-model=local-exec',
       '-fPIE','-D__SWITCH__','-D_REENTRANT','-fwrapv','-fno-strict-aliasing',
       '-I'+str(rt/'include'),'-I'+str(nx/'include'),'-I'+str(gen),
       '-I'+str(root/'libpxtone/src'),'-DpxINCLUDE_OGGVORBIS','-DpxINCLUDE_OGGVORBIS_STB']
def compile_one(f):
    obj=out/(f.stem+'.o')
    fast=f.parent==gen and '--baseline' not in sys.argv
    if fast:obj=out/('opt_'+f.stem+'.o')
    if f.name=='host.cpp' and '--test' in sys.argv:obj=out/'pad_test.o'
    if obj.exists() and obj.stat().st_size and obj.stat().st_mtime>max(f.stat().st_mtime,(gen/'recomp_decls.h').stat().st_mtime):
        return obj
    cxx=f.suffix=='.cpp'
    args=[prefix+('g++.exe' if cxx else 'gcc.exe'),*flags]
    if f.parent==gen: args+=['-O1' if fast else '-O0','-w','-fno-asynchronous-unwind-tables']
    else: args+=['-O2' if f.name in ('host.cpp','audio.cpp') or f.parent.name=='src' and cxx else '-O1','-DR8_SWITCH']
    if obj.name=='pad_test.o':args+=['-DR8_TEST']
    run([*args,'-c',f,'-o',obj])
    return obj

files=[] if '--host' in sys.argv else sorted(gen.glob('recomp_*.c'),key=lambda f:-f.stat().st_size)
assert (gen/'recomp_import_stubs.c').exists()
exe=out/'sd/switch/Rockman8FC/game/Rockman8FC.exe'
assert hashlib.sha256(exe.read_bytes()).hexdigest()=='28eb29c7c116f111c80dd2320090fcbb62cc96397f823978d5f199e5d3866bf0'
for source in files:
    data=source.read_bytes()
    patched=re.sub(rb'RT_UNSUPPORTED[(]0x[0-9a-f]+u, "rdtsc "[)];',
                   b'{ extern uint64_t r8_clock(void); uint64_t ticks=r8_clock(); eax=(uint32_t)ticks; edx=ticks>>32; }',data)
    patched=re.sub(rb'RT_UNSUPPORTED[(]0x[0-9a-f]+u, "pushf "[)];',
                   b'{esp-=2; W16(esp,0x202u|f_cf|(f_pf<<2)|(f_zf<<6)|(f_sf<<7)|(c->df<<10)|(f_of<<11));}',patched)
    patched=re.sub(rb'RT_UNSUPPORTED[(]0x[0-9a-f]+u, "popf "[)];',
                   b'{uint32_t v=R16(esp);esp+=2;f_cf=v&1;f_pf=(v>>2)&1;f_zf=(v>>6)&1;f_sf=(v>>7)&1;c->df=(v>>10)&1;f_of=(v>>11)&1;}',patched)
    # Use DxLib's software drawing branch without initializing PC D3D/DirectDraw.
    patched=patched.replace(b'  /*523360: call 0x524c10*/',b'  W32(0x7bbe08u,0); W32(0x7bbe0cu,1); goto L_523424; /*software*/')
    for symbol in (b'f_4ecb30',b'f_4e8f60',b'f_4ec4b0',b'f_694820',b'f_694a00',b'f_694910',b'f_672280',b'f_672300',b'f_674150',b'f_5037f0',b'f_525b70',b'f_527660',
                   b'f_580010e0',b'f_58001420',b'f_580015f0',b'f_58001730',b'f_58001790',
                   b'f_580012e0',b'f_58001610',b'f_58001750'):
        sig=b'\nvoid '+symbol+b'(Cpu* c) {'
        patched=patched.replace(sig,b'\nRT_WEAK '+sig[1:])
    if patched!=data:source.write_bytes(patched)
px=sorted((root/'libpxtone/src').glob('*.cpp'))
assert px
with ThreadPoolExecutor(max_workers=4) as pool:
    objs=list(pool.map(compile_one,files))
print(len(objs),'translation units compiled',flush=True)
if '--objects' in sys.argv: sys.exit()
for f in ['heap.c','runtime.c','log.cpp','imports_kernel32.cpp']:
    objs.append(compile_one(rt/'src'/f))
objs.extend(compile_one(f) for f in px+[root/'audio.cpp',root/'host.cpp'])
if '--host' in sys.argv: sys.exit()
run([prefix+'g++.exe',*flags,'-specs='+str(nx/'switch.specs'),'-Wl,--gc-sections',
     '-Wl,--no-keep-memory',*[p.name for p in objs],'-L'+str(nx/'lib'),'-lnx','-lm','-o','R8.elf'])
run([tools/'nacptool.exe','--create','Rockman 8 FC','MMURecomp','3.13b-test','R8.nacp'])
run([tools/'elf2nro.exe','R8.elf','test.nro' if '--test' in sys.argv else 'R8.nro','--icon='+str(root/'icon.jpg'),'--nacp=R8.nacp'])
