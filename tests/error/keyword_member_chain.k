// a keyword after a member's '.', pt.kind.int, names no member in both,
// where kc said enum color has no member 'int' (#867, kept by the
// review #868)
enum color { red, green }
struct point { kind:color; v:float64 }
let main():int32 {
    let pt:point = {red, 1.0}
    println(pt.kind.int)
    return 0
}
// error: expected a member or method name, found 'int'
