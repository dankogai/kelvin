// error: this value would be dropped: a body returns its value without 'return' only when it is one expression, so write 'return' before it
// {1, 2} at a body's end is a block of one expression, C's comma, said
// at its start (#808): kc said it at the 2
var n:int64 = 0
struct pt { x:int64, y:int64 }
let run(f:()) { f() }
let main():int32 {
    let t:():pt := { {1, 2} }
    println(t().x)
    return 0
}
