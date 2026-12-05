// an own struct BigFloat beside <BigNum>'s: the error at the program's,
// the module's named first, in kc as in kelvinc, where kc said it at
// BigNum.kh (#895)
#import <BigNum>
struct BigFloat { x:f64 }
let main():int32 {
    var b:BigFloat
    b.x = 1.0
    println(b.x)
    return 0
}
// error: 'BigFloat' is struct BigFloat already (BigNum.kh:268), and this is struct BigFloat: a name at the top level names one thing, so name this one otherwise
