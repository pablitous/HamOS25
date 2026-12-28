#include "lang.h"

Lang lang = ES;
static const char* const TABLE[T_COUNT][LANG_COUNT] = {
#define X(id, es, en) {es, en},
    TEXTS(X)
#undef X
};
const char* tr(Text t) { return TABLE[t][lang]; }
