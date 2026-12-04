// braces as the count of [P](n): a list is not a value here, as kelvinc
// says it, in kc too, where kc said a let's count is computed at run
// time, or of two, expected ')' (#880)
struct P { x:f64 }
let main():int32 {
    let a = [P]({.x = 1.0})
    println(a.count)
    return 0
}
// error: a list is not a value here: write a compound literal, as in '(point){1, 2}' or '([i32])[1, 2, 3]'; an anonymous function here writes its parameters, as in '{ (a:i64):i64 in a + 1 }'
