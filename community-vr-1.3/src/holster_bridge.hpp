#pragma once
#include <memory>
#include <unordered_map>
#include "self_visibility_props.hpp"

// Adapts the verified community 1.3 proxy without replacing its controller
// tracking or weapon controller. Native squeeze, reload and inventory gates
// still run before a draw or holster can be scheduled.
namespace holster_bridge {
using namespace manual_climb_bridge;
constexpr uintptr_t shoulderSite=0x147230;
constexpr uintptr_t choiceSite=0x14aa80;
constexpr uintptr_t inventorySite=0x14b870;
constexpr uintptr_t selectedSite=0x14b5d0;
constexpr uintptr_t weaponChoiceBranch=0x14acb4;
constexpr uintptr_t shoulderRequestStore=0x14ad89;
constexpr uintptr_t fastSwitchEligible=0x109920;
constexpr uintptr_t drawableFilter=0x151e00;
uintptr_t proxy{};
safetyhook::InlineHook shoulderHook,choiceHook,inventoryHook;
safetyhook::InlineHook holsterDrawFilter;
safetyhook::MidHook weaponChoiceHook,fastBackDrawHook;
thread_local int reachedSlot=-1,requestedSlot=-1;
thread_local bool switchWeapon{};
struct HolsterVisibility {
    struct Drawable {uintptr_t slot{},mesh{};bool strap{};};
    uintptr_t actor{},actorHandle{},controller{},weapon{},weaponHandle{};
    uint32_t actorGeneration{},weaponGeneration{};
    uint64_t started{};
    std::unordered_map<uintptr_t,Drawable> drawSlots;
};
std::atomic<std::shared_ptr<const HolsterVisibility>> hiddenHolster;
auto readHolsterField=[](uintptr_t address,auto& value){return readNative(address,value);};

void prepareHolsterVisibility(const std::byte* player,int slot,uint64_t now){
    if(!holsterDrawFilter)return;
    auto hide=std::make_shared<HolsterVisibility>();
    hide->actor=get<uintptr_t>(player,0);
    hide->actorHandle=get<uintptr_t>(player,0x68);
    hide->actorGeneration=get<uint32_t>(player,0x70);
    hide->controller=get<uintptr_t>(player,0x10);
    hide->started=now;
    const auto item=hide->controller+0x148+16*slot;
    uintptr_t owner{};
    uint32_t generation{};
    if(!hide->actor||!hide->actorHandle||!hide->actorGeneration||
       !readNative(item,hide->weaponHandle)||!hide->weaponHandle||
       !readNative(item+8,hide->weaponGeneration)||!hide->weaponGeneration||
       !readNative(hide->weaponHandle+8,hide->weapon)||!hide->weapon||
       !readNative(hide->weapon+0xbc,generation)||generation!=hide->weaponGeneration||
       !readNative(hide->weapon+(lostLegacyProcess?0x4e0:0x4c0),owner)||owner!=hide->actorHandle)return;
    const auto collect=[&](uintptr_t object,bool strap){
        uintptr_t mesh{},records{};
        uint32_t groups{};
        if(!object||!readNative(object+0x198,mesh)||!mesh||!readNative(mesh+8,records)||!records||
           !readNative(mesh+0x14,groups)||groups>128)return;
        for(unsigned i=0;i<groups;++i){
            const auto group=records+i*0x250;
            uint8_t lods{};
            if(!readNative(group+0x242,lods)||lods>12)continue;
            for(unsigned j=0;j<lods;++j){
                const auto entry=group+j*32;
                uintptr_t draw{};
                if(readNative(entry,draw)&&draw)
                    hide->drawSlots.emplace(draw,HolsterVisibility::Drawable{entry,mesh,strap});
            }
        }
    };
    collect(hide->weapon,false);
    if(slot==1){
        const auto strap=thief::attachedRifleStrap(hide->weapon,{hide->weaponHandle,hide->weaponGeneration},
            reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)),readHolsterField,lostLegacyProcess);
        collect(thief::resolveNativeIdentity(strap,readHolsterField),true);
    }
    if(!hide->drawSlots.empty())hiddenHolster.store(std::move(hide),std::memory_order_release);
}

void filterHolsteringWeapon(safetyhook::Context& context){
    const auto hide=hiddenHolster.load(std::memory_order_acquire);
    if(hide){
        const auto now=GetTickCount64();
        if(now<hide->started||now-hide->started>1800){
            auto expired=hide;
            hiddenHolster.compare_exchange_strong(expired,nullptr);
        }else if(const auto found=hide->drawSlots.find(context.rdi);found!=hide->drawSlots.end()){
            uintptr_t actor{},weapon{},mesh{},draw{},owner{};
            uint32_t actorGen{},weaponGen{};
            unsigned mode{};
            if(readNative(hide->actorHandle+8,actor)&&actor==hide->actor&&
               readNative(actor+0xbc,actorGen)&&actorGen==hide->actorGeneration&&
               readNative(hide->weaponHandle+8,weapon)&&weapon==hide->weapon&&
               readNative(weapon+0xbc,weaponGen)&&weaponGen==hide->weaponGeneration&&
               readNative(hide->controller+0x108,owner)&&owner==actor&&
               readNative(hide->controller+0x134,mode)&&
               (mode>=5&&mode<=7||(mode>=2&&mode<=4&&now-hide->started<210))){
                const auto& drawable=found->second;
                auto object=weapon;
                if(drawable.strap){
                    const auto strap=thief::attachedRifleStrap(weapon,{hide->weaponHandle,hide->weaponGeneration},
                        reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)),readHolsterField,lostLegacyProcess);
                    object=thief::resolveNativeIdentity(strap,readHolsterField);
                }
                if(object&&readNative(object+0x198,mesh)&&mesh==drawable.mesh&&
                   readNative(drawable.slot,draw)&&draw==context.rdi){
                    context.rflags|=uintptr_t{1}<<6;
                    return;
                }
            }
        }
    }
    holsterDrawFilter.call<void>(&context);
}

bool nearSide(const WorldPose& head,Vector hand,bool leftHanded){
    const auto& q=head.rotation;
    const float norm=q[0]*q[0]+q[1]*q[1]+q[2]*q[2]+q[3]*q[3];
    if(!std::isfinite(norm)||std::abs(norm-1.f)>.02f)return false;
    float fx=-2.f*(q[0]*q[2]+q[3]*q[1]),fz=2.f*(q[0]*q[0]+q[1]*q[1])-1.f;
    const float horizontal=std::hypot(fx,fz);
    if(horizontal<.2f)return false;
    fx/=horizontal;fz/=horizontal;
    const Vector d{hand.x-head.position.x,hand.y-head.position.y,hand.z-head.position.z};
    const float side=(-fz*d.x+fx*d.z)*(leftHanded?1.f:-1.f);
    if(side<.055f||d.y>-.22f||d.y<-.72f)return false;
    const float x=(side-.22f)/.26f,y=(d.y+.45f)/.26f,z=(fx*d.x+fz*d.z-.13f)/.36f;
    return x*x+y*y+z*z<=1.f;
}

bool shoulder(const WorldPose* head,const Vector* hand,unsigned side,bool wide,bool leftHanded){
    const bool weaponHand=side==(leftHanded?0u:1u);
    if(!weaponHand)return shoulderHook.call<bool>(head,hand,side,wide,leftHanded);
    if(head&&hand&&nearSide(*head,*hand,leftHanded)){
        reachedSlot=0;
        return true;
    }
    const bool back=shoulderHook.call<bool>(head,hand,side,wide,leftHanded);
    reachedSlot=back?1:-1;
    return back;
}

int inventory(const std::byte* player,int current,bool firearm){
    if(requestedSlot<0)return inventoryHook.call<int>(player,current,firearm);
    const int slot=inventoryHook.call<int>(player,requestedSlot,false);
    return slot==requestedSlot?slot:-1;
}

void chooseDrawInsteadOfHolster(safetyhook::Context64& context){
    // Keep the native shoulder request and its dispatch checks, using its
    // draw branch when the gesture targets a different inventory slot.
    if(switchWeapon&&context.rdi==2)context.rdi=1;
}
void fastHolsterDraw(safetyhook::Context64& context){
    if(requestedSlot<0||(requestedSlot==0&&!switchWeapon)||context.rdi!=1||
       context.r15!=static_cast<uintptr_t>(requestedSlot))return;
    const auto* player=reinterpret_cast<const std::byte*>(context.r14);
    if(!reinterpret_cast<bool(*)(const std::byte*)>(proxy+fastSwitchEligible)(player))return;
    // Store as a fast-selection request using the native owned dispatch.
    // Only skip the relocated store; preserve the rest of the queue record.
    auto* shoulder=reinterpret_cast<uint8_t*>(context.rbp-0x13);
    *shoulder=0;
    context.rip+=4;
}

void choice(const std::byte* player,const std::byte* tracking,bool gameplay,bool nextWeapon,bool fromShoulder,uint64_t now){
    const int target=fromShoulder?reachedSlot:-1;
    reachedSlot=-1;
    if(target>=0){
        const auto control=get<uintptr_t>(player,0x10);
        unsigned mode{};
        if(!control||!readNative(control+0x134,mode)||(mode!=0&&(mode<2||mode>4))){
            fromShoulder=false;
        }else if(mode){
            const auto current=reinterpret_cast<int(*)(const std::byte*)>(proxy+selectedSite)(player);
            if(current!=0&&current!=1)fromShoulder=false;
            else{
                switchWeapon=current!=target;
                if(gameplay&&!switchWeapon)prepareHolsterVisibility(player,target,now);
            }
        }
    }
    requestedSlot=fromShoulder?target:-1;
    choiceHook.call<void>(player,tracking,gameplay,nextWeapon,fromShoulder,now);
    requestedSlot=-1;
    switchWeapon=false;
}

void install(uintptr_t base,void (*trace)(const char*)){
    wchar_t enabled[2]{};
    if(GetEnvironmentVariableW(L"THIEF_EXPERIMENTAL_SIDE_HOLSTER",enabled,2)!=1||enabled[0]!=L'1')return;
    constexpr unsigned char shoulderSig[]{0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x57,0x48,0x81,0xec,0xf0,0x00,0x00,0x00};
    constexpr unsigned char choiceSig[]{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x48,0x89,0x7c,0x24,0x18};
    constexpr unsigned char inventorySig[]{0x48,0x89,0x5c,0x24,0x10,0x55,0x56,0x57,0x41,0x54};
    constexpr unsigned char selectedSig[]{0x48,0x89,0x5c,0x24,0x20,0x55,0x56,0x57,0x48,0x83,0xec,0x30};
    constexpr unsigned char branchSig[]{0x83,0xff,0x01,0x74,0x6e,0x41,0x0f,0xb6,0xd4};
    constexpr unsigned char storeSig[]{0x44,0x88,0x65,0xed,0x48,0x89,0x5d,0xef};
    const auto match=[base](uintptr_t rva,const auto& bytes){
        return !std::memcmp(reinterpret_cast<void*>(base+rva),bytes,sizeof(bytes));
    };
    if(!match(shoulderSite,shoulderSig)||!match(choiceSite,choiceSig)||
       !match(inventorySite,inventorySig)||!match(selectedSite,selectedSig)||!match(weaponChoiceBranch,branchSig)){
        trace("Side holster: incompatible proxy signatures.\n");
        return;
    }
    proxy=base;
    const auto hook=[base](uintptr_t rva,auto target){
        return safetyhook::create_inline(reinterpret_cast<void*>(base+rva),
            reinterpret_cast<void*>(target),safetyhook::InlineHook::StartDisabled);
    };
    inventoryHook=hook(inventorySite,inventory);
    choiceHook=hook(choiceSite,choice);
    shoulderHook=hook(shoulderSite,shoulder);
    weaponChoiceHook=safetyhook::create_mid(reinterpret_cast<void*>(base+weaponChoiceBranch),
        chooseDrawInsteadOfHolster,safetyhook::MidHook::StartDisabled);
    if(inventoryHook&&choiceHook&&shoulderHook&&weaponChoiceHook&&inventoryHook.enable()&&
       weaponChoiceHook.enable()&&choiceHook.enable()&&shoulderHook.enable()){
        trace("Side holster: cross-body short-gun draw and back long-gun draw; direct switching enabled.\n");
        constexpr unsigned char visibilitySig[]{0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x48,0x89,0x70,0x18,0x48,0x89,0x78,0x20};
        if(match(drawableFilter,visibilitySig)){
            holsterDrawFilter=hook(drawableFilter,filterHolsteringWeapon);
            if(holsterDrawFilter&&holsterDrawFilter.enable())
                trace("Side holster: owned pistol, rifle and rifle strap hidden during holster animation.\n");
        }
        constexpr unsigned char eligibilityCall[]{0x48,0x8b,0xcf,0xe8,0x98,0x1e,0xfc,0xff,0x84,0xc0};
        if(match(shoulderRequestStore,storeSig)&&match(0x147a80,eligibilityCall)){
            fastBackDrawHook=safetyhook::create_mid(reinterpret_cast<void*>(base+shoulderRequestStore),fastHolsterDraw);
            if(fastBackDrawHook)trace("Side holster: eligible back draws and direct sidearm switches use native fast selection.\n");
        }
        return;
    }
    shoulderHook.reset();choiceHook.reset();weaponChoiceHook.reset();inventoryHook.reset();
    trace("Side holster: native input bridge could not be installed.\n");
}
}
