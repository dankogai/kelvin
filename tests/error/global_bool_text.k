// a global's written type is checked in kc as in kelvinc (#884): text
// where a bool goes is refused, where kc built it, true (#892)
let gb:bool = "a"
let main():int32 {
    println(gb)
    return 0
}
// error: 'gb' is a bool, and this is text
