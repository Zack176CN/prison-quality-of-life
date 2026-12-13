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
               NativeChangeTerrain=0x605740,IsWallMaterial=0x60A800,
               NativeCookerDefinition=0x603C90,ObjectDefinitionCount=0xE085CC,NativeCookerRoom=0x7E0A50,
               NativeCookKitchenSlot=0x50AE20,NativeCookRestaurantSlot=0x50B370,NativeGrantLimit=0x5CDB40,
               NativeRevaluePrison=0x5A1D70,NativeGrantObjective=0x5CDA80,NativeCompleteGrantObjective=0x676030,
               EconomyLanguageLibrary=0xD57880,EconomyTranslate=0x11DBB0,WaitForEconomyUpdate=0x185390,
               NativeProcessorWork=0x6CFD20,NativeNewProductionObject=0x7DAC00,NativeRegisterProductionObject=0x7BAAF0,
               EconomyRoomDefinitions=0xDECCB0,EconomyRoomCount=0xDECCFC,NativeRoomHasRequiredObject=0x6F2EB0,
               NativeRoomIsIndoor=0x6F3410,NativeRoomIsOutdoor=0x6F34C0,
               NativeRoomGrade=0x6F6D00,NativeMaxRoomGrade=0x6F9D80,NativeRefreshRoomGrade=0x7B3430,
               FreeEconomy=0x8F2614,NativeWorkshopExportPrice=0x6039E0,
               NativeStaffJobWalk=0x532FD0,NativeTakeJobCargo=0x543990,NativeStockReservation=0x7A02D0,
               NativeStaffCanOccupy=0x533FF0,
               NativeMoveStockReferences=0x503520,NativeMoveJobReferences=0x7A5940,NativeStockTile=0x17FF00,
               EconomyWorkshopRecipes=0xDF7CA0,EconomyWorkshopRecipeCount=0xDF7CAC,NativeManufactured=0x6D7350,
               NativeRoomJobs=0x7164D0,NativeSectorWorkRoom=0x715F10)
EXPORTS = ('SaveEconomySettings','LoadEconomySettings','CheatEconomyActive','CheatEconomyRule','EconomyTransaction','EconomyYield','EconomyGrowth','EconomyProtect',
           'EconomyGrant','EconomyWorkRate','EconomyFarmStack','EconomyFarmDose','EconomyInfiniteStock',
           'EconomyWallProtected','EconomyHazardTerrain','EconomyDailyExpenses','EconomyFinalTax','EconomyLoanLimit',
           'EconomyCookTick','EconomyFinishMeal','EconomyGrantLimit','EconomyValuation','EconomySaleQuote','CheatGrantName',
           'EconomyWorkshopWork','EconomyWorkshopOutput','EconomyWorkshopFurniture','CheatRoomName',
           'EconomyRoomHasObject','EconomyRoomIsIndoor','EconomyRoomIsOutdoor','EconomyCellGrade','EconomyRoomJobLimit',
           'EconomyMergeWorkshopOutput','EconomySellStackOutput','EconomySellLooseOutput','EconomyFinishWorkshopObject',
           'EconomyFreeWorkshopInput','EconomyManufactured','EconomyStaffJobWalk','EconomyTakeJobCargo','EconomyVoluntaryResignation',
           'EconomyScheduledJobLimit','EconomyStaffHealthDelta','EconomyKeepWorkshopStock')


def relative(op, origin, target):
    return op + struct.pack('<i', target - origin - len(op) - 4)


def prepare(image, exports=None):
    bindings = SYMBOLS | {key: image.add_zeroed_state(size) for key,size in
                           (('EconomyRules',8),('EconomyWorld',8),('EconomyTreeFactor',4),('EconomyClockLocked',4),
                            ('EconomyInterestFactor',8))}
    # Four byte flags share the already allocated four-byte clock slot.
    bindings['EconomyIndoorPlacement']=bindings['EconomyClockLocked']+1
    bindings['EconomyOutdoorPlacement']=bindings['EconomyClockLocked']+2
    bindings['EconomyFreeLand']=bindings['EconomyClockLocked']+3
    proc = link_payload(image,json.loads((HERE/'rules.json').read_text(encoding='utf-8')),bindings)
    from ..cheat_persistence.feature import register
    register(image, proc['SaveEconomySettings'], proc['LoadEconomySettings'])
    image.cheat_reset_slots = getattr(image, 'cheat_reset_slots', []) + [bindings['EconomyWorld']]
    from .materials import prepare as preserve_materials
    proc.update(preserve_materials(image,proc))

    def hook(site, stock, generator, *, leaf=False):
        expected = bytes.fromhex(stock)
        def make(origin):
            body = generator(origin)
            return body + near_jump(origin+len(body),site+len(expected))
        entry=image.add_code(make,unwind_from=None if leaf else site)
        image.patch(site,expected,near_jump(site,entry).ljust(len(expected),b'\x90'))

    def world_init(origin):
        out=bytearray()
        for key,value in (('EconomyWorld',0),('EconomyTreeFactor',0x3f800000),('EconomyClockLocked',0)):
            prefix=b'\x48\xc7\x05' if key=='EconomyWorld' else b'\xc7\x05'
            out+=relative(prefix,origin+len(out)+4,bindings[key])+struct.pack('<I',value)
        out+=relative(b'\xc7\x05',origin+len(out)+4,bindings['EconomyInterestFactor']+4)+bytes(4)
        return out+bytes.fromhex('4889776844897770')
    hook(0x7B989B,'4889776844897770',world_init)

    site=0x5459BA
    image.patch(site,relative(b'\xe8',site,SYMBOLS['NativeStaffJobWalk']),
                relative(b'\xe8',site,proc['EconomyStaffJobWalk']))
    # The accepted WorkQueue job stays in nonvolatile RSI while the native
    # worker picks up a physical stack. R9 is free at this three-argument call.
    hook(0x54539E,'e8ede5ffff',lambda o: bytes.fromhex('4c8bce')+
         relative(b'\xe8',o+3,proc['EconomyTakeJobCargo']))
    hook(0x659FF2,'c6876503000001',lambda o: bytes.fromhex('488bcf')+
         relative(b'\xe8',o+3,proc['EconomyVoluntaryResignation']))

    # The two reports and the world updater use the same real grading function.
    for site in (0x1D1612,0x1E462E,0x7B349C):
        image.patch(site,relative(b'\xe8',site,SYMBOLS['NativeRoomGrade']),
                    relative(b'\xe8',site,proc['EconomyCellGrade']))

    # Only rooms that pass the native work, research and special facility
    # requirements reach the shared capacity clamp. R10D is its zero floor.
    def job_cap(o):
        body=bytes.fromhex('8bca')
        body+=relative(b'\xe8',o+len(body),proc['EconomyRoomJobLimit'])
        # Stock callers use EAX (int32). Reserve bit 32 for the maintenance
        # reader to distinguish a qualified room of zero area-based capacity.
        body+=bytes.fromhex('8bd04533d285c0750eb80100000048c1e020')
        body+=relative(b'\xe9',o+len(body),0x7165F7)
        body+=bytes.fromhex('83fa64')
        return body+relative(bytes.fromhex('0f8e'),o+len(body),0x7166AB)
    hook(0x7165E5,'83fa640f8ebd000000',job_cap)
    image.patch(0x700175,relative(b'\xe8',0x700175,0x7164D0),relative(b'\xe8',0x700175,proc['EconomyScheduledJobLimit']))

    def medical_action(o):
        # The medical rules module optionally scales the delta at 0x54688D.
        # Our preceding stock multiplication is disjoint and both factors compose.
        body=relative(bytes.fromhex('f30f593d'),o,0x546885+8+0x5D4963)
        body+=bytes.fromhex('488bcf0f28cf')
        body+=relative(b'\xe8',o+len(body),proc['EconomyStaffHealthDelta'])
        return body+bytes.fromhex('0f28f8')
    hook(0x546885,'f30f593d63495d00',medical_action)

    # The native menu uses R13D for its visible quote, affordability check and
    # confirmation. The resize operation keeps its charge in a stack local
    # before rebuilding the world, then skips the transaction when it is zero.
    def land_price(origin, original, zero):
        test=relative(b'\x80\x3d',origin+len(original)+1,bindings['EconomyFreeLand'])+b'\x00'
        return original+test+bytes((0x74,len(zero)))+zero
    for site, raw, zero in ((0x1CD078,'448be84433ea442bea','4533ed'),
                            (0x18DD75,'8bd833da2bda','33db')):
        stock=bytes.fromhex(raw)
        hook(site,raw,lambda o,s=stock,z=bytes.fromhex(zero): land_price(o,s,z),leaf=True)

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

    def expenses(o):
        body = bytes.fromhex('498bcf')  # RCX = finance ledger, R15 survives the callback.
        return body + relative(b'\xe8',o+len(body),proc['EconomyDailyExpenses']) + bytes.fromhex('41c7874c01000000000000')
    hook(0x59F70A,'41c7874c01000000000000',expenses)

    def tax(o):
        body = bytes.fromhex('498bcc')  # RCX = R12; the native function next initializes XMM0.
        body += relative(b'\xe8',o+len(body),proc['EconomyFinalTax'])
        return body + relative(bytes.fromhex('f30f1005'),o+len(body),0xB1BF30)
    hook(0x59F942,'f30f1005e6c55700',tax)

    # Both successful rating branches return rating squared times $2500. The
    # stock missing-research branch still returns zero before reaching either.
    def loan_limit(o):
        body=bytes.fromhex('8bd0488bcb')
        return body+relative(b'\xe8',o+len(body),proc['EconomyLoanLimit'])
    for site in (0x5A10E1,0x5A10F7):
        hook(site,'69c0c4090000',loan_limit)

    # The first three uses show the bank's effective interest. The fourth
    # recomputes principal on a missed payment. Other stock uses of 5% stay local.
    def interest(o,prefix):
        check=relative(bytes.fromhex('833d'),o+1,bindings['EconomyInterestFactor']+4)+b'\x00'
        custom=relative(prefix,o+len(check)+2,bindings['EconomyInterestFactor'])
        stock=relative(prefix,o+len(check)+2+len(custom)+2,0xB1B600)
        return check+bytes((0x74,len(custom)+2))+custom+bytes((0xeb,len(stock)))+stock
    for site, prefix in ((0x2FF847,'f20f5905'),(0x2FF8FE,'f20f1035'),
                         (0x300888,'f20f5905'),(0x5A14A2,'f20f5905')):
        op=bytes.fromhex(prefix)
        hook(site,relative(op,site,0xB1B600).hex(),lambda o,p=op: interest(o,p),leaf=site==0x5A14A2)

    # The acceptance check and the two availability controls share this cap.
    # The report's separate localized caption only has keys for the native 2/3.
    for site in (0x304913,0x3052F0,0x5CDD8F):
        image.patch(site,relative(b'\xe8',site,SYMBOLS['NativeGrantLimit']),
                    relative(b'\xe8',site,proc['EconomyGrantLimit']))

    # Sale payout and the share market both consume the real computed ledger value.
    def valuation(o):
        body=bytes.fromhex('8bd0488bcb')
        return body+relative(b'\xe8',o+len(body),proc['EconomyValuation'])+bytes.fromhex('4c8d9c2480000000')
    hook(0x5A22CD,'8943644c8d9c2480000000',valuation)
    # Use the native transfer's ordering of floating point operations for an
    # adjusted valuation, including rounding and large ownership products.
    hook(0x367EA0,'8b81340800000faf8124080000660f6ec00f5bc0f30f5905f8327b00f3440f2cf8',
         lambda o: relative(b'\xe8',o,proc['EconomySaleQuote'])+bytes.fromhex('448bf8'))

    # Skip only the two stock writes to TimeWithoutIncident; the rest of the
    # incident update, including all event state and penalties, runs normally.
    def clock_write(o, stock):
        check = relative(bytes.fromhex('803d'),o+1,bindings['EconomyClockLocked']) + b'\x00'
        return check + bytes((0x75,len(stock))) + stock
    for site, stock in ((0x612E8E,'f30f118394000000'),(0x613126,'4489ab94000000')):
        hook(site,stock,lambda o, code=bytes.fromhex(stock): clock_write(o,code))

    def cooking(o):
        body=bytes.fromhex('488bcb0f28ce')
        body+=relative(b'\xe8',o+len(body),proc['EconomyCookTick'])+bytes.fromhex('84c0')
        body+=relative(b'\x0f\x85',o+len(body),0x50B7A9)
        return body+bytes.fromhex('f30f109350020000')
    hook(0x50B723,'f30f109350020000',cooking)
    hook(0x50B108,'c7833802000055000000',
         lambda o: bytes.fromhex('488bcb')+relative(b'\xe8',o+3,proc['EconomyFinishMeal']))

    # The native processor already resolved its active work-order pointer into
    # this local. Let the rate check the physical operator of this very machine.
    hook(0x6CEFC9,'e8520d0000',lambda o: bytes.fromhex('4c8b4d87')+
         relative(b'\xe8',o+4,proc['EconomyWorkshopWork']))

    for site,stock,wrapped in ((0x6F7E87,'NativeRoomHasRequiredObject','EconomyRoomHasObject'),
                               (0x6F7E91,'NativeRoomIsIndoor','EconomyRoomIsIndoor'),
                               (0x6F7E9B,'NativeRoomIsOutdoor','EconomyRoomIsOutdoor')):
        image.patch(site,relative(b'\xe8',site,SYMBOLS[stock]),relative(b'\xe8',site,proc[wrapped]))

    # Manager-local object placement reads the definition's IndoorOutdoor enum.
    # Leave its other footprint, collision, utility and terrain checks intact.
    def effective_location(o,stock):
        body=bytearray(stock)
        for value,flag in ((1,'EconomyOutdoorPlacement'),(2,'EconomyIndoorPlacement')):
            body.extend(bytes((0x83,0xf8,value,0x75,11)))
            body.extend(relative(bytes.fromhex('803d'),o+len(body)+1,bindings[flag])+b'\0')
            body.extend(bytes.fromhex('740231c0'))
        return body
    for site,code in ((0x4BF338,'8b801c010000'),(0x4D8E04,'8b821c010000')):
        hook(site,code,lambda o,c=bytes.fromhex(code):effective_location(o,c))

    def skip_location(o,requirement,target,stock):
        flag='EconomyIndoorPlacement' if requirement==2 else 'EconomyOutdoorPlacement'
        check=relative(bytes.fromhex('803d'),o+1,bindings[flag])+b'\0'
        return check+relative(bytes.fromhex('0f85'),o+len(check),target)+stock
    for site,code,requirement,target in ((0x4C6001,'83be1c01000002',2,0x4C6024),
            (0x4C600C,'83be1c01000001',1,0x4C6024),(0x4D8C4A,'83bb1c01000002',2,0x4D8C78),
            (0x4D8C53,'83bb1c01000001',1,0x4D8C78),(0x4CE1AD,'4183b91c01000001',1,0x4CE1B7)):
        hook(site,code,lambda o,r=requirement,t=target,c=bytes.fromhex(code):skip_location(o,r,t,c))

    def produced(o,before,after):
        # ESI is the actual output type returned by the selected recipe.
        body=bytes.fromhex(before+'448bc6')
        return body+relative(b'\xe8',o+len(body),proc['EconomyWorkshopOutput'])+bytes.fromhex(after)
    # Stack merge, first stack, and native randomized loose outputs use the
    # effective count for both actual inventory and the manufactured statistic.
    hook(0x6CF460,'448b7567418bd6',
         lambda o:produced(o,'8b5567488bcf','448bf08bd0'))
    hook(0x6CF608,'448b75674489b03c020000',
         lambda o:produced(o,'8b5567488bcf','448bf0488bc34489b03c020000'))
    hook(0x6CF312,'8b442438894567',
         lambda o:produced(o,'8b542438488bcf','894567'))
    def output_call(o,moves,name):
        body=bytes.fromhex(moves)
        return body+relative(b'\xe8',o+len(body),proc[name])

    # R15 normally holds the real work-in-progress object for this frame.
    # For a waived recipe a negative value encodes only its input definition.
    # The native function reads kind, subtype and the consumed flag; all three
    # accesses below explicitly distinguish this value from a real pointer.
    def free_input(o):
        body=bytes.fromhex('4d85ff')
        # Complete an already committed physical workpiece. A selected
        # multi-unit recipe no longer removes extra units from its input stack.
        fallback=lambda here: bytes.fromhex('4885db')+relative(b'\x0f\x84',here+3,0x6CEFE1)+near_jump(here+9,0x6CEFD3)
        origin=o+len(body)+2
        stock=output_call(origin,'488bcf498bd74c8bc3','EconomyKeepWorkshopStock')
        stock+=bytes.fromhex('84c0740233db')
        stock+=fallback(origin+len(stock))
        body+=bytes((0x74,len(stock)))+stock
        body+=output_call(o+len(body),'488bcf498bd54c8bc3','EconomyFreeWorkshopInput')
        body+=bytes.fromhex('85c0')
        stock=fallback(o+len(body)+2)
        body+=bytes((0x79,len(stock)))+stock
        body+=bytes.fromhex('8bd033db448bf849f7d7')
        return body+near_jump(o+len(body),0x6CEFEF)
    hook(0x6CEFCE,'4885db740e',free_input)

    def input_field(actual,configured):
        return bytes.fromhex('4d85ff')+bytes((0x78,len(actual)+2))+actual+bytes((0xeb,len(configured)))+configured
    def input_product(o):
        body=bytes.fromhex('4885db')
        body+=relative(b'\x0f\x85',o+len(body),0x6CF2E8)
        body+=input_field(bytes.fromhex('418b5740'),bytes.fromhex('418bd7f7d2'))
        return body+near_jump(o+len(body),0x6CF2F4)
    hook(0x6CF2E3,'4885db7408',input_product)
    hook(0x6CF544,'49635740418bce',lambda o:
         input_field(bytes.fromhex('49635740'),bytes.fromhex('418bd7f7d2'))+bytes.fromhex('418bce'))
    hook(0x6CF598,'418b4744894344',lambda o:
         input_field(bytes.fromhex('418b4744'),bytes.fromhex('33c0'))+bytes.fromhex('894344'))
    hook(0x6CF64C,'41c6476c01',lambda o:
         bytes.fromhex('4d85ff780541c6476c01'))
    hook(0x6CF675,'e8d67c0000',lambda o:output_call(o,'4c8bcf','EconomyManufactured'))

    hook(0x6CF46A,'e8a1a60500',lambda o:output_call(o,'4c8bc7','EconomyMergeWorkshopOutput'))
    hook(0x6CF437,'e8b4b60e00',lambda o:output_call(o,'4c8bcf','EconomySellLooseOutput'))
    hook(0x6CF641,'ff9080000000',lambda o:output_call(o,'','EconomySellStackOutput'))
    # All randomized loose outputs have been handled individually. The last
    # pointer may already have been retired by a successful native sale.
    hook(0x6CF446,'e984010000',lambda o:bytes.fromhex('448b7567')+near_jump(o+4,0x6CF64C))
    def furniture(o):
        before=bytes.fromhex('448b4567488bd3488bcf')
        body=before+relative(b'\xe8',o+len(before),proc['EconomyFinishWorkshopObject'])+bytes.fromhex('448bf0')
        return body+near_jump(o+len(body),0x6CF64C)
    # Keep the actual first product alive until all packed copies are constructed.
    hook(0x6CF5B9,'488b07488d5338',furniture)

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
