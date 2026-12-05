// n += 300 of an i8: a literal that does not fit the type it goes into,
// refused as let x:i8 = 300 is (#663), the user's answer, in kelvinc as
// in kc (#897), where kelvinc built it, 45; n += 1.5 and n = n + 300
// are still built
let main():int32 {
    var n:int8 = 1
    n += 1.5
    n = n + 300
    n -= 300
    println(n)
    return 0
}
// error: 300 does not fit i8, whose values are -128 to 127
