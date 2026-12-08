#define THIEF_MANUAL_CLIMB_NATIVE_ANIMATION
#include "manual_climb_bridge.hpp"
#include <cassert>
int main() {
 using namespace manual_climb_bridge;
 Vector forward{};
 assert(horizontalForward({0,0,0,1},forward));
 assert(lateralBetween({-.2f,0,0},{0,0,0},forward,1.f)>.19f);
 assert(lateralBetween({9.8f,2,6},{10,2,6},forward,1.f)>.19f);
 const float quarter=std::sqrt(.5f);
 assert(horizontalForward({0,quarter,0,quarter},forward));
 assert(lateralBetween({0,0,.2f},{0,0,0},forward,1.f)>.19f);
}
