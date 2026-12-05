// p.quot of a C struct's pointer: its member is p^.quot, in kelvinc as in
// kc, and as of a Kelvin struct's pointer, where kelvinc said div_t^ has no
// member (#895)
#import <stdlib.h> as C
let main():int32 {
    var d:div_t = div(7, 2)
    let p := &d
    println(p.quot)
    return 0
}
// error: '.quot' of div_t^, a pointer: its member is 'p^.quot'
