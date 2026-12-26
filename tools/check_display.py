"""The display must show a knob while it turns, and only then: python3 check_display.py"""
import ctypes as C, random
import check_controls as cc, check_cv
check_cv.build(cc.ROOT + "/src", check_cv.OUT); cc.LIB = check_cv.OUT; l = cc.lib()
l.t_knobshow.argtypes = [C.c_int, C.c_int, C.c_float, C.c_int, C.c_double, C.POINTER(C.c_double), C.POINTER(C.c_int)]
until, shown = C.c_double(0), C.c_int(-1)
go = lambda k, x, t, first=0, reset=0: l.t_knobshow(reset, k, x, first, t, until, shown)
random.seed(1); go(0, .5, 0, 1, 1); go(1, .2, 0, 1)
for i in range(20000): go(0, .5 + random.uniform(-.008, .008), i * .01)
assert until.value == 0; print("a still knob never takes the display")
t = 300.; seen = []
for i in range(101): t += .01; go(0, .5 + .5 * i / 100, t); seen.append(shown.value)
assert seen[-1] == 99 and seen == sorted(seen) and until.value > t + 1; print("turning up:", seen[1], "to", seen[-1])
for i in range(200):
    t += .01
    if t < until.value: go(0, 1 - random.uniform(0, .008), t)
assert t > until.value; print("goes back to the preset number even if the reading trembles")
for i in range(101): t += .01; go(1, .2 - .2 * i / 100, t)
assert shown.value == 0; print("turning down reaches 0")
until.value, shown.value = t + 1.5, 7; go(1, .008, t + .1); assert shown.value == 7; print("a function's value is not disturbed")
