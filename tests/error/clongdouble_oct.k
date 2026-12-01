// error: '.oct' is a property of integers; f32 and f64 have .dec and .hex
let main():i32 {
    var a:clongdouble = 1.5
    println(a.oct)
    return 0
}
