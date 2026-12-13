"""Execute production category paging, grouping, enabled-list and hit geometry code in a native DLL."""
import csv
import ctypes
import json
import re
import subprocess
import sys

sys.dont_write_bytecode = True
from panel_test import PROJECT, SOURCE, configure

out_dir, work, zig, env = configure("navigation", __doc__)
panel = PROJECT / "features/cheat_panel"

def read(name):
    return (panel/name).read_text(encoding="utf-8")
def fn(source, name):
    start=re.search(r"^static [^(\n]*\b"+name+r"\([^;\n]*\) \{",source,re.M)
    assert start,name
    brace=source.index("{",start.start())
    depth=1
    for pos in range(brace+1,len(source)):
        if source[pos]=="{":depth+=1
        if source[pos]=="}":depth-=1
        if not depth:return source[start.start():pos+1]+"\n"
    raise AssertionError(name)

cat=read("catalog.inc")
shape = r'\{\{U"([^"]+)", U"([^"]+)"\}, (\d+), (\d+), (\d+), (\d+), (\d+|UINT32_MAX)\}'
new_records=re.findall(shape,cat)
# Use the previous published source as the reference when the local test fixture
# is not present. Source archive users can run the test in a full Git clone.
if (SOURCE / "legacy_catalog.tsv").is_file():
    with (SOURCE / "legacy_catalog.tsv").open(encoding="utf-8", newline="") as file:
        rows = csv.reader(file, delimiter="\t")
        assert next(rows) == ["english", "chinese", "action", "kind", "flags", "field"]
        legacy = list(rows)
else:
    previous = subprocess.check_output(
        ["git", "show", "v1.6.17:features/cheat_panel/catalog.inc"],
        cwd=PROJECT, encoding="utf-8")
    legacy = [list(row[:2] + row[3:]) for row in re.findall(shape, previous)]
assert len(new_records) == len(legacy) == 106
assert [list(r[:2] + r[3:]) for r in new_records] == legacy
c=read("catalog_ui.inc");e=read("enabled_ui.inc");g=read("grouped_ui.inc");s=read("suite.inc");d=read("dock.inc")
state=c[c.index('#include "catalog_sections.inc"'):c.index("extern CatalogUIState")]
state+=c[c.index('static const uint16_t navigation_filename'):c.index('static uint32_t favorite_key')]
assert len(re.findall(r'^    \{\{U"',read("catalog_sections.inc"),re.M))==60

group=g[g.index("typedef struct"):g.index("static const uint32_t *grouped_title")]
group_members={}
for n,line in enumerate(group.splitlines()):
    if not line.lstrip().startswith('{{U"'): continue
    for a,k in re.findall(r'\{(\d+),(\d+)\}',line): group_members[int(a),int(k)]=n
legacy_keys=[(int(r[3]),int(r[6]) if r[6].isdigit() else -1) for r in new_records]
base_groups=len(set(group_members.values()))
overflow_groups=max(0,28-base_groups)
inject_groups=''.join('{{U"Fixture",U"测试"},2,GroupChecks,{{%d,0},{%d,1}}},\n'%(240+i,240+i) for i in range(overflow_groups))
group=group.replace('};\n_Static_assert','#ifdef LARGER_CATALOG\n'+inject_groups+'#endif\n};\n_Static_assert',1)
systems=read("systems.inc")
registered_keys=[tuple(map(int,match)) for match in re.findall(r'^OPTION\((\d+),\s*(\d+),',systems,re.M)]
def displayed(keys):
    seen=set()
    for index,key in enumerate(keys):
        seen.add(("group",group_members[key]) if key in group_members else ("entry",index))
    return len(seen)
tooltip_end=s.index("} TextTooltip;")+len("} TextTooltip;")
tooltip=s[s.rindex("typedef struct {",0,tooltip_end):tooltip_end]
model = tooltip + "\n" + cat + state + "static CatalogUIState st,*CheatCatalogState=&st;\n" + group
(work / "catalog_model.inc").write_text(model, encoding="utf-8")
code = ""
for src,names in ((d,['dock_clamp','dock_min']),(s,['equal_button','action_row','button_row','dock_reset_rect']),
                  (read("extended.inc"),['extended_nav']),(e,['enabled_entries','enabled_expanded_height']),
                  (c,['catalog_first','favorite_key','load_navigation','store_navigation','favorite_slot','catalog_is_favorite',
                      'catalog_detail_ready','catalog_favorite','catalog_recent','catalog_prepare_order','catalog_results',
                      'catalog_select_system','catalog_system_rows','catalog_system_first',
                      'catalog_system_rect','catalog_system_arrow','catalog_scroll_systems','catalog_menu_rect','catalog_menu_entry',
                      'catalog_money_visible','catalog_tabs_rect','catalog_tabs','catalog_page_rect','catalog_enabled_height',
                      'catalog_list_row','catalog_page_rows','catalog_position','catalog_quick_funds','catalog_local_sections',
                      'catalog_jump_box','catalog_jump_cell','catalog_link_cell','catalog_related_target',
                      'catalog_visible_section','catalog_clear_query','catalog_jump','catalog_change_tab',
                      'catalog_choose','catalog_follow','catalog_row_selected','catalog_move_rows','catalog_key','catalog_query_rect',
                      'catalog_favorite_rect','catalog_clear_rect','catalog_mode_rect','catalog_nav_rect',
                      'navigation_settings_open','navigation_settings_flags','navigation_settings_toggle','navigation_settings_apply',
                      'catalog_seed_option']),
                  (e,['enabled_row','enabled_nav'])):
    for name in names:code+=fn(src,name)

(work/"catalog_functions.inc").write_text(code,encoding="utf-8")
(work/"systems.inc").write_text(systems,encoding="utf-8")
out=[]
for label,ext in (("legacy",0),("expanded",116),("overflow",260),("registered",len(registered_keys))):
    extra=read("expansion_catalog.inc") if label=="registered" else ''.join('{{U"Fixture",U"测试"}, 21, 58, 0, 0, UINT32_MAX},\n' for _ in range(ext))
    keys=legacy_keys+(registered_keys if label=="registered" else [(58,-1)]*ext)
    records,rows=len(keys),displayed(keys)
    flags=["-DREGISTERED"] if label=="registered" else []
    if label=="overflow":
        flags=['-DLARGER_CATALOG',f'-DFAKE_GROUPS={overflow_groups}']
        end=2*overflow_groups
        if end:
            extra=''.join(extra.splitlines(keepends=True)[:-end])
            extra+=''.join('{{U"Fixture",U"测试"},21,%d,0,0,%d},\n'%(240+i,k) for i in range(overflow_groups) for k in (0,1))
            rows-=overflow_groups
    (work/"expansion_catalog.inc").write_text(extra,encoding="utf-8")
    obj=work/f"test-{label}.obj"; dll=work/f"test-{label}.dll"
    subprocess.run([zig,"cc","-target","x86_64-windows-msvc","-O2","-ffreestanding","-fno-builtin","-fno-stack-protector",
                    "-I",str(work),"-I",str(panel),*flags,f"-DEXPECTED_RECORDS={records}",f"-DEXPECTED_ROWS={rows}",
                    "-c",str(SOURCE/"navigation_contract.c"),"-o",str(obj)],env=env,check=True)
    subprocess.run([zig,"lld-link",str(obj),"/dll","/noentry","/nodefaultlib",f"/out:{dll}"],env=env,check=True)
    library=ctypes.CDLL(str(dll)); result=library.run()
    assert result==0,(ext,result)
    out.append({"input":label,"records":records,"ordinaryRowsAcrossSystems":rows,"passed":True,
                "sections":60 if label=="registered" else None,
                "relatedRoundTrips":120 if label=="registered" else None,"geometryCases":23*27*2,
                "navigationAndFavorites":True,"groupAggregation":True,"seedFiltering":True})
print(json.dumps(out))
(out_dir/"navigation-verification.json").write_text(json.dumps({"legacyIdentityVerified":106,"systems":23,"tests":out},indent=2)+"\n")
