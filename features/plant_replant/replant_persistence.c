/* Serialize pending replacement intent into versioned properties of the native save root. */
#include <stddef.h>
#include <stdint.h>

#include "pending.h"

typedef unsigned char Byte;

typedef struct {
    union { char stack[16]; const char *heap; } text;
    uint64_t length;
    uint64_t capacity;
} NativeString;

extern void *AllocateNative(size_t bytes);
extern void FreeNative(void *memory);
extern Byte *InsertSaveProperty(void *root, const NativeString *key);
extern const Byte *FindSaveProperty(void *root, const NativeString *key);
extern void AssignNativeText(NativeString *value, const char *text, uint64_t length);

enum {
    Version1 = 0x41000000,
    VersionMask = 0xff000000,
    MaxSavedCount = 0x00ffffff,
    RecordsPerPart = 8,
    RecordChars = 56,
    NativeIntegerType = 1,
    NativeStringType = 4,
    CancelledFlag = 0x80000000,
    SpeciesBits = 0x000001ff,
};

static const NativeString Header = {.text.stack = "QoLRpPending", .length = 12, .capacity = 15};

_Static_assert(sizeof(ReplantIntent) == 32, "pending replant ABI changed");

static char HexDigit(unsigned value) {
    return (char)(value < 10 ? '0' + value : 'a' + value - 10);
}

static void EncodeHex(char *text, uint64_t value, unsigned digits) {
    for (unsigned end = digits; end; --end, value >>= 4) text[end - 1] = HexDigit(value & 15);
}

static int DecodeHex(const char *text, uint64_t *value, unsigned digits) {
    uint64_t result = 0;
    for (unsigned i = 0; i < digits; ++i) {
        const char digit = text[i];
        if (digit >= '0' && digit <= '9') result = (result << 4) + (unsigned)(digit - '0');
        else if (digit >= 'a' && digit <= 'f') result = (result << 4) + (unsigned)(digit - 'a' + 10);
        else return 0;
    }
    *value = result;
    return 1;
}

static NativeString PartName(uint32_t index) {
    NativeString key = {.text.stack = "QoLRpPart000000", .length = 15, .capacity = 15};
    EncodeHex(key.text.stack + 9, index, 6);
    return key;
}

static void EncodeIntent(char *text, const ReplantIntent *record) {
    EncodeHex(text, record->room_handle, 16);
    EncodeHex(text + 16, record->old_plant_handle, 16);
    EncodeHex(text + 32, (uint32_t)record->x, 8);
    EncodeHex(text + 40, (uint32_t)record->y, 8);
    const uint32_t species = record->species | ((record->reserved & 1U) ? CancelledFlag : 0U);
    EncodeHex(text + 48, species, 8);
}

static int DecodeIntent(const char *text, ReplantIntent *record) {
    uint64_t room, plant, x, y, species;
    if (!DecodeHex(text, &room, 16) || !DecodeHex(text + 16, &plant, 16) ||
        !DecodeHex(text + 32, &x, 8) || !DecodeHex(text + 40, &y, 8) ||
        !DecodeHex(text + 48, &species, 8) || (species & ~(uint64_t)(CancelledFlag | SpeciesBits))) return 0;
    *record = (ReplantIntent){.room_handle = room, .old_plant_handle = plant,
                              .x = (int32_t)x, .y = (int32_t)y, .species = (uint32_t)species & SpeciesBits,
                              .reserved = (species & CancelledFlag) != 0};
    return 1;
}

static size_t RecordsInPart(size_t left) { return left < RecordsPerPart ? left : RecordsPerPart; }

void SavePendingReplants(void *world, void *root) {
    if (!world || !root) return;
    const size_t count = replant_pending_export(world, NULL, 0);
    if (!count || count > MaxSavedCount || count > SIZE_MAX / sizeof(ReplantIntent)) return;
    ReplantIntent *records = AllocateNative(count * sizeof(*records));
    if (!records) return;
    if (replant_pending_export(world, records, count) != count) {
        FreeNative(records);
        return;
    }
    for (size_t start = 0; start < count; start += RecordsPerPart) {
        NativeString key = PartName((uint32_t)(start / RecordsPerPart));
        Byte *property = InsertSaveProperty(root, &key);
        if (!property) {
            FreeNative(records);
            return;
        }
        const size_t partSize = RecordsInPart(count - start);
        char text[1 + RecordsPerPart * RecordChars];
        text[0] = 'R';
        for (size_t i = 0; i < partSize; ++i) EncodeIntent(text + 1 + RecordChars * i, &records[start + i]);
        *(uint32_t *)(property + 0x20) = NativeStringType;
        AssignNativeText((NativeString *)(property + 0x30), text, 1 + RecordChars * partSize);
    }
    /* The header commits a complete set of parts. Old saves need no property. */
    Byte *property = InsertSaveProperty(root, &Header);
    if (property) {
        *(uint32_t *)(property + 0x20) = NativeIntegerType;
        *(uint32_t *)(property + 0x24) = Version1 | (uint32_t)count;
    }
    FreeNative(records);
}

static int LoadParts(void *root, ReplantIntent *records, size_t count) {
    for (size_t start = 0; start < count; start += RecordsPerPart) {
        NativeString key = PartName((uint32_t)(start / RecordsPerPart));
        const Byte *property = FindSaveProperty(root, &key);
        if (!property || *(const uint32_t *)(property + 0x20) != NativeStringType) return 0;
        const NativeString *value = (const NativeString *)(property + 0x30);
        const size_t partSize = RecordsInPart(count - start);
        if (value->length != 1 + RecordChars * partSize || value->capacity < value->length ||
            !value->text.heap || value->text.heap[0] != 'R') return 0;
        for (size_t i = 0; i < partSize; ++i) {
            if (!DecodeIntent(value->text.heap + 1 + RecordChars * i, &records[start + i])) return 0;
        }
    }
    return 1;
}

void LoadPendingReplants(void *world, void *root) {
    if (!world) return;
    replant_pending_import(world, NULL, 0);
    if (!root) return;
    const Byte *property = FindSaveProperty(root, &Header);
    if (!property || *(const uint32_t *)(property + 0x20) != NativeIntegerType) return;
    const uint32_t header = *(const uint32_t *)(property + 0x24);
    const size_t count = header & MaxSavedCount;
    if ((header & VersionMask) != Version1 || !count || count > replant_pending_limit(world) ||
        count > SIZE_MAX / sizeof(ReplantIntent)) return;
    ReplantIntent *records = AllocateNative(count * sizeof(*records));
    if (!records) return;
    if (LoadParts(root, records, count)) replant_pending_import(world, records, count);
    FreeNative(records);
}
