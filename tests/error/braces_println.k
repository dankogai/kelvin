// error: a list is not a value here: write a compound literal, as in '(i32[3]){1, 2, 3}'; as a function with no parameters and no result, this would do nothing
// braces given to println (#808): a function of no parameters and no
// result that would do nothing, as of C's function's argument; it was
// C's warning of kc's C, which built it
var n:int64 = 0
struct pt { x:int64, y:int64 }
let run(f:()) { f() }
let main():int32 {
    println({ 5 })
    return 0
}
