// a program that imports BigInt and names f128, whose module imports
// BigInt too (#851): kelvinc read f128's declarations before BigInt's,
// and refused f128.kh's 'lent BigInt'
#import <BigInt>
let main():int32 {
    let x:f128 = 1.5
    let b = 12n
    println(x, " ", b * b, " ", sqrt(x))
    return 0
}
// out: 1.5 144n 1.22474487139158904909864203735294562
