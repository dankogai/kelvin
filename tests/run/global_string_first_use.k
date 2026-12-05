// a global String of a literal, of $"..." and of an f128 given a bool is
// given its value at its first use, as kelvinc gives it, where kc's C
// wrote a call where C wants a constant (#894)
var gs:String = "abc"
var journal = $""
let j = $"def"
let gx:float128 = true
let main():int32 {
    journal += &gs
    journal += &j
    println(journal, " ", journal.count, " ", gx)
    return 0
}
// out: abcdef 6 1.0
