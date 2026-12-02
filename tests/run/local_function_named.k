// A variable that holds a function is what its name calls, whatever
// functions of the prelude have the name too (#830): sin and norm are
// many functions, and gcd two since ci128. kc chose among the functions
// and refused the call, where kelvinc called the variable
let main():i32 {
    let sin:(int64):int64 := { (a:int64):int64 in a + 1 }
    let norm:(int64):int64 := { (a:int64):int64 in a * a }
    let gcd:(int64, int64):int64 := { (a:int64, b:int64):int64 in b == 0 ? a : $(b, a % b) }
    println(sin(3), " ", norm(5), " ", gcd(48, 18))
    return 0
}
// out: 4 25 6
