// error: clongdouble has no method 'sin': it is a method of 'f64', 'f32', 'c64', 'c32'
let main():i32 {
    var a:clongdouble = 1.5
    println(a.sin())
    return 0
}
