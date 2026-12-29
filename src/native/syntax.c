#include "grammars/api.h"
#include <stdatomic.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <time.h>
#endif

#define GRAMMARS(X) \
    X(typescript) X(tsx) X(javascript) X(python) X(go) X(rust) X(java) \
    X(c) X(cpp) X(c_sharp) X(php) X(ruby) X(swift) X(kotlin) X(dart) \
    X(pascal) X(scala) X(lua) X(r) X(luau) X(objc) X(nix) X(terraform) \
    X(solidity) X(erlang) X(vbnet) X(COBOL) X(cfml) X(arkts) X(blood) X(cfscript)
#define DECLARE(id) extern const TSLanguage *tree_sitter_##id(void);
GRAMMARS(DECLARE)

#define PARSER(h) ((TSParser *)(uintptr_t)(h))
#define TREE(h) ((TSTree *)(uintptr_t)(h))
static _Atomic uint64_t live, serial;
uint64_t bcg_ts_live(void) { return live; }

uint64_t bcg_ts_new(void) {
    TSParser *p = ts_parser_new();
    if (p) ++live;
    return (uintptr_t)p;
}
void bcg_ts_delete(uint64_t h) { ts_parser_delete(PARSER(h)); --live; }
void bcg_ts_reset(uint64_t h) { ts_parser_reset(PARSER(h)); }
void bcg_ts_free(uint64_t h) { ts_tree_delete(TREE(h)); --live; }

int bcg_ts_language(uint64_t h, const uint8_t *key, size_t n) {
#define SELECT(id) if (n == sizeof(#id)-1 && !memcmp(key, #id, n)) \
    return ts_parser_set_language(PARSER(h), tree_sitter_##id()) ? 1 : -1;
    GRAMMARS(SELECT)
    return 0;
}

typedef struct {
    const uint8_t *src;
    uint32_t len;
    uint64_t start, timeout;
    bool cancelled;
} Input;

static const char *read_input(void *payload, uint32_t offset, TSPoint point, uint32_t *size) {
    (void)point;
    Input *in = payload;
    *size = offset < in->len ? in->len - offset : 0;
    return *size ? (const char *)in->src + offset : "";
}

static uint64_t micros(void) {
#ifdef _WIN32
    LARGE_INTEGER count, frequency;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&count);
    return (count.QuadPart / frequency.QuadPart) * 1000000 +
           (count.QuadPart % frequency.QuadPart) * 1000000 / frequency.QuadPart;
#else
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000 + t.tv_nsec / 1000;
#endif
}
static bool expired(TSParseState *state) {
    Input *in = state->payload;
    in->cancelled = micros() - in->start >= in->timeout;
    return in->cancelled;
}

uint64_t bcg_ts_parse(uint64_t h, const uint8_t *src, size_t len, uint64_t timeout, uint64_t *id, int32_t *cancelled) {
    Input in = {src, (uint32_t)len, timeout ? micros() : 0, timeout, false};
    TSInput input = {&in, read_input, TSInputEncodingUTF8, NULL};
    TSParseOptions options = {&in, timeout ? expired : NULL};
    TSTree *tree = ts_parser_parse_with_options(PARSER(h), NULL, input, options);
    *cancelled = in.cancelled;
    if (tree) {
        ++live;
        *id = ++serial;
    }
    return (uintptr_t)tree;
}

// Copy opaque node bits across the ABI without aliasing Blood storage.
typedef struct { uint64_t words[4]; } Raw;
_Static_assert(sizeof(TSNode) <= sizeof(Raw), "unexpected TSNode layout");
static TSNode unpack(const Raw *raw) {
    TSNode node;
    memcpy(&node, raw, sizeof node);
    return node;
}
static Raw pack(TSNode node) {
    Raw raw = {0};
    memcpy(&raw, &node, sizeof node);
    return raw;
}

Raw bcg_ts_root(uint64_t h) { return pack(ts_tree_root_node(TREE(h))); }
int bcg_ts_null(const Raw *r) { return ts_node_is_null(unpack(r)); }
Raw bcg_ts_field(const Raw *r, const uint8_t *key, size_t n) {
    return pack(ts_node_child_by_field_name(unpack(r), (const char *)key, (uint32_t)n));
}
#define NODE_OP(name) Raw bcg_ts_##name(const Raw *r) { return pack(ts_node_##name(unpack(r))); }
NODE_OP(parent)
NODE_OP(next_sibling)
NODE_OP(prev_sibling)
NODE_OP(next_named_sibling)
NODE_OP(prev_named_sibling)
Raw bcg_ts_child(const Raw *r, uint32_t i) { return pack(ts_node_child(unpack(r), i)); }
Raw bcg_ts_named_child(const Raw *r, uint32_t i) { return pack(ts_node_named_child(unpack(r), i)); }
#define VALUE(name) uint64_t bcg_ts_##name(const Raw *r) { return ts_node_##name(unpack(r)); }
VALUE(child_count)
VALUE(named_child_count)
VALUE(is_named)
VALUE(is_missing)
VALUE(is_error)
VALUE(has_error)

typedef struct { uint32_t start, end; TSPoint from, to; } Range;
Range bcg_ts_range(const Raw *r) {
    TSNode n = unpack(r);
    return (Range){ts_node_start_byte(n), ts_node_end_byte(n),
                   ts_node_start_point(n), ts_node_end_point(n)};
}

uint64_t bcg_ts_kind(const Raw *r, uint8_t *dst, size_t cap) {
    const char *name = ts_node_type(unpack(r));
    size_t len = strlen(name);
    if (len <= cap) memcpy(dst, name, len);
    return len;
}

uint32_t bcg_ts_abi(uint64_t h) {
    return ts_language_abi_version(ts_tree_language(TREE(h)));
}

uint64_t bcg_ts_child_field(const Raw *r, uint32_t index, uint8_t *dst, size_t cap) {
    const char *name = ts_node_field_name_for_child(unpack(r), index);
    if (!name) return 0;
    size_t len = strlen(name);
    if (len <= cap) memcpy(dst, name, len);
    return len;
}
