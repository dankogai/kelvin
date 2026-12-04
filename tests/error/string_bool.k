// true where a String goes is a bool, as where a struct goes (#879),
// in both compilers: kelvinc said a number, and kc's C failed (#884)
let main():int32 {
    var s:String = true
    return 0
}
// error: 's' is a String, and this is a bool
