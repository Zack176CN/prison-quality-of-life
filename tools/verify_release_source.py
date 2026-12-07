"""Verify the 1.6.17 source snapshot and full-history catalog; no game or network needed."""
import hashlib
import json
from pathlib import Path

root = Path(__file__).resolve().parents[1]
proof = json.loads((root / 'docs/release-1.6.17-provenance.json').read_bytes())
assert proof['version'] == '1.6.17'
sha = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()
for group in ('behaviorSourceHashes', 'packagingOverrides', 'payloadHashes', 'legacyCatalogHashes', 'toolHashes'):
    for name, expected in proof[group].items():
        expected = proof['packagingOverrides'].get(name, expected)
        assert sha(root / name) == expected, f'Source mismatch: {name}'
for version, previous in proof['retainedReleases'].items():
    assert sha(root / f'catalog/releases/v{version}.qcp') == previous['packedSha256']
    assert sha(root / f'docs/release-{version}-provenance.json') == previous['provenanceSha256']
packed = root / 'catalog/releases/v1.6.17.qcp'
assert sha(packed) == proof['packedSha256']
assert packed.stat().st_size == proof['packedBytes']
raw = root / 'catalog/patches.json'
assert raw.exists(), 'Run tools/Restore-ReleaseCatalog.ps1 first'
assert sha(raw) == proof['canonicalSha256'], 'Restored catalog checksum mismatch'
assert raw.stat().st_size == proof['canonicalBytes']
data = json.loads(raw.read_bytes())
counts = proof['historicalCatalogCounts']
assert len(data['builds']) == counts['builds']
assert len(data['previousCatalogs']) == counts['previousCatalogs'] and data['previousCatalog']
for build in data['builds']:
    previous = counts['perSource'][build['sourceSha256']]
    assert len(build['previousNativeEnhancementLayouts']) == previous['nativeEnhancementLayouts']
    assert len(build['previousCropLogisticsLayouts']) == previous['cropLogisticsLayouts']
    assert build['nativeEnhancementLayout']['allFeaturesSha256'] == proof['nativeImageHashes'][build['sourceSha256']]['allEnabled']
print(json.dumps({'version': proof['version'], 'sourceSnapshotMatches': True,
                  'canonicalSha256': sha(raw), 'allHistoricalCatalogsPreserved': True}))
