#pragma once
#include <algorithm>
#include <cmath>
struct FramePacer316 {
 static constexpr double Interval=1.0/30.0;
 double next=0;
 double remaining(double now)const{return next>now?next-now:0;}
 void begin(double now){next=now+Interval;} // No burst of catch-up frames after I/O.
};
