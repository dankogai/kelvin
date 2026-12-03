// an integer's bits are an Array of bools, which has no .cstr: kelvinc
// says kc's sentence (#858), where C's error came
let main():int32 {
    let i:int32 = 5
    println(i.bits.cstr)
    return 0
}
// error: an Array has no member 'cstr': see its properties and methods in documents/arrays.md
