// a C enum's value's text, c.cstr, is its number, as enums.md has it
// and kelvinc prints it; kc refused it as a member the enum has not
// (#856)
enum color { red, green, blue }
enum sign { minus = -1, zero, plus }
struct dot { c: color; x: float64 }
let pick(i:int64):color { i == 0 ? red : blue }
let main():int32 {
    let c:color = green
    println(c.cstr, " ", blue.cstr)
    let s:sign = minus
    println(s.cstr, " ", plus.cstr)
    let d:dot = {blue, 1.0}
    let a:[color] = [red, blue]
    println(d.c.cstr, " ", a[0].cstr, " ", pick(1).cstr)
    let t := c.cstr
    let u = String(t)
    println(u, " ", c.cstr.count)
    return 0
}
// out: 1 2
// out: -1 1
// out: 2 0 2
// out: 1 1
