// error: expected '}', found ';'
// a ; in braces where no function goes (#808): kelvinc reads a list
// there; kc said expected an expression
var n:int64 = 0
struct pt { x:int64, y:int64 }
let run(f:()) { f() }
let main():int32 {
    var x:int64 = { println("a"); println("b") }
    println(x)
    return 0
}
