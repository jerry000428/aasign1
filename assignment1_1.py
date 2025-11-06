import turtle
turtle.pensize(3)
d = 0
k = 5
for j in range(10):
    for i in range(4):
        turtle.fd(k)
        d += (90 + 1)
        turtle.seth(d)
        k += 5
turtle.done()