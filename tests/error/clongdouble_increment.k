// error: '++' is for pointers, and this is clongdouble: write 'x += 1'
let main():i32 {
    var a:clongdouble = 1.5
    a++
    return 0
}
