#pragma once
#include "manual_climb_gesture.hpp"

namespace thief {
struct ManualClimbPull {
    std::array<bool,2> used{};
    uint64_t actionUntil{},openSince{},retryAfter{};
    unsigned activeHand=2;
    ManualClimbCommand action{};
    uint64_t previousTick{};
    std::array<float,2> previousVertical{};

    ManualClimbCommand update(const std::array<bool,2>& held,
        const std::array<bool,2>& pressed,const std::array<float,2>& lateral,
        const std::array<float,2>& vertical,bool bothOpen,uint64_t tick) {
        std::array<float,2> upwardSpeed{};
        if(previousTick&&tick>previousTick&&tick-previousTick<=65){
            for(unsigned i=0;i<2;++i)
                upwardSpeed[i]=(vertical[i]-previousVertical[i])*1000.f/float(tick-previousTick);
        }
        previousVertical=vertical;
        previousTick=tick;
        for(unsigned i=0;i<2;++i)if(!pressed[i])used[i]=false;
        if(!bothOpen)openSince=retryAfter=0;
        if(bothOpen){
            activeHand=2;
            if(!openSince)openSince=tick;
            if(tick-openSince>=260&&tick>=retryAfter){
                retryAfter=tick+450;
                actionUntil=tick+105;
            }
            return {0,0,false,retryAfter&&tick<actionUntil};
        }
        if(activeHand<2&&tick<actionUntil)return action;
        activeHand=2;
        for(unsigned i=0;i<2;++i){
            if(!held[i]||used[i])continue;
            const float dx=lateral[i],dy=vertical[i];
            if(std::abs(dx)>.060f&&std::abs(dx)>1.12f*std::abs(dy))
                action={std::copysign(.96f,dx),0,false,false};
            else if(std::abs(dy)>.14f&&std::abs(dy)>1.45f*std::abs(dx)&&
                    (dy<0.f||upwardSpeed[i]>.85f))
                action={0,std::copysign(.85f,dy),dy>0.f,false};
            else continue;
            used[i]=true;
            activeHand=i;
            actionUntil=tick+(action.x!=0.f?170:140);
            return action;
        }
        return {};
    }
};
}
