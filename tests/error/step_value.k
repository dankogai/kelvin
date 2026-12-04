// '++' of a value, (a + 1)++: Kelvin's words in kelvinc too, as kc
// says them, where C said the expression is not assignable (#884)
let main():int32 {
    let a = 1
    (a + 1)++
    return 0
}
// error: '++' is for pointers, and this is i64: write 'x += 1'
