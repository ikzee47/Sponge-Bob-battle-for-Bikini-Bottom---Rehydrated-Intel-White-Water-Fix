#define INTEL_WATER_FIX_BUILD
#include "../include/intel_water_fix_api.h"

#include <dxgi1_6.h>
#include <wrl/client.h>

#include <atomic>
#include <new>
#include <utility>

using Microsoft::WRL::ComPtr;

namespace
{

template <typename Description>
void HideIntelVendor(Description* description) noexcept
{
    if (description && description->VendorId == 0x8086u) {
        description->VendorId = 0u;
    }
}

struct __declspec(uuid("B53292A1-3F88-4C9B-9767-FA0901495533"))
    IIntelWaterFixAdapterSource : IUnknown
{
    virtual HRESULT STDMETHODCALLTYPE GetSourceAdapter(
        IDXGIAdapter** sourceAdapter) = 0;
};

class FactoryAdapterProxy final
    : public IDXGIAdapter4,
      public IIntelWaterFixAdapterSource
{
public:
    FactoryAdapterProxy(IDXGIAdapter* source, IUnknown* parentFactory)
        : m_source(source), m_parentFactory(parentFactory)
    {
        m_source.As(&m_source1);
        m_source.As(&m_source2);
        m_source.As(&m_source3);
        m_source.As(&m_source4);
    }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** object) override
    {
        if (!object) return E_POINTER;
        *object = nullptr;
        if (iid == __uuidof(IUnknown) || iid == __uuidof(IDXGIObject) ||
            iid == __uuidof(IDXGIAdapter)) {
            *object = static_cast<IDXGIAdapter*>(this);
        }
        else if (iid == __uuidof(IDXGIAdapter1) && m_source1) {
            *object = static_cast<IDXGIAdapter1*>(this);
        }
        else if (iid == __uuidof(IDXGIAdapter2) && m_source2) {
            *object = static_cast<IDXGIAdapter2*>(this);
        }
        else if (iid == __uuidof(IDXGIAdapter3) && m_source3) {
            *object = static_cast<IDXGIAdapter3*>(this);
        }
        else if (iid == __uuidof(IDXGIAdapter4) && m_source4) {
            *object = static_cast<IDXGIAdapter4*>(this);
        }
        else if (iid == __uuidof(IIntelWaterFixAdapterSource)) {
            *object = static_cast<IIntelWaterFixAdapterSource*>(this);
        }
        else {
            return m_source->QueryInterface(iid, object);
        }
        AddRef();
        return S_OK;
    }

    ULONG STDMETHODCALLTYPE AddRef() override { return ++m_references; }
    ULONG STDMETHODCALLTYPE Release() override
    {
        const ULONG remaining = --m_references;
        if (remaining == 0u) delete this;
        return remaining;
    }

    HRESULT STDMETHODCALLTYPE GetSourceAdapter(
        IDXGIAdapter** sourceAdapter) override
    {
        if (!sourceAdapter) return E_POINTER;
        return m_source.CopyTo(sourceAdapter);
    }

    HRESULT STDMETHODCALLTYPE SetPrivateData(
        REFGUID name, UINT size, const void* data) override
    { return m_source->SetPrivateData(name, size, data); }
    HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(
        REFGUID name, const IUnknown* unknown) override
    { return m_source->SetPrivateDataInterface(name, unknown); }
    HRESULT STDMETHODCALLTYPE GetPrivateData(
        REFGUID name, UINT* size, void* data) override
    { return m_source->GetPrivateData(name, size, data); }
    HRESULT STDMETHODCALLTYPE GetParent(REFIID iid, void** parent) override
    {
        if (!parent) return E_POINTER;
        *parent = nullptr;
        return m_parentFactory
            ? m_parentFactory->QueryInterface(iid, parent)
            : E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE EnumOutputs(
        UINT index, IDXGIOutput** output) override
    { return m_source->EnumOutputs(index, output); }
    HRESULT STDMETHODCALLTYPE GetDesc(DXGI_ADAPTER_DESC* desc) override
    {
        const HRESULT result = m_source->GetDesc(desc);
        if (SUCCEEDED(result)) HideIntelVendor(desc);
        return result;
    }
    HRESULT STDMETHODCALLTYPE CheckInterfaceSupport(
        REFGUID iid, LARGE_INTEGER* version) override
    { return m_source->CheckInterfaceSupport(iid, version); }
    HRESULT STDMETHODCALLTYPE GetDesc1(DXGI_ADAPTER_DESC1* desc) override
    {
        const HRESULT result = m_source1
            ? m_source1->GetDesc1(desc)
            : E_NOINTERFACE;
        if (SUCCEEDED(result)) HideIntelVendor(desc);
        return result;
    }
    HRESULT STDMETHODCALLTYPE GetDesc2(DXGI_ADAPTER_DESC2* desc) override
    {
        const HRESULT result = m_source2
            ? m_source2->GetDesc2(desc)
            : E_NOINTERFACE;
        if (SUCCEEDED(result)) HideIntelVendor(desc);
        return result;
    }
    HRESULT STDMETHODCALLTYPE RegisterHardwareContentProtectionTeardownStatusEvent(
        HANDLE eventHandle, DWORD* cookie) override
    {
        return m_source3
            ? m_source3->RegisterHardwareContentProtectionTeardownStatusEvent(
                eventHandle, cookie)
            : E_NOINTERFACE;
    }
    void STDMETHODCALLTYPE UnregisterHardwareContentProtectionTeardownStatus(
        DWORD cookie) override
    {
        if (m_source3) {
            m_source3->UnregisterHardwareContentProtectionTeardownStatus(cookie);
        }
    }
    HRESULT STDMETHODCALLTYPE QueryVideoMemoryInfo(
        UINT node, DXGI_MEMORY_SEGMENT_GROUP group,
        DXGI_QUERY_VIDEO_MEMORY_INFO* info) override
    {
        return m_source3
            ? m_source3->QueryVideoMemoryInfo(node, group, info)
            : E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE SetVideoMemoryReservation(
        UINT node, DXGI_MEMORY_SEGMENT_GROUP group,
        UINT64 reservation) override
    {
        return m_source3
            ? m_source3->SetVideoMemoryReservation(node, group, reservation)
            : E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE RegisterVideoMemoryBudgetChangeNotificationEvent(
        HANDLE eventHandle, DWORD* cookie) override
    {
        return m_source3
            ? m_source3->RegisterVideoMemoryBudgetChangeNotificationEvent(
                eventHandle, cookie)
            : E_NOINTERFACE;
    }
    void STDMETHODCALLTYPE UnregisterVideoMemoryBudgetChangeNotification(
        DWORD cookie) override
    {
        if (m_source3) {
            m_source3->UnregisterVideoMemoryBudgetChangeNotification(cookie);
        }
    }
    HRESULT STDMETHODCALLTYPE GetDesc3(DXGI_ADAPTER_DESC3* desc) override
    {
        const HRESULT result = m_source4
            ? m_source4->GetDesc3(desc)
            : E_NOINTERFACE;
        if (SUCCEEDED(result)) HideIntelVendor(desc);
        return result;
    }

private:
    ~FactoryAdapterProxy() = default;
    std::atomic<ULONG> m_references = 1u;
    ComPtr<IDXGIAdapter> m_source;
    ComPtr<IDXGIAdapter1> m_source1;
    ComPtr<IDXGIAdapter2> m_source2;
    ComPtr<IDXGIAdapter3> m_source3;
    ComPtr<IDXGIAdapter4> m_source4;
    ComPtr<IUnknown> m_parentFactory;
};

void WrapAdapterOutput(
    IUnknown* parentFactory,
    REFIID requestedInterface,
    void** adapter) noexcept
{
    if (!parentFactory || !adapter || !*adapter) return;
    ComPtr<IUnknown> sourceUnknown;
    sourceUnknown.Attach(reinterpret_cast<IUnknown*>(*adapter));
    *adapter = nullptr;
    ComPtr<IDXGIAdapter> sourceAdapter;
    if (FAILED(sourceUnknown.As(&sourceAdapter))) {
        *adapter = sourceUnknown.Detach();
        return;
    }
    auto* proxy = new (std::nothrow) FactoryAdapterProxy(
        sourceAdapter.Get(), parentFactory);
    if (!proxy) {
        *adapter = sourceUnknown.Detach();
        return;
    }
    void* requestedProxy = nullptr;
    const HRESULT result = proxy->QueryInterface(
        requestedInterface, &requestedProxy);
    proxy->Release();
    if (FAILED(result)) {
        *adapter = sourceUnknown.Detach();
        return;
    }
    *adapter = requestedProxy;
}

class FactoryProxy final : public IDXGIFactory7, public IDXGIFactoryMedia
{
public:
    explicit FactoryProxy(IDXGIFactory* source) : m_source(source)
    {
        m_source.As(&m_source1);
        m_source.As(&m_source2);
        m_source.As(&m_source3);
        m_source.As(&m_source4);
        m_source.As(&m_source5);
        m_source.As(&m_source6);
        m_source.As(&m_source7);
        m_source.As(&m_sourceMedia);
    }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** object) override
    {
        if (!object) return E_POINTER;
        *object = nullptr;
        if (iid == __uuidof(IUnknown) || iid == __uuidof(IDXGIObject) ||
            iid == __uuidof(IDXGIFactory)) {
            *object = static_cast<IDXGIFactory*>(this);
        }
        else if (iid == __uuidof(IDXGIFactory1) && m_source1) {
            *object = static_cast<IDXGIFactory1*>(this);
        }
        else if (iid == __uuidof(IDXGIFactory2) && m_source2) {
            *object = static_cast<IDXGIFactory2*>(this);
        }
        else if (iid == __uuidof(IDXGIFactory3) && m_source3) {
            *object = static_cast<IDXGIFactory3*>(this);
        }
        else if (iid == __uuidof(IDXGIFactory4) && m_source4) {
            *object = static_cast<IDXGIFactory4*>(this);
        }
        else if (iid == __uuidof(IDXGIFactory5) && m_source5) {
            *object = static_cast<IDXGIFactory5*>(this);
        }
        else if (iid == __uuidof(IDXGIFactory6) && m_source6) {
            *object = static_cast<IDXGIFactory6*>(this);
        }
        else if (iid == __uuidof(IDXGIFactory7) && m_source7) {
            *object = static_cast<IDXGIFactory7*>(this);
        }
        else if (iid == __uuidof(IDXGIFactoryMedia) && m_sourceMedia) {
            *object = static_cast<IDXGIFactoryMedia*>(this);
        }
        else {
            return m_source->QueryInterface(iid, object);
        }
        AddRef();
        return S_OK;
    }

    ULONG STDMETHODCALLTYPE AddRef() override { return ++m_references; }
    ULONG STDMETHODCALLTYPE Release() override
    {
        const ULONG remaining = --m_references;
        if (remaining == 0u) delete this;
        return remaining;
    }

    HRESULT STDMETHODCALLTYPE SetPrivateData(
        REFGUID name, UINT size, const void* data) override
    { return m_source->SetPrivateData(name, size, data); }
    HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(
        REFGUID name, const IUnknown* unknown) override
    { return m_source->SetPrivateDataInterface(name, unknown); }
    HRESULT STDMETHODCALLTYPE GetPrivateData(
        REFGUID name, UINT* size, void* data) override
    { return m_source->GetPrivateData(name, size, data); }
    HRESULT STDMETHODCALLTYPE GetParent(REFIID iid, void** parent) override
    { return m_source->GetParent(iid, parent); }
    HRESULT STDMETHODCALLTYPE EnumAdapters(
        UINT index, IDXGIAdapter** adapter) override
    {
        const HRESULT result = m_source->EnumAdapters(index, adapter);
        if (SUCCEEDED(result)) {
            WrapAdapterOutput(
                static_cast<IDXGIFactory*>(this), __uuidof(IDXGIAdapter),
                reinterpret_cast<void**>(adapter));
        }
        return result;
    }
    HRESULT STDMETHODCALLTYPE MakeWindowAssociation(
        HWND window, UINT flags) override
    { return m_source->MakeWindowAssociation(window, flags); }
    HRESULT STDMETHODCALLTYPE GetWindowAssociation(HWND* window) override
    { return m_source->GetWindowAssociation(window); }
    HRESULT STDMETHODCALLTYPE CreateSwapChain(
        IUnknown* device, DXGI_SWAP_CHAIN_DESC* description,
        IDXGISwapChain** swapChain) override
    { return m_source->CreateSwapChain(device, description, swapChain); }
    HRESULT STDMETHODCALLTYPE CreateSoftwareAdapter(
        HMODULE module, IDXGIAdapter** adapter) override
    {
        const HRESULT result = m_source->CreateSoftwareAdapter(module, adapter);
        if (SUCCEEDED(result)) {
            WrapAdapterOutput(
                static_cast<IDXGIFactory*>(this), __uuidof(IDXGIAdapter),
                reinterpret_cast<void**>(adapter));
        }
        return result;
    }
    HRESULT STDMETHODCALLTYPE EnumAdapters1(
        UINT index, IDXGIAdapter1** adapter) override
    {
        if (!m_source1) return E_NOINTERFACE;
        const HRESULT result = m_source1->EnumAdapters1(index, adapter);
        if (SUCCEEDED(result)) {
            WrapAdapterOutput(
                static_cast<IDXGIFactory*>(this), __uuidof(IDXGIAdapter1),
                reinterpret_cast<void**>(adapter));
        }
        return result;
    }
    BOOL STDMETHODCALLTYPE IsCurrent() override
    { return m_source1 ? m_source1->IsCurrent() : FALSE; }
    BOOL STDMETHODCALLTYPE IsWindowedStereoEnabled() override
    { return m_source2 ? m_source2->IsWindowedStereoEnabled() : FALSE; }
    HRESULT STDMETHODCALLTYPE CreateSwapChainForHwnd(
        IUnknown* device, HWND window,
        const DXGI_SWAP_CHAIN_DESC1* description,
        const DXGI_SWAP_CHAIN_FULLSCREEN_DESC* fullscreenDescription,
        IDXGIOutput* restrictToOutput,
        IDXGISwapChain1** swapChain) override
    {
        return m_source2
            ? m_source2->CreateSwapChainForHwnd(
                device, window, description, fullscreenDescription,
                restrictToOutput, swapChain)
            : E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE CreateSwapChainForCoreWindow(
        IUnknown* device, IUnknown* window,
        const DXGI_SWAP_CHAIN_DESC1* description,
        IDXGIOutput* restrictToOutput,
        IDXGISwapChain1** swapChain) override
    {
        return m_source2
            ? m_source2->CreateSwapChainForCoreWindow(
                device, window, description, restrictToOutput, swapChain)
            : E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE GetSharedResourceAdapterLuid(
        HANDLE resource, LUID* luid) override
    {
        return m_source2
            ? m_source2->GetSharedResourceAdapterLuid(resource, luid)
            : E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE RegisterStereoStatusWindow(
        HWND window, UINT message, DWORD* cookie) override
    {
        return m_source2
            ? m_source2->RegisterStereoStatusWindow(window, message, cookie)
            : E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE RegisterStereoStatusEvent(
        HANDLE eventHandle, DWORD* cookie) override
    {
        return m_source2
            ? m_source2->RegisterStereoStatusEvent(eventHandle, cookie)
            : E_NOINTERFACE;
    }
    void STDMETHODCALLTYPE UnregisterStereoStatus(DWORD cookie) override
    { if (m_source2) m_source2->UnregisterStereoStatus(cookie); }
    HRESULT STDMETHODCALLTYPE RegisterOcclusionStatusWindow(
        HWND window, UINT message, DWORD* cookie) override
    {
        return m_source2
            ? m_source2->RegisterOcclusionStatusWindow(window, message, cookie)
            : E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE RegisterOcclusionStatusEvent(
        HANDLE eventHandle, DWORD* cookie) override
    {
        return m_source2
            ? m_source2->RegisterOcclusionStatusEvent(eventHandle, cookie)
            : E_NOINTERFACE;
    }
    void STDMETHODCALLTYPE UnregisterOcclusionStatus(DWORD cookie) override
    { if (m_source2) m_source2->UnregisterOcclusionStatus(cookie); }
    HRESULT STDMETHODCALLTYPE CreateSwapChainForComposition(
        IUnknown* device, const DXGI_SWAP_CHAIN_DESC1* description,
        IDXGIOutput* restrictToOutput,
        IDXGISwapChain1** swapChain) override
    {
        return m_source2
            ? m_source2->CreateSwapChainForComposition(
                device, description, restrictToOutput, swapChain)
            : E_NOINTERFACE;
    }
    UINT STDMETHODCALLTYPE GetCreationFlags() override
    { return m_source3 ? m_source3->GetCreationFlags() : 0u; }
    HRESULT STDMETHODCALLTYPE EnumAdapterByLuid(
        LUID luid, REFIID iid, void** adapter) override
    {
        if (!m_source4) return E_NOINTERFACE;
        const HRESULT result = m_source4->EnumAdapterByLuid(luid, iid, adapter);
        if (SUCCEEDED(result)) {
            WrapAdapterOutput(static_cast<IDXGIFactory*>(this), iid, adapter);
        }
        return result;
    }
    HRESULT STDMETHODCALLTYPE EnumWarpAdapter(
        REFIID iid, void** adapter) override
    {
        if (!m_source4) return E_NOINTERFACE;
        const HRESULT result = m_source4->EnumWarpAdapter(iid, adapter);
        if (SUCCEEDED(result)) {
            WrapAdapterOutput(static_cast<IDXGIFactory*>(this), iid, adapter);
        }
        return result;
    }
    HRESULT STDMETHODCALLTYPE CheckFeatureSupport(
        DXGI_FEATURE feature, void* data, UINT size) override
    {
        return m_source5
            ? m_source5->CheckFeatureSupport(feature, data, size)
            : E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE EnumAdapterByGpuPreference(
        UINT index, DXGI_GPU_PREFERENCE preference,
        REFIID iid, void** adapter) override
    {
        if (!m_source6) return E_NOINTERFACE;
        const HRESULT result = m_source6->EnumAdapterByGpuPreference(
            index, preference, iid, adapter);
        if (SUCCEEDED(result)) {
            WrapAdapterOutput(static_cast<IDXGIFactory*>(this), iid, adapter);
        }
        return result;
    }
    HRESULT STDMETHODCALLTYPE RegisterAdaptersChangedEvent(
        HANDLE eventHandle, DWORD* cookie) override
    {
        return m_source7
            ? m_source7->RegisterAdaptersChangedEvent(eventHandle, cookie)
            : E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE UnregisterAdaptersChangedEvent(
        DWORD cookie) override
    {
        return m_source7
            ? m_source7->UnregisterAdaptersChangedEvent(cookie)
            : E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE CreateSwapChainForCompositionSurfaceHandle(
        IUnknown* device, HANDLE surface,
        const DXGI_SWAP_CHAIN_DESC1* description,
        IDXGIOutput* restrictToOutput,
        IDXGISwapChain1** swapChain) override
    {
        return m_sourceMedia
            ? m_sourceMedia->CreateSwapChainForCompositionSurfaceHandle(
                device, surface, description, restrictToOutput, swapChain)
            : E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE CreateDecodeSwapChainForCompositionSurfaceHandle(
        IUnknown* device, HANDLE surface,
        DXGI_DECODE_SWAP_CHAIN_DESC* description,
        IDXGIResource* decodeBuffers,
        IDXGIOutput* restrictToOutput,
        IDXGIDecodeSwapChain** swapChain) override
    {
        return m_sourceMedia
            ? m_sourceMedia->CreateDecodeSwapChainForCompositionSurfaceHandle(
                device, surface, description, decodeBuffers,
                restrictToOutput, swapChain)
            : E_NOINTERFACE;
    }

private:
    ~FactoryProxy() = default;
    std::atomic<ULONG> m_references = 1u;
    ComPtr<IDXGIFactory> m_source;
    ComPtr<IDXGIFactory1> m_source1;
    ComPtr<IDXGIFactory2> m_source2;
    ComPtr<IDXGIFactory3> m_source3;
    ComPtr<IDXGIFactory4> m_source4;
    ComPtr<IDXGIFactory5> m_source5;
    ComPtr<IDXGIFactory6> m_source6;
    ComPtr<IDXGIFactory7> m_source7;
    ComPtr<IDXGIFactoryMedia> m_sourceMedia;
};

} // namespace

extern "C" int RasterGameProxyIsEnabled(void)
{
    return 1;
}

extern "C" HRESULT RasterGameProxyProcessDeviceCreation(
    ID3D11Device**, ID3D11DeviceContext**, IDXGISwapChain**)
{
    return S_FALSE;
}

extern "C" HRESULT RasterGameProxyUnwrapAdapter(
    IDXGIAdapter* requestedAdapter,
    IDXGIAdapter** outSourceAdapter)
{
    if (!outSourceAdapter) return E_POINTER;
    *outSourceAdapter = nullptr;
    if (!requestedAdapter) return E_INVALIDARG;
    ComPtr<IIntelWaterFixAdapterSource> source;
    const HRESULT result = requestedAdapter->QueryInterface(
        __uuidof(IIntelWaterFixAdapterSource),
        reinterpret_cast<void**>(source.GetAddressOf()));
    if (FAILED(result)) return S_FALSE;
    return source->GetSourceAdapter(outSourceAdapter);
}

extern "C" HRESULT RasterGameProxyWrapFactory(
    REFIID requestedInterface,
    void** inOutFactory)
{
    if (!inOutFactory || !*inOutFactory) return E_INVALIDARG;
    IUnknown* original = reinterpret_cast<IUnknown*>(*inOutFactory);
    ComPtr<IDXGIFactory> sourceFactory;
    const HRESULT factoryResult = original->QueryInterface(
        IID_PPV_ARGS(&sourceFactory));
    if (FAILED(factoryResult)) return factoryResult;
    auto* proxy = new (std::nothrow) FactoryProxy(sourceFactory.Get());
    if (!proxy) return E_OUTOFMEMORY;
    void* requestedProxy = nullptr;
    const HRESULT queryResult = proxy->QueryInterface(
        requestedInterface, &requestedProxy);
    proxy->Release();
    if (FAILED(queryResult)) return queryResult;
    original->Release();
    *inOutFactory = requestedProxy;
    return S_OK;
}

extern "C" const wchar_t* RasterGameProxyGetLastError(void)
{
    return L"";
}
