// (x){1} of a variable, which names no type: a value in parentheses, and
// its '{' what follows, in both, where kelvinc's C refused it as a
// compound literal (#899)
let main():int32 {
    let x = 1
    println((x){1})
    return 0
}
// error: expected ')', found '{'
