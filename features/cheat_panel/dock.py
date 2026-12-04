"""Bind the draggable entrance to the game's per-user settings directory."""


PROFILE_FOLDER = 0x114280
PROFILE_PROLOGUE = bytes.fromhex("48 8b c4 57 48 83 ec 70")
PROFILE_READ_CALL = 0x3ED99E
PROFILE_READ_STOCK = bytes.fromhex("e8 dd 68 d2 ff")
DOCK_STATE_SIZE = 32
APPEARANCE_STATE_SIZE = 44

SYMBOLS = {
    "DockProfileDirectory": PROFILE_FOLDER,
    "DockReleaseString": 0xED220,
    "DockGetFileSize": 0xA451F0,
    "DockFlushFile": 0xA452B0,
    "DockReadFile": 0xA452F0,
    "DockWriteFile": 0xA452F8,
    "DockCreateFile": 0xA45308,
    "DockCloseFile": 0xA45320,
    "DockDeleteFile": 0xA45330,
    "DockUtf8ToWide": 0xA453D8,
    "DockProcessId": 0xA45408,
    "DockMoveFile": 0xA45590,
}


def dock_bindings(image):
    if (image.read(PROFILE_FOLDER, len(PROFILE_PROLOGUE)) != PROFILE_PROLOGUE or
            image.read(PROFILE_READ_CALL, len(PROFILE_READ_STOCK)) != PROFILE_READ_STOCK):
        raise ValueError(f"{image.build}: unexpected native preferences directory accessor")
    return SYMBOLS | {
        "CheatDock": image.add_zeroed_state(DOCK_STATE_SIZE),
        "CheatAppearance": image.add_zeroed_state(APPEARANCE_STATE_SIZE),
    }
