// error: '.dec' is a property of integers and of f32/f64, and this is clongdouble, C's long double: convert it, as in 'f64(x).dec'
let main():i32 {
    var a:clongdouble = 1.5
    println(a.dec)
    return 0
}
