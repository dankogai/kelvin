// names read where no C header is imported, each declared, none refused
// as declared nowhere (#890): a global, a let and an enumerator written
// after main, a function written after it read as a value, a case's and
// an if let's bindings, a for's, a prelude enumerator bare, nfd, and the
// case words of .is(ok) (#892)
let main():int32 {
    let f:(i64):i64 := later
    var t:tint = cyan
    var r:Result<i64, String> = ok(total)
    switch r { case ok(v): print(v, " "); case err(e): print(e, " ") }
    if let ok(w) = r { print(w + limit, " ") }
    for k, v in ${"a": 1} { print(k, v, " ") }
    var s = $"é"
    println(f(2), " ", t == cyan, " ", r.is(ok), " ", s.normalize(nfd).codepoints.count, " ", `${total}`)
    return 0
}
var total:i64 = 7
let later(x:i64):i64 { return x + total }
enum tint { blue, cyan }
let limit = 3
// out: 7 10 a1 9 true true 2 7
