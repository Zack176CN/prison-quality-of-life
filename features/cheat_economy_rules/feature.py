"""Finance, construction and farming rules in the single-player simulation."""
import json
from pathlib import Path
import struct

from ..cheat_panel.services import link_payload
from patch_image import near_jump

HERE = Path(__file__).parent
SYMBOLS = dict(InsertSaveProperty=0x1610E0, FindSaveProperty=0x161040, Game=0xD57900, AllocateEconomy=0x8F261C, AddTransaction=0x5A0410,
               NativeGrowth=0x591BF0, NativeCompostFactor=0xB1B5C8, NativePremiumFactor=0xB1B6A4,
               ResolveEconomyObject=0x7BADC0, IsDoorKind=0x7DD6B0, IsUtilityBuildItem=0x1F4E70,
               CanRepair=0x7DE580, IsObjectMenuItem=0x22E530,NativeWorkRate=0x7AD040,
               NativeChangeStack=0x729B10, NativeRemoveStock=0x7BAC70,
               NativeChangeTerrain=0x605740,IsWallMaterial=0x60A800)
EXPORTS = ('SaveEconomySettings','LoadEconomySettings','CheatEconomyActive','CheatEconomyRule','EconomyTransaction','EconomyYield','EconomyGrowth','EconomyProtect',
           'EconomyGrant','EconomyWorkRate','EconomyFarmStack','EconomyFarmDose','EconomyInfiniteStock',
           'EconomyWallProtected','EconomyHazardTerrain')


def relative(op, origin, target):
    return op + struct.pack('<i', target - origin - len(op) - 4)


def prepare(image, exports=None):
    bindings = SYMBOLS | {key: image.add_zeroed_state(size) for key,size in
                           (('EconomyRules',8),('EconomyWorld',8),('EconomyTreeFactor',4))}
    proc = link_payload(image,json.loads((HERE/'rules.json').read_text(encoding='utf-8')),bindings)
    from ..cheat_persistence.feature import register
    register(image, proc['SaveEconomySettings'], proc['LoadEconomySettings'])
    image.cheat_reset_slots = getattr(image, 'cheat_reset_slots', []) + [bindings['EconomyWorld']]
    from .materials import prepare as preserve_materials
    proc.update(preserve_materials(image,proc))

    def hook(site, stock, generator):
        expected = bytes.fromhex(stock)
        def make(origin):
            body = generator(origin)
            return body + near_jump(origin+len(body),site+len(expected))
        entry=image.add_code(make,unwind_from=site)
        image.patch(site,expected,near_jump(site,entry).ljust(len(expected),b'\x90'))

    def world_init(origin):
        out=bytearray()
        for key,value in (('EconomyWorld',0),('EconomyTreeFactor',0x3f800000)):
            prefix=b'\x48\xc7\x05' if key=='EconomyWorld' else b'\xc7\x05'
            out+=relative(prefix,origin+len(out)+4,bindings[key])+struct.pack('<I',value)
        return out+bytes.fromhex('4889776844897770')
    hook(0x7B989B,'4889776844897770',world_init)

    # The transaction's nonvolatile registers retain the ledger, key and logging flags.
    hook(0x5A04C0,'660f6ef30f5bf60f28c6f30f584130f30f114130',
         lambda o: relative(b'\xe8',o,proc['EconomyTransaction'])+
         bytes.fromhex('8bd88bd0498bcc4d8bc7660f6ef30f5bf6'))
    # Category zero is the federal daily grant. The native campaign override to
    # 3,000 has already run. Other cash-flow components are accounted separately.
    def daily(o):
        body=bytearray.fromhex('498bcc')
        body+=relative(b'\xe8',o+len(body),proc['EconomyGrant'])
        return body+relative(b'\x48\x8b\x05',o+len(body),SYMBOLS['Game'])
    hook(0x59F3DC,'488b051d857b00',daily)

    def yield_units(o):
        body=bytearray.fromhex('8bd1488bcb')
        body+=relative(b'\xe8',o+len(body),proc['EconomyYield'])
        return body+bytes.fromhex('898378020000488d9380020000')
    hook(0x592C75,'898b78020000',yield_units)
    site=0x591165
    image.patch(site,relative(b'\xe8',site,SYMBOLS['NativeGrowth']),relative(b'\xe8',site,proc['EconomyGrowth']))
    site=0x7A948B
    image.patch(site,relative(b'\xe8',site,SYMBOLS['NativeWorkRate']),relative(b'\xe8',site,proc['EconomyWorkRate']))

    # Scale only the tick used for natural growth, after the original WorldObject::Update.
    # The same delta feeds both normal growth and the Forestry research bonus.
    def tree(o):
        body=relative(b'\xf3\x0f\x59\x35',o,bindings['EconomyTreeFactor'])
        return body+bytes.fromhex('f30f108338020000')
    hook(0x745A1C,'f30f108338020000',tree)

    # WorldObject::Damage has already rejected indestructible definitions.
    # Retain attacker, damage, and stock RCX across our category predicate.
    def damage(o):
        body=bytearray.fromhex('4c894424484c894c2450f30f114c24584c8bc3')
        body+=relative(b'\xe8',o+len(body),proc['EconomyProtect'])
        body+=bytes.fromhex('84c04c8b4424484c8b4c2450f30f104c2458488bcf')
        body+=relative(b'\x0f\x85',o+len(body),0x7DA45B)
        body+=bytes.fromhex('f30f104168')
        return body+relative(b'\xf3\x0f\x10\x15',o+len(body),0xB1B464)
    hook(0x7DA1F2,'f30f104168f30f101565123400',damage)
    def fire(o):
        body=bytearray.fromhex('488bce')
        body+=relative(b'\xe8',o+len(body),proc['EconomyWallProtected'])
        body+=b'\x84\xc0'
        body+=relative(b'\x0f\x85',o+len(body),0x5A5A73)
        return body+bytes.fromhex('f30f108f40020000')
    hook(0x5A5804,'f30f108f40020000',fire)
    # Isolate destructive events from player-issued construction and demolition.
    # Electrical explosion, subsidence, fence chewing and lightning strike.
    for site in (0x56D780,0x56F709,0x56F765,0x56F835,0x646D25,0x77C003):
        image.patch(site,relative(b'\xe8',site,SYMBOLS['NativeChangeTerrain']),
                    relative(b'\xe8',site,proc['EconomyHazardTerrain']))
    if exports is not None:
        exports.update(proc)
    return proc['CheatEconomyRule']


def connect_supplies(image, linked, sources):
    """Redirect consumption only after successful spraying or sowing. Hauling keeps its stock transfers."""
    for site_key,old,new in (
            ('SeedSpendSite','NativeChangeStack','EconomyFarmStack'),
            ('FertilizerStackSpendSite','NativeChangeStack','EconomyFarmStack'),
            ('LooseFertilizerSpendSite','NativeRemoveStock','EconomyFarmDose')):
        if site_key not in sources:
            continue
        site=sources[site_key]
        offset=site-image.new_section_rva
        original=relative(b'\xe8',site,SYMBOLS[old])
        if offset<0 or image.payload[offset:offset+5] != original:
            raise ValueError(f'Unexpected {site_key} call during cheat composition')
        image.payload[offset:offset+5]=relative(b'\xe8',site,linked[new])
    if 'ShedCheckoutCompletionSite' in sources:
        from .materials import connect_shed
        connect_shed(image, sources['ShedCheckoutCompletionSite'], sources['NativeShedCheckoutCompletion'],
                     linked['MaterialsKeepShedInput'])


if __name__=='__main__':
    import sys
    from ..multicore_circuits.build_thunks import export
    payload=export(Path(sys.argv[1]).read_bytes(),EXPORTS)
    (HERE/'rules.json').write_text(json.dumps(payload,indent=2)+'\n',encoding='utf-8')
