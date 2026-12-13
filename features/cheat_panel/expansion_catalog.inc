/* The same registered operations provide UI rows, types and dispatch. */
#define SYSTEM(id, target, flags, count, en, zh)
#define OPTION(id, index, category, type, mode, en, zh) {{U##en, U##zh}, category, id, 0, mode, index},
#include "systems.inc"
#undef SYSTEM
#undef OPTION
