/* Keep the draggable entrance in the native player's profile and viewport. */

typedef struct {
    int32_t cursor_x, cursor_y, grip_x, grip_y, draft_x, draft_y;
    uint16_t x, y;
    bool loaded, custom;
    uint8_t held;
    bool dragged;
} CheatDockState;

typedef struct {
    uint32_t magic;
    uint16_t version, custom, x, y;
    uint32_t reserved;
} CheatDockRecord;

_Static_assert(sizeof(CheatDockState) == 32 && sizeof(CheatDockRecord) == 16, "cheat dock layout");

extern CheatDockState CheatDock;
extern NativeName *DockProfileDirectory(NativeName *out);
extern void DockReleaseString(NativeName *name);
extern int32_t (*const DockUtf8ToWide)(uint32_t page, uint32_t flags, const char *input,
                                       int32_t length, uint16_t *output, int32_t capacity);
extern void *(*const DockCreateFile)(const uint16_t *path, uint32_t access, uint32_t share,
                                     void *security, uint32_t create, uint32_t flags, void *template_file);
extern int32_t (*const DockGetFileSize)(void *file, int64_t *size);
extern int32_t (*const DockReadFile)(void *file, void *out, uint32_t length, uint32_t *written, void *overlapped);
extern int32_t (*const DockWriteFile)(void *file, const void *out, uint32_t length, uint32_t *written, void *overlapped);
extern int32_t (*const DockFlushFile)(void *file);
extern int32_t (*const DockCloseFile)(void *file);
extern int32_t (*const DockDeleteFile)(const uint16_t *path);
extern int32_t (*const DockMoveFile)(const uint16_t *from, const uint16_t *to, uint32_t flags);
extern uint32_t (*const DockProcessId)(void);

enum {
    DockMagic = 0x444c4f51, DockVersion = 1, DockCoordinateMax = UINT16_MAX,
    DockMargin = 8, DockGap = 7, DockMotion = 6, DockPathCapacity = 512,
    DockIgnore = 0, DockConsumes, DockClick,
    DockIdle = 0, DockGrabbed, DockReleasePending,
};
enum {
    WinCreateAlways = 2, WinOpenExisting = 3, WinNormalFile = 0x80, WinShareAll = 7,
    WinReplaceExisting = 1, WinWriteThrough = 8, Utf8 = 65001, RejectInvalidCharacters = 8,
};

static int32_t dock_min(int32_t a, int32_t b) { return a < b ? a : b; }
static int32_t dock_clamp(int64_t value, int32_t first, int32_t last) {
    return value < first ? first : value > last ? last : (int32_t)value;
}

static uint32_t profile_path(uint16_t *path, const uint16_t *suffix) {
    NativeName directory;
    DockProfileDirectory(&directory);
    const char *name = directory.capacity < 16 ? directory.value.inline_text : directory.value.long_text;
    int32_t length = 0;
    if (name && directory.length && directory.length < DockPathCapacity && directory.length <= directory.capacity) {
        length = DockUtf8ToWide(Utf8, RejectInvalidCharacters, name, (int32_t)directory.length,
                                path, DockPathCapacity - 32);
    }
    DockReleaseString(&directory);
    if (length <= 0) return 0;
    if (path[length - 1] != '/' && path[length - 1] != '\\') path[length++] = '\\';
    for (uint32_t i = 0; suffix[i]; ++i) path[length++] = suffix[i];
    path[length] = 0;
    return (uint32_t)length;
}

static bool read_profile_record(const uint16_t *suffix, void *record, uint32_t length) {
    uint16_t path[DockPathCapacity];
    if (!profile_path(path, suffix)) return false;
    void *file = DockCreateFile(path, 0x80000000u, WinShareAll, NULL, WinOpenExisting, WinNormalFile, NULL);
    if (file == (void *)(intptr_t)-1) return false;
    uint32_t read;
    int64_t size;
    const bool valid = DockGetFileSize(file, &size) && size == length &&
        DockReadFile(file, record, length, &read, NULL) && read == length;
    DockCloseFile(file);
    return valid;
}

static bool write_profile_record(const uint16_t *suffix, const void *record, uint32_t bytes) {
    uint16_t path[DockPathCapacity], temporary[DockPathCapacity + 16];
    uint32_t length = profile_path(path, suffix);
    if (!length) return false;
    for (uint32_t i = 0; i < length; ++i) temporary[i] = path[i];
    temporary[length++] = '.';
    uint32_t process = DockProcessId();
    for (uint32_t i = 0; i < 8; ++i, process >>= 4) {
        const uint32_t digit = process & 15;
        temporary[length++] = (uint16_t)(digit < 10 ? '0' + digit : 'a' + digit - 10);
    }
    temporary[length] = 0;
    void *file = DockCreateFile(temporary, 0x40000000u, 0, NULL, WinCreateAlways, WinNormalFile, NULL);
    if (file == (void *)(intptr_t)-1) return false;
    uint32_t written;
    const bool saved = DockWriteFile(file, record, bytes, &written, NULL) &&
                       written == bytes && DockFlushFile(file);
    DockCloseFile(file);
    if (saved && DockMoveFile(temporary, path, WinReplaceExisting | WinWriteThrough)) return true;
    DockDeleteFile(temporary);
    return false;
}

static const uint16_t dock_filename[] = u"qol-cheats-dock.dat";

static void read_cheat_dock(void) {
    if (CheatDock.loaded) return;
    CheatDock.loaded = true;
    CheatDockRecord record;
    if (read_profile_record(dock_filename, &record, sizeof(record)) && record.magic == DockMagic &&
        record.version == DockVersion && record.custom == 1 && record.reserved == 0) {
        CheatDock.custom = true;
        CheatDock.x = record.x;
        CheatDock.y = record.y;
    }
}

static bool write_cheat_dock(void) {
    const CheatDockRecord record = {DockMagic, DockVersion, CheatDock.custom, CheatDock.x, CheatDock.y, 0};
    return write_profile_record(dock_filename, &record, sizeof(record));
}

static bool restore_cheat_dock(void) {
    read_cheat_dock();
    CheatDock.custom = false;
    CheatDock.held = DockIdle;
    CheatDock.dragged = false;
    CheatDock.x = CheatDock.y = 0;
    return write_cheat_dock();
}

static Rect dock_viewport(void) {
    return (Rect){0, 0, READ(int32_t, Viewport, 0x20), READ(int32_t, Viewport, 0x24)};
}

static int32_t dock_span(int32_t viewport, int32_t box) {
    return viewport - box - 2 * DockMargin;
}

static int32_t dock_denormalize(uint16_t ratio, int32_t span) {
    return DockMargin + (int32_t)(((uint64_t)ratio * (uint32_t)span + DockCoordinateMax / 2) / DockCoordinateMax);
}

static uint16_t dock_normalize(int32_t pixel, int32_t span) {
    return (uint16_t)(((uint64_t)(pixel - DockMargin) * DockCoordinateMax + (uint32_t)span / 2) / (uint32_t)span);
}

static Rect draggable_cheat_entry(void) {
    read_cheat_dock();
    const Rect view = dock_viewport();
    const int32_t available_x = dock_span(view.width, EntryWidth), available_y = dock_span(view.height, EntryHeight);
    if (CheatDock.dragged) {
        return (Rect){dock_clamp(CheatDock.draft_x, DockMargin, DockMargin + available_x),
                      dock_clamp(CheatDock.draft_y, DockMargin, DockMargin + available_y), EntryWidth, EntryHeight};
    }
    if (CheatDock.custom) {
        return (Rect){dock_denormalize(CheatDock.x, available_x), dock_denormalize(CheatDock.y, available_y),
                      EntryWidth, EntryHeight};
    }
    const int32_t dock_offset = view.width < NarrowViewport ? RaisedDock : ToolbarDock;
    return (Rect){view.width / 2 - EntryWidth / 2, view.height - dock_offset, EntryWidth, EntryHeight};
}

static int32_t cheat_dock_panel_height(Rect entry, int32_t wanted) {
    /* On short screens the dock button can sit too high for the list and
       footer. Let place_cheat_dock_panel use the available viewport instead. */
    if (!CheatDock.custom && !CheatDock.dragged && entry.y - 17 >= 292)
        return dock_min(wanted, entry.y - 17);
    return dock_min(wanted, dock_viewport().height - 2 * DockMargin);
}

static Rect place_cheat_dock_panel(Rect entry, int32_t width, int32_t height) {
    const Rect view = dock_viewport();
    const int32_t above = entry.y - DockGap, below = entry.y + entry.height + DockGap;
    const int32_t right = entry.x + entry.width + DockGap, left = entry.x - DockGap;
    int32_t x = dock_clamp(entry.x + entry.width / 2 - width / 2, DockMargin, view.width - width - DockMargin);
    int32_t y;
    if (above - height >= DockMargin) y = above - height;
    else if (below + height <= view.height - DockMargin) y = below;
    else if (right + width <= view.width - DockMargin || left - width >= DockMargin) {
        x = right + width <= view.width - DockMargin ? right : left - width;
        y = dock_clamp(entry.y + entry.height / 2 - height / 2, DockMargin, view.height - height - DockMargin);
    } else {
        y = above >= view.height - below ? DockMargin : view.height - height - DockMargin;
    }
    return (Rect){x, y, width, height};
}

static bool dock_motion(int32_t x, int32_t y) {
    const int64_t dx = (int64_t)x - CheatDock.cursor_x, dy = (int64_t)y - CheatDock.cursor_y;
    return dx >= DockMotion || dx <= -DockMotion || dy >= DockMotion || dy <= -DockMotion ||
           dx * dx + dy * dy >= (int64_t)DockMotion * DockMotion;
}

static bool cancel_dock_capture(bool left) {
    const bool captured = CheatDock.held != DockIdle;
    CheatDock.held = captured && left ? DockReleasePending : DockIdle;
    CheatDock.dragged = false;
    return captured;
}

static uint32_t route_cheat_dock(bool new_press, bool held, int32_t x, int32_t y) {
    if (CheatDock.held == DockReleasePending) {
        if (!held) CheatDock.held = DockIdle;
        return DockConsumes;
    }
    if (CheatDock.held == DockIdle) {
        if (!new_press) return DockIgnore;
        const Rect entry = draggable_cheat_entry();
        if (!contains(entry, x, y)) return DockIgnore;
        CheatDock.held = DockGrabbed;
        CheatDock.cursor_x = x;
        CheatDock.cursor_y = y;
        CheatDock.grip_x = x - entry.x;
        CheatDock.grip_y = y - entry.y;
        return DockConsumes;
    }

    const Rect view = dock_viewport();
    const int32_t available_x = dock_span(view.width, EntryWidth), available_y = dock_span(view.height, EntryHeight);
    if (CheatDock.dragged || dock_motion(x, y)) {
        CheatDock.dragged = true;
        CheatDock.draft_x = dock_clamp((int64_t)x - CheatDock.grip_x, DockMargin, DockMargin + available_x);
        CheatDock.draft_y = dock_clamp((int64_t)y - CheatDock.grip_y, DockMargin, DockMargin + available_y);
    }
    if (held) return DockConsumes;

    CheatDock.held = DockIdle;
    if (!CheatDock.dragged) return contains(draggable_cheat_entry(), x, y) ? DockClick : DockConsumes;
    CheatDock.dragged = false;
    CheatDock.custom = true;
    CheatDock.x = dock_normalize(CheatDock.draft_x, available_x);
    CheatDock.y = dock_normalize(CheatDock.draft_y, available_y);
    write_cheat_dock();
    return DockConsumes;
}
