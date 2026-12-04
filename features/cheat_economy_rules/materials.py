"""Keep actual cooking, planting and construction inputs after successful stock work."""

import argparse
import json
from pathlib import Path
import struct

from features.cheat_panel.services import link_payload


HERE = Path(__file__).resolve().parent
PAYLOAD = HERE / 'materials.json'
EXPORTS = ('MaterialsCookInput', 'MaterialsConstructInput', 'MaterialsFarmInstall', 'MaterialsKeepShedInput')


def relative(opcode, origin, target):
    return opcode + struct.pack('<i', target - origin - len(opcode) - 4)


def splice(image, site, expected, build):
    expected = bytes.fromhex(expected)
    resume = site + len(expected)
    entry = image.add_code(lambda origin: build(origin, resume), unwind_from=site)
    branch = b'\xf8' + relative(b'\x0f\x83', site + 1, entry)
    image.patch(site, expected, branch.ljust(len(expected), b'\x90'))


def prepare(image, symbols):
    payload = json.loads(PAYLOAD.read_text(encoding='utf-8'))
    linked = link_payload(image, payload, {'EconomyInfiniteStock': symbols['EconomyInfiniteStock'],
                                           'ReleaseConsumedStock': 0x7DFE00,
                                           'ReleaseWorkerStock': 0x543C90,
                                           'Game': 0xD57900,
                                           'FindMaterialObject': 0x7BADC0,
                                           'StockMaterialDefinition': 0x603C90})

    def cooking(origin, resume, incoming, restore=b''):
        call = relative(b'\xe8', origin + len(incoming), linked['MaterialsCookInput'])
        body = incoming + call + restore
        return body + relative(b'\xe9', origin + len(body), resume)

    splice(image, 0x50C197, '41 c6 46 6c 01 b0 01',
           lambda origin, resume: cooking(origin, resume, bytes.fromhex('49 8b ce')))
    splice(image, 0x50C51F, 'b0 01 48 8b b4 24 88 00 00 00 41 c6 47 6c 01',
           lambda origin, resume: cooking(origin, resume, bytes.fromhex('49 8b cf'),
                                          bytes.fromhex('48 8b b4 24 88 00 00 00')))

    def construct(origin, resume):
        finish = 0x7AC1CF
        setup = bytes.fromhex('48 8b cf 49 8b d4')
        code = setup + relative(b'\xe8', origin + len(setup), linked['MaterialsConstructInput']) + b'\x84\xc0'
        code += relative(b'\x0f\x85', origin + len(code), finish)
        code += bytes.fromhex('8b 47 20 4d 85 e4')
        code += relative(b'\x0f\x84', origin + len(code), finish)
        code += bytes.fromhex('41 83 7c 24 40 02')
        code += relative(b'\x0f\x85', origin + len(code), 0x7AC1AB)
        return code + relative(b'\xe9', origin + len(code), resume)

    splice(image, 0x7AC155, '4d 85 e4 74 75 41 83 7c 24 40 02 75 49', construct)

    def farm_install(origin, resume):
        setup = bytes.fromhex('48 8b cf 48 8b d3')
        code = setup + relative(b'\xe8', origin + len(setup), linked['MaterialsFarmInstall'])
        return code + relative(b'\xe9', origin + len(code), resume)

    definition_call = relative(b'\xe8', 0x7AA1D7, 0x603C90)
    splice(image, 0x7AA1D4, (bytes.fromhex('8b 4b 40') + definition_call).hex(), farm_install)
    return linked


def connect_shed(image, site, original_finish, keep_input):
    def guarded_finish(origin):
        body = bytearray.fromhex('48 83 ec 38 48 89 4c 24 20 48 89 54 24 28')
        body += relative(b'\xe8', origin + len(body), keep_input)
        body += bytes.fromhex('48 8b 4c 24 20 48 8b 54 24 28 48 83 c4 38 84 c0 75 05')
        body += relative(b'\xe9', origin + len(body), original_finish)
        return body + b'\xc3'

    offset = site - image.new_section_rva
    original = relative(b'\xe8', site, original_finish)
    if offset < 0 or image.payload[offset:offset + 5] != original:
        raise ValueError('Unexpected manual shed checkout completion call during cheat composition')
    thunk = image.add_code(guarded_finish, unwind=bytes.fromhex('01 04 01 00 04 62 00 00'))
    image.payload[offset:offset + 5] = relative(b'\xe8', site, thunk)


if __name__ == '__main__':
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('object_file', type=Path)
    args = parser.parse_args()
    payload = export(args.object_file.read_bytes(), EXPORTS)
    PAYLOAD.write_text(json.dumps(payload, indent=2) + '\n', encoding='utf-8')
