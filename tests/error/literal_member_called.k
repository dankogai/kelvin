// a number literal's member it has not, called (#854)
let main():int32 {
    println(1.nosuch())
    return 0
}
// error: '1.nosuch': literals have no suffixes in Kelvin, and 'nosuch' is not a method
