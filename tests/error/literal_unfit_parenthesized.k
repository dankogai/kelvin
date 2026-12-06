// n += (300) of an i8, a literal in parentheses that does not fit:
// kc's sentence at the 300 in kelvinc too, where kelvinc built it, as
// n += 300 (#663, #900); (127) fits
let main():int32 {
    var n:i8 = (127)
    n += (300)
    println(n)
    return 0
}
// error: 300 does not fit i8, whose values are -128 to 127
