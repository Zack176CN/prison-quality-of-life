#ifndef QOL_CHEAT_PERSISTENCE_H
#define QOL_CHEAT_PERSISTENCE_H
#include <stdint.h>
#include <stddef.h>

/* Native MSVC std::string and Property integer representation.  Keys are
   consumed synchronously by the existing World property lookup/insert calls. */
typedef struct {
    union { char small[16]; const char *large; } data;
    uint64_t length, capacity;
} QolSaveKey;
extern uint8_t *InsertSaveProperty(void *root, const QolSaveKey *key);
extern const uint8_t *FindSaveProperty(void *root, const QolSaveKey *key);

static inline QolSaveKey QolPropertyKey(const char *name) {
    QolSaveKey key = {0};
    while (name[key.length]) ++key.length;
    key.capacity = key.length < 16 ? 15 : key.length;
    if (key.length < 16) {
        for (uint64_t i = 0; i < key.length; ++i) key.data.small[i] = name[i];
    } else key.data.large = name;
    return key;
}
static inline void QolSaveInt(void *root, const char *name, int32_t value) {
    if (!root) return;
    QolSaveKey key = QolPropertyKey(name);
    uint8_t *property = InsertSaveProperty(root, &key);
    if (property) {
        *(uint32_t *)(property + 0x20) = 1;
        *(int32_t *)(property + 0x24) = value;
    }
}
static inline int32_t QolLoadInt(void *root, const char *name, int32_t fallback) {
    if (!root) return fallback;
    QolSaveKey key = QolPropertyKey(name);
    const uint8_t *property = FindSaveProperty(root, &key);
    return property && *(const uint32_t *)(property + 0x20) == 1
        ? *(const int32_t *)(property + 0x24) : fallback;
}
#endif
