"""Bind personnel actions to the supported native simulation."""

import argparse
import json
from pathlib import Path
import struct

from patch_image import near_jump


PAYLOAD = Path(__file__).with_name('personnel.json')
UPDATE = 0x621180
UPDATE_BODY = bytes.fromhex('40 57 48 83 EC 50')
UPDATE_UNWIND = bytes.fromhex('01 06 02 00 06 92 02 70')
GRADE_SCORE = 0x6DDBEE
GRADE_SCORE_BODY = bytes.fromhex('E8 0D FD FF FF')
AVAILABLE = (13, 14, 15, 16, 17, 18, 19)
SYMBOLS = {
    'InsertSaveProperty': 0x1610E0, 'FindSaveProperty': 0x161040,
    'Game': 0xD57900,
    'PeopleAllocate': 0x8F261C, 'PeopleFree': 0x8F2614,
    'ObjectDefinitions': 0xDECCA0,
    'ObjectDefinitionCount': 0xE085CC,
    'NeedDefinitionCount': 0xDF37CC,
    'CourseDefinitionCount': 0xDF850C,
    'WaitForPrisonUpdate': 0x185390,
    'IsActorIncapacitated': 0x5434D0,
    'NativeFinishHire': 0x4D5810,
    'NativeAttemptRelease': 0x6B25D0,
    'NativeSpawnObject': 0x608780,
    'NativeRegisterArrival': 0x7A5800,
    'NativeObjectOnTile': 0x7BAE20,
    'NativeGradeCourse': 0x6DDB10,
    'NativeGradeScore': 0x6DD900,
    'NativeActorRoom': 0x7E0A50,
    'NativeIsAttending': 0x6DBAA0,
    'NativeFinishPresentation': 0x6E2150,
}
PEOPLE_EXPORTS = ('CheatSelectPeople', 'CheatPeopleCount', 'CheatSelectedPerson', 'CheatSelectedPeople', 'CheatApplyPeople', 'CheatPeopleNeeds', 'CheatPeopleNeedsBatch', 'CheatPeopleCourses', 'CheatPeopleNeedActive', 'CheatBatchPeople', 'CheatPickPerson', 'CheatCommitPeopleSelection')
EXPORTS = ('SavePersonnelSettings', 'LoadPersonnelSettings', 'BindPersonnelSettings', 'CheatPersonnel', 'CheatUpdateNeeds', 'CheatCourseGradeScore', 'CheatPickInmate', 'CheatInmateCaption') + PEOPLE_EXPORTS


def prepare(image, exports=None):
    hire_prologue = bytes.fromhex('48 8B C4 57 48 81 EC 90 00 00 00')
    if image.read(SYMBOLS['NativeFinishHire'], len(hire_prologue)) != hire_prologue:
        raise ValueError(f'{image.build}: unexpected staff placement procedure')
    if image.read(UPDATE, len(UPDATE_BODY)) != UPDATE_BODY:
        raise ValueError(f'{image.build}: unexpected needs update procedure')

    def stock_update(origin):
        # Use an indirect-entry-compatible conditional transfer after replaying the prologue.
        start = origin + len(UPDATE_BODY) + 1
        destination = UPDATE + len(UPDATE_BODY)
        return UPDATE_BODY + b'\xf8\x0f\x83' + struct.pack('<i', destination - start - 6)

    original_update = image.add_code(stock_update, unwind=UPDATE_UNWIND)
    bindings = SYMBOLS | {
        'OriginalUpdateNeeds': original_update,
        'CheatPersonnelState': image.add_zeroed_state(88),
        'CheatPeopleState': image.add_zeroed_state(8),
        'CheatPeopleEpoch': (exports or {}).get('CheatPeopleEpoch') or image.add_zeroed_state(8),
        'CheatPeopleCoursePass': (exports or {}).get('CheatPeopleCoursePass'),
        'CheatPeopleApplyRule': (exports or {}).get('CheatPeopleApplyRule'),
    }
    if not bindings['CheatPeopleCoursePass']:
        bindings['CheatPeopleCoursePass'] = image.add_code(lambda _: b'\x31\xc0\xc3')
    if not bindings['CheatPeopleApplyRule']:
        bindings['CheatPeopleApplyRule'] = image.add_code(lambda _: b'\x83\xc8\xff\xc3')
    payload = json.loads(PAYLOAD.read_text(encoding='utf-8'))

    def link(origin):
        code = bytearray.fromhex(payload['code'])
        for offset, adjustment, symbol, addend in payload['relocations']:
            destination = origin + symbol if isinstance(symbol, int) else bindings[symbol] + addend
            struct.pack_into('<i', code, offset, destination - origin - offset - adjustment - 4)
        return code

    origin = image.add_code(link)
    for start, end, unwind in payload['runtime']:
        image.add_runtime_function(origin + start, origin + end, unwind=bytes.fromhex(unwind))
    from features.cheat_persistence.feature import register
    register(image, origin + payload['procedures']['SavePersonnelSettings'], origin + payload['procedures']['LoadPersonnelSettings'], bind=origin + payload['procedures']['BindPersonnelSettings'])
    update = origin + payload['procedures']['CheatUpdateNeeds']
    image.patch(UPDATE, UPDATE_BODY, near_jump(UPDATE, update) + b'\x90')
    grade_score = origin + payload['procedures']['CheatCourseGradeScore']
    image.patch(GRADE_SCORE, GRADE_SCORE_BODY, b'\xe8' + near_jump(GRADE_SCORE, grade_score)[1:])
    if exports is not None:
        for symbol in ('CheatPickInmate', 'CheatInmateCaption') + PEOPLE_EXPORTS:
            exports[symbol] = origin + payload['procedures'][symbol]
    return origin + payload['procedures']['CheatPersonnel']


if __name__ == '__main__':
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('object_file', type=Path)
    args = parser.parse_args()
    payload = export(args.object_file.read_bytes(), EXPORTS)
    names = {symbol for _, _, symbol, _ in payload['relocations'] if isinstance(symbol, str)}
    if not names <= set(SYMBOLS) | {'OriginalUpdateNeeds', 'CheatPersonnelState', 'CheatPeopleState', 'CheatPeopleEpoch', 'CheatPeopleCoursePass', 'CheatPeopleApplyRule'}:
        raise ValueError(f'Unexpected personnel externals: {sorted(names)}')
    PAYLOAD.write_text(json.dumps(payload, indent=2) + '\n', encoding='utf-8')

