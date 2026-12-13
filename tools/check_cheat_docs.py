"""Compare the bilingual indexes and manager help with the compiled panel's inputs."""
from pathlib import Path
import re
from check_cheat_systems import ROOT, check, load, require


def verify():
    systems, actions, groups = check()
    records = re.findall(r'\{\{U"([^"]+)", U"([^"]+)"\}, (\d+),', load('catalog.inc'))
    require(len(records) == 106, 'legacy index count')
    fields = sum(len(a['options']) for a in actions.values())
    size = fields + len(records)
    sizes = re.findall(r'(\d+),\s*Group\w+,\s*\{', load('grouped_ui.inc'))
    require(len(sizes) == groups, 'unexpected grouping format')
    ordinary = size - sum(int(n)-1 for n in sizes)
    guide = (ROOT/'docs/engineering/cheat-expansion.md').read_text(encoding='utf-8')
    for n in range(1, len(actions)+1):
        action = actions[n+57]
        zh = [s for s in guide.splitlines() if s.startswith(f'| {n:02d} ') and not s.startswith(f'| {n:02d} |')]
        en = [s for s in guide.splitlines() if s.startswith(f'| {n:02d} |')]
        require(len(zh) == len(en) == 1, f'index row {n}')
        opts = action['options']
        cats = '、'.join(dict.fromkeys(systems[f[0]][1] for f in opts))
        require(f'| {cats} | ' + '、'.join(f[-1] for f in opts) + ' |' in zh[0], f'Chinese fields {n}')
        require(f'| {action["en"]} | ' + ', '.join(f[-2] for f in opts) + ' |' in en[0], f'English fields {n}')
    for lang, doc in enumerate(('README.en.md','README.md')):
        text = (ROOT/doc).read_text(encoding='utf-8-sig')
        versions = re.findall(r"^## (\d+\.\d+\.\d+) (?:本地测试版|local test build)", text, re.M)
        require(len(versions) == len(set(versions)), f"duplicate local build headings in {doc}")
        require((f'{fields} new fields', f'{fields} 个字段')[lang] in text, f'stale expansion count in {doc}')
        require('docs/engineering/cheat-expansion.md' in text, f'missing expansion link {doc}')
        expected = (f'{len(systems)} categories and {ordinary} entries', f'{len(systems)} 个分类、{ordinary} 个功能入口')
        require(expected[lang] in text and str(size) in text, f'count mismatch in {doc}')
        for idx, record in enumerate(records, 1):
            category = systems[int(record[2])][lang]
            title = record[lang]
            require(f'| {idx} | {category} → {title} |' in text, f'{doc} category or title at {idx}')
    help_text = (ROOT/'app/FeatureHelp.cs').read_text(encoding='utf-8-sig')
    require(f'{len(systems)} systems' in help_text and f'{len(systems)} 个系统' in help_text, 'stale manager help')
    print(f'PASS documentation for {size} fields, {ordinary} rows, both languages')


if __name__ == '__main__':
    verify()
