/* Copyright (c) 2026 bhgv
 * [GC:] EN: Check exact replacement arguments, counted return and revocation.
 * RU: Проверить точные аргументы замены, результат с длиной и отзыв.
 */
#include "text_callbacks.hpp"
#include "../../src/core/object_root_scope.hpp"
#include "flashvm/gc.h"
#include <cstdio>
#include <cstring>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"native replace:%d: %s\n",__LINE__,#x); return false; } } while (0)

namespace
{
/* EN: Create borrowed text. RU: Создать заимствованную строку. */
FVM_Value text(const char *s)
{
    FVM_Value out;
    fvm_value_string(&out,s);
    return out;
}


/* EN: Compare bytes including embedded NUL. RU: Сравнить байты с NUL. */
bool same(const FVM_Value &out,const char *s,size_t size)
{
    return out.type==FVM_VALUE_STRING && fvm_value_string_size(&out)==size &&
        !std::memcmp(out.string,s,size);
}
}


bool text_callbacks(FVM_Object *root,State &state,const FVM_Value &callback,
    GuestMember replace,GuestMember construct)
{
    FVM_Value out,regex;
    const unsigned int before=state.calls;
    FVM_Value args[]={text("ababa"),text("replace"),text("ba"),callback};
    CHECK(replace(root,args,out)==FVM_OK && same(out,"a$&\0ba",6));
    CHECK(state.calls==before+1);
    /* EN: Test global matches, participating and nonparticipating capture and offsets.
     * RU: Проверить global, участвующий и неучаствующий захват и смещения. */
    const FVM_Value pattern[]={text("(b)(z)?a"),text("g")};
    CHECK(construct(root,pattern,regex)==FVM_OK && regex.type==FVM_VALUE_OBJECT);
    FVM_ObjectRootScope keep(root->owner,regex.object);
    args[2]=regex;
    CHECK(fvm_gc_collect(root->owner,0)==FVM_OK);
    CHECK(replace(root,args,out)==FVM_OK && same(out,"a$&\0$&\0",7));
    CHECK(state.calls==before+3 && state.text_calls==3 && state.blocked==state.calls);
    return true;
}


bool revoked_text_callback(FVM_Object *root,State &state,const FVM_Value &callback,GuestMember replace)
{
    FVM_Value out;
    const unsigned int before=state.calls;
    FVM_Value args[]={text("ababa"),text("replace"),text("ba"),callback};
    CHECK(replace(root,args,out)==FVM_NOT_FOUND && state.calls==before);
    args[2]=text("xx");
    CHECK(replace(root,args,out)==FVM_OK && same(out,"ababa",5) && state.calls==before);
    return true;
}
