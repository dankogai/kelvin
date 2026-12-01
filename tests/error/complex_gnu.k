// GNU C's __complex__ names <math>'s cf64 and cf32 (#404)
let main():i32 {
    var z:__complex__ f64
    return 0
}
// error: '__complex__' is a C compiler keyword; use cf64 or cf32 of #import <math> (#404)
