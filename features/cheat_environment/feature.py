"""Native environment actions and the reversible map visibility override."""

import json
from pathlib import Path
import struct

from features.cheat_panel.services import link_payload


HERE = Path(__file__).resolve().parent
AVAILABLE = (20, 21, 22, 23, 24, 25)
EXTENDED_AVAILABLE = (76, 77, 78, 79, 80, 81, 82, 83, 86, 87, 88, 89, 106, 107, 108, 115, 116, 117, 118, 144, 145, 146, 147, 148, 149, 150, 151)
ENTRY = 'CheatEnvironment'
STATE_SIZE = 80
FOG_GATE = 0x7D15E4
FOG_STOCK = bytes.fromhex('80 b9 a0 47 00 00 00')
EVENT_GATE = 0x57B1B1
EVENT_STOCK = bytes.fromhex('f3 0f 10 4f 30 f3 0f 5c ce')
WEATHER_GATE = 0x77A171
WEATHER_STOCK = bytes.fromhex('48 8b 11 41 0f 28 c8 ff 52 08')
WORLD_INITIALIZE = 0x7B987F
WORLD_INITIALIZE_STOCK = bytes.fromhex('c6 87 f8 45 00 00 00')
SAVE_SITES = (0x184E2C, 0x18B01E, 0x18F0EA, 0x248606, 0x248D25, 0x265FBD, 0x3B7D06)
SYMBOLS = {
    'InsertSaveProperty': 0x1610E0, 'FindSaveProperty': 0x161040,
    'Game': 0xD57900,
    'Viewport': 0xD57868,
    'Font': 0xD57898,
    'RefreshVisibility': 0x7D15E0,
    'IsDoorKind': 0x7DD6B0,
    'ResolveObject': 0x7BADC0,
    'DoorAction': 0x1FB2A0,
    'AllocateNative': 0x8252E0,
    'ReserveEventSlots': 0x141DA0,
    'CreateNativeEvent': 0x57B840,
    'StartNativeEvent': 0x56CA20,
    'OnWeatherChanged': 0x77D380,
    'ScheduledActivity': 0x722560,
    'WaitForPrisonUpdate': 0x185390,
    'SavePrison': 0x188A90,
    'WeatherOnTheFlyTable': 0xB12240, 'WeatherForecastTable': 0xB124B8,
    'StockWeatherTemperature': 0x7839D0, 'StockForecastTemperature': 0x785110,
    'StockLightColor': 0x5F5C50, 'StockDayColor': 0xD2D9D8, 'StockNightColor': 0xD2DA08,
    'StockHotDemand': 0x76B680, 'StockWaterEdge': 0x76AEE0, 'StockPipeFreeze': 0x76A990,
    'StockTileTemperature': 0x779220, 'StockHeatCommit': 0x779180,
    'StockFinishEvent': 0x56C990, 'FreeEventAllocation': 0x8252F0,
    'StockEndBlackout': 0x576360, 'StockThawPipes': 0x76AE10,
    'StockFindTableTray': 0x71EFD0, 'CreateKitchenObject': 0x7DAC00,
    'RegisterKitchenObject': 0x7BAAF0, 'PutKitchenObject': 0x71F060, 'RemoveKitchenObject': 0x7BAC70,
    'StockClearMeals': 0x71DF30, 'StockPerishableKind': 0x5928F0,
    'StockAdjustEatingNeed': 0x6243C0,
    'StockFoodReservation': 0x7A02D0, 'ChangeFoodQuantity': 0x729B10,
    'KitchenRoom': 0x7E0A50, 'KitchenDefinition': 0x603C90,
    'KitchenSector': 0x70CE50, 'AssignedDiningRooms': 0x715600,
    'StockMentalEligibility': 0x6B9270, 'StockPrisonerBlow': 0x538180,
    'StockPrisonerDirectedBlow': 0x5381D0,
    'StockSabotageUpdate': 0x6ABD70, 'StockFightUpdate': 0x6ADAC0, 'StockDestroyUpdate': 0x6A9BA0, 'StockEndMisbehavior': 0x6AED00,
    'StockTunnelDecision': 0x631D50, 'StockTunnelCandidate': 0x648800,
    'StockTunnelMember': 0x563520, 'StockChooseEscapeVehicle': 0x6C11B0,
    'StockDispatchBasket': 0x5F0670,
    'CheatNativeFootprint': 0x7DA610,
}


def relative(opcode, origin, target):
    return opcode + struct.pack('<i', target - origin - len(opcode) - 4)


def world_gate(origin, state, field, skip, stock_bytes, resume, *, load_world=False):
    code = bytearray()
    fallbacks = []

    def branch(opcode, target):
        code.extend(relative(opcode, origin + len(code), target))

    branch(b'\x48\x8d\x05', state)
    if load_world:
        branch(b'\x4c\x8b\x1d', SYMBOLS['Game'])
        code.extend(bytes.fromhex('4d 8b 9b 98 01 00 00'))
    else:
        code.extend(bytes.fromhex('4c 8b d9'))
    for guard in (f'80 78 {field:02x} 00', '4c 3b 18', '4d 8b 93 e8 48 00 00 4c 3b 50 08',
                  '4d 8b 93 80 00 00 00 4c 3b 50 10'):
        code.extend(bytes.fromhex(guard))
        fallbacks.append(len(code))
        code.extend(b'\x00' * 6)
    branch(b'\xe9', skip)
    stock = origin + len(code)
    for index, fallback in enumerate(fallbacks):
        opcode = (b'\x0f\x84' if index == 0 else b'\x0f\x82' if index == 3 else b'\x0f\x85')
        code[fallback:fallback + 6] = relative(opcode, origin + fallback, stock)
    code.extend(stock_bytes)
    branch(b'\xe9', resume)
    return code


def render_clock(image, state, site, original, world_register, load, day, night, resume):
    def helper(at):
        code = bytearray(relative(bytes.fromhex(world_register), at, state))
        foreign = len(code)
        code.extend(bytes(6))
        code.extend(relative(b'\x80\x3d', at + len(code) + 1, state + 60) + b'\x01')
        daylight = len(code)
        code.extend(bytes(6))
        code.extend(relative(b'\x80\x3d', at + len(code) + 1, state + 60) + b'\x02')
        stock = len(code)
        code.extend(bytes(6))
        code.extend(relative(load, at + len(code), night))
        code.extend(relative(b'\xe9', at + len(code), resume))
        day_offset = len(code)
        code.extend(relative(load, at + len(code), day))
        code.extend(relative(b'\xe9', at + len(code), resume))
        original_offset = len(code)
        code.extend(original)
        code.extend(relative(b'\xe9', at + len(code), site + len(original)))
        for index, opcode, target in ((foreign, b'\x0f\x85', original_offset), (daylight, b'\x0f\x84', day_offset),
                                       (stock, b'\x0f\x85', original_offset)):
            code[index:index+6] = relative(opcode, at + index, at + target)
        return code
    gate = image.add_code(helper, unwind_from=site)
    image.patch(site, original, relative(b'\xe9', site, gate).ljust(len(original), b'\x90'))


def water_solver(image, state, site, instructions, constant, active_bytes, *, distance=0):
    # r11 is unused in WaterSystem's cell-pressure solver. The original scalar
    # instructions are rebuilt with their original constants on the fallback.
    def scalar(at):
        out = bytearray()
        for opcode in instructions:
            out.extend(relative(bytes.fromhex(opcode), at + len(out), constant))
        return out
    original = scalar(site)
    end = site + len(original)
    def hook(at):
        code = bytearray(relative(b'\x48\x83\x3d', at + 1, state) + b'\0')
        branch = [len(code)]
        code.extend(bytes(6))
        code.extend(relative(b'\x4c\x8b\x1d', at + len(code), state + 64))
        code.extend(bytes.fromhex('4d 85 db'))
        branch.append(len(code))
        code.extend(bytes(6))
        if distance:
            if distance==3:
                # This fallback pipe kind handles both grid layers. Native r9b identifies the layer.
                code.extend(bytes.fromhex('45 84 c9 74 07 41 f6 43 08 02 eb 05 41 f6 43 08 01'))
            else:
                code.extend(bytes.fromhex('41 f6 43 08')+bytes((distance,)))
            branch.append(len(code))
            code.extend(bytes(6))
        code.extend(bytes.fromhex(active_bytes))
        code.extend(relative(b'\xe9', at + len(code), end))
        fallback = at + len(code)
        for index in branch:
            code[index:index+6] = relative(b'\x0f\x84', at + index, fallback)
        code.extend(scalar(fallback))
        return code + relative(b'\xe9', at + len(code), end)
    gate = image.add_code(hook, unwind_from=site)
    image.patch(site, original, relative(b'\xe9', site, gate).ljust(len(original), b'\x90'))


def prepare(image, exports=None):
    state = image.add_zeroed_state(STATE_SIZE)
    # Use the selected destination sector with the native bed/room enumeration
    # and its usual stock, job, and bed occupancy checks. RBX remains the basket.
    def issue_from_sector(at):
        prologue=bytes.fromhex('40 53 48 81 ec 80 00 00 00 48 c7 44 24 20 fe ff ff ff 48 8b d9')
        if image.read(0x5EEF10,len(prologue))!=prologue:
            raise ValueError('Unsupported laundry sector dispatch prologue')
        body=prologue+bytes.fromhex('48 8b c2')
        body+=relative(bytes.fromhex('4c 8b 1d'),at+len(body),SYMBOLS['Game'])
        body+=bytes.fromhex('4d 8b 9b 98 01 00 00')
        return body+relative(b'\xe9',at+len(body),0x5EEF4A)
    issue=image.add_code(issue_from_sector,unwind_from=0x5EEF10)
    payload = json.loads((HERE / 'environment.json').read_text(encoding='utf-8'))
    symbols = link_payload(image, payload, SYMBOLS | {'CheatEnvironmentState': state,'StockIssueUniformsInSector':issue})
    def new_event(at):
        body=bytes.fromhex('48 8b cb')
        body+=relative(b'\xe8',at+len(body),symbols['NewEventIdentity'])
        body+=bytes.fromhex('48 8b 5c 24 30')
        return body+relative(b'\xe9',at+len(body),0x57B8FB)
    gate=image.add_code(new_event,unwind_from=0x57B8F3)
    image.patch(0x57B8F3,bytes.fromhex('48 8b c3 48 8b 5c 24 30'),relative(b'\xe9',0x57B8F3,gate)+b'\x90'*3)
    for sites, native, helper in (
        ((0x65FDD5, 0x6F72DF, 0x7214DC, 0x76CA36), 'StockHotDemand', 'HotWaterDemand'),
        ((0x76CA19, 0x76CB0D, 0x76CB7B), 'StockWaterEdge', 'SourceWaterEdge'),
        ((0x57653E,), 'StockPipeFreeze', 'PipeFreeze'),
        ((0x71D72E,0x71D95E), 'StockFindTableTray', 'CleanServingTray'),
        ((0x71E1BF,), 'StockClearMeals', 'ClearServingMeals'),
        ((0x62387E,), 'StockAdjustEatingNeed', 'AdjustEatingNeed'),
        ((0x6348CA,0x6B158F), 'StockAdjustEatingNeed', 'AdjustUniformNeed'),
        ((0x6B9205,), 'StockMentalEligibility','InmateMentalEligibility'),
        # Prisoner-only AI sites, including mental behaviours and riots.
        ((0x63EFB2,0x640B2D,0x6AA324,0x6AA486,0x6AC685,0x6BBB16,0x6BC5AB,0x6BE954,
          0x6BF057,0x6BF3B8,0x6C0149), 'StockPrisonerBlow','InmateBlow'),
        ((0x6AABDB,0x6ADFF4,0x6B0A1F,0x6BB71C,0x6BB83F), 'StockPrisonerDirectedBlow','InmateDirectedBlow'),
        ((0x6AEBC1,), 'StockSabotageUpdate','UpdateInmateSabotage'),
        ((0x6AEB89,), 'StockFightUpdate','UpdateInmateFight'),
        ((0x6AEB6D,), 'StockDestroyUpdate','UpdateInmateDestruction'),
        ((0x62FBC9,), 'StockTunnelDecision','InmateTunnelDecision'),
        ((0x64867B,), 'StockTunnelCandidate','InmateTunnelCandidate'),
        ((0x6B7A8A,), 'StockChooseEscapeVehicle','ChooseEscapeVehicle'),
        ((0x5EE848,), 'StockDispatchBasket','DispatchCleanBasket'),
        ((0x1D6A6D,0x285DE0,0x44419A,0x572D77,0x6218F1,0x63BF2C,0x65CA63),
         'StockTileTemperature', 'LocalTileTemperature'),
    ):
        for site in sites:
            image.patch(site, relative(b'\xe8',site,SYMBOLS[native]),relative(b'\xe8',site,symbols[helper]))
    for site, original, arguments, helper in (
        (0x72A1F3, bytes.fromhex('8b 4b 44')+relative(b'\xe8',0x72A1F6,0x5928F0), '8b 4b 44 48 8b d3','CookedShelfLife'),
        (0x71DCD6,bytes.fromhex('48 8b 84 24 c8 00 00 00 ff 88 3c 02 00 00'),'48 8b 8c 24 c8 00 00 00','ConsumeCleanTray'),
        (0x50B112,bytes.fromhex('40 88 73 6f c6 43 72 01'),'40 88 73 6f c6 43 72 01 48 8b cb','DeliverCookedStack'),
        (0x5ADADE,bytes.fromhex('48 89 95 4c 02 00 00'),'48 8b cd','AssignCookedStack'),
    ):
        def change(at, prefix=bytes.fromhex(arguments), target=symbols[helper], end=site+len(original)):
            body=prefix+relative(b'\xe8',at+len(prefix),target)
            return body+relative(b'\xe9',at+len(body),end)
        gate=image.add_code(change,unwind_from=site)
        image.patch(site,original,relative(b'\xe9',site,gate).ljust(len(original),b'\x90'))
    def end_target(at):
        body=relative(b'\xe8',at,symbols['EndInmateTarget'])+bytes.fromhex('48 8b cb')
        return body+relative(b'\xe9',at+len(body),0x6AED2B)
    end_gate=image.add_code(end_target,unwind_from=0x6AED20)
    image.patch(0x6AED20,bytes.fromhex('48 c7 81 24 0a 00 00 ff ff ff ff'),
                relative(b'\xe9',0x6AED20,end_gate)+b'\x90'*6)
    # Three targeted branches cover explicit requests, the randomized decision
    # list, and each eligible fight opponent before the stock ranking pass.
    def ai_branch(site, original, arguments, helper, reject, resume):
        def emit(at):
            body=arguments+relative(b'\xe8',at+len(arguments),symbols[helper])+b'\x84\xc0'
            body+=relative(b'\x0f\x85',at+len(body),reject)
            body+=resume(at+len(body))
            return body+relative(b'\xe9',at+len(body),site+len(original))
        gate=image.add_code(emit,unwind_from=site)
        image.patch(site,original,relative(b'\xe9',site,gate).ljust(len(original),b'\x90'))
    # The timed door-vandalism fallback sets the mental state directly, outside
    # the random mental selector. Check before detaching its actor from a holder.
    door_cmp=bytes.fromhex('80 7b 6e 00')
    ai_branch(0x6B9EA2,door_cmp+bytes.fromhex('74 0c'),bytes.fromhex('48 8b cb'),
              'RejectDoorVandalism',0x6B9EDB,
              lambda at:door_cmp+relative(b'\x0f\x84',at+len(door_cmp),0x6B9EB4))
    raw=bytes.fromhex('66 41 c7 86 00 0a 00 00 00 00')
    ai_branch(0x6AEED1,raw,bytes.fromhex('49 8b ce 8b d7'),'RejectInmateIntent',
              0x6AF9D5,lambda at:raw)
    # EDI no longer holds a live count after the native RNG modulus.
    ai_branch(0x6AF970,bytes.fromhex('8b 0c 83 41 39 8e 2c 0a 00 00'),
              bytes.fromhex('8b 3c 83 8b d7 49 8b ce'),'RejectInmateIntent',0x6AF9C8,
              lambda at:bytes.fromhex('8b cf 41 39 8e 2c 0a 00 00'))
    # Original ActorUnavailable also leaves RCX pointing to this candidate.
    target=bytes.fromhex('48 8b cf')
    ai_branch(0x6AD17D,target+relative(b'\xe8',0x6AD180,0x5434D0),
              bytes.fromhex('48 8b cd 48 8b d7'),'RejectFightCandidate',0x6AD457,
              lambda at:target+relative(b'\xe8',at+len(target),0x5434D0))
    # Selected real donor, before stock copies its subtype into the prepared
    # meal. The following native comparison recreates FLAGS and R11 is dead.
    def consume_portion(at):
        code=bytearray();branches=[]
        def jump(op,label):
            branches.append((len(code),op,label));code.extend(bytes(len(op)+4))
        code.extend(relative(bytes.fromhex('48 83 3d'),at+1,state)+b'\x00')
        jump(b'\x0f\x84','stock')
        code.extend(relative(bytes.fromhex('4c 8b 1d'),at+len(code),state+64)+bytes.fromhex('4d 85 db'))
        jump(b'\x0f\x84','stock')
        code.extend(bytes.fromhex('83 b9 38 02 00 00 55'))
        jump(b'\x0f\x85','staff')
        code.extend(bytes.fromhex('41 f6 83 b4 02 00 00 01'))
        jump(b'\x0f\x85','end')
        jump(b'\xe9','stock')
        labels={'staff':at+len(code)}
        code.extend(bytes.fromhex('83 b9 38 02 00 00 51'))
        jump(b'\x0f\x85','stock')
        code.extend(bytes.fromhex('41 f6 83 b4 02 00 00 02'))
        jump(b'\x0f\x85','end')
        labels['stock']=at+len(code);code.extend(bytes.fromhex('ff 89 3c 02 00 00'))
        labels['end']=at+len(code)
        for pos,op,label in branches:code[pos:pos+len(op)+4]=relative(op,at+pos,labels[label])
        return code+relative(b'\xe9',at+len(code),0x71DBF7)
    gate=image.add_code(consume_portion,unwind_from=0x71DBF1)
    image.patch(0x71DBF1,bytes.fromhex('ff 89 3c 02 00 00'),relative(b'\xe9',0x71DBF1,gate)+b'\x90')
    # The first factory belongs to the needs component's owner. The second
    # is the native intake/transfer path, with the prisoner already in RBX.
    for site,actor in ((0x633E5E,'48 8b 56 20'),(0x7AB759,'48 8b d3')):
        def worn_uniform(at,actor=bytes.fromhex(actor)):
            return actor+relative(b'\xe9',at+len(actor),symbols['DiscardWornUniform'])
        gate=image.add_code(worn_uniform)
        image.patch(site,relative(b'\xe8',site,SYMBOLS['CreateKitchenObject']),relative(b'\xe8',site,gate))
    # In the stock per-need loop RDI is the current need and RBX its owner
    # component. A separate world event can also raise a specific need just
    # before the native chooser runs. Only clothing (native ID 15) is gated.
    def clothing_tick(at,forced):
        body=bytearray(bytes.fromhex('83 ff 0f' if forced else '83 7f 20 0f'))
        other_need=len(body);body.extend(bytes(6))
        body.extend(bytes.fromhex('48 8b 4b 20'))
        body.extend(relative(b'\xe8',at+len(body),symbols['UniformProtected']))
        body.extend(bytes.fromhex('84 c0'))
        unprotected=len(body);body.extend(bytes(6))
        if not forced:body.extend(bytes.fromhex('c7 47 30 00 00 00 00'))
        body.extend(relative(b'\xe9',at+len(body),0x62164F if forced else 0x6215DE))
        stock=at+len(body)
        body[other_need:other_need+6]=relative(b'\x0f\x85',at+other_need,stock)
        body[unprotected:unprotected+6]=relative(b'\x0f\x84',at+unprotected,stock)
        if forced:
            body.extend(bytes.fromhex('3b 7b 34'))
            body.extend(relative(b'\x0f\x8d',at+len(body),0x62164F))
            return body+relative(b'\xe9',at+len(body),0x621631)
        body.extend(bytes.fromhex('48 63 47 20 85 c0'))
        return body+relative(b'\xe9',at+len(body),0x621487)
    for site,expected,forced in ((0x621481,'48 63 47 20 85 c0',False),(0x62162C,'3b 7b 34 7d 1e',True)):
        stock=bytes.fromhex(expected)
        gate=image.add_code(lambda at,forced=forced:clothing_tick(at,forced),unwind_from=site)
        image.patch(site,stock,relative(b'\xe9',site,gate).ljust(len(stock),b'\x90'))
    def debit_laundry(at):
        stock=bytes.fromhex('ff 8e 3c 02 00 00')
        body=bytes.fromhex('83 be 38 02 00 00 5b 74 0b')+stock
        body+=relative(b'\xe9',at+len(body),0x729E07)
        body+=bytes.fromhex('48 8b ce')
        body+=relative(b'\xe8',at+len(body),symbols['DebitLaundrySource'])
        return body+relative(b'\xe9',at+len(body),0x729E07)
    gate=image.add_code(debit_laundry,unwind_from=0x729E01)
    image.patch(0x729E01,bytes.fromhex('ff 8e 3c 02 00 00'),relative(b'\xe9',0x729E01,gate)+b'\x90')
    def uniform_delivery(at):
        body=bytes.fromhex('49 8b cd 8b d5 44 8b c6')
        body+=relative(b'\xe8',at+len(body),symbols['DeliverUniformToBed'])+bytes.fromhex('84 c0')
        body+=relative(b'\x0f\x85',at+len(body),0x5EF3BB)
        body+=bytes.fromhex('48 8d 54 24 48 49 8b cd')
        return body+relative(b'\xe9',at+len(body),0x5EF316)
    gate=image.add_code(uniform_delivery,unwind_from=0x5EF30E)
    image.patch(0x5EF30E,bytes.fromhex('48 8d 54 24 48 49 8b cd'),relative(b'\xe9',0x5EF30E,gate)+b'\x90'*3)
    # Scale only actual accumulated processing time. The ironing comparison
    # rebuilds FLAGS for the stock saw branch and keeps the native prologue live.
    for site,raw,reg,iron in (
        (0x5F09C9,'f3 0f 58 b3 50 02 00 00','f3 41 0f 59 b3',False),
        (0x5F0AA2,'f3 0f 58 b3 50 02 00 00','f3 41 0f 59 b3',False),
        (0x6CFD35,'81 79 40 19 01 00 00 f3 0f 58 89 58 02 00 00','f3 41 0f 59 8b',True),
    ):
        stock=bytes.fromhex(raw);end=site+len(stock)
        def laundry_timer(at,stock=stock,reg=bytes.fromhex(reg),iron=iron,end=end):
            body=bytearray();branches=[]
            def stock_if(op):
                branches.append((len(body),op));body.extend(bytes(6))
            if iron:
                body.extend(bytes.fromhex('44 8b 59 40 41 81 eb 15 01 00 00 41 83 fb 01'))
                stock_if(b'\x0f\x87')
            body.extend(relative(bytes.fromhex('48 83 3d'),at+len(body)+1,state)+b'\0')
            stock_if(b'\x0f\x84')
            body.extend(relative(bytes.fromhex('4c 8b 1d'),at+len(body),state+64)+bytes.fromhex('4d 85 db'))
            stock_if(b'\x0f\x84')
            body.extend(reg+struct.pack('<I',728 if iron else 700))
            for pos,op in branches:body[pos:pos+6]=relative(op,at+pos,at+len(body))
            body.extend(stock)
            return body+relative(b'\xe9',at+len(body),end)
        gate=image.add_code(laundry_timer,unwind_from=site)
        image.patch(site,stock,relative(b'\xe9',site,gate).ljust(len(stock),b'\x90'))
    # Publish the completed heat buffer through the game's original callback.
    image.patch(0x77EB53,relative(b'\x48\x8d\x0d',0x77EB53,SYMBOLS['StockHeatCommit']),
                relative(b'\x48\x8d\x0d',0x77EB53,symbols['CommitLocalHeat']))
    image.patch(0x629983, bytes.fromhex('48 8b 01 ff 50 40'), relative(b'\xe8',0x629983,symbols['ValveWeather']) + b'\x90')
    for site, op, constant, override in (
        (0x76BC71, 'f3 0f 10 15', 0xB1B408, 'f3 41 0f 10 53 14'),
        (0x76BCD3, '0f 2f 0d', 0xB1B3FC, '41 0f 2f 4b 1c'),
        (0x76BCE3, 'f3 0f 10 0d', 0xB1B464, 'f3 41 0f 10 4b 18'),
    ):
        water_solver(image,state,site,(op,),constant,override)
    for site, constant, layer in ((0x76BC9D,0xB1B520,1),(0x76BCF7,0xB1B524,2),(0x76BD15,0xB1B53C,3)):
        water_solver(image,state,site,('f3 0f 59 1d','f3 0f 59 25'),constant,'',distance=layer)
    # These three fixed-base files store absolute pointers in the original slots.
    # The same virtual dispatch feeds heat diffusion and the temperature readout.
    image_base = struct.unpack_from('<Q', image.source, image.optional + 24)[0]
    for table, original, replacement in (
        (0xB12240, 'StockWeatherTemperature', 'WeatherTemperature'),
        (0xB124B8, 'StockForecastTemperature', 'ForecastTemperature'),
    ):
        image.patch(table + 15 * 8, struct.pack('<Q', image_base + SYMBOLS[original]),
                    struct.pack('<Q', image_base + symbols[replacement]))
    # The other two native palette callers update separate simulation systems.
    # Only the light-map and render pass receive the fixed palette.
    for site in (0x181553, 0x5F5901):
        image.patch(site, relative(b'\xe8', site, SYMBOLS['StockLightColor']),
                    relative(b'\xe8', site, symbols['RenderLightColor']))
    midnight = image.add_code(lambda _: struct.pack('<dd', 0.0, 720.0))
    render_clock(image, state, 0x1814C2, bytes.fromhex('f2 44 0f 10 89 80 00 00 00'), '48 3b 0d',
                 bytes.fromhex('f2 44 0f 10 0d'), midnight + 8, midnight, 0x1814CB)
    render_clock(image, state, 0x41D87F, bytes.fromhex('f2 0f 10 81 80 00 00 00'), '48 3b 0d',
                 bytes.fromhex('f2 0f 10 05'), midnight + 8, midnight, 0x41D887)
    render_clock(image, state, 0x420190, bytes.fromhex('80 bb 6a 2f 00 00 00'), '48 3b 1d',
                 bytes.fromhex('f2 0f 10 35'), 0xB1BA28, midnight, 0x4201AD)

    speed_site = 0x184C4F
    load_speed = bytes.fromhex('f3 0f 10 90 88 00 00 00')
    fast_forward = image.add_code(lambda _: struct.pack('<f', 20.0))
    def frame_speed(origin):
        # xmm6 is the stock zero at this point. A true pause remains zero.
        # Keep the UI-selected resume speed even when normal hotkeys are used.
        code = bytearray(load_speed)
        code.extend(relative(b'\xf3\x0f\x10\x05', origin + len(code), state + 44))
        code.extend(bytes.fromhex('0f 2f c6'))
        branches = []
        def fallback(op):
            branches.append((len(code), op))
            code.extend(bytes(6))
        fallback(b'\x0f\x86')
        code.extend(relative(b'\x48\x3b\x05', origin + len(code), state))
        fallback(b'\x0f\x85')
        code.extend(bytes.fromhex('0f 2f d6'))
        fallback(b'\x0f\x86')
        code.extend(bytes.fromhex('0f 2e d0'))
        fallback(b'\x0f\x84')
        code.extend(relative(b'\xf3\x0f\x11\x15', origin + len(code), state + 48))
        code.extend(bytes.fromhex('f3 0f 11 80 88 00 00 00 0f 28 d0'))
        for offset, opcode in branches:
            code[offset:offset+6] = relative(opcode, origin + offset, origin + len(code))
        # Fast-forward changes only this frame's effective speed. Never
        # overwrite TimeIndex, the selected speed or the saved pause flag.
        branches.clear()
        code.extend(relative(b'\xf2\x0f\x10\x05',origin+len(code),state+72))
        code.extend(bytes.fromhex('66 0f 2f c6'))  # target <= 0
        fallback(b'\x0f\x86')
        code.extend(relative(b'\x48\x3b\x05',origin+len(code),state))
        fallback(b'\x0f\x85')
        code.extend(bytes.fromhex('66 0f 2f 80 80 00 00 00 77 0d'))
        code.extend(relative(b'\xf2\x0f\x11\x35',origin+len(code),state+72))
        code.extend(relative(b'\xe9',origin+len(code),speed_site+len(load_speed)))
        code.extend(bytes.fromhex('0f 2f d6'))
        fallback(b'\x0f\x86')
        code.extend(relative(b'\xf3\x0f\x10\x15',origin+len(code),fast_forward))
        for offset, opcode in branches:
            code[offset:offset+6]=relative(opcode,origin+offset,origin+len(code))
        return code + relative(b'\xe9', origin + len(code), speed_site + len(load_speed))
    speed_gate = image.add_code(frame_speed, unwind_from=speed_site)
    image.patch(speed_site, load_speed, relative(b'\xe9', speed_site, speed_gate).ljust(len(load_speed), b'\x90'))
    from features.cheat_persistence.feature import register
    register(image, symbols['SaveEnvironmentSettings'], symbols['LoadEnvironmentSettings'], bind=symbols['BindEnvironmentSettings'])
    # Only the corresponding automatic selection is suppressed. Active events
    # and the subsequent weather effects still run through their game code.
    for site, stock, field, skip, read_game in (
        (FOG_GATE, FOG_STOCK, 0x1c, 0x7D15FF, False),
        (EVENT_GATE, EVENT_STOCK, 0x1d, 0x57B4F7, False),
        (WEATHER_GATE, WEATHER_STOCK, 0x1e, 0x77A17B, True),
    ):
        gate = image.add_code(lambda origin: world_gate(origin, state, field, skip, stock, site + len(stock),
                                                          load_world=read_game), unwind_from=site)
        transfer = b'\xf8' + relative(b'\x0f\x83', site + 1, gate)
        image.patch(site, stock, transfer.ljust(len(stock), b'\x90'))
    for site in SAVE_SITES:
        image.patch(site, relative(b'\xe8', site, SYMBOLS['SavePrison']),
                    relative(b'\xe8', site, symbols['CheatSavePrison']))
    def clear_environment(origin):
        # Reset door count and runtime toggles even if a new map reuses memory.
        clear = bytearray()
        for field in (0, 0x18, 0x28, 0x30, 0x38, 0x48):
            clear.extend(relative(b'\x48\xc7\x05', origin + len(clear) + 4, state + field) + b'\0' * 4)
        resume = WORLD_INITIALIZE + len(WORLD_INITIALIZE_STOCK)
        return clear + WORLD_INITIALIZE_STOCK + relative(b'\xe9', origin + len(clear) + len(WORLD_INITIALIZE_STOCK), resume)

    gate = image.add_code(clear_environment, unwind_from=WORLD_INITIALIZE)
    jump = b'\xf8' + relative(b'\x0f\x83', WORLD_INITIALIZE + 1, gate)
    image.patch(WORLD_INITIALIZE, WORLD_INITIALIZE_STOCK, jump)
    if exports is not None:
        exports[ENTRY] = symbols[ENTRY]
        exports['CheatEventName'] = symbols['CheatEventName']
        exports['CheatDrawContraband'] = symbols['CheatDrawContraband']
        exports['CheatBatchEnvironment'] = symbols['CheatBatchEnvironment']
    return symbols[ENTRY]


if __name__ == "__main__":
    from features.multicore_circuits.build_thunks import export_object_cli

    export_object_cli(__doc__, HERE / "environment.json", (
        "SaveEnvironmentSettings", "LoadEnvironmentSettings", "BindEnvironmentSettings",
        ENTRY, "CheatEventName", "NewEventIdentity", "CheatDrawContraband", "CheatSavePrison", "CheatBatchEnvironment",
        "WeatherTemperature", "ForecastTemperature", "RenderLightColor",
        "HotWaterDemand", "SourceWaterEdge", "PipeFreeze", "ValveWeather",
        "LocalTileTemperature", "CommitLocalHeat",
        "CleanServingTray", "ConsumeCleanTray", "ClearServingMeals", "CookedShelfLife", "AdjustEatingNeed",
        "DeliverCookedStack", "AssignCookedStack",
        "DebitLaundrySource", "DiscardWornUniform", "DeliverUniformToBed", "UniformProtected", "AdjustUniformNeed",
        "InmateMentalEligibility","RejectDoorVandalism","InmateBlow","InmateDirectedBlow",
        "DispatchCleanBasket","EndInmateTarget","RejectInmateIntent","RejectFightCandidate","UpdateInmateFight",
        "UpdateInmateDestruction","UpdateInmateSabotage","InmateTunnelDecision","InmateTunnelCandidate","ChooseEscapeVehicle",
    ))
