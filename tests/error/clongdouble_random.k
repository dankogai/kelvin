// error: '.random()' is of an integer's type, of f32, f64 or of bool, and clongdouble is C's long double: convert one, as in 'clongdouble(f64.random())'
let main():i32 {
    println(clongdouble.random())
    return 0
}
