"""Run selected people, search, research and safety checks with native services and a synthetic engine."""
import ctypes
import json
import re
import subprocess
import sys

sys.dont_write_bytecode = True
from panel_test import PROJECT, SOURCE, configure

out_dir, w, zig, env = configure("people", __doc__)
project = PROJECT

def cmd(args,**kw):
    return subprocess.run([zig,*map(str,args)],cwd=w,env=env,**kw)
common=['cc','-target','x86_64-windows-msvc','-O2','-fno-builtin','-fno-stack-protector','-ffreestanding','-ffunction-sections','-fdata-sections']
objects = []
for source in (SOURCE/'people_contract.c',project/'features/cheat_personnel/personnel.c',
               project/'features/cheat_people_rules/rules.c',project/'features/cheat_construction/construction.c'):
    objects.append(source.stem+'.obj')
    cmd(common+['-I',project/'features/cheat_panel','-c',source,'-o',objects[-1]],check=True)
cmd(common+['-DPinyinToolbarMatch=CheatSelectorMatches','-c',project/'features/pinyin_search/matcher.c','-o','details-matcher.obj'],check=True)
link=['lld-link',*objects,'details-matcher.obj','/dll','/noentry','/nodefaultlib','/opt:ref','/errorlimit:0','/out:people.dll']
first=cmd(link,capture_output=True,text=True)
names=sorted(set(re.findall(r'undefined symbol: ([\w]+)',first.stderr)))
if first.returncode and not names: raise RuntimeError(first.stderr)
asm=['.data','.p2align 4','.globl KeysPressed','KeysPressed:','.zero 256','.text',
     '.globl inject_key','inject_key:','leaq KeysPressed(%rip),%r8','movb %dl,(%r8,%rcx)','retq']
for name in names:
    if name in ('inject_key','KeysPressed'):continue
    asm+=[f'.globl {name}',f'{name}:']
    if name=='PinyinDictionary':
        asm+=[f'.incbin "{(project/"features/pinyin_search/pronunciations.bin").as_posix()}"']
    elif name=='memset':
        asm+=['movq %rcx,%rax','testq %r8,%r8','jz 2f','1: movb %dl,(%rcx)','incq %rcx','decq %r8','jnz 1b','2: retq']
    elif name=='memcpy':
        asm+=['movq %rcx,%rax','testq %r8,%r8','jz 2f','1: movb (%rdx),%r9b','movb %r9b,(%rcx)','incq %rcx','incq %rdx','decq %r8','jnz 1b','2: retq']
    elif name=='_fltused':asm+=['.byte 0,0,0,0']
    else:asm+=['xorl %eax,%eax','retq','.zero 64']
(w/'ui_service_stubs.s').write_text('\n'.join(asm)+'\n')
cmd(common+['-c','ui_service_stubs.s','-o','ui_service_stubs.obj'],check=True)
cmd(link+['ui_service_stubs.obj'],check=True)
lib=ctypes.CDLL(str(w/'people.dll'))
line = lib.verify_people()
print('Interaction failures at line',line,flush=True)
assert not line, line
rows=[]
for width,height,wide in [(400,420,0),(480,420,0),(640,480,0),(760,480,1),
                          (800,600,1),(1280,720,0),(1920,1080,1)]:
    for font in range(12,19):
        line=lib.verify_layout(width,height,wide,font)
        rows.append(dict(width=width,height=height,wide=bool(wide),font=font,failureLine=line))
        assert not line, rows[-1]
(out_dir/'people-results.json').write_text(json.dumps(dict(interactionFailureLine=0,layouts=rows),indent=2)+'\n')
print('Layouts passed',len(rows))
