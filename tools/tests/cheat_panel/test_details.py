"""Execute the actual panel catalog, suite_hit, scope selection and grouped submit."""
import ctypes
import json
import re
import subprocess
import sys

sys.dont_write_bytecode = True
from panel_test import PROJECT, SOURCE, configure

out_dir, w, zig, env = configure("details", __doc__)
project = PROJECT

def cmd(args,**kw):
    return subprocess.run([zig,*map(str,args)],cwd=w,env=env,**kw)
common=['cc','-target','x86_64-windows-msvc','-O2','-fno-builtin','-fno-stack-protector','-ffreestanding','-ffunction-sections','-fdata-sections']
cmd(common+['-I',project/'features/cheat_panel','-c',SOURCE / 'detail_contract.c','-o','details.obj'],check=True)
cmd(common+['-DPinyinToolbarMatch=CheatSelectorMatches','-c',project/'features/pinyin_search/matcher.c','-o','details-matcher.obj'],check=True)
link=['lld-link','details.obj','details-matcher.obj','/dll','/noentry','/nodefaultlib','/opt:ref','/errorlimit:0','/out:details.dll']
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
lib=ctypes.CDLL(str(w/'details.dll'))
rows=[]
for width,height,wide,y in [(400,420,0,309),(480,420,0,170),(640,480,0,360),(760,480,1,390),
                            (800,600,1,460),(1280,720,0,540),(1920,1080,1,800)]:
    line=lib.verify_details(width,height,wide,y)
    row=dict(width=width,height=height,wide=wide,entryY=y,scopeClicks=lib.detail_count(0),groupFields=lib.detail_count(1),
             testedGroups=lib.detail_count(2),searchedHighIndices=lib.detail_count(3),realSystems=lib.detail_count(4),enabledScopeFields=lib.detail_count(5),coursePicks=lib.detail_count(6),batchSubmits=lib.detail_count(7),failureLine=line)
    rows.append(row)
    print(row,flush=True)
(out_dir/'details-results.json').write_text(json.dumps(rows,indent=2)+'\n')
assert all(not row['failureLine'] for row in rows)
