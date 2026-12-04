"""Verify the shipped source snapshot and full-history catalog; no game or network needed."""
import hashlib
import json
from pathlib import Path
root=Path(__file__).resolve().parents[1]
proof=json.loads((root/'docs/release-1.6.16-provenance.json').read_bytes())
sha=lambda path:hashlib.sha256(path.read_bytes()).hexdigest()
for name,expected in proof['behaviorSourceHashes'].items():
    expected=proof['packagingOverrides'].get(name,expected)
    assert sha(root/name)==expected, f'Source mismatch: {name}'
for name,expected in proof['packagingOverrides'].items():
    assert sha(root/name)==expected, f'Packaging mismatch: {name}'
packed=root/'catalog/releases/v1.6.16.qcp'
assert sha(packed)==proof['packedSha256']
assert packed.stat().st_size==proof['packedBytes']
raw=root/'catalog/patches.json'
assert sha(raw)==proof['canonicalSha256'], 'Run tools/Restore-ReleaseCatalog.ps1 first'
assert raw.stat().st_size==proof['canonicalBytes']
data=json.loads(raw.read_bytes())
assert len(data['builds'])==3
assert len(data['previousCatalogs'])==10 and data['previousCatalog']
for build in data['builds']:
    assert len(build['previousNativeEnhancementLayouts'])==42
    assert len(build['previousCropLogisticsLayouts'])==20
print(json.dumps({'sourceSnapshotMatches':True,'canonicalSha256':sha(raw),'allHistoricalCatalogsPreserved':True}))
