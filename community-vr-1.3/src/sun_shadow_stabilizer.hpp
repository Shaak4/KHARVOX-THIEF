#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace thief {
struct SunShadowBounds {
    float x{},y{},radius{};
};

struct SunShadowStabilizer {
    SunShadowBounds retained{};
    uint64_t previous{};
    SunShadowBounds update(SunShadowBounds live,uint64_t tick){
        if(!std::isfinite(live.x)||!std::isfinite(live.y)||!std::isfinite(live.radius)||
           live.radius<1.f||live.radius>2000.f)return live;
        const float slack=std::clamp(live.radius*.0125f,.15f,.45f);
        const float drift=std::max(std::abs(live.x-retained.x),std::abs(live.y-retained.y));
        if(!previous||tick<previous||tick-previous>250||
           drift+live.radius>retained.radius||retained.radius-live.radius>2.f*slack){
            retained={live.x,live.y,live.radius+slack};
        }
        previous=tick;
        return retained;
    }
};
}
