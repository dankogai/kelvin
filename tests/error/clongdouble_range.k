// error: a range is of integers, not clongdouble
let main():i32 {
    for x:clongdouble in 0..<2 { println(x) }
    return 0
}
