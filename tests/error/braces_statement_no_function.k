// error: expected an expression, found 'return'
// braces of statements where no function goes (#808): kelvinc reads a
// list there, and says what is no list's; kc, which read a body, says it too
var n:int64 = 0
struct pt { x:int64, y:int64 }
let run(f:()) { f() }
let main():int32 {
    var x:int64 = { return 7 }
    println(x)
    return 0
}
