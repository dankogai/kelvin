// (!t)++: a bool stepped, in kelvinc's words as in kc's, where C's error
// came (#895)
let main():int32 {
    let t = true
    (!t)++
    println(t)
    return 0
}
// error: '++' is for pointers, and this is bool: write 'x += 1'
