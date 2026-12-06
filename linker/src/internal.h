/* Private bounded linker storage. Context destruction owns every accepted copy. */
#ifndef SWL_INTERNAL_H
#define SWL_INTERNAL_H
#include "swl.h"

#define SWL_LIMIT (64u * 1024u * 1024u)
#define SWL_OBJECT_LIMIT 4096U /* Object and archive member cap. / Лимит объектов и членов архива. */
#define SWL_RESOURCE_LIMIT 1024U /* Resource and event caps. / Лимиты ресурсов и событий. */
#define SWL_INITIAL_OBJECT_CAPACITY 16U /* Initial allocation for code objects. / Начальный размер таблицы кода. */
#define SWL_AVM1_GET_MEMBER 0x4eU /* Bounded, payload-free member read in a SWO action block. */
#define SWL_AVM1_SET_MEMBER 0x4fU /* Bounded, payload-free member write in a SWO action block. */
#define SWL_AVM1_RETURN 0x3eU /* Return one stack value from a nested action block. */
#define SWL_AVM1_FUNCTION_DEPTH 5U /* One root callback and up to four lexical children. */
#define SWL_AVM1_PARAMETERS 8U /* Maximum formal count in a SWO method. */
#define SWL_AVM1_PARAMETER_LENGTH 253U /* Byte limit for one formal name. */


/* Canonical owned object: name plus validated AVM1 ActionEnd-terminated bytes. */
typedef struct
{
    char name[256];
    unsigned char *data;
    size_t size;
    unsigned flags;
} Item;


/* Resource payload plus SWF character ID and whether PlaceObject is legal. */
typedef struct
{
    Item item;
    unsigned id;
    int displayable;
} Asset;


/* Ordered placement/sound command; coordinates are caller-supplied pixels. */
typedef struct
{
    unsigned tag, id, x, y, depth;
} Event;


struct SwlContext
{
    SwlOptions options;
    Item *objects;
    Asset assets[SWL_RESOURCE_LIMIT];
    Event events[SWL_RESOURCE_LIMIT];
    size_t count, object_capacity, asset_count, event_count, bytes;
};


/* Growable emission buffer; failed is sticky and forbids partial publication. */
typedef struct
{
    unsigned char *data;
    size_t size, capacity;
    int failed;
} Buffer;


int swl_fail(char *, size_t, const char *);


uint32_t swl_u32(const unsigned char *);


void swl_bytes(Buffer *, const void *, size_t);


void swl_byte(Buffer *, unsigned);


void swl_word(Buffer *, unsigned);


void swl_dword(Buffer *, uint32_t);


void swl_tag(Buffer *, unsigned, const void *, size_t);


void swl_rect(Buffer *, unsigned, unsigned);


void swl_resources(SwlContext *, Buffer *);
#endif
