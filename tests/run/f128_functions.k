// f128's functions (#815), with #import <BigNum>: exp, log, sin and their
// kin, pow and atan2, each BigFloat's, reckoned past an f128's bits and
// rounded once to the nearest f128
#import <BigNum>

let main():i32 {
    let one:f128 = 1
    let half:f128 = 0.5
    // what they are known to be, to the last bit
    println(exp(one) == f128.e, " ", log(f128(2)) == f128.ln2, " ", f128(10).log() == f128.ln10, " ", atan(one) * 4 == f128.pi)
    println(f128(2).pow(0.5) == f128.sqrt2, " ", f128(2).pow(0.5) == f128(2).sqrt(), " ", atan2(one, one) * 4 == f128.pi, " ", half.asin() * 6 == f128.pi)
    // each as a function and as a method
    println(one.exp(), " ", exp(one))
    println(sin(half), " ", cos(half), " ", tan(half))
    println(half.asin(), " ", half.acos(), " ", half.atan())
    println(half.sinh(), " ", half.cosh(), " ", half.tanh())
    println(half.asinh(), " ", (half + 1).acosh(), " ", half.atanh())
    println(pow(f128(2), f128(10)), " ", f128(10).pow(-5), " ", f128(2).pow(half), " ", one.atan2(-1))
    // where an f64 runs out of bits
    let tiny:f128 = 1e-30
    println(sin(tiny) == tiny, " ", exp(tiny), " ", log(1 + tiny), " ", cos(tiny) == 1)
    println(sin(f128.pi), " ", cos(f128.pi), " ", sin(f128.pi).f64 == 0.0)
    // the edges: no number, the infinities, the zeros' signs, past the range
    println(f128(-1).log(), " ", f128.zero.log(), " ", f128(2).asin(), " ", f128.nan.sin(), " ", f128.infinity.exp(), " ", (-f128.infinity).exp())
    println(sin(-f128.zero), " ", atan2(-f128.zero, one), " ", (-f128.zero).tanh(), " ", cos(-f128.zero), " ", exp(-f128.zero))
    println(exp(f128(12000)), " ", exp(f128(-12000)), " ", exp(f128(11356)), " ", exp(f128(-11400)))
    // an f128 as a BigFloat, exactly, and the nearest f128 to a BigFloat
    println(BigFloat(f128.pi), " ", f128(BigFloat.pi(200)) == f128.pi, " ", f128(BigFloat("0.1", 200)) == f128("0.1"))
    // an f64's are its own still, of the platform's C library: its last digit is not asked
    let s:f64 = sin(1.5)
    let e:f64 = exp(1.0)
    println(s > 0.9974949866 && s < 0.9974949867, " ", e > 2.7182818284 && e < 2.7182818285, " ", f128(e) == f128.e)
    return 0
}
// out: true true true true
// out: true true true true
// out: 2.71828182845904523536028747135266231 2.71828182845904523536028747135266231
// out: 0.479425538604203000273287935215571402 0.877582561890372716116281582603829681 0.546302489843790513255179465780285354
// out: 0.523598775598298873077107230546583832 1.04719755119659774615421446109316766 0.463647609000806116214256231461214397
// out: 0.521095305493747361622425626411491546 1.12762596520638078522622516140267203 0.462117157260009758502318483643672557
// out: 0.481211825059603447497758913424368423 0.962423650119206894995517826848736845 0.549306144334054845697622618461262805
// out: 1024.0 9.99999999999999999999999999999999966e-06 1.41421356237309504880168872420969798 2.3561944901923449288469825374596271
// out: true 1.00000000000000000000000000000099994 9.99942827125852854906663747789594265e-31 true
// out: 8.67181013012378102479704402604335225e-35 -1.0 false
// out: nan -inf nan nan inf 0.0
// out: -0.0 -0.0 -0.0 1.0 1.0
// out: inf 0.0 7.04914579998566243846196748833784977e+4931 1.10384044562529026680041474533509262e-4951
// out: 3.14159265358979323846264338327950279747906809813729557300450433187429671866298 true true
// out: true true false
