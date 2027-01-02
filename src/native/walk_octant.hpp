#pragma once
#include <cmath>
#include <cstdint>
namespace ffx {
inline int walkOctant(double degrees) {
    return (static_cast<int>(std::round(degrees/45))+8)&7;
}
struct WalkOctant {
    int current=-1;
    uint64_t since=0;
    int choose(double degrees,uint64_t now,bool hysteresis=true) {
        const int desired=walkOctant(degrees);
        if(desired==current) return current;
        if(hysteresis && current>=0) {
            const double difference=std::remainder(degrees-current*45,360.0);
            const int gap=std::abs(desired-current);
            if(std::abs(difference)<=32.5 || ((gap==1 || gap==7) && now-since<250)) return current;
        }
        since=now;
        return current=desired;
    }
};
}
