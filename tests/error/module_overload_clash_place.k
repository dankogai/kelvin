// an own prime_u64 of another result beside <Prime>'s: the error at the
// program's, the module's read first at its #import, in kc as in kelvinc,
// where kc said it at Prime.kh (#895)
#import <Prime>
let prime_u64(n:u64):i64 { 1 }
let main():int32 {
    println(prime_u64(3))
    return 0
}
// error: 'prime_u64' is declared with these parameter types already, with another result: overloads differ in their parameter types
