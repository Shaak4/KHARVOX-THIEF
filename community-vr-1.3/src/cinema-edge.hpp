#pragma once

#include <d3d12.h>
#include <openxr/openxr_platform.h>
#include <wrl/client.h>
#include <algorithm>

namespace cinema_edge {
using Microsoft::WRL::ComPtr;
constexpr UINT width = 256, height = 144;
constexpr float overscan = 1.08f;

inline unsigned char opacity(float x, float y) {
    constexpr float aspect = float(width) / height;
    constexpr float radius = .11f, feather = .05f;
    // Measure against the cinema image, which sits inside the larger mask.
    // Finish the fade slightly before the image boundary so edge sampling
    // cannot leave a coloured texel between the film and the black surround.
    constexpr float inset = .012f;
    const float dx = std::abs(x-.5f)*aspect*overscan - (aspect*.5f-radius-inset);
    const float dy = std::abs(y-.5f)*overscan - (.5f-radius-inset);
    const float distance = std::hypot(std::max(dx,0.f), std::max(dy,0.f)) +
        std::min(std::max(dx,dy),0.f) - radius;
    const float t = std::clamp(1.f+distance/feather,0.f,1.f);
    return static_cast<unsigned char>(std::lround(255.f*t*t*(3.f-2.f*t)));
}

class Mask {
    enum class State { New, Waiting, Uploading, Ready, Unavailable };
    State state = State::New;
    XrSwapchain swap{};
    PFN_xrWaitSwapchainImage wait{};
    PFN_xrReleaseSwapchainImage release{};
    ComPtr<ID3D12Device> device;
    ComPtr<ID3D12CommandQueue> queue;
    ComPtr<ID3D12Resource> upload;
    ComPtr<ID3D12GraphicsCommandList> list;
    ComPtr<ID3D12CommandAllocator> allocator;
    ComPtr<ID3D12Fence> fence;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{};
    std::vector<XrSwapchainImageD3D12KHR> images;
    uint32_t index{};
    bool steeringMark{};

    template<class T> static T proc(PFN_xrGetInstanceProcAddr next, XrInstance instance, const char* name) {
        PFN_xrVoidFunction function{};
        next(instance,name,&function);
        return reinterpret_cast<T>(function);
    }

    bool initialize(PFN_xrGetInstanceProcAddr next, XrInstance instance, XrSession session) {
        const auto formats = proc<PFN_xrEnumerateSwapchainFormats>(next,instance,"xrEnumerateSwapchainFormats");
        const auto create = proc<PFN_xrCreateSwapchain>(next,instance,"xrCreateSwapchain");
        const auto enumerate = proc<PFN_xrEnumerateSwapchainImages>(next,instance,"xrEnumerateSwapchainImages");
        const auto acquire = proc<PFN_xrAcquireSwapchainImage>(next,instance,"xrAcquireSwapchainImage");
        wait = proc<PFN_xrWaitSwapchainImage>(next,instance,"xrWaitSwapchainImage");
        release = proc<PFN_xrReleaseSwapchainImage>(next,instance,"xrReleaseSwapchainImage");
        uint32_t count{};
        if (!formats || !create || !enumerate || !acquire || !wait || !release ||
            XR_FAILED(formats(session,0,&count,nullptr)) || !count) return false;
        std::vector<int64_t> supported(count);
        if (XR_FAILED(formats(session,count,&count,supported.data()))) return false;
        int64_t format{};
        for (auto candidate : {DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, DXGI_FORMAT_B8G8R8A8_UNORM_SRGB,
                              DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT_B8G8R8A8_UNORM})
            if (std::find(supported.begin(),supported.end(),candidate)!=supported.end()) { format=candidate; break; }
        if (!format) return false;
        XrSwapchainCreateInfo info{XR_TYPE_SWAPCHAIN_CREATE_INFO};
        info.createFlags=XR_SWAPCHAIN_CREATE_STATIC_IMAGE_BIT;
        info.usageFlags=XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT|XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT;
        info.format=format;
        info.sampleCount=info.faceCount=info.arraySize=info.mipCount=1;
        info.width=width;
        info.height=height;
        if (XR_FAILED(create(session,&info,&swap)) || XR_FAILED(enumerate(swap,0,&count,nullptr)) || !count) return false;
        images.assign(count,{XR_TYPE_SWAPCHAIN_IMAGE_D3D12_KHR});
        if (XR_FAILED(enumerate(swap,count,&count,reinterpret_cast<XrSwapchainImageBaseHeader*>(images.data()))) ||
            !images[0].texture) return false;
        const auto texture=images[0].texture->GetDesc();
        UINT64 bytes{};
        device->GetCopyableFootprints(&texture,0,1,0,&footprint,nullptr,nullptr,&bytes);
        D3D12_HEAP_PROPERTIES heap{};
        heap.Type=D3D12_HEAP_TYPE_UPLOAD;
        D3D12_RESOURCE_DESC buffer{};
        buffer.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;
        buffer.Width=bytes;
        buffer.Height=buffer.DepthOrArraySize=buffer.MipLevels=buffer.SampleDesc.Count=1;
        buffer.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        if (FAILED(device->CreateCommittedResource(&heap,D3D12_HEAP_FLAG_NONE,&buffer,
                  D3D12_RESOURCE_STATE_GENERIC_READ,nullptr,IID_PPV_ARGS(&upload))) ||
            FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,IID_PPV_ARGS(&allocator))) ||
            FAILED(device->CreateCommandList(0,D3D12_COMMAND_LIST_TYPE_DIRECT,allocator.Get(),nullptr,IID_PPV_ARGS(&list))) ||
            FAILED(device->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&fence)))) return false;
        unsigned char* pixels{};
        const D3D12_RANGE noRead{};
        if (FAILED(upload->Map(0,&noRead,reinterpret_cast<void**>(&pixels)))) return false;
        std::memset(pixels,0,static_cast<size_t>(bytes));
        if(steeringMark){
            for(UINT y=0;y<height;++y)for(UINT x=0;x<width;++x){
                const float dx=float(x)-(width-1)*.5f,dy=float(y)-(height-1)*.5f;
                const float radius=std::hypot(dx,dy);
                const float ring=std::abs(radius-43.f);
                const float horizontal=std::hypot(std::max(std::abs(dx)-41.f,0.f),dy);
                const float lower=std::hypot(dx,dy-std::clamp(dy,0.f,41.f));
                const float edge=std::min({ring-3.5f,horizontal-2.5f,lower-2.5f,radius-8.f});
                auto* p=pixels+footprint.Offset+y*footprint.Footprint.RowPitch+4*x;
                p[0]=p[1]=p[2]=223;
                p[3]=static_cast<unsigned char>(std::lround(240.f*std::clamp(.5f-edge,0.f,1.f)));
            }
        }else for(UINT y=0;y<height;++y)for(UINT x=0;x<width;++x)
            pixels[footprint.Offset+y*footprint.Footprint.RowPitch+4*x+3]=opacity((x+.5f)/width,(y+.5f)/height);
        upload->Unmap(0,nullptr);
        XrSwapchainImageAcquireInfo acquisition{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
        if (XR_FAILED(acquire(swap,&acquisition,&index)) || index>=images.size()) return false;
        state=State::Waiting;
        return true;
    }

    bool submitUpload() {
        auto* texture=images[index].texture;
        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition={texture,D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
                            D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_COPY_DEST};
        list->ResourceBarrier(1,&barrier);
        D3D12_TEXTURE_COPY_LOCATION dst{texture,D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX};
        D3D12_TEXTURE_COPY_LOCATION src{upload.Get(),D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT};
        src.PlacedFootprint=footprint;
        list->CopyTextureRegion(&dst,0,0,0,&src,nullptr);
        std::swap(barrier.Transition.StateBefore,barrier.Transition.StateAfter);
        list->ResourceBarrier(1,&barrier);
        if (FAILED(list->Close())) return false;
        ID3D12CommandList* commands[]{list.Get()};
        queue->ExecuteCommandLists(1,commands);
        return SUCCEEDED(queue->Signal(fence.Get(),1));
    }

public:
    Mask(ID3D12Device* d, ID3D12CommandQueue* q,bool needle=false) : device(d), queue(q),steeringMark(needle) {}

    XrSwapchain image(PFN_xrGetInstanceProcAddr next, XrInstance instance, XrSession session) {
        if (state==State::New && !initialize(next,instance,session)) state=State::Unavailable;
        if (state==State::Waiting) {
            XrSwapchainImageWaitInfo info{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
            const auto result=wait(swap,&info);
            if (result==XR_TIMEOUT_EXPIRED) return {};
            state=result==XR_SUCCESS && submitUpload() ? State::Uploading : State::Unavailable;
        }
        if (state==State::Uploading) {
            const auto completed=fence->GetCompletedValue();
            if (!completed) return {};
            XrSwapchainImageReleaseInfo info{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
            state=completed==1 && XR_SUCCEEDED(release(swap,&info)) ? State::Ready : State::Unavailable;
            upload.Reset(); list.Reset(); allocator.Reset(); fence.Reset();
        }
        return state==State::Ready ? swap : XR_NULL_HANDLE;
    }

};
}
