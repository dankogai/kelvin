// an argument of a function defined inside a function is of its
// parameter's type (#799), by the name written: kc left it to C
let main():int32 {
    let inner(c:cstr):int64 { return 1 }
    println(inner(5))
    return 0
}
// error: 'c' of 'inner' is a cstr, and this is a number
