#pragma once
#include <windows.h>
#include <tlhelp32.h>
#include <Xinput.h>
#include <safetyhook.hpp>
#include "manual_climb_gesture.hpp"
#include "ground_arm_jump.hpp"
#include "physical_bar_swing.hpp"
#include "physical_swimming.hpp"
#include "physical_rope_pull.hpp"
#include "sun_shadow_stabilizer.hpp"
#include "game_binary.hpp"
#ifdef THIEF_MANUAL_CLIMB_FREE_ARMS
#include "manual_climb_pull.hpp"
#endif
#include <cstddef>
#include <cstring>
#include <atomic>
#include <mutex>
#pragma comment(lib,"user32.lib")

namespace manual_climb_bridge {
namespace {
constexpr uintptr_t outputSite = 0x145132;
constexpr uintptr_t trackingRead = 0xb7f70;
bool lostLegacyProcess{};
constexpr uintptr_t climbAxes = 0x131300;
constexpr uintptr_t cinemaCopyGate = 0x43487;
constexpr uintptr_t afterCinemaCopy = 0x43d4f;
constexpr uintptr_t swimButtonPublish = 0x173a00;
constexpr uintptr_t nativeReloadBlock = 0xd9700;
constexpr uintptr_t nativeManualReload = 0xdcfb0;
constexpr uintptr_t nativeManualCocking = 0xe31f0;
constexpr uintptr_t activeWeaponSample = 0xcd750;
constexpr uintptr_t nativeUnderwaterSample = 0x1749c5;
constexpr uintptr_t groundRopeAttached = 0x145650;
constexpr uintptr_t contactRead = 0xca880;
constexpr uintptr_t worldGrip = 0x137a80;
constexpr uintptr_t rigMutex = 0x2ef1d0;
constexpr uintptr_t lockRig = 0x1956ac;
constexpr uintptr_t unlockRig = 0x1956d8;
constexpr uintptr_t freshRig = 0x1378a0;
constexpr uintptr_t climbCameraCenter = 0x12d323;
constexpr uintptr_t headJointPosition = 0x1381c0;
constexpr uintptr_t cameraPositionCommit = 0x12e242;
constexpr uintptr_t sunBoundsOutput = 0x80752;
constexpr uintptr_t sunResolveEntry = 0x75760;
constexpr uintptr_t shadowRasterCopy = 0x7bd10;
constexpr uintptr_t cloudShadowUpload = 0x93ed0;
constexpr unsigned char climbCameraBytes[]{
    0x40,0x38,0x75,0xa6,0x74,0x17,0x40,0x38,0x75,0xb0,0x75,0x11,
    0x83,0xbd,0xf0,0x00,0x00,0x00,0x0b,0x74,0x08,0x0f,0x57,0xf6,
    0x0f,0x57,0xff,0xeb,0x0a,0xf3,0x0f,0x10,0x7d,0x98,0xf3,0x0f,
    0x10,0x75,0x90,0xf3,0x44,0x0f,0x10,0x45,0x10,0xf3,0x41,0x0f,0x58,0xf0
};
constexpr unsigned char outputBytes[]{0x0f,0xb6,0xbd,0x5a,0x06,0x00,0x00,0x40,0x3a,0x3d,0x00,0x76,0x2e,0x00,0x74,0x3c};
constexpr unsigned char trackingBytes[]{0x48,0x89,0x5c,0x24,0x08,0x55,0x48,0x8d,0x6c,0x24,0xa0,0x48,0x81,0xec,0x60,0x01,0x00,0x00};

struct alignas(16) TrackingBuffer { std::byte bytes[0x140]{}; };
using ReadTracking = void*(*)(TrackingBuffer*);
ReadTracking readTracking{};
using GroundRopeAttached=bool(*)(const std::byte*);
GroundRopeAttached readGroundRope{};
bool pimaxJump{};
struct Vector { float x{},y{},z{}; };
struct WorldPose { float rotation[4]{};Vector position{}; };
struct EdgeContact { Vector center{};float rotation[4]{};uint64_t attachment{};float halfSpan{}; };
static_assert(offsetof(EdgeContact,attachment)==0x20 && offsetof(WorldPose,position)==0x10);
using ReadContact=bool(*)(const std::byte*,EdgeContact*);
#ifdef THIEF_MANUAL_CLIMB_FREE_ARMS
constexpr uintptr_t contactPointsSite=0xcac78;
thread_local std::array<Vector,2> nativeContactPoints{};
thread_local bool nativeContactPointsValid{};
void captureContactPoints(safetyhook::Context64& context){
    std::memcpy(&nativeContactPoints[0],reinterpret_cast<const void*>(context.rbp-0x49),sizeof(Vector));
    std::memcpy(&nativeContactPoints[1],reinterpret_cast<const void*>(context.rbp-0x59),sizeof(Vector));
    nativeContactPointsValid=true;
}
float distanceTo(Vector a,Vector b){
    return std::hypot(a.x-b.x,a.y-b.y,a.z-b.z);
}
#endif
using ConvertGrip=bool(*)(const std::byte*,bool,WorldPose*);
using RigLock=int(*)(void*);
using RigFresh=bool(*)();
ReadContact readContact{};
ConvertGrip convertGrip{};
RigLock enterRig{},leaveRig{};
RigFresh isRigFresh{};
void* rigLock{};
uint64_t previousAttachment{};
#ifdef THIEF_MANUAL_CLIMB_NATIVE_ANIMATION
struct Transfer {
    unsigned hand=2;
    uint64_t started{},arrived{},retry{};
    uintptr_t owner{};
    uint32_t generation{};
    bool flew{},squeezed{};
    Vector origin{};
    uint64_t attachment{};
};
Transfer transfer{};
void trackTransferGrip(const TrackingBuffer& sample);
#endif
uintptr_t nativeBase{};
constexpr uintptr_t armNativePass=0x1695e2;
constexpr uintptr_t armTrackedPass=0x169638;
constexpr uintptr_t armTargetsOut=0x16975d;
constexpr uintptr_t cameraPosition=0x2ee9d4;
constexpr uintptr_t cameraRotation=0x2eea08;
std::mutex palmMutex;
struct ArmAnchors {
 uintptr_t owner{};
 uint32_t generation{};
 uint64_t tick{};
#ifdef THIEF_MANUAL_CLIMB_FREE_ARMS
 uint64_t session{},attachment{};
 Vector controllerAtGrip[2]{};
 bool needsRelease[2]{};
 uint64_t gripAt[2]{},contactLostAt[2]{};
 thief::ManualClimbPull pull;
#endif
 WorldPose pose[2]{};
 bool held[2]{};
};
ArmAnchors armAnchors;
void (*trace)(const char*){};
#ifdef THIEF_MANUAL_CLIMB_NATIVE_ANIMATION
thief::FreeHandClimbGesture gesture;
#else
thief::ManualClimbGesture gesture;
#endif
uintptr_t playerOwner{};
uint32_t playerGeneration{};
uint64_t controllerSession{};
uint64_t previousTick{};
bool reported{};

template<class T> T get(const std::byte* ptr,size_t offset) {
    T value{};
    std::memcpy(&value,ptr+offset,sizeof(value));
    return value;
}

template<class T> bool readNative(uintptr_t address,T& value){
    SIZE_T size{};
    return address&&ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(address),
        &value,sizeof(value),&size)&&size==sizeof(value);
}
using ActiveWeaponSample=uintptr_t(*)(const std::byte*);
ActiveWeaponSample readActiveWeapon{};

bool atticToyGun(uintptr_t weapon){
    uint32_t type{};
    return weapon&&readNative(weapon+0x820,type)&&type==0xa0884721u;
}

bool retainOriginalReload() noexcept {return false;}
void retainOriginalCocking() noexcept {}

void bypassToyManualReload(safetyhook::Context64& context){
    if(context.rcx&&atticToyGun(readActiveWeapon(reinterpret_cast<const std::byte*>(context.rcx))))
        context.rip=reinterpret_cast<uintptr_t>(retainOriginalReload);
}
void bypassToyManualCocking(safetyhook::Context64& context){
    if(context.rcx&&atticToyGun(readActiveWeapon(reinterpret_cast<const std::byte*>(context.rcx))))
        context.rip=reinterpret_cast<uintptr_t>(retainOriginalCocking);
}
#ifdef THIEF_MANUAL_CLIMB_FREE_ARMS
struct GripRotation {float x,y,z,w;};
GripRotation multiply(GripRotation a,GripRotation b){
    return {a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,
        a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,
        a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,
        a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z};
}
bool animatedGrip(const std::byte* player,unsigned hand,Vector locator,WorldPose& grip){
    const auto anim=get<uintptr_t>(player,0x40);
    uintptr_t skeleton{},names{},poses{},aux{};
    unsigned count{};
    if(!readNative(anim+0x18,skeleton)||!readNative(skeleton+0x38,count)||count<1||count>1024||
       !readNative(skeleton+0x58,names)||!readNative(anim+0x108,poses)||!readNative(anim+0x110,aux))return false;
    struct WristIndices { uintptr_t skeleton{}; unsigned count{}; unsigned joints[2]{1024,1024}; };
    static thread_local WristIndices indices;
    if(indices.skeleton!=skeleton||indices.count!=count){
        if(!names)return false;
        std::array<std::array<uint32_t,4>,1024> records{};
        SIZE_T read{};
        const auto size=count*sizeof(records[0]);
        if(!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(names),records.data(),size,&read)||read!=size)return false;
        indices={skeleton,count};
        for(unsigned j=0;j<count;++j){
            if(records[j][0]==0x57f325c7)indices.joints[0]=j;
            if(records[j][0]==0x658ac43c)indices.joints[1]=j;
        }
    }
    const auto joint=indices.joints[hand];
    uint64_t bits{};
    struct JointPose {Vector position;float padding;GripRotation rotation;};
    JointPose wrist{};
    if(joint>=count||!poses||(aux&&(!readNative(anim+0x70+(joint/64)*8,bits)||
       !(bits&(uint64_t(1)<<(joint%64)))))||!readNative(poses+joint*32,wrist)||
       !(distanceTo(wrist.position,locator)<.22f))return false;
    const auto q=wrist.rotation;
    const float norm=q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w;
    if(!std::isfinite(norm)||std::abs(norm-1.f)>.04f)return false;
    constexpr float diagonal=.70710678118f;
    const GripRotation basis=hand?GripRotation{-diagonal,-diagonal,0,0}:
        GripRotation{0,0,-diagonal,diagonal};
    static const float halfPitch=[]{
        wchar_t value[32]{};
        const auto size=GetEnvironmentVariableW(L"THIEF_HAND_PITCH_DOWN",value,32);
        const float deg=size&&size<32?wcstof(value,nullptr):25.f;
        return (std::isfinite(deg)?std::clamp(deg,-45.f,60.f):25.f)*.00872664626f;
    }();
    const auto transform=multiply({std::sin(halfPitch),0,0,std::cos(halfPitch)},basis);
    auto rotation=multiply(q,{-transform.x,-transform.y,-transform.z,transform.w});
    const float inv=1.f/std::sqrt(norm);
    rotation={rotation.x*inv,rotation.y*inv,rotation.z*inv,rotation.w*inv};
    const auto offset=multiply(multiply(rotation,{hand?-.025f:.025f,0,-.08f,0}),
        {-rotation.x,-rotation.y,-rotation.z,rotation.w});
    grip={{rotation.x,rotation.y,rotation.z,rotation.w},
        {wrist.position.x-offset.x,wrist.position.y-offset.y,wrist.position.z-offset.z}};
    return true;
}
#endif

Vector edgePoint(const EdgeContact& edge,const WorldPose& world,float extraSpan) {
    // Rotate the horizontal contact axis using the native locator rotation.
    const auto* q=edge.rotation;
    const Vector axis{1.f-2.f*(q[1]*q[1]+q[2]*q[2]),2.f*(q[0]*q[1]+q[2]*q[3]),2.f*(q[0]*q[2]-q[1]*q[3])};
    const Vector d{world.position.x-edge.center.x,world.position.y-edge.center.y,world.position.z-edge.center.z};
    const float span=edge.halfSpan+extraSpan;
    const float t=std::clamp(d.x*axis.x+d.y*axis.y+d.z*axis.z,-span,span);
    return {edge.center.x+axis.x*t,edge.center.y+axis.y*t,edge.center.z+axis.z*t};
}
#ifdef THIEF_MANUAL_CLIMB_NATIVE_ANIMATION
struct Rotation {float x,y,z,w;};
bool horizontalForward(Rotation q,Vector& forward) {
    const float norm=q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w;
    if(!std::isfinite(norm)||std::abs(norm-1.f)>.03f)return false;
    const float x=2.f*(q.x*q.z+q.y*q.w), z=1.f-2.f*(q.x*q.x+q.y*q.y);
    const float length=std::hypot(x,z);
    if(length<.1f)return false;
    forward={x/length,0,z/length};return true;
}
float lateralBetween(const Vector& free,const Vector& support,const Vector& forward,float scale) {
    return (-(free.x-support.x)*forward.z+(free.z-support.z)*forward.x)/scale;
}
float worldScale() {
    static const float scale=[] {
        wchar_t value[32]{};
        if(!GetEnvironmentVariableW(L"THIEF_WORLD_SCALE",value,32))return 1.f;
        const float parsed=wcstof(value,nullptr);
        return std::isfinite(parsed)&&parsed>=.25f&&parsed<=2.f?parsed:1.f;
    }();
    return scale;
}
#endif

bool reachable(const EdgeContact& edge,const WorldPose& world) {
    const auto p=edgePoint(edge,world,.16f);
    return std::hypot(world.position.x-p.x,world.position.y-p.y,world.position.z-p.z)<=.37f;
}

bool gripPressed(const std::byte* hand,bool holding) {
    const auto squeeze=get<float>(hand,0x50);
    return std::isfinite(squeeze)&&squeeze<=1.01f&&squeeze>(holding?.24f:.55f);
}

#ifdef THIEF_MANUAL_CLIMB_NATIVE_ANIMATION
void trackTransferGrip(const TrackingBuffer& sample) {
    if(transfer.hand>=2)return;
    const auto* hand=sample.bytes+transfer.hand*0x78;
    if(get<uint8_t>(hand,0x58)!=1)return;
    const bool down=gripPressed(hand,transfer.squeezed);
    transfer.squeezed=down;
}
#endif

bool bothGripsOpen(const TrackingBuffer& sample){
    for(unsigned i=0;i<2;++i){
        const auto* hand=sample.bytes+i*0x78;
        const auto value=get<float>(hand,0x50);
        if(get<uint8_t>(hand,0x58)!=1||!std::isfinite(value)||value<0.f||value>.20f)return false;
    }
    return true;
}

bool isEdge(const std::byte* player) {
    return get<uint8_t>(player,0x90)==1 &&
        std::memcmp(player+0xd4,".?AVEdge@Player@@",sizeof(".?AVEdge@Player@@"))==0;
}
bool armedLedgeEnabled{};
safetyhook::InlineHook armedLedgeShotHook;
safetyhook::InlineHook armedLedgeAutoAimHook;
bool (*readLedgeRenderedMuzzle)(uintptr_t,WorldPose*){};
struct ArmedLedgeRay {uintptr_t weapon{};Vector forward{},wrist{},aimOrigin{};uint64_t at{};};
std::mutex armedLedgeRayMutex;
ArmedLedgeRay armedLedgeRay;
struct ArmedLedgeProjectile {uintptr_t weapon{},originSlot{};Vector origin{},forward{};uint64_t at{};};
thread_local ArmedLedgeProjectile armedLedgeProjectile;
struct ArmedLedgeHandRequest {
    uintptr_t controller{},weapon{},actor{},handle{};
    uint32_t generation{};
    uint64_t at{};
    bool fireFromHang{};
};
std::mutex ledgeHandMutex;
ArmedLedgeHandRequest ledgeHandRequest;
std::array<safetyhook::InlineHook,8> ledgeSideHooks;
safetyhook::InlineHook ledgeAttachmentHook;
safetyhook::InlineHook ledgeFireQueueHook;
safetyhook::InlineHook ledgeControllerUpdateHook;
void (*queueLedgeShot)(uintptr_t){};
void (*setLedgeWeaponHand)(uintptr_t,unsigned){};
void (*setLedgeWeaponLocator)(uintptr_t,uint32_t){};
unsigned armedLedgeHand(){
    wchar_t value[12]{};
    const auto length=GetEnvironmentVariableW(L"THIEF_LEFT_HAND_MODE",value,12);
    return length&&length<12&&_wcsicmp(value,L"off")?0u:1u;
}
bool ledgeAimContext(const std::byte* player){
    return player&&get<uint8_t>(player,0x90)==1&&(isEdge(player)||
        !std::memcmp(player+0xd4,".?AVEdgeAimNew@Player@@",sizeof(".?AVEdgeAimNew@Player@@"))||
        !std::memcmp(player+0xd4,".?AVPeekOver@Player@@",sizeof(".?AVPeekOver@Player@@")));
}
struct LedgeReloadOwner {uintptr_t weapon{},actorHandle{},actor{};uint32_t generation{};uint64_t at{};};
std::mutex ledgeReloadMutex;
LedgeReloadOwner ledgeReloadOwner;
void (*repairGroundWeapon)(const std::byte*){};

void observeLedgeReload(const std::byte* player,bool gameplay){
    if(gameplay&&repairGroundWeapon)repairGroundWeapon(player);
    LedgeReloadOwner next{};
    if(gameplay&&ledgeAimContext(player)){
        const auto control=get<uintptr_t>(player,0x10);
        const auto actor=get<uintptr_t>(player,0);
        const auto handle=get<uintptr_t>(player,0x68);
        const auto generation=get<uint32_t>(player,0x70);
        uintptr_t owner{},item{},weapon{};
        uint32_t itemGeneration{},liveGeneration{};
        if(actor&&handle&&generation&&control&&readNative(control+0x108,owner)&&owner==actor&&
           readNative(control+0x148,item)&&item&&readNative(control+0x150,itemGeneration)&&itemGeneration&&
           readNative(item+8,weapon)&&weapon&&readNative(weapon+0xbc,liveGeneration)&&liveGeneration==itemGeneration)
            next={weapon,handle,actor,generation,GetTickCount64()};
    }
    std::lock_guard guard(ledgeReloadMutex);
    ledgeReloadOwner=next;
}

void allowContextualNativeReload(safetyhook::Context64& context){
    if(!lostLegacyProcess&&atticToyGun(context.rcx)){
        context.rip=reinterpret_cast<uintptr_t>(retainOriginalReload);
        return;
    }
    LedgeReloadOwner reload;
    {
        std::lock_guard guard(ledgeReloadMutex);
        reload=ledgeReloadOwner;
    }
    const auto now=GetTickCount64();
    uintptr_t actor{},owner{};
    uint32_t generation{};
    if(reload.weapon!=context.rcx||!reload.at||now<reload.at||now-reload.at>150||
       !readNative(reload.actorHandle+8,actor)||actor!=reload.actor||
       !readNative(actor+0xbc,generation)||generation!=reload.generation||
       !readNative(reload.weapon+(lostLegacyProcess?0x4e0:0x4c0),owner)||owner!=reload.actorHandle)return;
    context.rip=reinterpret_cast<uintptr_t>(retainOriginalReload);
}
bool armedLedge(const std::byte* player){
    if(!armedLedgeEnabled||!ledgeAimContext(player))return false;
    const auto actor=get<uintptr_t>(player,0);
    const auto control=get<uintptr_t>(player,0x10);
    const auto image=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    uintptr_t type{},owner{};
    unsigned mode{},side{};
    return actor&&control&&readNative(control,type)&&type==image+(lostLegacyProcess?0x2a47f90:0x28fa708)&&
        readNative(control+0x108,owner)&&owner==actor&&readNative(control+0x134,mode)&&mode>=2&&mode<=4&&
        readNative(control+(lostLegacyProcess?0x444:0x384),side)&&side==armedLedgeHand()&&
        reinterpret_cast<int(*)(const std::byte*)>(nativeBase+0x14b5d0)(player)==0;
}

ArmedLedgeHandRequest liveLedgeHand(){
    ArmedLedgeHandRequest request;
    {
        std::lock_guard guard(ledgeHandMutex);
        request=ledgeHandRequest;
    }
    const auto now=GetTickCount64();
    uintptr_t actor{},owner{};
    uint32_t generation{};
    if(!request.at||now<request.at||now-request.at>110||
       !readNative(request.handle+8,actor)||actor!=request.actor||
       !readNative(actor+0xbc,generation)||generation!=request.generation||
       !readNative(request.controller+0x108,owner)||owner!=actor)return {};
    return request;
}

void repairLedgeWeaponHand(const ArmedLedgeHandRequest& request){
    if(!setLedgeWeaponHand||!request.weapon)return;
    uintptr_t weaponHandle{},weapon{},owner{},animationController{},activeHandle{};
    uint32_t generation{},liveGeneration{};
    unsigned mode{},side{};
    if(!readNative(request.controller+0x134,mode)||(mode!=2&&mode!=4)||
       !readNative(request.controller+(lostLegacyProcess?0x444:0x384),side)||side>1||
       !readNative(request.controller+0x148,weaponHandle)||!weaponHandle||
       !readNative(request.controller+0x150,generation)||!generation||
       !readNative(weaponHandle+8,weapon)||weapon!=request.weapon||
       !readNative(weapon+0xbc,liveGeneration)||liveGeneration!=generation||
       !readNative(weapon+(lostLegacyProcess?0x4e0:0x4c0),owner)||owner!=request.handle||
       !readNative(request.actor+(lostLegacyProcess?0x1df0:0x1b90),animationController)||!animationController||
       !readNative(animationController+0x30,activeHandle)||activeHandle!=weaponHandle)return;
    const unsigned desired=armedLedgeHand();
    if(side!=desired){
        setLedgeWeaponHand(request.controller,desired);
        static std::atomic<unsigned> samples{};
        if(samples.fetch_add(1,std::memory_order_relaxed)<12)
            trace("Armed ledge: re-equipped sidearm returned to the configured weapon hand.\n");
    }
    if(!setLedgeWeaponLocator)return;
    const auto desiredLocator=desired?0x61a48e01u:0xe446a2ceu;
    const auto opposite=desired?0xe446a2ceu:0x61a48e01u;
    uintptr_t locators{},entries{};
    unsigned count{},hash{};
    uint8_t locator{};
    if(readNative(request.actor+0x1e0,locators)&&locators&&readNative(locators+8,entries)&&entries&&
       readNative(locators+4,count)&&count<=1024&&
       readNative(weapon+(lostLegacyProcess?0x688:0x678),locator)&&locator<count&&
       readNative(entries+size_t(locator)*48+32,hash)&&hash==opposite)
        setLedgeWeaponLocator(weapon,desiredLocator);
}

void updateLedgeWeaponHand(safetyhook::Context& context){
    const auto request=liveLedgeHand();
    if(request.controller&&context.rcx==request.controller)repairLedgeWeaponHand(request);
    ledgeControllerUpdateHook.call<void>(&context);
}

void queueArmedLedgeFire(safetyhook::Context& context){
    ledgeFireQueueHook.call<void>(&context);
    const auto request=liveLedgeHand();
    if(!request.weapon)return;
    uintptr_t fire{},type{},owner{};
    const auto image=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    if(!readNative(request.actor+(lostLegacyProcess?0x1d98:0x1b38),fire)||!fire||fire!=context.rdi||
       !readNative(fire,type)||type!=image+(lostLegacyProcess?0x2a23568:0x28d5e68)||
       !readNative(fire+0x108,owner)||owner!=request.actor)return;
    repairLedgeWeaponHand(request);
    if(!request.fireFromHang||!queueLedgeShot)return;
    uint8_t accepted{};
    int queued{};
    uint64_t ticket{};
    if(!readNative(fire+0x1b8,accepted)||!accepted||!readNative(fire+0x1e0,queued)||
       queued<0||queued>1||!readNative(fire+0x150,ticket)||!ticket)return;
    static std::mutex ticketMutex;
    static ArmedLedgeHandRequest previous;
    static uint64_t previousTicket{};
    {
        std::lock_guard guard(ticketMutex);
        if(previous.handle==request.handle&&previous.generation==request.generation&&
           previous.weapon==request.weapon&&previousTicket==ticket)return;
        previous=request;previousTicket=ticket;
    }
    if(!queued)queueLedgeShot(fire);
}

bool suppressArmedLedgeAutoAim(uintptr_t controller,void* point,void* target){
    const auto request=liveLedgeHand();
    uintptr_t aim{},owner{};
    if(request.actor&&target&&readNative(request.actor+(lostLegacyProcess?0x1d90:0x1b30),aim)&&
       aim==controller&&readNative(controller+0x108,owner)&&owner==request.actor){
        const std::array<std::byte,16> empty{};
        SIZE_T written{};
        if(WriteProcessMemory(GetCurrentProcess(),target,empty.data(),empty.size(),&written)&&written==empty.size()){
            static std::atomic<unsigned> samples{};
            if(samples.fetch_add(1,std::memory_order_relaxed)<6)
                trace("Armed ledge: native target assistance suppressed for the owned aim controller.\n");
            return false;
        }
    }
    return armedLedgeAutoAimHook.call<bool>(controller,point,target);
}

template<unsigned i> void selectArmedLedgeSide(safetyhook::Context& context){
    ledgeSideHooks[i].call<void>(&context);
    if(context.rdx<=1&&context.rcx==liveLedgeHand().controller)
        context.rdx=armedLedgeHand();
}

void selectArmedLedgeAttachment(safetyhook::Context& context){
    ledgeAttachmentHook.call<void>(&context);
    const auto locator=uint32_t(context.rdx);
    if(locator!=0x61a48e01u&&locator!=0xe446a2ceu)return;
    const auto request=liveLedgeHand();
    uintptr_t owner{};
    if(request.weapon&&request.weapon==context.rcx&&
       readNative(context.rcx+(lostLegacyProcess?0x4e0:0x4c0),owner)&&owner==request.handle)
        context.rdx=armedLedgeHand()?0x61a48e01u:0xe446a2ceu;
}

bool armedLedgeTracking(TrackingBuffer& sample){
    if(readTracking(&sample)!=&sample||get<uint8_t>(sample.bytes,0x118)!=1||
       get<uint8_t>(sample.bytes+armedLedgeHand()*0x78,0x58)!=1)return false;
    const auto tick=get<uint64_t>(sample.bytes,0xf8),now=GetTickCount64();
    return tick&&now>=tick&&now-tick<=100;
}
Vector aimForward(const WorldPose& aim){
    const auto& q=aim.rotation;
    return {2.f*(q[0]*q[2]+q[3]*q[1]),2.f*(q[1]*q[2]-q[3]*q[0]),1.f-2.f*(q[0]*q[0]+q[1]*q[1])};
}

void steerArmedLedgeShot(safetyhook::Context& context){
    armedLedgeShotHook.call<void>(&context);
    armedLedgeProjectile={};
    if(!context.rdi||!context.rsi)return;
    ArmedLedgeRay ray;
    {
        std::lock_guard guard(armedLedgeRayMutex);
        ray=armedLedgeRay;
    }
    const auto now=GetTickCount64();
    if(ray.weapon!=context.rsi||now<ray.at||now-ray.at>85)return;
    auto axis=ray.forward;
    Vector origin{};
    if(!readNative(context.r14,origin))return;
    const auto distance=[](Vector a,Vector b){return std::hypot(a.x-b.x,a.y-b.y,a.z-b.z);};
    if(!std::isfinite(distance(origin,ray.aimOrigin))||distance(origin,ray.aimOrigin)>1.1f)return;
    auto emittedOrigin=ray.aimOrigin;
    bool barrel=false;
    WorldPose visible{{0,0,0,1},ray.wrist};
    if(readLedgeRenderedMuzzle&&readLedgeRenderedMuzzle(ray.weapon,&visible)&&
       distance(visible.position,ray.wrist)<.65f){
        const auto candidate=aimForward(visible);
        const auto length=std::hypot(candidate.x,candidate.y,candidate.z);
        if(std::isfinite(length)&&length>.95f&&length<1.05f){
            axis={candidate.x/length,candidate.y/length,candidate.z/length};
            emittedOrigin=visible.position;
            barrel=true;
        }
    }
    if(!barrel&&!lostLegacyProcess){
        // Same muzzle cache as normal ground shots. A stale attachment
        // carried by the ledge animation must still agree with the live wrist.
        WorldPose muzzle{};
        if(readNative(ray.weapon+0x930,muzzle.position)&&
           readNative(ray.weapon+0x940,muzzle.rotation)&&
           distance(muzzle.position,ray.wrist)<.55f){
            const auto candidate=aimForward(muzzle);
            const auto length=std::hypot(candidate.x,candidate.y,candidate.z);
            const float agreement=candidate.x*axis.x+candidate.y*axis.y+candidate.z*axis.z;
            if(std::isfinite(length)&&length>.95f&&length<1.05f&&agreement>.85f){
                axis={candidate.x/length,candidate.y/length,candidate.z/length};
                emittedOrigin=muzzle.position;
                barrel=true;
            }
        }
    }
    if(!std::isfinite(origin.x)||!std::isfinite(origin.y)||!std::isfinite(origin.z))return;
    const Vector point{emittedOrigin.x+axis.x*200.f,emittedOrigin.y+axis.y*200.f,emittedOrigin.z+axis.z*200.f};
    const float direction[4]{axis.x,axis.y,axis.z,0};
    std::memcpy(reinterpret_cast<void*>(context.rdi),&point,sizeof(point));
    std::memcpy(reinterpret_cast<void*>(context.rdi+0x10),direction,sizeof(direction));
    armedLedgeProjectile={ray.weapon,context.r14,emittedOrigin,axis,now};
    static std::atomic<unsigned> samples{};
    if(samples.fetch_add(1,std::memory_order_relaxed)<6)
        trace(barrel?"Armed ledge: weapon muzzle supplied projectile point and direction.\n":
            "Armed ledge: tracked aim supplied projectile point and direction.\n");
}

void finishArmedLedgeShot(safetyhook::Context64& context){
    const auto shot=armedLedgeProjectile;
    armedLedgeProjectile={};
    const auto now=GetTickCount64();
    if(!shot.weapon||shot.weapon!=context.rsi||shot.originSlot!=context.r14||now<shot.at||now-shot.at>20)return;
    // Both executables put the post-spread direction in this stack slot.
    // Correct the final ray before the native projectile builder consumes it.
    const float direction[4]{shot.forward.x,shot.forward.y,shot.forward.z,0};
    std::memcpy(reinterpret_cast<void*>(context.rsp+0x50),direction,sizeof(direction));
    std::memcpy(context.xmm6.f32,direction,sizeof(direction));
    std::memcpy(reinterpret_cast<void*>(shot.originSlot),&shot.origin,sizeof(shot.origin));
    static std::atomic<unsigned> samples{};
    if(samples.fetch_add(1,std::memory_order_relaxed)<6)
        trace("Armed ledge: final projectile origin and direction aligned after native spread.\n");
}

void allowArmedLedgeArm(safetyhook::Context& context){
    if(armedLedge(reinterpret_cast<const std::byte*>(context.rbp)+0x5c0))
        context.rip=nativeBase+armTrackedPass;
}
void publishClimbArmTargets(safetyhook::Context& context,const WorldPose (&targets)[2],
    const WorldPose& head,const bool (&tracked)[2]){
    auto* frame=reinterpret_cast<std::byte*>(context.rbp);
    static_assert(sizeof(targets)==0x38&&sizeof(head)==0x1c);
    std::memcpy(frame+0x198,targets,sizeof(targets));
    std::memcpy(frame+0x178,&head,sizeof(head));
    std::memcpy(frame-0x7c,tracked,sizeof(tracked));
    context.rax=(context.rax&~uintptr_t(0xff))|1;
}

void writeArmedLedgeTarget(safetyhook::Context& context){
    auto* frame=reinterpret_cast<std::byte*>(context.rbp);
    if(!armedLedge(frame+0x5c0))return;
    TrackingBuffer tracking;
    if(!armedLedgeTracking(tracking)||enterRig(rigLock)!=0)return;
    WorldPose targets[2]{},head{{0,0,0,1},{}};
    bool tracked[2]{};
    const auto hand=armedLedgeHand();
    if(isRigFresh()){
        head.position=get<Vector>(reinterpret_cast<const std::byte*>(nativeBase),cameraPosition);
        tracked[hand]=convertGrip(tracking.bytes+hand*0x78,false,&targets[hand]);
        WorldPose aim{};
        if(tracked[hand]&&convertGrip(tracking.bytes+hand*0x78,true,&aim)){
            std::memcpy(targets[hand].rotation,aim.rotation,sizeof(aim.rotation));
            const auto weapon=readActiveWeapon?readActiveWeapon(frame+0x5c0):0;
            auto direction=aimForward(aim);
            const auto length=std::hypot(direction.x,direction.y,direction.z);
            if(weapon&&std::isfinite(length)&&length>.95f&&length<1.05f){
                std::lock_guard guard(armedLedgeRayMutex);
                armedLedgeRay={weapon,{direction.x/length,direction.y/length,direction.z/length},
                    targets[hand].position,aim.position,GetTickCount64()};
            }
        }
    }
    leaveRig(rigLock);
    if(!tracked[hand])return;
    publishClimbArmTargets(context,targets,head,tracked);
}
bool armOwner(const std::byte* player,const ArmAnchors& anchors,uint64_t now) {
    return isEdge(player)&&anchors.owner&&anchors.owner==get<uintptr_t>(player,0x68)&&
        anchors.generation==get<uint32_t>(player,0x70)&&now>=anchors.tick&&now-anchors.tick<=100;
}
void allowClimbArmTracking(safetyhook::Context& context) {
    const auto* player=reinterpret_cast<const std::byte*>(context.rbp)+0x5c0;
    std::lock_guard guard(palmMutex);
    if(armOwner(player,armAnchors,GetTickCount64())) context.rip=nativeBase+armTrackedPass;
}
void writeClimbArmTargets(safetyhook::Context& context) {
    auto* frame=reinterpret_cast<std::byte*>(context.rbp);
    const auto* player=frame+0x5c0;
    ArmAnchors anchors;
    {
        std::lock_guard guard(palmMutex);
        anchors=armAnchors;
    }
    const auto now=GetTickCount64();
    if(!armOwner(player,anchors,now))return;
    TrackingBuffer tracking;
    if(readTracking(&tracking)!=&tracking)return;
#ifdef THIEF_MANUAL_CLIMB_FREE_ARMS
    if(get<uint64_t>(tracking.bytes,0x108)!=anchors.session)return;
#endif
    const auto tick=get<uint64_t>(tracking.bytes,0xf8);
    if(!tick||now<tick||now-tick>100||enterRig(rigLock)!=0)return;
    WorldPose targets[2]{};
    bool tracked[2]{};
    WorldPose head{{0.f,0.f,0.f,1.f},{}};
    if(isRigFresh()){
        head.position=get<Vector>(reinterpret_cast<const std::byte*>(nativeBase),cameraPosition);
        for(unsigned i=0;i<2;++i){
            const auto* hand=tracking.bytes+i*0x78;
            if(anchors.held[i]&&get<uint8_t>(hand,0x58)==1&&gripPressed(hand,true)) {
                // A fixed wrist uses only its captured world-space pose.
                targets[i]=anchors.pose[i];
                tracked[i]=true;
            }else tracked[i]=convertGrip(hand,false,&targets[i]);
        }
    }
    leaveRig(rigLock);
    if(!tracked[0]&&!tracked[1])return;
    publishClimbArmTargets(context,targets,head,tracked);
}

void applyGroundArmJump(const std::byte* player,XINPUT_GAMEPAD* pad,bool gameplay) {
    static thief::GroundArmJump detector;
    static uintptr_t owner{};
    static uint32_t generation{};
    static uint64_t session{};
    static bool sent{};
    const auto actor=get<uintptr_t>(player,0x68);
    const auto serial=get<uint32_t>(player,0x70);
    const bool sliding=std::memcmp(player+0xd4,".?AVSlide@Player@@",sizeof(".?AVSlide@Player@@"))==0;
    if(!pad||!gameplay||!actor||!serial||get<uint8_t>(player,0x90)!=1||
       (!sliding&&std::memcmp(player+0xd4,".?AVMove@Player@@",sizeof(".?AVMove@Player@@"))!=0)){
        detector.clear();sent=false;return;
    }
    TrackingBuffer sample;
    if(readTracking(&sample)!=&sample){detector.clear();sent=false;return;}
    const auto tick=get<uint64_t>(sample.bytes,0xf8),nextSession=get<uint64_t>(sample.bytes,0x108);
    const auto now=GetTickCount64();
    if(!tick||!nextSession||now<tick||now-tick>90){detector.clear();sent=false;return;}
    if(actor!=owner||serial!=generation||nextSession!=session){
        detector.clear();sent=false;owner=actor;generation=serial;session=nextSession;
    }
    std::array<float,2> heights{};
    for(unsigned i=0;i<2;++i){
        const auto* hand=sample.bytes+i*0x78;
        const auto trigger=get<float>(hand,0x4c);
        if(get<uint8_t>(hand,0x58)!=1||!std::isfinite(trigger)||trigger>.22f||gripPressed(hand,true)){
            detector.clear();sent=false;return;
        }
        heights[i]=get<float>(hand,0x14);
    }
    const bool moving=sliding||std::hypot(float(pad->sThumbLX),float(pad->sThumbLY))>.65f*32767.f;
    const bool jump=detector.update(tick,heights,pimaxJump,moving);
    if(jump)pad->wButtons|=XINPUT_GAMEPAD_A;
    if(jump&&!sent)trace(sliding?"Manual climb: slide two-arm jump sent.\n":"Manual climb: grounded two-arm jump sent.\n");
    sent=jump;
}

bool nativeSwingAxes() noexcept { return false; }
bool explicitJumpAxes() noexcept { return true; }
struct LateralJumpRay {
    uintptr_t owner{};
    uint32_t generation{};
    uint64_t until{};
    Vector direction{};
};
thread_local LateralJumpRay lateralJumpRay;

bool pitonPlanted(const std::byte* player){
    if(!player||!isEdge(player))return false;
    const auto actor=get<uintptr_t>(player,0);
    const auto module=GetModuleHandleW(L"u4.exe");
    const auto image=reinterpret_cast<uintptr_t>(lostLegacyProcess?GetModuleHandleW(L"tll.exe"):
        (module?module:GetModuleHandleW(L"u4-l.exe")));
    if(!actor||!image)return false;
    uintptr_t controller{},vtable{},owner{};
    int total{},planted{};
    return readNative(actor+(lostLegacyProcess?0x1fc0:0x1d60),controller)&&controller&&
        readNative(controller,vtable)&&vtable==image+(lostLegacyProcess?0x2a34280:0x28e6d70)&&
        readNative(controller+8,owner)&&owner==actor&&
        readNative(controller+0x10,total)&&readNative(controller+0x14,planted)&&
        planted>0&&planted<=total;
}

void preservePimaxPause(safetyhook::Context64& context){
    const auto* frame=reinterpret_cast<const std::byte*>(context.rsp);
    static thread_local uint64_t lastTracked{};
    static thread_local bool yielding{};
    const bool paused=get<uint32_t>(frame,0x31b0)==2;
    TrackingBuffer tracking;
    const auto now=GetTickCount64();
    bool tracked=false;
    if(readTracking(&tracking)==&tracking){
        const auto tick=get<uint64_t>(tracking.bytes,0xf8);
        tracked=tick&&now>=tick&&now-tick<=150&&
            (get<uint8_t>(tracking.bytes,0x58)==1||get<uint8_t>(tracking.bytes,0xd0)==1);
    }
    if(tracked)lastTracked=now;
    const bool next=paused&&!tracked&&(yielding||(lastTracked&&now-lastTracked<=4000));
    if(next!=yielding)trace(next?"Pimax pause: deferred cinema copy while controllers are unavailable.\n":
        "Pimax pause: cinema copy resumed.\n");
    yielding=next;
    if(yielding)context.rip=nativeBase+afterCinemaCopy;
}

bool nativeBarInput(const std::byte* player){
    if(!player)return false;
    static std::mutex mutex;
    static struct {
        uintptr_t owner{};
        uint32_t generation{};
        uint64_t until{};
        EdgeContact contact{};
        bool valid{};
    } recent;
    const auto owner=get<uintptr_t>(player,0x68);
    const auto generation=get<uint32_t>(player,0x70);
    const bool swing=std::memcmp(player+0xd4,".?AVOverHeadSwing@Player@@",
        sizeof(".?AVOverHeadSwing@Player@@"))==0;
    const auto now=GetTickCount64();
    if(swing){
        EdgeContact contact{};
        const bool valid=owner&&readContact(player,&contact);
        std::lock_guard guard(mutex);
        if(valid)recent={owner,generation,now+1600,contact,true};
        return true;
    }
    if(!isEdge(player)){
        std::lock_guard guard(mutex);
        if(owner==recent.owner&&generation==recent.generation)recent={};
        return false;
    }
    EdgeContact previous{};
    {
        std::lock_guard guard(mutex);
        if(!recent.valid||owner!=recent.owner||generation!=recent.generation||now>=recent.until)return false;
        previous=recent.contact;
    }
    EdgeContact current{};
    if(!readContact(player,&current)||current.attachment!=previous.attachment)return false;
    return std::hypot(current.center.x-previous.center.x,current.center.y-previous.center.y,
        current.center.z-previous.center.z)<=.40f;
}

void preserveOverheadSwing(safetyhook::Context& context) {
    const auto* player=reinterpret_cast<const std::byte*>(context.rcx);
    if(player&&isEdge(player)&&lateralJumpRay.owner==get<uintptr_t>(player,0x68)&&
       lateralJumpRay.generation==get<uint32_t>(player,0x70)&&GetTickCount64()<lateralJumpRay.until&&
       std::abs(context.xmm1.f32[0])>.16f){
        auto* direction=reinterpret_cast<Vector*>(context.r9);
        auto* magnitude=get<float*>(reinterpret_cast<const std::byte*>(context.rsp),0x28);
        if(direction&&magnitude){
            *direction=lateralJumpRay.direction;
            *magnitude=.95f;
            context.rip=reinterpret_cast<uintptr_t>(explicitJumpAxes);
            return;
        }
    }
    if(pitonPlanted(player)&&std::abs(context.xmm1.f32[0])>.16f&&std::abs(context.xmm2.f32[0])>.16f){
        context.rip=reinterpret_cast<uintptr_t>(nativeSwingAxes);
        return;
    }
    if(!nativeBarInput(player))return;
    static bool reported{};
    if(!reported){reported=true;trace("Manual climb: overhead swing uses native stick axes.\n");}
    context.rip=reinterpret_cast<uintptr_t>(nativeSwingAxes);
}

struct BarTracking {
    thief::PhysicalBarSwing swing;
    uintptr_t owner{};
    uint64_t session{};
    uint32_t generation{};
    float axisX{},axisZ{};
    bool left{},right{},sent{};
};
BarTracking barTracking;

struct RopePullTracking {
    thief::PhysicalRopePull gesture;
    uintptr_t owner{};
    uint32_t generation{};
    uint64_t session{},epoch{};
    float axisX{},axisZ{};
    bool basis{},sent{};
    std::array<bool,2> grip{};
};
RopePullTracking ropePullTracking;

bool applyPhysicalRopePull(const std::byte* player,XINPUT_GAMEPAD* pad,bool gameplay){
    if(!gameplay||!pad||!readGroundRope||!(pad->wButtons&XINPUT_GAMEPAD_LEFT_SHOULDER)||
       !readGroundRope(player)){
        ropePullTracking={};return false;
    }
    TrackingBuffer sample;
    if(readTracking(&sample)!=&sample){ropePullTracking={};return false;}
    const auto now=GetTickCount64();
    const auto tick=get<uint64_t>(sample.bytes,0xf8),session=get<uint64_t>(sample.bytes,0x108);
    const auto epoch=get<uint64_t>(sample.bytes,0x110);
    const auto owner=get<uintptr_t>(player,0x68);
    const auto generation=get<uint32_t>(player,0x70);
    if(!owner||!session||!tick||now<tick||now-tick>95||get<uint8_t>(sample.bytes,0x118)!=1){
        ropePullTracking={};return false;
    }
    auto& pull=ropePullTracking;
    if(owner!=pull.owner||generation!=pull.generation||session!=pull.session||epoch!=pull.epoch){
        pull={};
        pull.owner=owner;pull.generation=generation;pull.session=session;pull.epoch=epoch;
    }
    std::array<float,2> x{},z{},forward{};
    bool bothTracked=true;
    for(unsigned i=0;i<2;++i){
        const auto* hand=sample.bytes+i*0x78;
        const bool tracked=get<uint8_t>(hand,0x58)==1;
        bothTracked=bothTracked&&tracked;
        pull.grip[i]=tracked&&gripPressed(hand,pull.grip[i]);
        x[i]=get<float>(hand,0x10);z[i]=get<float>(hand,0x18);
    }
    if(!pull.grip[0]&&!pull.grip[1]){pull={};return false;}
    if(!pull.basis&&bothTracked){
        const auto dx=x[1]-x[0],dz=z[1]-z[0];
        const auto span=std::hypot(dx,dz);
        if(span>.14f&&span<1.6f){
            pull.axisX=dz/span;pull.axisZ=-dx/span;pull.basis=true;
        }
    }
    if(!pull.basis)return true;
    for(unsigned i=0;i<2;++i)forward[i]=pull.axisX*x[i]+pull.axisZ*z[i];
    const bool active=pull.gesture.update(tick,forward,pull.grip);
    if(active&&std::hypot(float(pad->sThumbLX),float(pad->sThumbLY))<7500.f){
        pad->sThumbLX=0;
        pad->sThumbLY=-30200;
        if(!pull.sent)trace("Physical rope pull: backward tug sent on grounded attachment.\n");
    }
    pull.sent=active;
    return true;
}

struct SwimTracking {
    thief::PhysicalSwimming motion;
    uintptr_t owner{};
    uint32_t generation{};
    uint64_t session{},epoch{};
    bool active{};
    uint64_t exitUntil{};
    thief::PhysicalSwimming::Motion previous{};
};
SwimTracking swimTracking;
std::mutex swimTrackingMutex;
uintptr_t underwaterOwner{};
uint32_t underwaterGeneration{};
uint64_t underwaterAt{};

void observeUnderwater(safetyhook::Context64& context){
    const auto* player=reinterpret_cast<const std::byte*>(context.rbp+0x180);
    std::lock_guard guard(swimTrackingMutex);
    underwaterOwner=get<uintptr_t>(player,0x68);
    underwaterGeneration=get<uint32_t>(player,0x70);
    underwaterAt=GetTickCount64();
}

void applyMappedPad(const std::byte* player,XINPUT_GAMEPAD* pad,bool gameplay,bool tracked);

void applyPhysicalSwimming(safetyhook::Context64& context){
    const auto* player=reinterpret_cast<const std::byte*>(context.rcx);
    const auto* snapshot=reinterpret_cast<const std::byte*>(context.rdx);
    auto* pad=reinterpret_cast<XINPUT_GAMEPAD*>(context.r8);
    const bool gameplay=(context.r9&0xff)!=0;
    if(lostLegacyProcess&&player&&pad)applyMappedPad(player,pad,gameplay,gameplay);
    std::lock_guard guard(swimTrackingMutex);
    if(!(context.r9&0xff)||!player||!snapshot||!pad||get<int>(player,0xd0)!=12||
       get<uint8_t>(snapshot,0x118)!=1){
        swimTracking={};return;
    }
    const auto now=GetTickCount64();
    const auto tick=get<uint64_t>(snapshot,0xf8),session=get<uint64_t>(snapshot,0x108);
    const auto epoch=get<uint64_t>(snapshot,0x110);
    const auto owner=get<uintptr_t>(player,0x68);
    const auto generation=get<uint32_t>(player,0x70);
    if(!owner||!session||!tick||now<tick||now-tick>95||
       get<uint8_t>(snapshot,0x58)!=1||get<uint8_t>(snapshot,0xd0)!=1){
        swimTracking={};return;
    }
    if(!swimTracking.active||owner!=swimTracking.owner||generation!=swimTracking.generation||
       session!=swimTracking.session||epoch!=swimTracking.epoch)
        swimTracking={{},owner,generation,session,epoch,true};
    std::array<thief::PhysicalSwimming::Hand,2> hands{};
    for(unsigned i=0;i<2;++i){
        const auto* hand=snapshot+i*0x78;
        hands[i]={get<float>(hand,0x10),get<float>(hand,0x14),get<float>(hand,0x18)};
    }
    using Motion=thief::PhysicalSwimming::Motion;
    const bool submerged=owner==underwaterOwner&&generation==underwaterGeneration&&
        now>=underwaterAt&&now-underwaterAt<=120;
    const bool exitGrip=!submerged&&gripPressed(snapshot,false)&&gripPressed(snapshot+0x78,false);
    const auto motion=swimTracking.motion.update(tick,hands,exitGrip);
    if(exitGrip&&motion==Motion::ReachForExit&&motion!=swimTracking.previous){
        swimTracking.exitUntil=tick+430;
        trace("Physical swimming: water exit requested.\n");
    }
    if(submerged)swimTracking.exitUntil=0;
    swimTracking.previous=motion;
    const auto manual=pad->wButtons&(XINPUT_GAMEPAD_A|XINPUT_GAMEPAD_B);
    const bool nativeStick=std::hypot(float(pad->sThumbLX),float(pad->sThumbLY))>7000.f;
    if(tick<swimTracking.exitUntil&&!manual){
        if(!nativeStick)pad->sThumbLY=32767;
        pad->wButtons|=XINPUT_GAMEPAD_A;
    }else if(motion==Motion::Forward&&!nativeStick){
        pad->sThumbLX=0;
        pad->sThumbLY=28000;
    }
}

bool applyPhysicalBarSwing(const std::byte* player,XINPUT_GAMEPAD& pad,bool knownBar){
    TrackingBuffer sample;
    if(readTracking(&sample)!=&sample){barTracking={};return false;}
    const auto now=GetTickCount64();
    const auto tick=get<uint64_t>(sample.bytes,0xf8);
    const auto session=get<uint64_t>(sample.bytes,0x108);
    const auto owner=get<uintptr_t>(player,0x68);
    const auto generation=get<uint32_t>(player,0x70);
    const auto* left=sample.bytes;
    const auto* right=left+0x78;
    if(!tick||now<tick||now-tick>90||!session||!owner||
       get<uint8_t>(left,0x58)!=1||get<uint8_t>(right,0x58)!=1){
        barTracking={};return false;
    }
    if(owner!=barTracking.owner||generation!=barTracking.generation||session!=barTracking.session){
        barTracking={};
        barTracking.owner=owner;barTracking.generation=generation;barTracking.session=session;
    }
    barTracking.left=gripPressed(left,barTracking.left);
    barTracking.right=gripPressed(right,barTracking.right);
    const bool held=barTracking.left&&barTracking.right;
    const float lx=get<float>(left,0x10),lz=get<float>(left,0x18);
    const float rx=get<float>(right,0x10),rz=get<float>(right,0x18);
    if(held&&!barTracking.swing.active()){
        const float dx=rx-lx,dz=rz-lz;
        const float span=std::hypot(dx,dz);
        if(!(span>=.10f&&span<=1.6f))return false;
        barTracking.axisX=dz/span;
        barTracking.axisZ=-dx/span;
    }
    const auto swing=barTracking.swing.update(tick,
        ((lx+rx)*barTracking.axisX+(lz+rz)*barTracking.axisZ)*.5f,held,bothGripsOpen(sample));
    if(!knownBar&&!swing.ready)return false;
    if(std::abs(swing.axis)>.01f&&std::abs(int(pad.sThumbLY))<7500){
        static uint64_t nextReport{};
        if(now>=nextReport){nextReport=now+1000;trace("Manual climb: physical bar forward pump sent.\n");}
        pad.sThumbLX=0;
        pad.sThumbLY=SHORT(swing.axis*32767.f);
    }
    if(swing.jump){
        pad.wButtons|=XINPUT_GAMEPAD_A;
        if(!barTracking.sent)trace("Manual climb: physical bar release jump sent.\n");
    }
    barTracking.sent=swing.jump;
    return knownBar||swing.ready;
}

bool applyArmedLedgeControls(const std::byte* player,XINPUT_GAMEPAD* pad,bool gameplay){
    if(!gameplay||!pad||!armedLedgeEnabled||!ledgeAimContext(player))return false;
    TrackingBuffer input;
    if(!armedLedgeTracking(input))return false;
    const auto hand=armedLedgeHand();
    const auto* weaponHand=input.bytes+hand*0x78;
    const auto* support=input.bytes+(1-hand)*0x78;
    const float aim=get<float>(support,0x4c);
    const float trigger=get<float>(weaponHand,0x4c);
    const bool directAim=pad->bLeftTrigger>102||
        (get<uint8_t>(support,0x58)==1&&std::isfinite(aim)&&aim>.40f);
    const bool equipped=armedLedge(player);
    const bool fireFromHang=isEdge(player)&&std::isfinite(trigger)&&trigger>.25f;
    if(!directAim&&!fireFromHang){
        if(equipped)pad->bRightTrigger=0;
        return equipped;
    }
    if(!equipped&&reinterpret_cast<int(*)(const std::byte*,int,bool)>(nativeBase+0x14b870)(player,0,false)!=0)
        return false;
    const auto controller=get<uintptr_t>(player,0x10);
    uintptr_t weaponHandle{},weapon{};
    uint32_t itemGeneration{},liveGeneration{};
    if(readNative(controller+0x148,weaponHandle)&&weaponHandle&&
       readNative(controller+0x150,itemGeneration)&&itemGeneration&&
       readNative(weaponHandle+8,weapon)&&weapon&&readNative(weapon+0xbc,liveGeneration)&&
       liveGeneration==itemGeneration){
        std::lock_guard guard(ledgeHandMutex);
        ledgeHandRequest={controller,weapon,get<uintptr_t>(player,0),get<uintptr_t>(player,0x68),
            get<uint32_t>(player,0x70),GetTickCount64(),fireFromHang};
    }
    if(directAim)pad->bLeftTrigger=255;
    if(equipped||((fireFromHang||!isEdge(player))&&liveLedgeHand().weapon)){
        if(std::isfinite(trigger))pad->bRightTrigger=static_cast<BYTE>(std::clamp(trigger,0.f,1.f)*255.f);
    }
    return true;
}

void applyMappedPad(const std::byte* player,XINPUT_GAMEPAD* pad,bool gameplay,bool tracked) {
    observeLedgeReload(player,gameplay);
    if(applyArmedLedgeControls(player,pad,gameplay)){
        gesture.clear();
        return;
    }
    const bool nativeBar=pad&&(!lostLegacyProcess||gameplay)&&nativeBarInput(player);
    const bool eligibleBarStart=gameplay&&pad&&isEdge(player);
    const bool physicalBar=(nativeBar||eligibleBarStart)&&applyPhysicalBarSwing(player,*pad,nativeBar);
    if(nativeBar||physicalBar){
        gesture.clear();
#ifdef THIEF_MANUAL_CLIMB_NATIVE_ANIMATION
        transfer={};
#endif
        {std::lock_guard guard(palmMutex);armAnchors={};}
        return;
    }
    if(!eligibleBarStart)barTracking={};
    if(applyPhysicalRopePull(player,pad,gameplay))return;
    applyGroundArmJump(player,pad,gameplay);
#ifdef THIEF_MANUAL_CLIMB_NATIVE_ANIMATION
    const auto transferNow=GetTickCount64();
    const auto* state=player+0xd4;
    if(transfer.hand<2) {
        const auto owner=get<uintptr_t>(player,0x68);
        const auto generation=get<uint32_t>(player,0x70);
        const bool travelling=!std::memcmp(state,".?AVJump@Player@@",sizeof(".?AVJump@Player@@"))||
            !std::memcmp(state,".?AVFall@Player@@",sizeof(".?AVFall@Player@@"));
        if(owner!=transfer.owner||generation!=transfer.generation||transferNow-transfer.started>2300)
            transfer={};
        else if(travelling&&tracked) {
            transfer.flew=true;
            TrackingBuffer flight;
            if(readTracking(&flight)==&flight){
                const auto t=get<uint64_t>(flight.bytes,0xf8);
                if(t&&transferNow>=t&&transferNow-t<=100)trackTransferGrip(flight);
            }
        }else if(!isEdge(player))transfer={};
    }
#endif
    // Matches the native post-merge path immediately after its own pull-up check.
    if (!pad || !gameplay ||
        std::memcmp(player+0xd4,".?AVEdge@Player@@",sizeof(".?AVEdge@Player@@"))!=0) {
        gesture.clear();
        playerOwner=0;
        {std::lock_guard guard(palmMutex);armAnchors={};}
        return;
    }
    const auto owner = get<uintptr_t>(player,0x68);
    const auto generation = get<uint32_t>(player,0x70);
    if (!owner || !generation) return;
    const bool planted=pitonPlanted(player);
    if(planted&&std::hypot(float(pad->sThumbLX),float(pad->sThumbLY))>9500.f){
        gesture.clear();
#ifdef THIEF_MANUAL_CLIMB_NATIVE_ANIMATION
        transfer={};
#endif
        return;
    }
    TrackingBuffer tracking;
    if (readTracking(&tracking)!=&tracking) return;
    const auto* snapshot=tracking.bytes;
    const auto tick = get<uint64_t>(snapshot,0xf8);
    const auto session = get<uint64_t>(snapshot,0x108);
    const auto now = GetTickCount64();
    if (!session || !tick || now<tick || now-tick>100) {
        gesture.clear();
        previousTick=0;
        return;
    }
    if (owner!=playerOwner || generation!=playerGeneration || session!=controllerSession ||
        (previousTick && tick<previousTick)) {
        gesture.clear();
        playerOwner=owner;
        playerGeneration=generation;
        controllerSession=session;
    }
    previousTick=tick;
    EdgeContact edge{};
#ifdef THIEF_MANUAL_CLIMB_FREE_ARMS
    nativeContactPointsValid=false;
#endif
    if(!readContact || !readContact(player,&edge) || !std::isfinite(edge.halfSpan) || edge.halfSpan<0 || edge.halfSpan>1) {
        gesture.clear();
        return;
    }
    if(edge.attachment!=previousAttachment){
        gesture.clear();
        previousAttachment=edge.attachment;
    }
    if(enterRig(rigLock)!=0)return;
    const bool ready=isRigFresh();
    WorldPose world[2]{};
    bool worldValid[2]{};
#ifdef THIEF_MANUAL_CLIMB_NATIVE_ANIMATION
    Rotation gaze{};
    if(ready)gaze=get<Rotation>(reinterpret_cast<const std::byte*>(nativeBase),cameraRotation);
#endif
    if(ready)for(unsigned i=0;i<2;++i)worldValid[i]=convertGrip(snapshot+i*0x78,false,&world[i]);
    leaveRig(rigLock);
    if(!ready){gesture.clear();return;}
    std::array<thief::ManualClimbHand,2> hands{};
    for (unsigned i=0;i<hands.size();++i) {
        const auto* hand=snapshot+i*0x78;
        const auto x=get<float>(hand,0x10), y=get<float>(hand,0x14);
        const bool held=gesture.holding(i);
        const bool tracked=get<uint8_t>(hand,0x58)==1;
        // Each candidate must be close to the current native ledge.
        hands[i]={x,y,tracked,gripPressed(hand,held),!held&&worldValid[i]&&reachable(edge,world[i])};
    }
#ifdef THIEF_MANUAL_CLIMB_NATIVE_ANIMATION
    Vector bodyForward{},lookForward{};
    const bool bodyBasis=get<uint8_t>(player,0x91)==1&&horizontalForward(get<Rotation>(player,0x80),bodyForward);
    const bool bodyCoordinates=bodyBasis&&worldValid[0]&&worldValid[1];
    const bool lookBasis=bodyCoordinates&&horizontalForward(gaze,lookForward);
    const auto& gestureForward=lookBasis?lookForward:bodyForward;
    static bool previousBodyCoordinates{};
    if(bodyCoordinates!=previousBodyCoordinates){gesture.clear();previousBodyCoordinates=bodyCoordinates;}
    if(bodyCoordinates)
        for(unsigned i=0;i<2;++i)
            hands[i].x=lateralBetween(world[i].position,world[1-i].position,gestureForward,worldScale());
#endif
    if(!hands[0].tracked&&!hands[1].tracked) {gesture.clear();return;}
#ifdef THIEF_MANUAL_CLIMB_FREE_ARMS
    if(!nativeContactPointsValid){
        return;
    }
    // The animation's two locators provide the actual grip positions and
    // a stable traversal axis even on sloped edges or invalid root rotation.
    const auto a=nativeContactPoints[0],b=nativeContactPoints[1];
    Vector rightAxis{b.x-a.x,0.f,b.z-a.z};
    const float axisLength=std::hypot(rightAxis.x,rightAxis.z);
    Vector orientation=bodyForward;
    const bool orientationValid=bodyBasis||horizontalForward(gaze,orientation);
    const bool usableAxis=orientationValid&&axisLength>.04f;
    if(usableAxis){
        const float side=rightAxis.x*(-orientation.z)+rightAxis.z*orientation.x;
        const float factor=(side>=0.f?1.f:-1.f)/axisLength;
        rightAxis.x*=factor;
        rightAxis.z*=factor;
    }
    thief::ManualClimbCommand command;
    {
        std::lock_guard guard(palmMutex);
        auto& anchors=armAnchors;
        if(anchors.owner!=owner||anchors.generation!=generation||anchors.session!=session||
           tick<anchors.tick||tick-anchors.tick>100){
            anchors={};
        }
        const bool changedContact=anchors.attachment!=edge.attachment;
        anchors.owner=owner;
        anchors.generation=generation;
        anchors.session=session;
        anchors.attachment=edge.attachment;
        anchors.tick=tick;
        std::array<bool,2> held{},pressed{};
        std::array<float,2> lateralPull{},verticalPull{};
        for(unsigned i=0;i<2;++i){
            const bool wasHeld=anchors.held[i];
            const auto* hand=snapshot+i*0x78;
            if(!hands[i].tracked){
                anchors.held[i]=false;
                anchors.needsRelease[i]=true;
                continue;
            }
            pressed[i]=gripPressed(hand,wasHeld||anchors.needsRelease[i]||anchors.gripAt[i]);
            if(!pressed[i]){
                anchors.needsRelease[i]=false;
                anchors.gripAt[i]=anchors.contactLostAt[i]=0;
            }else if(!anchors.gripAt[i]) anchors.gripAt[i]=tick;
            if(wasHeld&&pressed[i]){
                const auto old=anchors.pose[i].position;
                if(changedContact){
                    anchors.needsRelease[i]=true;
                }else if(std::min(distanceTo(old,a),distanceTo(old,b))>.28f){
                    if(!anchors.contactLostAt[i])anchors.contactLostAt[i]=tick;
                    if(tick-anchors.contactLostAt[i]>150)anchors.needsRelease[i]=true;
                }else anchors.contactLostAt[i]=0;
            }
            anchors.held[i]=false;
            if(!pressed[i]||anchors.needsRelease[i])continue;
            if(!wasHeld){
                if(tick-anchors.gripAt[i]>320){
                    anchors.needsRelease[i]=true;
                    continue;
                }
                if(!worldValid[i])continue;
                const auto pos=world[i].position;
                const float toA=distanceTo(a,pos),toB=distanceTo(b,pos);
                const unsigned other=1-i;
                const bool occupiedA=anchors.held[other]&&distanceTo(anchors.pose[other].position,a)<.045f;
                const bool occupiedB=anchors.held[other]&&distanceTo(anchors.pose[other].position,b)<.045f;
                const bool useA=!occupiedA&&toA<=.25f&&(occupiedB||toA<=toB);
                if(!useA&&(occupiedB||!(toB<=.25f)))continue;
                anchors.pose[i]=world[i];
                anchors.pose[i].position=useA?a:b;
                // Prefer the evaluated wrist pose, including its orientation,
                // over using a palm locator directly as the wrist target.
                animatedGrip(player,i,anchors.pose[i].position,anchors.pose[i]);
                anchors.controllerAtGrip[i]=pos;
            }
            anchors.held[i]=true;
            held[i]=worldValid[i];
            if(!held[i])continue;
            const auto origin=anchors.controllerAtGrip[i];
            const auto pos=world[i].position;
            if(usableAxis)
                lateralPull[i]=((origin.x-pos.x)*rightAxis.x+(origin.z-pos.z)*rightAxis.z)/worldScale();
            else if(orientationValid)
                lateralPull[i]=lateralBetween(origin,pos,orientation,worldScale());
            verticalPull[i]=(origin.y-world[i].position.y)/worldScale();
        }
        command=anchors.pull.update(held,pressed,lateralPull,verticalPull,bothGripsOpen(tracking),tick);
    }
#else
#ifdef THIEF_MANUAL_CLIMB_NATIVE_ANIMATION
    if(transfer.hand<2){
        trackTransferGrip(tracking);
        const auto d=std::hypot(edge.center.x-transfer.origin.x,
                                edge.center.y-transfer.origin.y,
                                edge.center.z-transfer.origin.z);
        if(!transfer.arrived&&(transfer.flew||edge.attachment!=transfer.attachment||d>.30f))
            transfer.arrived=now;
        if(transfer.arrived){
            pad->sThumbLX=pad->sThumbLY=0;
            const auto h=transfer.hand;
            if(transfer.squeezed&&hands[h].tracked&&
               worldValid[h]&&reachable(edge,world[h])){
                trace(h?"Manual climb: next ledge confirmed with right grip.\n":"Manual climb: next ledge confirmed with left grip.\n");
                transfer={};
                gesture.clear();
                return;
            }
            if(!bothGripsOpen(tracking)){
                transfer.retry=0;
                if(now-transfer.arrived>620){
                    // A continuously closed grip preserves the native hold even
                    // if the visible wrist never crossed the confirmation radius.
                    transfer={};gesture.clear();
                }
                return;
            }
            if(!planted&&now-transfer.arrived>420){
                if(!transfer.retry||now-transfer.retry>=450){
                    transfer.retry=now;
                    trace("Manual climb: new ledge not confirmed; native drop sent.\n");
                }
                if(now-transfer.retry<110)pad->wButtons|=XINPUT_GAMEPAD_B;
            }
            return;
        }
    }
#endif
    const bool heldBefore[]{gesture.holding(0),gesture.holding(1)};
#ifdef THIEF_MANUAL_CLIMB_NATIVE_ANIMATION
    // Gaze must face toward the current wall and generally upward. The game
    // still decides whether that ledge allows its original climb-up animation.
    const float lookUp=2.f*(gaze.y*gaze.z-gaze.x*gaze.w);
    const bool topIntent=bodyCoordinates&&(lookUp>.90f||
        (lookBasis&&bodyForward.x*lookForward.x+bodyForward.z*lookForward.z>.20f&&lookUp>-.21f));
    const auto command=gesture.update(hands,tick,topIntent,planted);
#else
    const auto command=gesture.update(hands,tick);
#endif
    for(unsigned i=0;i<hands.size();++i)
        if(!heldBefore[i]&&gesture.holding(i))
            trace(i?"Manual climb: right grip latched.\n":"Manual climb: left grip latched.\n");
    {
        std::lock_guard guard(palmMutex);
        if(armAnchors.owner!=owner||armAnchors.generation!=generation)armAnchors={};
        armAnchors.owner=owner;armAnchors.generation=generation;armAnchors.tick=tick;
        for(unsigned i=0;i<2;++i){
            const bool held=gesture.holding(i)&&(armAnchors.held[i]||worldValid[i]);
            if(held&&!armAnchors.held[i]){
                armAnchors.pose[i]=world[i];
                armAnchors.pose[i].position=edgePoint(edge,world[i],.16f);
            }
            armAnchors.held[i]=held;
        }
    }
    static bool launched{};
    if(command.launch&&!launched){
        trace(command.x!=0.f?"Manual climb: lateral arm jump sent.\n":"Manual climb: arm boost sent.\n");
#ifdef THIEF_MANUAL_CLIMB_NATIVE_ANIMATION
        transfer={};
        transfer.hand=gesture.leadingHand();
        if(transfer.hand==2)trace("Manual climb: downward mantle gesture sent.\n");
        transfer.started=now;
        transfer.owner=owner;
        transfer.generation=generation;
        transfer.origin=edge.center;
        transfer.attachment=edge.attachment;
#endif
    }
    launched=command.launch;
#endif
    static bool dropped{};
    const bool dropAllowed=!planted&&command.drop&&bothGripsOpen(tracking);
    if(dropAllowed&&!dropped)trace("Manual climb: both grips released; native drop sent.\n");
    dropped=dropAllowed;
    float lateral=command.x;
#ifdef THIEF_MANUAL_CLIMB_NATIVE_ANIMATION
    // The native ledge selector reverses a new lateral command when looking
    // backwards. Cancel that reversal for gestures already measured along the body.
    static bool sideOngoing{},nativeReversed{};
    if(lateral==0||!bodyCoordinates)sideOngoing=false;
    else if(!sideOngoing){
        if(lookBasis){
            const auto facing=bodyForward.x*lookForward.x+bodyForward.z*lookForward.z;
            if(facing<-.8660254f)nativeReversed=true;
            else if(facing>-.5f)nativeReversed=false;
        }else nativeReversed=false;
        sideOngoing=true;
    }
#ifdef THIEF_MANUAL_CLIMB_FREE_ARMS
    if(bodyBasis&&nativeReversed)lateral=-lateral;
#else
    // The gesture is relative to the headset. Convert to the body-side
    // selector once, unless this planted diagonal uses native stick axes.
    const bool nativeDiagonal=planted&&std::abs(lateral)>.16f&&std::abs(command.y)>.16f;
    const bool lookingFromOtherSide=lookBasis&&bodyForward.x*lookForward.x+bodyForward.z*lookForward.z<-.12f;
    if(bodyCoordinates&&!nativeDiagonal&&(nativeReversed!=lookingFromOtherSide))lateral=-lateral;
    if(command.launch&&command.x!=0.f&&lookBasis){
        if(now>=lateralJumpRay.until||lateralJumpRay.owner!=owner||lateralJumpRay.generation!=generation){
            const float sign=std::copysign(1.f,command.x);
            const float length=std::hypot(1.f,command.y);
            lateralJumpRay={owner,generation,now+105,
                {-lookForward.z*sign/length,command.y/length,lookForward.x*sign/length}};
            trace(command.x>0.f?"Manual climb: fixed world ray right.\n":"Manual climb: fixed world ray left.\n");
        }
        lateral=command.x;
    }
#endif
#endif
#ifdef THIEF_MANUAL_CLIMB_FREE_ARMS
    // Keep native directional jumps available through explicit stick + jump.
    if(command.launch||!(pad->wButtons&XINPUT_GAMEPAD_A)){
#endif
        pad->sThumbLX=SHORT(lateral*32767.f);
        pad->sThumbLY=SHORT(command.y*32767.f);
#ifdef THIEF_MANUAL_CLIMB_FREE_ARMS
    }
#endif
    if(command.launch)pad->wButtons|=XINPUT_GAMEPAD_A;
    if(dropAllowed)pad->wButtons|=XINPUT_GAMEPAD_B;
    if (!reported) {
        reported=true;
        trace("Manual climb: live ledge and controller samples accepted.\n");
    }
}
}
void mappedPad(safetyhook::Context& context) {
    const auto* frame=reinterpret_cast<const std::byte*>(context.rbp);
    const bool tracked=get<uint8_t>(frame-0x7d,0)!=0;
    const bool gameplay=tracked&&get<uint8_t>(frame-0x7f,0);
    applyMappedPad(frame+0x2f0,reinterpret_cast<XINPUT_GAMEPAD*>(context.rbx),gameplay,tracked);
}

void easeClimbCameraCenter(safetyhook::Context64& context) {
    const auto* player=reinterpret_cast<const std::byte*>(context.r14);
    const auto* frame=reinterpret_cast<const std::byte*>(context.rbp-0x70);
    const auto zero=static_cast<unsigned char>(context.rsi);
    const bool centered=get<unsigned char>(frame,0x16)!=zero &&
        get<unsigned char>(frame,0x20)==zero && get<int>(frame,0x160)!=11;
    const bool supported=isEdge(player) ||
        std::memcmp(player+0xd4,".?AVOverHeadSwing@Player@@",sizeof(".?AVOverHeadSwing@Player@@"))==0;
    static thread_local uint64_t last{},started{};
    static thread_local uintptr_t owner{};
    static thread_local uint32_t generation{};
    static thread_local bool wasCentered{};
    const auto now=GetTickCount64();
    const auto nextOwner=get<uintptr_t>(player,0x68);
    const auto nextGeneration=get<uint32_t>(player,0x70);
    if(!supported || !nextOwner || !last || now-last>100 ||
       nextOwner!=owner || nextGeneration!=generation) {
        started=0;
    }else if(centered&&!wasCentered) {
        started=now;
    }
    last=now;
    owner=nextOwner;
    generation=nextGeneration;
    wasCentered=centered;
    if(centered&&supported&&nativeBarInput(player)){
        // A bar can temporarily report Edge. Keep the animated head offset
        // during that handoff instead of centering on the hanging body root.
        context.xmm6.f32[0]=get<float>(frame,0);
        context.xmm7.f32[0]=get<float>(frame,8);
        started=0;
        return;
    }
    if(!supported || !centered || !started || now-started>=120)return;

    // Ease only the horizontal head-to-body correction. Native root and HMD
    // transforms are applied downstream on the same frame.
    const float t=static_cast<float>(now-started)/120.f;
    const float remaining=1.f-t*t*(3.f-2.f*t);
    context.xmm6.f32[0]=get<float>(frame,0)*remaining;
    context.xmm7.f32[0]=get<float>(frame,8)*remaining;
}

void retainNativeSunResolve() noexcept {}
uintptr_t retainNativeShadowRaster() noexcept {return 0;}
std::atomic<unsigned> shadowComparisonMode{};
constexpr unsigned shadowDefault=0,shadowNativeResolve=1,shadowNativeRaster=2,shadowNativeCloud=3;

void compareCloudShadow(safetyhook::Context64& context){
    if(shadowComparisonMode.load()==shadowNativeCloud)
        context.rip=reinterpret_cast<uintptr_t>(retainNativeSunResolve);
}

void compareSunRaster(safetyhook::Context64& context){
    const auto path=static_cast<uint32_t>(context.r9);
    if(shadowComparisonMode.load()==shadowNativeRaster&&(path==1||path==2))
        context.rip=reinterpret_cast<uintptr_t>(retainNativeShadowRaster);
}

void compareSunResolve(safetyhook::Context64& context){
    static std::atomic<bool> previousKey{};
    const bool key=(GetAsyncKeyState(VK_F6)&0x8000)!=0;
    if(key&&!previousKey.exchange(key)){
        DWORD foreground{};
        GetWindowThreadProcessId(GetForegroundWindow(),&foreground);
        if(foreground==GetCurrentProcessId()){
            const auto mode=(shadowComparisonMode.load()+1)%(shadowNativeCloud+1);
            shadowComparisonMode.store(mode);
            constexpr const char* messages[]{"Sun shadow comparison: mod defaults.\n",
                "Sun shadow comparison: native projection.\n","Sun shadow comparison: native solar raster.\n",
                "Sun shadow comparison: native cloud shadows.\n"};
            trace(messages[mode]);
        }
    }
    if(!key)previousKey.store(false);
    if(shadowComparisonMode.load()==shadowNativeResolve)context.rip=reinterpret_cast<uintptr_t>(retainNativeSunResolve);
}

void stabilizeSunBounds(safetyhook::Context64& context){
    // Inside the existing shared sun fitter, after validation and before
    // native culling, rasterization, texel snapping and per-eye resolve.
    const auto* scope=reinterpret_cast<const std::byte*>(context.r14+context.r15);
    const auto cascade=get<uintptr_t>(scope,0x10);
    if(!cascade)return;
    struct Cascade {uintptr_t camera{};thief::SunShadowStabilizer bounds;};
    static thread_local std::array<Cascade,8> states{};
    auto* entry=&states.front();
    for(auto& state:states){
        if(state.camera==cascade){entry=&state;break;}
        if(state.bounds.previous<entry->bounds.previous)entry=&state;
    }
    if(entry->camera!=cascade)*entry={cascade,{}};
    const auto radius=context.xmm0.f64[0];
    if(!std::isfinite(radius)||radius<1.||radius>2000.)return;
    const thief::SunShadowBounds live{context.xmm9.f32[0],context.xmm7.f32[0],float(radius)};
    const auto stable=entry->bounds.update(live,GetTickCount64());
    context.xmm0.f64[0]=stable.radius;
    context.xmm9.f32[0]=stable.x;
    context.xmm7.f32[0]=stable.y;
}

bool wadingInWater(const std::byte* player){
    constexpr char wadingType[]=".?AVPlayerMoveModeWadeInWater@@";
    const auto actor=get<uintptr_t>(player,0);
    const auto image=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    uintptr_t mode{},vtable{},locator{};
    std::array<uint32_t,6> rtti{};
    char name[sizeof(wadingType)]{};
    return actor&&readNative(actor+(lostLegacyProcess?0x3eb0:0x3c50),mode)&&
        readNative(mode,vtable)&&vtable>image&&vtable-image<0x3500000&&
        readNative(vtable-8,locator)&&readNative(locator,rtti)&&rtti[0]==1&&
        locator==image+rtti[5]&&rtti[3]<0x3800000&&
        readNative(image+rtti[3]+16,name)&&!std::memcmp(name,wadingType,sizeof(name));
}

void boundAnimatedHeadCamera(safetyhook::Context64& context){
    if(!(context.r12&0xff))return;
    const auto* player=reinterpret_cast<const std::byte*>(context.r14);
    if(!player||get<uint8_t>(player,0x90)!=1)return;
    const auto* state=reinterpret_cast<const char*>(player+0xd4);
    const auto body=get<int>(player,0xd0);
    const bool swimming=body==12;
    const bool wading=!std::strcmp(state,".?AVMove@Player@@")&&wadingInWater(player);
    const bool crouching=std::strcmp(state,".?AVCrouch@Player@@")==0;
    const bool airborne=!std::strcmp(state,".?AVJump@Player@@")||!std::strcmp(state,".?AVFall@Player@@");
    static thread_local uintptr_t previousOwner{};
    static thread_local uint32_t previousGeneration{};
    static thread_local uint64_t lastAirborne{};
    const auto owner=get<uintptr_t>(player,0x68);
    const auto generation=get<uint32_t>(player,0x70);
    const auto now=GetTickCount64();
    if(owner!=previousOwner||generation!=previousGeneration)lastAirborne=0;
    previousOwner=owner;previousGeneration=generation;
    if(airborne)lastAirborne=now;
    const bool catchTransition=isEdge(player)&&lastAirborne&&now-lastAirborne<=400;
    if(!swimming&&!wading&&!crouching&&!airborne&&!catchTransition&&
       std::strcmp(state,".?AVEdgeClimbUp@Player@@")&&std::strcmp(state,".?AVOverHeadSwing@Player@@"))return;

    Vector head{};
    const auto joint=reinterpret_cast<bool(*)(const std::byte*,Vector*)>(nativeBase+headJointPosition);
    if(!joint(player,&head))return;
    const auto* settings=get<const std::byte*>(reinterpret_cast<const std::byte*>(context.rbp),8);
    if(!settings)return;
    const auto scale=get<float>(settings,0x34);
    if(!std::isfinite(scale)||scale<.25f||scale>3.f)return;
    head.y+=.13f*scale;
    const auto dx=context.xmm12.f32[0]-head.x;
    const auto dy=context.xmm9.f32[0]-head.y;
    const auto dz=context.xmm13.f32[0]-head.z;
    const auto residual=std::hypot(dx,dy,dz);
    const auto limit=(crouching?.16f:(swimming||wading)?.095f:.085f)*scale;
    if(!std::isfinite(residual)||residual<=limit)return;
    const float fraction=limit/residual;
    // Both the layer's shared camera carrier and its final output consume
    // these registers. Retain the current HMD rotation and native trajectory.
    context.xmm12.f32[0]=head.x+dx*fraction;
    context.xmm9.f32[0]=head.y+dy*fraction;
    context.xmm13.f32[0]=head.z+dz*fraction;
    static uint64_t nextReport{};
    if(now>=nextReport){
        nextReport=now+2000;
        if(wading)trace("Animated head anchor: shallow-water walk correction applied.\n");
        else trace(swimming?"Animated head anchor: swim correction applied.\n":"Animated head anchor: traversal correction applied.\n");
    }
}

inline void install(void (*output)(const char*),bool deliberateJump,bool pimax,
    void (*installHolster)(uintptr_t,void (*)(const char*))=nullptr) {
    static bool attempted{};
    if (attempted) return;
    attempted=true;
    pimaxJump=deliberateJump;
    lostLegacyProcess=GetModuleHandleW(L"tll.exe")!=nullptr;
    if (!lostLegacyProcess&&!GetModuleHandleW(L"u4.exe")&&!GetModuleHandleW(L"u4-l.exe"))return;
    const HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE,GetCurrentProcessId());
    if(snapshot==INVALID_HANDLE_VALUE)return;
    MODULEENTRY32W module{};module.dwSize=sizeof(module);
    uintptr_t base{};
    for(BOOL ok=Module32FirstW(snapshot,&module);ok;ok=Module32NextW(snapshot,&module)) {
        if (_wcsicmp(module.szModule,L"dxgi.dll")||module.modBaseSize<rigMutex+0x50) continue;
        const auto address=reinterpret_cast<uintptr_t>(module.modBaseAddr);
        if (!std::memcmp(reinterpret_cast<void*>(address+outputSite),outputBytes,sizeof(outputBytes))&&
            !std::memcmp(reinterpret_cast<void*>(address+trackingRead),trackingBytes,sizeof(trackingBytes))) {
            base=address;break;
        }
    }
    CloseHandle(snapshot);
    if(!base){output("Manual climb: THIEF 1.3 signature mismatch.\n");return;}
    const auto matches=[base](uintptr_t rva,const unsigned char* bytes,size_t size){
        return !std::memcmp(reinterpret_cast<void*>(base+rva),bytes,size);
    };
    // Validate the shared inventory entry before the holster installs its
    // inline detour there. Both features can call the resulting entry.
    constexpr unsigned char armedInventorySignature[]{0x48,0x89,0x5c,0x24,0x10,0x55,0x56,0x57,0x41,0x54};
    const bool armedInventoryValid=matches(0x14b870,armedInventorySignature,sizeof(armedInventorySignature));
    if(installHolster)installHolster(base,output);
    // CactusVRStudios v1.4 (fbea168): the attic script owns toy-gun darts.
    // Forward native reload and exclude only that U4 weapon from VR reload
    // and cocking. These signatures are specific to the packaged 1.3 build.
    constexpr unsigned char weaponSampleSignature[]{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x57,0x48,0x83,0xec,0x20};
    if(matches(activeWeaponSample,weaponSampleSignature,sizeof(weaponSampleSignature)))
        readActiveWeapon=reinterpret_cast<ActiveWeaponSample>(base+activeWeaponSample);
    constexpr unsigned char reloadBlockSignature[]{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x48,0x89,0x7c,0x24,0x18,0x55};
    constexpr unsigned char manualWeaponSignature[]{0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x48,0x89,0x70,0x18,0x48,0x89,0x78,0x20,0x55};
    const bool reloadBlockMatches=matches(nativeReloadBlock,reloadBlockSignature,sizeof(reloadBlockSignature));
    static auto block=reloadBlockMatches?safetyhook::create_mid(reinterpret_cast<void*>(base+nativeReloadBlock),
        allowContextualNativeReload):safetyhook::MidHook{};
    if(block)output("Ledge reload: automatic native reload allowed for the owned sidearm while hanging.\n");
    if(!lostLegacyProcess&&readActiveWeapon&&block&&
       matches(nativeManualReload,manualWeaponSignature,sizeof(manualWeaponSignature))&&
       matches(nativeManualCocking,manualWeaponSignature,sizeof(manualWeaponSignature))){
        readActiveWeapon=reinterpret_cast<ActiveWeaponSample>(base+activeWeaponSample);
        static auto reload=safetyhook::create_mid(reinterpret_cast<void*>(base+nativeManualReload),bypassToyManualReload);
        static auto cock=safetyhook::create_mid(reinterpret_cast<void*>(base+nativeManualCocking),bypassToyManualCocking);
        if(block&&reload&&cock)output("Attic toy gun: original reload enabled (CactusVRStudios v1.4 backport).\n");
        else{
            reload.reset();cock.reset();
            output("Attic toy gun: reload hook failed.\n");
        }
    }else if(!lostLegacyProcess)output("Attic toy gun: reload signature mismatch.\n");
    wchar_t enabled[2]{};
    constexpr unsigned char swimPublishSignature[]{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10};
    constexpr unsigned char legacyPadCall[]{0x4c,0x8b,0xc6,0x48,0x8d,0x95,0x70,0x06,0x00,0x00,
        0x48,0x8d,0x8d,0x70,0x04,0x00,0x00,0xe8,0x97,0x10,0x03,0x00};
    if(GetEnvironmentVariableW(L"THIEF_EXPERIMENTAL_HAND_CLIMB",enabled,2)!=1||enabled[0]!=L'1'){
        wchar_t firstPerson[2]{};
        if(!block||GetEnvironmentVariableW(L"THIEF_FIRST_PERSON",firstPerson,2)!=1||firstPerson[0]!=L'1')return;
        if(lostLegacyProcess){
            if(matches(0x142953,legacyPadCall,sizeof(legacyPadCall))&&
               matches(swimButtonPublish,swimPublishSignature,sizeof(swimPublishSignature))){
                static auto observer=safetyhook::create_mid(reinterpret_cast<void*>(base+swimButtonPublish),+[](safetyhook::Context64& c){
                    observeLedgeReload(reinterpret_cast<const std::byte*>(c.rcx),(c.r9&0xff)!=0);
                });
            }
        }else{
            static auto observer=safetyhook::create_mid(reinterpret_cast<void*>(base+outputSite),+[](safetyhook::Context64& c){
                const auto* frame=reinterpret_cast<const std::byte*>(c.rbp);
                observeLedgeReload(frame+0x2f0,get<uint8_t>(frame-0x7d,0)&&get<uint8_t>(frame-0x7f,0));
            });
        }
        return;
    }
    constexpr unsigned char contactSignature[]{0x48,0x8b,0xc4,0x55,0x53,0x56,0x57,0x41,0x54};
    constexpr unsigned char gripSignature[]{0x48,0x8b,0xc4,0x48,0x89,0x78,0x18,0x55};
    constexpr unsigned char lockSignature[]{0x33,0xd2,0xe9,0x49,0x00,0x00,0x00};
    constexpr unsigned char unlockSignature[]{0x48,0x83,0xec,0x28,0x83,0x69,0x4c,0x01};
    constexpr unsigned char freshSignature[]{0x48,0x83,0xec,0x28,0x80,0x3d,0x96,0x70,0x1b,0x00};
    if(!matches(contactRead,contactSignature,sizeof(contactSignature))||
       !matches(worldGrip,gripSignature,sizeof(gripSignature))||
       !matches(lockRig,lockSignature,sizeof(lockSignature))||
       !matches(unlockRig,unlockSignature,sizeof(unlockSignature))||
       !matches(freshRig,freshSignature,sizeof(freshSignature))){
        output("Manual climb: native contact signature mismatch.\n");return;
    }
    readTracking=reinterpret_cast<ReadTracking>(base+trackingRead);
    readContact=reinterpret_cast<ReadContact>(base+contactRead);
    convertGrip=reinterpret_cast<ConvertGrip>(base+worldGrip);
    enterRig=reinterpret_cast<RigLock>(base+lockRig);
    leaveRig=reinterpret_cast<RigLock>(base+unlockRig);
    isRigFresh=reinterpret_cast<RigFresh>(base+freshRig);
    rigLock=reinterpret_cast<void*>(base+rigMutex);
    trace=output;
    nativeBase=base;
#if defined(THIEF_MANUAL_CLIMB_NATIVE_ANIMATION) && !defined(THIEF_MANUAL_CLIMB_FREE_ARMS)
    constexpr unsigned char armedArmPass[]{0xff,0x15,0x78,0x7b,0x07,0x00,0x48,0x8b,0x15};
    constexpr unsigned char armedTrackedPass[]{0x66,0x44,0x0f,0x6f,0x15,0x2f,0x1b,0x08,0x00};
    constexpr unsigned char armedArmOutput[]{0x84,0xc0,0x0f,0x84,0x7d,0xfd,0xff,0xff};
    constexpr unsigned char armedSlotSignature[]{0x48,0x89,0x5c,0x24,0x20,0x55,0x56,0x57,0x48,0x83,0xec,0x30};
    wchar_t armedMode[2]{};
    if(GetEnvironmentVariableW(L"THIEF_EXPERIMENTAL_ARMED_LEDGE",armedMode,2)==1&&armedMode[0]==L'1'&&
       matches(armNativePass,armedArmPass,sizeof(armedArmPass))&&
       matches(armTrackedPass,armedTrackedPass,sizeof(armedTrackedPass))&&
       matches(armTargetsOut,armedArmOutput,sizeof(armedArmOutput))&&
       matches(0x14b5d0,armedSlotSignature,sizeof(armedSlotSignature))&&
       armedInventoryValid){
        static auto armOutput=safetyhook::create_mid(reinterpret_cast<void*>(base+armTargetsOut),writeArmedLedgeTarget);
        static auto armEntry=safetyhook::create_mid(reinterpret_cast<void*>(base+armNativePass),allowArmedLedgeArm);
        armedLedgeEnabled=bool(armOutput)&&bool(armEntry);
        if(!armedLedgeEnabled){armOutput.reset();armEntry.reset();}
        output(armedLedgeEnabled?"Armed ledge: one-arm tracking and native trigger enabled.\n":"Armed ledge: input hooks failed.\n");
        constexpr unsigned char shotCallback[]{0x40,0x55,0x56,0x57,0x48,0x8d,0xac,0x24,0x90,0xfa,0xff,0xff};
        constexpr unsigned char renderedMuzzleSignature[]{0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x57,0x48,0x8d,0xac,0x24};
        constexpr unsigned char autoAimSignature[]{0x48,0x89,0x5c,0x24,0x20,0x55,0x56,0x57,0x41,0x56,0x41,0x57};
        if(armedLedgeEnabled&&matches(0xf5fe0,renderedMuzzleSignature,sizeof(renderedMuzzleSignature)))
            readLedgeRenderedMuzzle=reinterpret_cast<bool(*)(uintptr_t,WorldPose*)>(base+0xf5fe0);
        if(armedLedgeEnabled&&matches(0xcdbc0,autoAimSignature,sizeof(autoAimSignature))){
            armedLedgeAutoAimHook=safetyhook::create_inline(reinterpret_cast<void*>(base+0xcdbc0),
                reinterpret_cast<void*>(suppressArmedLedgeAutoAim));
            if(armedLedgeAutoAimHook)output("Armed ledge: scoped native aim assistance guard installed.\n");
        }
        if(armedLedgeEnabled&&readActiveWeapon&&matches(0xd55a0,shotCallback,sizeof(shotCallback))){
            armedLedgeShotHook=safetyhook::create_inline(reinterpret_cast<void*>(base+0xd55a0),
                reinterpret_cast<void*>(steerArmedLedgeShot));
            if(armedLedgeShotHook)output("Armed ledge: controller direction connected to native projectile steering.\n");
            const auto image=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
            const auto afterSpread=image+(lostLegacyProcess?0x1519f06:0x144ce49);
            uint8_t bytes[7]{};
            const uint8_t expected[]{0x48,0x8b,0x86,static_cast<uint8_t>(lostLegacyProcess?0xe0:0xc0),0x04,0x00,0x00};
            if(armedLedgeShotHook&&ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(afterSpread),
               bytes,sizeof(bytes),nullptr)&&!std::memcmp(bytes,expected,sizeof(expected))){
                static auto finalShot=safetyhook::create_mid(reinterpret_cast<void*>(afterSpread),finishArmedLedgeShot);
                if(finalShot)output("Armed ledge: post-spread native projectile alignment installed.\n");
            }
        }
        constexpr unsigned char handCallback[]{0x40,0x56,0x48,0x81,0xec,0xd0,0x03,0x00,0x00};
        constexpr unsigned char locatorCallback[]{0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x41,0x56};
        constexpr unsigned char fireQueueCallback[]{0x40,0x55,0x56,0x48,0x8d,0xac,0x24,0x58,0xfc,0xff,0xff};
        const uintptr_t sites[]{0xcb160,0xcb420,0xcb6e0,0xcb9a0,0xcbc60,0xcbf20,0xcc1e0,0xcc4a0};
        void (*callbacks[])(safetyhook::Context&){selectArmedLedgeSide<0>,selectArmedLedgeSide<1>,
            selectArmedLedgeSide<2>,selectArmedLedgeSide<3>,selectArmedLedgeSide<4>,selectArmedLedgeSide<5>,
            selectArmedLedgeSide<6>,selectArmedLedgeSide<7>};
        if(armedLedgeEnabled&&matches(0xd52d0,locatorCallback,sizeof(locatorCallback))){
            bool ready=true;
            for(unsigned i=0;i<ledgeSideHooks.size()&&ready;++i){
                if(!matches(sites[i],handCallback,sizeof(handCallback))){ready=false;break;}
                ledgeSideHooks[i]=safetyhook::create_inline(reinterpret_cast<void*>(base+sites[i]),
                    reinterpret_cast<void*>(callbacks[i]),safetyhook::InlineHook::StartDisabled);
                ready=bool(ledgeSideHooks[i]);
            }
            if(ready){
                ledgeAttachmentHook=safetyhook::create_inline(reinterpret_cast<void*>(base+0xd52d0),
                    reinterpret_cast<void*>(selectArmedLedgeAttachment),safetyhook::InlineHook::StartDisabled);
                ready=bool(ledgeAttachmentHook)&&bool(ledgeAttachmentHook.enable());
            }
            if(ready)for(auto& hand:ledgeSideHooks)if(!hand.enable()){ready=false;break;}
            if(!ready){for(auto& hand:ledgeSideHooks)hand.reset();ledgeAttachmentHook.reset();}
            output(ready?"Armed ledge: draw side and attachment use the configured weapon hand.\n":
                "Armed ledge: weapon-side adapters could not be installed.\n");
        }
        const auto image=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
        if(armedLedgeEnabled&&thief::gameBinary()!=thief::GameBinary::Unknown&&ledgeAttachmentHook){
            // These native entry points are already wrapped by the verified
            // stock proxy. Invoke them from a simulation update, never IK.
            setLedgeWeaponHand=reinterpret_cast<void(*)(uintptr_t,unsigned)>(image+(lostLegacyProcess?0x10ac270:0x1020cd0));
            setLedgeWeaponLocator=reinterpret_cast<void(*)(uintptr_t,uint32_t)>(image+(lostLegacyProcess?0x1ed0580:0x1da90a0));
            constexpr unsigned char updateSig[]{0x40,0x55,0x57,0x48,0x8d,0xac,0x24,0xd8,0xfe,0xff,0xff};
            if(!lostLegacyProcess&&matches(0xce900,updateSig,sizeof(updateSig))){
                ledgeControllerUpdateHook=safetyhook::create_inline(reinterpret_cast<void*>(base+0xce900),
                    reinterpret_cast<void*>(updateLedgeWeaponHand));
            }
        }
        const auto enqueue=image+(lostLegacyProcess?0xe2a460:0xd9c8c0);
        constexpr unsigned char enqueueSignature[]{0x40,0x53,0x48,0x83,0xec,0x70};
        unsigned char enqueueBytes[sizeof(enqueueSignature)]{};
        if(armedLedgeEnabled&&matches(0xcf150,fireQueueCallback,sizeof(fireQueueCallback))&&
           ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(enqueue),enqueueBytes,sizeof(enqueueBytes),nullptr)&&
           !std::memcmp(enqueueBytes,enqueueSignature,sizeof(enqueueBytes))){
            queueLedgeShot=reinterpret_cast<void(*)(uintptr_t)>(enqueue);
            ledgeFireQueueHook=safetyhook::create_inline(reinterpret_cast<void*>(base+0xcf150),
                reinterpret_cast<void*>(queueArmedLedgeFire));
            if(ledgeFireQueueHook)output("Armed ledge: normal hang uses native accepted-fire queue.\n");
        }
    }else if(armedMode[0]==L'1')output("Armed ledge: proxy signatures did not match.\n");
#endif
#ifdef THIEF_SHADOW_DIAGNOSTICS
    constexpr unsigned char sunResolveSignature[]{0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x74,0x24,0x20,0x55,0x57};
    constexpr unsigned char shadowRasterSignature[]{0x48,0x8b,0xc4,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55};
    constexpr unsigned char cloudShadowSignature[]{0x40,0x55,0x56,0x57,0x48,0x8b,0xec,0x48,0x83,0xec,0x70};
    if(matches(sunResolveEntry,sunResolveSignature,sizeof(sunResolveSignature))&&
       matches(shadowRasterCopy,shadowRasterSignature,sizeof(shadowRasterSignature))&&
       matches(cloudShadowUpload,cloudShadowSignature,sizeof(cloudShadowSignature))){
        static auto cloudCompare=safetyhook::create_mid(reinterpret_cast<void*>(base+cloudShadowUpload),compareCloudShadow);
        static auto rasterCompare=safetyhook::create_mid(reinterpret_cast<void*>(base+shadowRasterCopy),compareSunRaster);
        static auto shadowCompare=safetyhook::create_mid(reinterpret_cast<void*>(base+sunResolveEntry),compareSunResolve);
        if(shadowCompare&&rasterCompare&&cloudCompare){
            shadowComparisonMode.store(shadowNativeCloud);
            output("Sun shadow comparison: native cloud shadows enabled at launch; F6 restores mod defaults.\n");
        }else output("Sun shadow comparison: hook failed.\n");
    }else output("Sun shadow comparison: signature mismatch.\n");
    constexpr unsigned char sunBoundsSignature[]{0xf2,0x0f,0x5a,0xf0,0xf3,0x0f,0x11,0x75,0x70,
        0xf3,0x0f,0x11,0x75,0x40};
    if(matches(sunBoundsOutput,sunBoundsSignature,sizeof(sunBoundsSignature))){
        static auto sunBounds=safetyhook::create_mid(reinterpret_cast<void*>(base+sunBoundsOutput),stabilizeSunBounds);
        output(sunBounds?"Sun shadow stabilization: shared fit hook installed.\n":"Sun shadow stabilization: shared fit hook failed.\n");
    }else output("Sun shadow stabilization: signature mismatch.\n");
#endif
    constexpr unsigned char cinemaGateSignature[]{0x83,0xbc,0x24,0xa8,0x02,0x00,0x00,0x00,0x0f,0x84,0xba,0x08,0x00,0x00};
    if(pimax&&matches(cinemaCopyGate,cinemaGateSignature,sizeof(cinemaGateSignature))){
        static auto pause=safetyhook::create_mid(reinterpret_cast<void*>(base+cinemaCopyGate),preservePimaxPause);
        output(pause?"Pimax pause: cinema-copy guard installed.\n":"Pimax pause: cinema-copy guard failed.\n");
    }
    constexpr unsigned char cameraCommitSignature[]{0xf3,0x44,0x0f,0x11,0x25,0x89,0x07,0x1c,0x00,
        0xf3,0x44,0x0f,0x11,0x0d,0x84,0x07,0x1c,0x00};
    constexpr unsigned char headJointSignature[]{0x48,0x89,0x5c,0x24,0x10,0x55,0x56,0x57,0x41,0x56};
    if(matches(cameraPositionCommit,cameraCommitSignature,sizeof(cameraCommitSignature))&&
       matches(headJointPosition,headJointSignature,sizeof(headJointSignature))){
        static auto animatedHead=safetyhook::create_mid(reinterpret_cast<void*>(base+cameraPositionCommit),boundAnimatedHeadCamera);
        output(animatedHead?"Animated head anchor: camera hook installed.\n":"Animated head anchor: camera hook failed.\n");
    }else output("Animated head anchor: signature mismatch.\n");
    constexpr unsigned char groundRopeSignature[]{0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
    if(matches(groundRopeAttached,groundRopeSignature,sizeof(groundRopeSignature)))
        readGroundRope=reinterpret_cast<GroundRopeAttached>(base+groundRopeAttached);
    else output("Physical rope pull: attachment signature mismatch.\n");
    if(matches(climbCameraCenter-39,climbCameraBytes,sizeof(climbCameraBytes))){
        static auto camera=safetyhook::create_mid(reinterpret_cast<void*>(base+climbCameraCenter),easeClimbCameraCenter);
        output(camera?"Manual climb: ledge camera transition installed.\n":"Manual climb: ledge camera hook failed.\n");
    }else output("Manual climb: ledge camera signature mismatch.\n");
#if defined(THIEF_MANUAL_CLIMB_FREE_ARMS) || !defined(THIEF_MANUAL_CLIMB_NATIVE_ANIMATION)
#ifdef THIEF_MANUAL_CLIMB_FREE_ARMS
    constexpr unsigned char contactPointsSignature[]{0xf3,0x41,0x0f,0x11,0x3e,0xf3,0x45,0x0f,0x11,0x46,0x04};
    if(!matches(contactPointsSite,contactPointsSignature,sizeof(contactPointsSignature))){
        output("Manual climb: hand locator signature mismatch.\n");return;
    }
    static auto contacts=safetyhook::create_mid(reinterpret_cast<void*>(base+contactPointsSite),captureContactPoints);
    if(!contacts){output("Manual climb: hand locator hook failed.\n");return;}
#endif
    constexpr unsigned char armPassSignature[]{0xff,0x15,0x78,0x7b,0x07,0x00,0x48,0x8b,0x15};
    constexpr unsigned char trackedSignature[]{0x66,0x44,0x0f,0x6f,0x15,0x2f,0x1b,0x08,0x00};
    constexpr unsigned char armTargetsSignature[]{0x84,0xc0,0x0f,0x84,0x7d,0xfd,0xff,0xff};
    if(matches(armNativePass,armPassSignature,sizeof(armPassSignature))&&
       matches(armTrackedPass,trackedSignature,sizeof(trackedSignature))&&
       matches(armTargetsOut,armTargetsSignature,sizeof(armTargetsSignature))){
        auto* targets=new safetyhook::MidHook(safetyhook::create_mid(reinterpret_cast<void*>(base+armTargetsOut),writeClimbArmTargets));
        if(*targets){
            auto* arms=new safetyhook::MidHook(safetyhook::create_mid(reinterpret_cast<void*>(base+armNativePass),allowClimbArmTracking));
            if(*arms)output("Manual climb: free hand and anchored wrist hooks installed.\n");
            else {delete arms;delete targets;}
        }else delete targets;
    }else output("Manual climb: free-arm signature mismatch.\n");
#else
    output("Manual climb: original arm and body animation active.\n");
#endif
    if(!lostLegacyProcess){
        auto* hook=new safetyhook::MidHook(safetyhook::create_mid(reinterpret_cast<void*>(base+outputSite),mappedPad));
        if(!*hook){delete hook;output("Manual climb: input hook failed.\n");return;}
        output("Manual climb: THIEF 1.3 input hook installed.\n");
    }
    constexpr unsigned char underwaterSignature[]{0x4c,0x8d,0x44,0x24,0x31,0x48,0x8d,0x54,0x24,0x30};
    if((!lostLegacyProcess||matches(0x142953,legacyPadCall,sizeof(legacyPadCall)))&&
       matches(swimButtonPublish,swimPublishSignature,sizeof(swimPublishSignature))&&
       matches(nativeUnderwaterSample,underwaterSignature,sizeof(underwaterSignature))){
        static auto underwater=safetyhook::create_mid(reinterpret_cast<void*>(base+nativeUnderwaterSample),observeUnderwater);
        if(underwater){
            static auto swimming=safetyhook::create_mid(reinterpret_cast<void*>(base+swimButtonPublish),applyPhysicalSwimming);
            output(swimming?"Physical swimming: input hooks installed.\n":"Physical swimming: input hook failed.\n");
            if(lostLegacyProcess&&swimming)output("Lost Legacy: gestures installed on the native controller path.\n");
        }else output("Physical swimming: underwater observation hook failed.\n");
    }else output("Physical swimming: signature mismatch.\n");
    constexpr unsigned char climbAxesSignature[]{0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x48,0x89,0x70,0x10,0x48,0x89,0x78,0x18};
    if(matches(climbAxes,climbAxesSignature,sizeof(climbAxesSignature))){
        auto* swing=new safetyhook::MidHook(safetyhook::create_mid(reinterpret_cast<void*>(base+climbAxes),preserveOverheadSwing));
        if(!*swing){delete swing;output("Manual climb: native overhead swing hook failed.\n");}
    }
}
}
