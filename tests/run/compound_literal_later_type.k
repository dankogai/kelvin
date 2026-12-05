// (T){...} and sizeof(T) of a struct, a union or C's enum written after
// the function that names it: a type both compilers see, as a declared
// one, where kc said 'Late' names no type and its C failed (#894)
let main():int32 {
    let a = (Late){1.5, 2}
    println(a.x, " ", a.n, " ", (Late){.n = 3}.n)
    println((Word){.i = 1}.i, " ", (Hue){1} == blue)
    println(sizeof(Late) == sizeof(Late^) * 2, " ", sizeof(Word))
    return 0
}
struct Late { x:float64; n:int32 }
union Word { i:int32; f:float32 }
enum Hue { red, blue }
// out: 1.5 2 3
// out: 1 true
// out: true 4
