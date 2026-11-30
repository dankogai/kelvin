// error: a list is not a value here: write a compound literal, as in '(point){1, 2}' or '([i32])[1, 2, 3]'; an anonymous function here writes its parameters, as in '{ (a:i64):i64 in a + 1 }'
// braces as an arm of a choice are a list, no value: no type is wanted
// of an arm (#808). kc built them, a function's body, and one that
// names $0 too
var n:int64 = 0
let run(f:()) { f() }
let main():int32 {
    run(n > 0 ? { println("y") } : { println("z") })
    return 0
}
