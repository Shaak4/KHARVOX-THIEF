#include <openxr/openxr.h>
#include <openxr/openxr_loader_negotiation.h>
#include <windows.h>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>
#include "cinema-edge.hpp"
#include "manual_climb_bridge.hpp"
#include "holster_bridge.hpp"

namespace {
constexpr char layerName[] = "XR_APILAYER_LOCAL_pimax_cinema";

struct Instance {
    PFN_xrGetInstanceProcAddr next{};
    PFN_xrDestroyInstance destroy{};
    PFN_xrCreateSession createSession{};
    PFN_xrDestroySession destroySession{};
    PFN_xrLocateViews locate{};
    PFN_xrEndFrame endFrame{};
    PFN_xrWaitFrame waitFrame{};
    PFN_xrDestroySwapchain destroySwapchain{};
    PFN_xrDestroySpace destroySpace{};
    bool pimax{};
};
std::mutex lock;
std::unordered_map<XrInstance, Instance> instances;
std::unordered_map<XrSession, XrInstance> sessions;
std::unordered_map<XrSession, std::shared_ptr<cinema_edge::Mask>> masks;
struct WheelMark {std::shared_ptr<cinema_edge::Mask> texture;XrSpace view{};};
std::unordered_map<XrSession,WheelMark> wheelMarks;
struct CinemaHistory {
    std::array<XrCompositionLayerQuad,2> quads{};
    XrTime shown{};
    bool shouldRender{};
};
std::unordered_map<XrSession,CinemaHistory> cinemaHistory;
template<class T>
T resolve(const Instance& instance, XrInstance handle, const char* name) {
    PFN_xrVoidFunction function{};
    instance.next(handle, name, &function);
    return reinterpret_cast<T>(function);
}

void trace(const char* message) {
    wchar_t file[32768]{};
    if (!GetEnvironmentVariableW(L"THIEF_LOG", file, 32768)) return;
    HANDLE output = CreateFileW(file, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (output == INVALID_HANDLE_VALUE) return;
    DWORD written{};
    WriteFile(output, message, static_cast<DWORD>(std::strlen(message)), &written, nullptr);
    CloseHandle(output);
}

XrVector3f screenLocal(const XrPosef& screen, const XrVector3f& point) {
    const auto& q = screen.orientation;
    const XrVector3f v{point.x-screen.position.x, point.y-screen.position.y, point.z-screen.position.z};
    const XrVector3f t{2*(q.z*v.y-q.y*v.z), 2*(q.x*v.z-q.z*v.x), 2*(q.y*v.x-q.x*v.y)};
    return {v.x+q.w*t.x+q.z*t.y-q.y*t.z,
            v.y+q.w*t.y+q.x*t.z-q.z*t.x,
            v.z+q.w*t.z+q.y*t.x-q.x*t.y};
}

bool project(const XrCompositionLayerQuad& quad, const XrView& eye, XrCompositionLayerProjectionView& view) {
    const auto p = screenLocal(quad.pose, eye.pose.position);
    if (!(p.z > .02f) || !std::isfinite(p.z)) return false;
    float halfWidth = quad.size.width*.5f, halfHeight = quad.size.height*.5f;
    view = {XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW};
    view.subImage=quad.subImage;
#ifdef THIEF_INTEGRATED_CINEMA_EDGE
    // The cinema transfer shader places the film inside a transparent margin.
    // Enlarge the projection by the same factor to keep the film's size.
    auto& rect=view.subImage.imageRect;
    const auto extent=rect.extent;
    if (extent.width>=256 && extent.height>=256 &&
        std::abs(float(extent.width)/extent.height-16.f/9.f)<.015f) {
        // Keep the compositor's sampling footprint inside the explicitly
        // cleared guard band of the film, away from unused swapchain rows.
        const int guard=std::min(16,extent.height/100);
        rect.offset.x+=guard;
        rect.offset.y+=guard;
        rect.extent.width-=2*guard;
        rect.extent.height-=2*guard;
        halfWidth *= 1.65f*float(rect.extent.width)/extent.width;
        halfHeight *= 1.65f*float(rect.extent.height)/extent.height;
    }
#endif
    view.pose = {quad.pose.orientation, eye.pose.position};
    view.fov = {std::atan2(-halfWidth-p.x,p.z), std::atan2(halfWidth-p.x,p.z),
                std::atan2(halfHeight-p.y,p.z), std::atan2(-halfHeight-p.y,p.z)};
    return std::isfinite(view.fov.angleLeft) && std::isfinite(view.fov.angleRight) &&
           std::isfinite(view.fov.angleUp) && std::isfinite(view.fov.angleDown);
}

const XrCompositionLayerQuad* asQuad(const XrCompositionLayerBaseHeader* layer) {
    if (!layer || layer->type != XR_TYPE_COMPOSITION_LAYER_QUAD) return nullptr;
    return reinterpret_cast<const XrCompositionLayerQuad*>(layer);
}

bool isCinemaPair(const XrCompositionLayerQuad& a, const XrCompositionLayerQuad& b) {
    return a.eyeVisibility == XR_EYE_VISIBILITY_LEFT && b.eyeVisibility == XR_EYE_VISIBILITY_RIGHT &&
        a.space == b.space && a.subImage.swapchain != b.subImage.swapchain && !a.next && !b.next &&
        a.layerFlags == b.layerFlags && a.size.width == b.size.width && a.size.height == b.size.height &&
        a.size.width > 0 && a.size.height > 0 && std::memcmp(&a.pose,&b.pose,sizeof(a.pose)) == 0;
}

Instance sessionInstance(XrSession session) {
    std::lock_guard guard(lock);
    auto found = sessions.find(session);
    return found == sessions.end() ? Instance{} : instances.at(found->second);
}

XrSwapchain cinemaMask(XrSession session, const Instance& instance) {
    std::shared_ptr<cinema_edge::Mask> mask;
    XrInstance handle{};
    {
        std::lock_guard guard(lock);
        const auto found=masks.find(session);
        if (found==masks.end()) return {};
        mask=found->second;
        handle=sessions.at(session);
    }
    return mask->image(instance.next,handle,session);
}

bool steeringMark(XrSession session,const Instance& instance,const manual_climb_bridge::WorldPose& pose,XrCompositionLayerQuad& mark){
    WheelMark resource;
    XrInstance handle{};
    {
        std::lock_guard guard(lock);
        const auto found=wheelMarks.find(session);
        if(found==wheelMarks.end())return false;
        resource=found->second;
        handle=sessions.at(session);
    }
    if(!resource.view){
        const auto create=resolve<PFN_xrCreateReferenceSpace>(instance,handle,"xrCreateReferenceSpace");
        XrReferenceSpaceCreateInfo info{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
        info.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_VIEW;
        info.poseInReferenceSpace.orientation.w=1.f;
        if(!create||XR_FAILED(create(session,&info,&resource.view)))return false;
        std::lock_guard guard(lock);
        if(const auto found=wheelMarks.find(session);found!=wheelMarks.end())found->second.view=resource.view;
    }
    const auto texture=resource.texture->image(instance.next,handle,session);
    if(!texture)return false;
    mark.layerFlags=XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT|XR_COMPOSITION_LAYER_UNPREMULTIPLIED_ALPHA_BIT;
    mark.space=resource.view;
    mark.eyeVisibility=XR_EYE_VISIBILITY_BOTH;
    mark.subImage={texture,{{0,0},{cinema_edge::width,cinema_edge::height}},0};
    mark.pose={{pose.rotation[0],pose.rotation[1],pose.rotation[2],pose.rotation[3]},
        {pose.position.x,pose.position.y,pose.position.z}};
    mark.size={.1734f,.0975375f};
    return true;
}

XrResult submitFrame(XrSession session, const XrFrameEndInfo* frame) {
    const auto instance = sessionInstance(session);
    if (!instance.endFrame) return XR_ERROR_HANDLE_INVALID;
    if(frame&&frame->layers&&frame->layerCount>0&&frame->layerCount<4&&frame->layers[0]&&
       frame->layers[0]->type==XR_TYPE_COMPOSITION_LAYER_PROJECTION){
        manual_climb_bridge::WorldPose wheelPose{};
        XrCompositionLayerQuad mark{XR_TYPE_COMPOSITION_LAYER_QUAD};
        if(manual_climb_bridge::currentWheelIndicator(wheelPose)&&steeringMark(session,instance,wheelPose,mark)){
            std::array<const XrCompositionLayerBaseHeader*,4> layers{};
            std::copy_n(frame->layers,frame->layerCount,layers.begin());
            layers[frame->layerCount]=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&mark);
            auto submission=*frame;
            submission.layerCount=frame->layerCount+1;
            submission.layers=layers.data();
            const auto result=instance.endFrame(session,&submission);
            static std::once_flag firstSteeringMark;
            std::call_once(firstSteeringMark,[result]{trace(XR_SUCCEEDED(result)?"Physical vehicle: steering icon accepted by OpenXR.\n":"Physical vehicle: steering icon rejected by OpenXR.\n");});
            return result;
        }
    }
    if (!frame || !frame->layers || frame->layerCount < 2)
        return instance.endFrame(session,frame);
    for (uint32_t i=0; i+1<frame->layerCount; ++i) {
        const auto* left=asQuad(frame->layers[i]);
        const auto* right=asQuad(frame->layers[i+1]);
        if (!left || !right || !isCinemaPair(*left,*right)) continue;
        if (!instance.pimax) {
#ifdef THIEF_INTEGRATED_CINEMA_EDGE
            std::array<XrCompositionLayerQuad,2> quads{*left,*right};
            if (std::any_of(quads.begin(),quads.end(),[](const auto& q){
                const auto e=q.subImage.imageRect.extent;
                return e.width<256||e.height<256||std::abs(float(e.width)/e.height-16.f/9.f)>=.015f;
            })) break;
            for (auto& quad:quads) {
                auto& rect=quad.subImage.imageRect;
                const auto extent=rect.extent;
                const int inset=std::min(16,extent.height/100);
                rect.offset.x+=inset;
                rect.offset.y+=inset;
                rect.extent.width-=2*inset;
                rect.extent.height-=2*inset;
                quad.size.width*=1.65f*float(rect.extent.width)/extent.width;
                quad.size.height*=1.65f*float(rect.extent.height)/extent.height;
                quad.layerFlags|=XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;
            }
            std::vector<const XrCompositionLayerBaseHeader*> layers(frame->layers,frame->layers+frame->layerCount);
            for(unsigned eye=0;eye<2;++eye)
                layers[i+eye]=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&quads[eye]);
            auto submission=*frame;
            submission.layers=layers.data();
            const auto result=instance.endFrame(session,&submission);
            if(XR_SUCCEEDED(result)){
                static std::once_flag reported;
                std::call_once(reported,[]{trace("Cinema quad size compensated for the active OpenXR runtime.\n");});
            }
            return result;
#else
            break;
#endif
        }
        XrViewLocateInfo request{XR_TYPE_VIEW_LOCATE_INFO};
        request.viewConfigurationType=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
        request.displayTime=frame->displayTime;
        request.space=left->space;
        XrViewState state{XR_TYPE_VIEW_STATE};
        std::array<XrView,2> eyes{{{XR_TYPE_VIEW},{XR_TYPE_VIEW}}};
        uint32_t count{};
        if (XR_FAILED(instance.locate(session,&request,&state,2,&count,eyes.data())) || count!=2 ||
            !(state.viewStateFlags&XR_VIEW_STATE_POSITION_VALID_BIT)) break;
        std::array<XrCompositionLayerProjectionView,2> views{};
        if (!project(*left,eyes[0],views[0]) || !project(*right,eyes[1],views[1])) break;
        XrCompositionLayerProjection projection{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
        projection.layerFlags=left->layerFlags;
#ifdef THIEF_INTEGRATED_CINEMA_EDGE
        projection.layerFlags |= XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;
#endif
        projection.space=left->space;
        projection.viewCount=2;
        projection.views=views.data();
        std::vector<const XrCompositionLayerBaseHeader*> layers(frame->layers,frame->layers+frame->layerCount);
        layers[i]=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&projection);
        XrCompositionLayerQuad edge{XR_TYPE_COMPOSITION_LAYER_QUAD};
        const auto mask=cinemaMask(session,instance);
        if (mask) {
            edge.layerFlags=XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;
            edge.space=left->space;
            edge.eyeVisibility=XR_EYE_VISIBILITY_BOTH;
            edge.subImage={mask,{{0,0},{cinema_edge::width,cinema_edge::height}},0};
            edge.pose=left->pose;
            edge.size={left->size.width*cinema_edge::overscan,left->size.height*cinema_edge::overscan};
            layers[i+1]=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&edge);
        } else {
            layers.erase(layers.begin()+i+1);
        }
        auto submission=*frame;
        submission.layerCount=static_cast<uint32_t>(layers.size());
        submission.layers=layers.data();
        const auto result=instance.endFrame(session,&submission);
        if (mask && XR_SUCCEEDED(result)) {
            static std::once_flag firstEdge;
            std::call_once(firstEdge,[]{trace("Pimax cinema compatibility: feathered edge accepted.\n");});
        }
        static std::once_flag firstProjection;
        std::call_once(firstProjection,[result] {
            if (XR_SUCCEEDED(result)) trace("Pimax cinema compatibility: stereo projection accepted.\n");
            else trace("Pimax cinema compatibility: stereo projection rejected.\n");
        });
        return result;
    }
    return instance.endFrame(session,frame);
}

XrResult XRAPI_CALL endFrame(XrSession session,const XrFrameEndInfo* frame) {
    if(!manual_climb_bridge::lostLegacyProcess||!frame||frame->next)
        return submitFrame(session,frame);
    std::array<XrCompositionLayerQuad,2> quads{};
    bool hasPair=false;
    if(frame->layers){
        for(uint32_t i=0;i+1<frame->layerCount;++i){
            const auto* left=asQuad(frame->layers[i]);
            const auto* right=asQuad(frame->layers[i+1]);
            if(left&&right&&!left->next&&!right->next&&isCinemaPair(*left,*right)){
                quads={*left,*right};
                hasPair=true;
                break;
            }
        }
    }
    bool repeat=false;
    {
        std::lock_guard guard(lock);
        auto& history=cinemaHistory[session];
        constexpr XrDuration hold=45'000'000; // Up to four frames at 90 Hz.
        repeat=!frame->layerCount&&history.shouldRender&&history.shown&&
            frame->displayTime>history.shown&&frame->displayTime-history.shown<=hold;
        if(repeat)quads=history.quads;
        if(!repeat&&!hasPair)history.shown=0;
    }
    if(repeat){
        const XrCompositionLayerBaseHeader* layers[]{
            reinterpret_cast<const XrCompositionLayerBaseHeader*>(&quads[0]),
            reinterpret_cast<const XrCompositionLayerBaseHeader*>(&quads[1])};
        auto retained=*frame;
        retained.layerCount=2;
        retained.layers=layers;
        return submitFrame(session,&retained);
    }
    const auto result=submitFrame(session,frame);
    if(hasPair){
        std::lock_guard guard(lock);
        auto& history=cinemaHistory[session];
        history.quads=quads;
        history.shown=XR_SUCCEEDED(result)?frame->displayTime:0;
    }
    return result;
}

XrResult XRAPI_CALL waitFrame(XrSession session,const XrFrameWaitInfo* info,XrFrameState* state){
    const auto instance=sessionInstance(session);
    const auto result=instance.waitFrame(session,info,state);
    if(manual_climb_bridge::lostLegacyProcess&&XR_SUCCEEDED(result)){
        std::lock_guard guard(lock);
        auto& history=cinemaHistory[session];
        history.shouldRender=state->shouldRender!=XR_FALSE;
        if(!history.shouldRender)history.shown=0;
    }
    return result;
}

template<class Handle,class Test,class Function>
XrResult destroyCinemaResource(Handle handle,Test matches,Function Instance::* func){
    Function next=nullptr;
    {
        std::lock_guard guard(lock);
        for(auto& entry:cinemaHistory){
            auto& history=entry.second;
            if(history.shown&&(matches(history.quads[0],handle)||matches(history.quads[1],handle)))
                history.shown=0;
        }
        // A runtime dispatch trampoline is shared by the instances of this layer.
        if(!instances.empty())next=instances.begin()->second.*func;
    }
    return next?next(handle):XR_ERROR_HANDLE_INVALID;
}

XrResult XRAPI_CALL destroySwapchain(XrSwapchain handle){
    return destroyCinemaResource(handle,[](const auto& q,auto value){return q.subImage.swapchain==value;},
        &Instance::destroySwapchain);
}
XrResult XRAPI_CALL destroySpace(XrSpace handle){
    return destroyCinemaResource(handle,[](const auto& q,auto value){return q.space==value;},
        &Instance::destroySpace);
}

XrResult XRAPI_CALL createSession(XrInstance handle,const XrSessionCreateInfo* info,XrSession* session) {
    Instance instance;
    {
        std::lock_guard guard(lock);
        const auto found=instances.find(handle);
        if (found==instances.end()) return XR_ERROR_HANDLE_INVALID;
        instance=found->second;
    }
    const auto result=instance.createSession(handle,info,session);
    if (XR_SUCCEEDED(result)) {
        std::lock_guard guard(lock);
        sessions.emplace(*session,handle);
        if(info)for(auto* item=static_cast<const XrBaseInStructure*>(info->next);item;item=item->next){
            if(item->type!=XR_TYPE_GRAPHICS_BINDING_D3D12_KHR)continue;
            const auto* graphics=reinterpret_cast<const XrGraphicsBindingD3D12KHR*>(item);
            if(graphics->device&&graphics->queue)
                wheelMarks.emplace(*session,WheelMark{std::make_shared<cinema_edge::Mask>(graphics->device,graphics->queue,true),{}});
            break;
        }
#ifndef THIEF_INTEGRATED_CINEMA_EDGE
        if (instance.pimax && info) {
            for (auto* item=static_cast<const XrBaseInStructure*>(info->next); item; item=item->next) {
                if (item->type!=XR_TYPE_GRAPHICS_BINDING_D3D12_KHR) continue;
                const auto* graphics=reinterpret_cast<const XrGraphicsBindingD3D12KHR*>(item);
                if (graphics->device && graphics->queue)
                    masks.emplace(*session,std::make_shared<cinema_edge::Mask>(graphics->device,graphics->queue));
                break;
            }
        }
#endif
    }
    return result;
}

XrResult XRAPI_CALL destroySession(XrSession session) {
    const auto instance=sessionInstance(session);
    if (!instance.destroySession) return XR_ERROR_HANDLE_INVALID;
    const auto result=instance.destroySession(session);
    if (XR_SUCCEEDED(result)) {
        std::lock_guard guard(lock);
        masks.erase(session);
        wheelMarks.erase(session);
        cinemaHistory.erase(session);
        sessions.erase(session);
    }
    return result;
}

XrResult XRAPI_CALL destroyInstance(XrInstance handle) {
    Instance instance;
    {
        std::lock_guard guard(lock);
        const auto found=instances.find(handle);
        if (found==instances.end()) return XR_ERROR_HANDLE_INVALID;
        instance=found->second;
    }
    const auto result=instance.destroy(handle);
    if (XR_SUCCEEDED(result)) {
        std::lock_guard guard(lock);
        std::erase_if(sessions,[handle](const auto& entry){
            if (entry.second!=handle) return false;
            masks.erase(entry.first);
            wheelMarks.erase(entry.first);
            cinemaHistory.erase(entry.first);
            return true;
        });
        instances.erase(handle);
    }
    return result;
}

XrResult XRAPI_CALL getProc(XrInstance handle,const char* name,PFN_xrVoidFunction* function) {
    if (!function || !name) return XR_ERROR_VALIDATION_FAILURE;
    if (std::strcmp(name,"xrGetInstanceProcAddr")==0) {
        *function=reinterpret_cast<PFN_xrVoidFunction>(getProc);
        return XR_SUCCESS;
    }
    Instance instance;
    {
        std::lock_guard guard(lock);
        const auto found=instances.find(handle);
        if (found==instances.end()) return XR_ERROR_HANDLE_INVALID;
        instance=found->second;
    }
    const auto result=instance.next(handle,name,function);
    if (XR_FAILED(result)) return result;
    if (!std::strcmp(name,"xrDestroyInstance")) *function=reinterpret_cast<PFN_xrVoidFunction>(destroyInstance);
    else if (!std::strcmp(name,"xrCreateSession")) *function=reinterpret_cast<PFN_xrVoidFunction>(createSession);
    else if (!std::strcmp(name,"xrDestroySession")) *function=reinterpret_cast<PFN_xrVoidFunction>(destroySession);
    else if (!std::strcmp(name,"xrEndFrame")) *function=reinterpret_cast<PFN_xrVoidFunction>(endFrame);
    else if (!std::strcmp(name,"xrWaitFrame")) *function=reinterpret_cast<PFN_xrVoidFunction>(waitFrame);
    else if (!std::strcmp(name,"xrDestroySwapchain")&&manual_climb_bridge::lostLegacyProcess)
        *function=reinterpret_cast<PFN_xrVoidFunction>(destroySwapchain);
    else if (!std::strcmp(name,"xrDestroySpace")&&manual_climb_bridge::lostLegacyProcess)
        *function=reinterpret_cast<PFN_xrVoidFunction>(destroySpace);
    return result;
}

XrResult XRAPI_CALL createInstance(const XrInstanceCreateInfo* info,const XrApiLayerCreateInfo* layer,XrInstance* handle) {
    auto forwarded=*layer;
    forwarded.nextInfo=layer->nextInfo->next;
    const auto result=layer->nextInfo->nextCreateApiLayerInstance(info,&forwarded,handle);
    if (XR_FAILED(result)) return result;
    Instance instance{layer->nextInfo->nextGetInstanceProcAddr};
    instance.destroy=resolve<PFN_xrDestroyInstance>(instance,*handle,"xrDestroyInstance");
    instance.createSession=resolve<PFN_xrCreateSession>(instance,*handle,"xrCreateSession");
    instance.destroySession=resolve<PFN_xrDestroySession>(instance,*handle,"xrDestroySession");
    instance.locate=resolve<PFN_xrLocateViews>(instance,*handle,"xrLocateViews");
    instance.endFrame=resolve<PFN_xrEndFrame>(instance,*handle,"xrEndFrame");
    instance.waitFrame=resolve<PFN_xrWaitFrame>(instance,*handle,"xrWaitFrame");
    instance.destroySwapchain=resolve<PFN_xrDestroySwapchain>(instance,*handle,"xrDestroySwapchain");
    instance.destroySpace=resolve<PFN_xrDestroySpace>(instance,*handle,"xrDestroySpace");
    const auto getProperties=resolve<PFN_xrGetInstanceProperties>(instance,*handle,"xrGetInstanceProperties");
    XrInstanceProperties properties{XR_TYPE_INSTANCE_PROPERTIES};
    bool deliberateJump=false;
    if (getProperties && XR_SUCCEEDED(getProperties(*handle,&properties))) {
        instance.pimax=instance.locate && std::strstr(properties.runtimeName,"Pimax");
        deliberateJump=instance.pimax||std::strstr(properties.runtimeName,"VirtualDesktop");
    }
    {
        std::lock_guard guard(lock);
        instances.emplace(*handle,instance);
    }
    manual_climb_bridge::install(trace,deliberateJump,instance.pimax,holster_bridge::install);
    if (instance.pimax) trace("Pimax cinema compatibility: OpenXR layer active.\n");
    return result;
}
}

extern "C" __declspec(dllexport) XrResult XRAPI_CALL xrNegotiateLoaderApiLayerInterface(
    const XrNegotiateLoaderInfo* loader,const char* name,XrNegotiateApiLayerRequest* request) {
    if (!loader || !request || !name || std::strcmp(name,layerName) ||
        loader->minInterfaceVersion>1 || loader->maxInterfaceVersion<1 ||
        loader->maxApiVersion<XR_MAKE_VERSION(1,0,0)) return XR_ERROR_INITIALIZATION_FAILED;
    request->layerInterfaceVersion=1;
    request->layerApiVersion=loader->maxApiVersion;
    request->getInstanceProcAddr=getProc;
    request->createApiLayerInstance=createInstance;
    return XR_SUCCESS;
}
