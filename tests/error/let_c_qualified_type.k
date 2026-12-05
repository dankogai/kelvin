// let d:C.div_t = ...: a let of the type C, as kelvinc reads it, needs a
// value, in kc as in kelvinc, where kc said expected ';' (#895)
#import <stdlib.h> as C
let main():int32 {
    let d:C.div_t = {.quot = 3}
    println(d.quot)
    return 0
}
// error: a let needs a value: write 'let d = ...', or 'var d' if it changes later
