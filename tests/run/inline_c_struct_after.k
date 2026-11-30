// a function written before an #inline C that takes a struct written
// after it, which holds one of the C's types (#807): kelvinc moved the
// struct up to the function, past the C that declares its member's
// type, C's error, unknown type name; the function goes after the
// struct, and the C calls a function written before it still
let bump(n:int64):int64 { n + 1 }
let area(b:box):int64 { return b.w * b.h + bump(0) }
let grow(b:box^) { b^.w += 1 }
#inline C {
typedef struct { int64_t v; } cval;
static int64_t twice_bump(void) { return bump(1) * 2; }
}
struct box { w:int64, h:int64, c:cval }
let main():int32 {
    var g:box
    g.w = 2
    g.h = 3
    g.c.v = 5
    grow(&g)
    println(area(g), " ", twice_bump(), " ", g.c.v)
    return 0
}
// out: 10 4 5
