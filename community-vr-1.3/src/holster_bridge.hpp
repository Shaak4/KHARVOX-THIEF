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
safetyhook::InlineHook interactionPromptHook;

void repairInteractionPrompt(safetyhook::Context& context){
    interactionPromptHook.call<void>(&context);
    if(uint32_t(context.rdi)!=0x0c6a7b12u)return;
    // Same packed route/profile snapshot consumed by the packaged callback.
    const auto word=std::atomic_ref(*reinterpret_cast<uint64_t*>(proxy+0x42be10)).load(std::memory_order_acquire);
    const auto route=(word>>1)&15,profile=(word>>5)&7;
    if(!(word&1)||uint32_t(GetTickCount64())-uint32_t(word>>32)>250||
       (route!=1&&route!=2)||profile<1||profile>4||(word&(1ull<<15)))return;
    auto* text=reinterpret_cast<char*>(context.rsp+0x50);
    if(std::memcmp(text,"key_e",6))return;
    std::memcpy(text,profile==4||(word&(1ull<<31))?"a_xb":"x_xb",5);
    static std::atomic<bool> reported{};
    if(!reported.exchange(true))trace("Interaction audit: corrected keyboard interact symbol during VR gameplay.\n");
}
safetyhook::MidHook weaponChoiceHook,fastBackDrawHook;
safetyhook::MidHook leftPistolAimHook,leftPistolFingersHook,leftPistolSpanHook;
safetyhook::MidHook leftPistolVisibilityHook;
struct LeftPistolCapture {
    uintptr_t profile{};
    std::array<unsigned char,20> identity{};
};
LeftPistolCapture leftPistolCapture;

bool capturingLeftPistol(const safetyhook::Context& context){
    const auto* stack=reinterpret_cast<const unsigned char*>(context.rsp);
    uint32_t primarySide{};
    std::memcpy(&primarySide,stack+0x4c,sizeof(primarySide));
    using WeaponSlot=int(*)(uintptr_t,uintptr_t);
    return primarySide==0&&reinterpret_cast<WeaponSlot>(proxy+0xce260)(context.r13,context.rsi)==0;
}

void rejectOverlappingPistolWrists(safetyhook::Context& context){
    float separation{};
    std::memcpy(&separation,reinterpret_cast<const void*>(context.rsp+0x50),sizeof(separation));
    if(separation<.06f&&capturingLeftPistol(context))context.rip=proxy+0xfb3aa;
}

void preserveLeftPistolGrip(safetyhook::Context& context){
    auto* frame=reinterpret_cast<unsigned char*>(context.rbp);
    auto* profile=reinterpret_cast<const unsigned char*>(context.r14);
    if(!profile[0x68]||!profile[0x290]||profile[0x292]||!capturingLeftPistol(context))return;

    // The native capture still computes right-hand support. Feed it the
    // calibrated left palm and prop so composing the binding keeps the pistol in place.
    constexpr size_t transformSize=0x30,transformLane=0x10;
    const auto* primaryPalm=profile+0x230;
    const auto* primaryProp=profile+0x260;
    std::memcpy(frame+0x440,primaryPalm,transformSize);
    // This build stores the prop's scale, rotation and translation in
    // separate locations before assembling the 48-byte native transform.
    std::memcpy(frame+0x80,primaryProp,transformLane);
    std::memcpy(frame-0x10,primaryProp+transformLane,transformLane);
    std::memcpy(&context.xmm10,primaryProp+2*transformLane,transformLane);
    leftPistolCapture.profile=context.r14;
    std::memcpy(leftPistolCapture.identity.data(),profile,leftPistolCapture.identity.size());
}

void preserveLeftPistolFingers(safetyhook::Context& context){
    const auto* profile=reinterpret_cast<const unsigned char*>(context.r14);
    if(context.r14!=leftPistolCapture.profile||std::memcmp(profile,leftPistolCapture.identity.data(),leftPistolCapture.identity.size()))return;
    const auto* state=reinterpret_cast<const unsigned char*>(context.rsi);
    if(!profile[0x68]||state[0x188]!=0)return;
    struct Range {uintptr_t begin,end;};
    Range fingers{},initial{},aimed{};
    std::memcpy(&fingers,state+0x58,sizeof(fingers));
    std::memcpy(&initial,profile+0x50,sizeof(initial));
    std::memcpy(&aimed,profile+0x208,sizeof(aimed));
    constexpr size_t fingerStride=0xb0,matrixSize=0x30;
    if(!fingers.begin||!initial.begin||!aimed.begin||fingers.end<=fingers.begin||
       (fingers.end-fingers.begin)%fingerStride)return;
    const auto count=(fingers.end-fingers.begin)/fingerStride;
    if(count>80||initial.end-initial.begin!=count*matrixSize||aimed.end-aimed.begin!=count*matrixSize)return;
    for(size_t i=0;i<count;++i){
        uint32_t hand{};
        std::memcpy(&hand,reinterpret_cast<const void*>(fingers.begin+i*fingerStride+4),sizeof(hand));
        if(hand==0)std::memcpy(reinterpret_cast<void*>(aimed.begin+i*matrixSize),
                              reinterpret_cast<const void*>(initial.begin+i*matrixSize),matrixSize);
    }
}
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

void restoreDrawnLeftPistol(const std::byte* player,bool simulation){
    if(!player||get<uint8_t>(player,0x90)!=1)return;
    const auto actor=get<uintptr_t>(player,0);
    const auto actorHandle=get<uintptr_t>(player,0x68);
    const auto controller=get<uintptr_t>(player,0x10);
    unsigned side{},mode{};
    uintptr_t owner{},handle{},weapon{},weaponOwner{},resolvedOwner{},mesh{};
    uint32_t generation{},liveGeneration{};
    if(!actor||!actorHandle||!controller||!readNative(controller+0x108,owner)||owner!=actor||
       !readNative(controller+0x134,mode)||(mode<2||mode>4)||
       !readNative(controller+0x444,side)||side>1||
       reinterpret_cast<int(*)(const std::byte*)>(proxy+selectedSite)(player)!=0||
       !readNative(controller+0x148,handle)||!handle||!readNative(controller+0x150,generation)||
       !readNative(handle+8,weapon)||!weapon||!readNative(weapon+0xbc,liveGeneration)||generation!=liveGeneration||
       !readNative(weapon+0x4e0,weaponOwner)||!weaponOwner||!readNative(weaponOwner+8,resolvedOwner)||resolvedOwner!=actor||
       !readNative(weapon+0x198,mesh)||!mesh)return;
    if(const auto hidden=hiddenHolster.load(std::memory_order_acquire);hidden&&hidden->weapon==weapon&&hidden->weaponGeneration==generation){
        const auto now=GetTickCount64();
        if(now>=hidden->started&&now-hidden->started<210)return;
    }
    if(simulation&&mode==4&&side!=0&&setLedgeWeaponHand)setLedgeWeaponHand(controller,0);
    uint8_t locatorIndex{};
    uintptr_t locators{},entries{};
    uint32_t locatorCount{},locatorHash{};
    constexpr uint32_t leftHandLocator=0xe446a2ce;
    const bool locatorValid=readNative(actor+0x1e0,locators)&&locators&&readNative(locators+4,locatorCount)&&
       locatorCount<=1024&&readNative(locators+8,entries)&&entries&&readNative(weapon+0x688,locatorIndex)&&
       locatorIndex<locatorCount&&readNative(entries+size_t(locatorIndex)*48+32,locatorHash);
    if(simulation&&(mode==4||(mode==2&&side==0))&&setLedgeWeaponLocator&&(!locatorValid||locatorHash!=leftHandLocator)){
        setLedgeWeaponLocator(weapon,leftHandLocator);
        static uint64_t nextReport{};
        const auto now=GetTickCount64();
        if(now>=nextReport){nextReport=now+2000;trace("Lost Legacy: equipped pistol reattached to the left-hand locator.\n");}
    }
    const auto game=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    using ShowMesh=void(*)(uintptr_t);
    // Paired native main-view visibility setters clear only the weapon's
    // draw exclusions, including its loaded LODs, even after a new draw.
    reinterpret_cast<ShowMesh>(game+0x1754820)(mesh);
    reinterpret_cast<ShowMesh>(game+0x1754880)(mesh);
}
void restoreDrawnLeftPistolVisibility(safetyhook::Context& context){
    restoreDrawnLeftPistol(reinterpret_cast<const std::byte*>(context.rdx),false);
}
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
    const float forward=fx*d.x+fz*d.z;
    const float x=(side-.22f)/.26f,y=(d.y+.45f)/.26f,z=(forward-.13f)/.36f;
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
        }else if(!mode&&lostLegacyProcess&&target==0){
            if(auto hidden=hiddenHolster.load(std::memory_order_acquire);hidden&&hidden->controller==control)
                hiddenHolster.compare_exchange_strong(hidden,nullptr);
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
    constexpr unsigned char promptEntry[]{0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20};
    constexpr unsigned char promptContext[]{0x48,0x8b,0x1d,0x1e,0x64,0x30,0x00};
    if(match(0x1259b0,promptEntry)&&match(0x1259eb,promptContext)){
        interactionPromptHook=safetyhook::create_inline(reinterpret_cast<void*>(base+0x1259b0),
            reinterpret_cast<void*>(repairInteractionPrompt));
        if(interactionPromptHook)trace("Interaction audit: gameplay interact symbol adapter installed.\n");
    }
    constexpr unsigned char gripScopeSig[]{0x48,0x8b,0xc4,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
    constexpr unsigned char showMeshSig[]{0x83,0x61,0x18,0xfe,0x45,0x33,0xc0,0x4c,0x8b,0xc9,0x44,0x39,0x41,0x14,0x76,0x4c};
    constexpr unsigned char showDrawableSig[]{0x45,0x33,0xc0,0x4c,0x8b,0xc9,0x44,0x39,0x41,0x14,0x76,0x53};
    const auto game=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    if(lostLegacyProcess&&armedLedgeHand()==0&&match(0xf8d40,gripScopeSig)&&
       !std::memcmp(reinterpret_cast<const void*>(game+0x1754820),showMeshSig,sizeof(showMeshSig))&&
       !std::memcmp(reinterpret_cast<const void*>(game+0x1754880),showDrawableSig,sizeof(showDrawableSig))){
        leftPistolVisibilityHook=safetyhook::create_mid(reinterpret_cast<void*>(base+0xf8d40),restoreDrawnLeftPistolVisibility);
        repairGroundWeapon=+[](const std::byte* player){restoreDrawnLeftPistol(player,true);};
        if(leftPistolVisibilityHook)trace("Lost Legacy: drawn left pistol native visibility repair installed.\n");
    }
    constexpr unsigned char aimCaptureSig[]{0x0f,0x28,0x85,0x40,0x04,0x00,0x00,0x41,0x0f,0x11,0x86,0x80,0x00,0x00,0x00};
    constexpr unsigned char weaponSlotSig[]{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18};
    constexpr unsigned char fingerCaptureSig[]{0x80,0xbe,0x81,0x01,0x00,0x00,0x00,0x0f,0x84,0xa7,0x02,0x00,0x00};
    constexpr unsigned char spanSig[]{0x41,0x80,0xbe,0x91,0x02,0x00,0x00,0x00,0x74,0x1f};
    if(lostLegacyProcess&&match(0xfb202,aimCaptureSig)&&match(0xce260,weaponSlotSig)&&match(0x104562,fingerCaptureSig)&&match(0xfb1c1,spanSig)){
        leftPistolSpanHook=safetyhook::create_mid(reinterpret_cast<void*>(base+0xfb1c1),rejectOverlappingPistolWrists);
        if(leftPistolSpanHook)trace("Lost Legacy: overlapping two-hand pistol poses rejected.\n");
        leftPistolFingersHook=safetyhook::create_mid(reinterpret_cast<void*>(base+0x104562),preserveLeftPistolFingers);
        if(leftPistolFingersHook)leftPistolAimHook=safetyhook::create_mid(reinterpret_cast<void*>(base+0xfb202),preserveLeftPistolGrip);
        if(leftPistolAimHook)trace("Lost Legacy: left pistol grip and finger pose preserved during native aim capture.\n");
        else leftPistolFingersHook.reset();
    }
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
