#pragma once
namespace Demi
{
struct Take
{
    const char* actor;
    const char* name;
    const char* action;
    const char* source;
    float seconds;
};
inline constexpr Take Catalog[]={
#define DE_TAKE(A,B,C,D,E) {A,B,C,D,E},
#include "Motion/PerformanceTable.inl"
#undef DE_TAKE
};
static_assert(sizeof(Catalog)/sizeof(Take)==108);
}
