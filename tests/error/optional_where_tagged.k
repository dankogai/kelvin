// an i64? where an enum with values goes: the Optional's sentence in kc
// too, where C's error of kc's C came, and fig, not struct fig, in
// kelvinc (#900)
enum fig { circle: f64; square: f64 }
let main():int32 {
    let x:i64? = 1
    var c:fig = x
    println(c)
    return 0
}
// error: this is i64?, an Optional, where fig goes: unwrap it with '!', or give a default with '??'
