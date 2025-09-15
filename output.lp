Min
4 XA4
Subject To
\ 开始时间约束
  X4 = 1
  Xb1 + Xb2 + Xb3 = 1
  Xg1 + Xg2 = 1
  Xh1 = 1
  Xi1 = 1
  Xj1 = 1
  Xk2 + Xk3 = 1
  Xl2 = 1
  Xm2 = 1
  Xn3 = 1
  Xo3 + Xo4 = 1
  Xp2 + Xp3 + Xp4 = 1
  Xq4 = 1
  XA4 = 1
\ 顺序依赖约束
  1 Xg1 + 2 Xg2 - 2 Xk2 - 3 Xk3 >= 3
  1 Xh1 - 2 Xk2 - 3 Xk3 >= 3
  1 Xi1 - 2 Xk2 - 3 Xk3 >= 3
  1 Xh1 - 2 Xl2 >= 2
  1 Xi1 - 2 Xl2 >= 2
  1 Xj1 - 2 Xl2 >= 2
  1 Xi1 - 2 Xm2 >= 2
  1 Xj1 - 2 Xm2 >= 2
  2 Xl2 - 3 Xn3 >= 2
  2 Xm2 - 3 Xn3 >= 2
  1 Xb1 + 2 Xb2 + 3 Xb3 - 3 Xo3 - 4 Xo4 >= 2
  1 Xh1 - 3 Xo3 - 4 Xo4 >= 2
  2 Xk2 + 3 Xk3 - 3 Xo3 - 4 Xo4 >= 2
  1 Xg1 + 2 Xg2 - 2 Xp2 - 3 Xp3 - 4 Xp4 >= 1
  3 Xn3 - 4 Xq4 >= 1
  4 XA4 - 3 Xo3 - 4 Xo4 >= 2
  4 XA4 - 2 Xp2 - 3 Xp3 - 4 Xp4 >= 1
  4 XA4 - 4 Xq4 >= 1
\ 资源约束
  Xh1 <= 2
  Xg1 + Xj1 <= 2
  Xi1 <= 1
  Xl2 + Xm2 <= 2
  Xg2 + Xk2 <= 2
  Xp2 <= 1
  Xn3 + Xo3 <= 2
  Xk3 <= 2
  Xp3 <= 1
  Xo4 <= 2
  Xp4 + Xq4 <= 1
Binary
X4
XA4
Xb1
Xb2
Xb3
Xg1
Xg2
Xh1
Xi1
Xj1
Xk2
Xk3
Xl2
Xm2
Xn3
Xo3
Xo4
Xp2
Xp3
Xp4
Xq4
End
