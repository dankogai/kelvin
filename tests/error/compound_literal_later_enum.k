// (Hue){1.0}.x of C's enum written after main: the enum's sentence in
// both, where kc said 'Hue' names no type (#894)
let main():int32 {
    println((Hue){1.0}.x)
    return 0
}
enum Hue { red, blue }
// error: enum Hue has no member 'x'
