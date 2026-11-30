// zeros of a count computed at run time where a cstr goes (#800), an
// argument's as a declaration's
let tx(c:cstr):int64 { return 1 }

let main():int32 {
    var n:int64 = 2
    println(tx([uint8](n)))
    return 0
}
// error: [u8](n) of a count computed at run time is no value in C: declare the array, 'var a:[u8](n)', and give it
