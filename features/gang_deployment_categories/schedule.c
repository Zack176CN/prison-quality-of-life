/* Add deployed gang sectors to the stock Reports > Schedule room filter. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    union { char inline_text[16]; const char *long_text; } value;
    uint64_t length, capacity;
} NativeName;

typedef struct {
    union { uint32_t inline_text[4]; const uint32_t *long_text; } value;
    uint64_t length, capacity;
} WideText;

extern uint8_t *const Game;
extern const void *LanguageLibrary;
extern const NativeName GameLanguage;
extern bool NativeHasDlc(uint32_t id, bool enabled);
extern const WideText *Translate(void *unused, const NativeName *name);
extern void AddNativeDropdownOption(uint8_t *dropdown, const WideText *caption, int32_t value, bool enabled);

enum { FirstGangZoneChoice = 0x101, Legacy = 1, FirstDlcMode = 2, LastDlcMode = 4 };

static bool chinese(void) {
    static const char language[] = "simplifiedchinese";
    if (GameLanguage.length != sizeof(language) - 1 || GameLanguage.capacity < 16) return false;
    const char *actual = GameLanguage.value.long_text;
    if (!actual) return false;
    for (size_t i = 0; i < sizeof(language) - 1; ++i) {
        if (actual[i] != language[i]) return false;
    }
    return true;
}

static WideText caption_for(const uint32_t *letters) {
    WideText caption = {0};
    while (letters[caption.length]) ++caption.length;
    if (caption.length < 4) {
        caption.capacity = 3;
        for (size_t i = 0; i < caption.length; ++i) caption.value.inline_text[i] = letters[i];
    } else {
        caption.capacity = caption.length;
        caption.value.long_text = letters;
    }
    return caption;
}

void BindGangScheduleFilter(uint8_t *control, uint8_t *report) {
    static const char gang_keys[][3][18] = {
        {"gang_red", "gang_green", "gang_blue"},
        {"gang_vipers", "gang_bonebreakers", "gang_jackals"},
    };
    static const uint32_t default_names[][2][4][22] = {
        {{U"Red Gang", U"Green Gang", U"Blue Gang", U"All Gangs"},
         {U"红帮", U"绿帮", U"蓝帮", U"所有帮派"}},
        {{U"The Vipers", U"The Bone Breakers", U"The Jackals", U"All Gangs"},
         {U"毒蛇帮", U"碎骨帮", U"豺狼帮", U"所有帮派"}},
    };
    const uint8_t *world = Game ? *(uint8_t **)(Game + 0x198) : NULL;
    const int32_t mode = world ? *(const int32_t *)(world + 0x4644) : 0;
    const int variant = mode != Legacy;
    if (mode == Legacy || (mode >= FirstDlcMode && mode <= LastDlcMode && NativeHasDlc(10, true))) {
        const bool use_chinese = chinese();
        for (int index = 0; index < 4; ++index) {
            const WideText fallback = caption_for(default_names[variant][use_chinese][index]);
            const WideText *caption = &fallback;
            if (index < 3 && LanguageLibrary) {
                const char *text = gang_keys[variant][index];
                NativeName key = {0};
                while (text[key.length]) ++key.length;
                key.capacity = key.length < 16 ? 15 : key.length;
                if (key.capacity == 15) {
                    for (size_t i = 0; i < key.length; ++i) key.value.inline_text[i] = text[i];
                } else {
                    key.value.long_text = text;
                }
                const WideText *localized = Translate(NULL, &key);
                if (localized && localized->length > 0) caption = localized;
            }
            AddNativeDropdownOption(control, caption, FirstGangZoneChoice + index, true);
        }
    }
    int32_t *selection = (int32_t *)(report + 0x114);
    *(int32_t **)(control + 0xB8) = selection;
    control[0x28] = 1;
    typedef void (*Select)(uint8_t *, int32_t);
    Select select = (*(Select **)control)[4];
    select(control, *selection);
}

__attribute__((naked)) void AddGangScheduleOptions(void) {
    __asm__("mov %rdi, %rcx\n\t"
            "mov %r15, %rdx\n\t"
            "jmp BindGangScheduleFilter");
}

/* R14 holds the stock selection minus one. RAX is the room's resolved sector. */
__attribute__((naked)) void MatchGangScheduleSector(void) {
    __asm__("mov %r14d, %r8d\n\t"
            "sub $0x100, %r8d\n\t"
            "cmp $3, %r8d\n\t"
            "ja 2f\n\t"
            "test %rax, %rax\n\t"
            "jz RejectScheduleRoom\n\t"
            "cmp $3, %r8d\n\t"
            "je 1f\n\t"
            "lea 5(%r8), %ecx\n\t"
            "bt %ecx, 0x1cc(%rax)\n\t"
            "jc KeepScheduleRoom\n\t"
            "jnc RejectScheduleRoom\n\t"
            "1: testl $0xe0, 0x1cc(%rax)\n\t"
            "jnz KeepScheduleRoom\n\t"
            "jz RejectScheduleRoom\n\t"
            "2: test %rax, %rax\n\t"
            "jz RejectScheduleRoom\n\t"
            "cmp %r14d, 0x64(%rax)\n\t"
            "je KeepScheduleRoom\n\t"
            "jne RejectScheduleRoom");
}

__attribute__((naked)) void MatchGangScheduleSectorEnd(void) {
    __asm__("int3");
}
