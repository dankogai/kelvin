// a C enum's value's text, c.cstr, where #856's runs left it out: a
// template, an argument, a method's member, an Optional, a Dictionary's
// value, a String's, its own text's text and a value made 'as' the enum,
// each its number in both compilers (#856, #857)
enum color { red, green, blue }
struct holder { c: color }
let width(t:cstr):int64 { t.count }
let holder.text():String { String(.c.cstr) }
let main():int32 {
    let c:color = green
    let s = $`${c.cstr}! ${c}`
    println(s, " ", width(blue.cstr))
    let h:holder = {blue}
    let o:color? = blue
    var d = Dictionary<int64, color>()
    d[1] = red
    println(h.text(), " ", o!.cstr, " ", d[1]!.cstr)
    var t = String()
    t += c.cstr
    println(t, " ", String(c.cstr) == "1", " ", c.cstr.cstr, " ", (c).cstr)
    let i:int32 = 2
    let e = i as color
    println(e.cstr)
    return 0
}
// out: 1! 1 1
// out: 2 2 0
// out: 1 true 1 1
// out: 2
