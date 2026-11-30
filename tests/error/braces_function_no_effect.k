// error: this function, of type (), has no result, so its body would discard this value: write a call or an assignment, or give the type a result
// {1, 2} where a function of no result goes is its body, one
// expression that does nothing, said at its comma (#808): kc said this
// is no function, where () goes
var n:int64 = 0
struct pt { x:int64, y:int64 }
let run(f:()) { f() }
let main():int32 {
    run({1, 2})
    return 0
}
