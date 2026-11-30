// error: assignment is a statement in Kelvin, not a value: assign on a line of its own
// an assignment in braces where no function goes (#808): kelvinc reads
// a list there; kc said expected an expression, found '+='
var n:int64 = 0
struct pt { x:int64, y:int64 }
let run(f:()) { f() }
let main():int32 {
    var x:int64 = { n += 1 }
    println(x)
    return 0
}
