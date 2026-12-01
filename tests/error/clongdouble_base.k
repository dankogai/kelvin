// error: a base is for reading an integer from text; clongdouble(text) reads decimal, or C's hex floats as in "0x1.8p1"
let main():i32 {
    println(clongdouble("12", 8))
    return 0
}
