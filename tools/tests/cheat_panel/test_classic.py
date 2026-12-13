"""Exercise the real panel, construction, environment and supply services against a synthetic prison."""
import ctypes
import json
import re
import subprocess
import sys

sys.dont_write_bytecode = True
from panel_test import PROJECT, SOURCE, configure

out, build, zig, env = configure("classic", __doc__)
features = PROJECT / "features"
def run(*args, **kwargs):
    return subprocess.run([str(zig), *map(str,args)], cwd=build, env=env, **kwargs)

flags = ["cc", "-target","x86_64-windows-msvc","-O2","-fno-builtin","-fno-stack-protector",
         "-ffreestanding","-ffunction-sections","-fdata-sections","-I",features/"cheat_panel"]
objects = []
for path in [SOURCE/"classic_contract.c", features/"cheat_construction/construction.c",features/"cheat_environment/environment.c",
             features/"cheat_logistics/logistics.c"]:
    obj = path.stem + ".obj"
    run(*flags, "-c", path, "-o", obj, check=True)
    objects.append(obj)
link = ["lld-link",*objects,"/dll","/noentry","/nodefaultlib","/opt:ref","/errorlimit:0","/out:classic.dll"]
first = run(*link, capture_output=True,text=True)
names = sorted(set(re.findall(r"undefined symbol: ([\w]+)", first.stderr)))
if first.returncode and not names:
    raise RuntimeError(first.stderr)
for required in ("CheatConstruction","CopyCheatConstructionPlan","CheatLogistics","CheatFarmDiagnostics","CheatEnvironment",
                 "CheatBatchLogistics","RunCheat","CheatAreaApplySaved","SpawnSupplyCrate","FindRoomAtTile",
                 "DoorAction","IsDoorKind","ResolveObject","CheatNativeFootprint","AllocateNative","OnWeatherChanged"):
    assert required not in names, f"missing tested service {required}"
asm = [".data",".p2align 4",".globl KeysPressed","KeysPressed:",".zero 256",".text",
       ".globl inject_key","inject_key:","leaq KeysPressed(%rip),%r8","movb %dl,(%r8,%rcx)","retq"]
for name in names:
    if name in ("KeysPressed","inject_key"):
        continue
    asm += [f".globl {name}",f"{name}:"]
    if name=="memset":
        asm += ["movq %rcx,%rax","testq %r8,%r8","jz 2f","1: movb %dl,(%rcx)","incq %rcx","decq %r8","jnz 1b","2: retq"]
    elif name=="memcpy":
        asm += ["movq %rcx,%rax","testq %r8,%r8","jz 2f","1: movb (%rdx),%r9b","movb %r9b,(%rcx)",
                "incq %rcx","incq %rdx","decq %r8","jnz 1b","2: retq"]
    elif name=="_fltused":
        asm += [".byte 0,0,0,0"]
    else:
        asm += ["xorl %eax,%eax","retq",".zero 64"]
(build/"classic_stubs.s").write_text("\n".join(asm)+"\n")
run(*flags,"-c","classic_stubs.s","-o","classic_stubs.obj",check=True)
run(*link,"classic_stubs.obj",check=True)
module=ctypes.CDLL(str(build/"classic.dll"))
cases = ["switches","failure","guard","undo","confirm","replay","time","weather","items","sheds","devices","context",
         "doorRestore","retry","controls"]
report = {"test":"classic panel + real construction, logistics and environment services, simulated engine",
          "engine":"synthetic", "cases":{}, "stubSymbols":names}
lines=(SOURCE/"classic_contract.c").read_text(encoding="utf-8").splitlines()
for index,name in enumerate(cases):
    print(name, end=" ",flush=True)
    error = module.verify_classic(index)
    report["cases"][name]={"passed":not error, "errorLine":error,
                         "assertion":lines[error-1].strip() if 0<error<=len(lines) else None}
    print("passed" if not error else f"line {error} {report['cases'][name]['assertion']}",flush=True)
    (out/"classic-results.json").write_text(json.dumps(report,ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
sys.exit(int(any(not case["passed"] for case in report["cases"].values())))
