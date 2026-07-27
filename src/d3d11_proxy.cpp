#include "../include/intel_water_fix_api.h"

#include <Windows.h>
#include <d3d11.h>

#include <array>
#include <atomic>
#include <filesystem>
#include <mutex>

namespace
{

constexpr std::array<const char*, 51> kExportNames = {
    "CreateDirect3D11DeviceFromDXGIDevice",
    "CreateDirect3D11SurfaceFromDXGISurface",
    "D3D11CoreCreateDevice",
    "D3D11CoreCreateLayeredDevice",
    "D3D11CoreGetLayeredDeviceSize",
    "D3D11CoreRegisterLayers",
    "D3D11CreateDevice",
    "D3D11CreateDeviceAndSwapChain",
    "D3D11CreateDeviceForD3D12",
    "D3D11On12CreateDevice",
    "D3DKMTCloseAdapter",
    "D3DKMTCreateAllocation",
    "D3DKMTCreateContext",
    "D3DKMTCreateDevice",
    "D3DKMTCreateSynchronizationObject",
    "D3DKMTDestroyAllocation",
    "D3DKMTDestroyContext",
    "D3DKMTDestroyDevice",
    "D3DKMTDestroySynchronizationObject",
    "D3DKMTEscape",
    "D3DKMTGetContextSchedulingPriority",
    "D3DKMTGetDeviceState",
    "D3DKMTGetDisplayModeList",
    "D3DKMTGetMultisampleMethodList",
    "D3DKMTGetRuntimeData",
    "D3DKMTGetSharedPrimaryHandle",
    "D3DKMTLock",
    "D3DKMTOpenAdapterFromHdc",
    "D3DKMTOpenResource",
    "D3DKMTPresent",
    "D3DKMTQueryAdapterInfo",
    "D3DKMTQueryAllocationResidency",
    "D3DKMTQueryResourceInfo",
    "D3DKMTRender",
    "D3DKMTSetAllocationPriority",
    "D3DKMTSetContextSchedulingPriority",
    "D3DKMTSetDisplayMode",
    "D3DKMTSetDisplayPrivateDriverFormat",
    "D3DKMTSetGammaRamp",
    "D3DKMTSetVidPnSourceOwner",
    "D3DKMTSignalSynchronizationObject",
    "D3DKMTUnlock",
    "D3DKMTWaitForSynchronizationObject",
    "D3DKMTWaitForVerticalBlankEvent",
    "D3DPerformance_BeginEvent",
    "D3DPerformance_EndEvent",
    "D3DPerformance_GetStatus",
    "D3DPerformance_SetMarker",
    "EnableFeatureLevelUpgrade",
    "OpenAdapter10",
    "OpenAdapter10_2",
};

HMODULE g_realD3D11 = nullptr;
HMODULE g_preloadedSystemDxgi = nullptr;
std::once_flag g_realD3D11Once;
std::array<std::atomic<void*>, kExportNames.size()> g_exports = {};

void LoadRealD3D11()
{
    std::array<wchar_t, MAX_PATH> systemDirectory = {};
    const UINT length = GetSystemDirectoryW(
        systemDirectory.data(), static_cast<UINT>(systemDirectory.size()));
    if (length == 0u || length >= systemDirectory.size()) return;
    std::filesystem::path path(systemDirectory.data());
    const std::filesystem::path dxgiPath = path / L"dxgi.dll";

    // If an application imports its app-local dxgi proxy before d3d11, the
    // system D3D11 runtime may call DXGI compatibility ordinals while it is
    // itself being loaded. Load the real DXGI image before entering that
    // loader-locked dependency path so the proxy can forward those calls to
    // a fully mapped module.
    g_preloadedSystemDxgi = LoadLibraryExW(
        dxgiPath.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);

    path /= L"d3d11.dll";
    g_realD3D11 = LoadLibraryExW(
        path.c_str(), nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
}

[[noreturn]] void MissingRealExport()
{
    RaiseFailFastException(nullptr, nullptr, 0u);
    TerminateProcess(GetCurrentProcess(), ERROR_PROC_NOT_FOUND);
    __assume(0);
}

} // namespace

extern "C" FARPROC WINAPI RasterD3D11ResolveExport(UINT index)
{
    if (index >= kExportNames.size()) MissingRealExport();
    void* cached = g_exports[index].load(std::memory_order_acquire);
    if (cached) return reinterpret_cast<FARPROC>(cached);
    std::call_once(g_realD3D11Once, &LoadRealD3D11);
    if (!g_realD3D11) MissingRealExport();
    FARPROC resolved = GetProcAddress(g_realD3D11, kExportNames[index]);
    if (!resolved) MissingRealExport();
    g_exports[index].store(
        reinterpret_cast<void*>(resolved), std::memory_order_release);
    return resolved;
}

extern "C" HRESULT WINAPI D3D11CreateDevice(
    IDXGIAdapter* adapter,
    D3D_DRIVER_TYPE driverType,
    HMODULE software,
    UINT flags,
    const D3D_FEATURE_LEVEL* featureLevels,
    UINT featureLevelCount,
    UINT sdkVersion,
    ID3D11Device** device,
    D3D_FEATURE_LEVEL* createdFeatureLevel,
    ID3D11DeviceContext** immediateContext)
{
    using Function = decltype(&D3D11CreateDevice);
    const auto real = reinterpret_cast<Function>(
        RasterD3D11ResolveExport(6u));
    IDXGIAdapter* sourceAdapter = nullptr;
    if (adapter) {
        RasterGameProxyUnwrapAdapter(adapter, &sourceAdapter);
    }
    const HRESULT result = real(
        sourceAdapter ? sourceAdapter : adapter,
        driverType, software, flags, featureLevels,
        featureLevelCount, sdkVersion, device, createdFeatureLevel,
        immediateContext);
    if (sourceAdapter) sourceAdapter->Release();
    if (SUCCEEDED(result)) {
        RasterGameProxyProcessDeviceCreation(
            device, immediateContext, nullptr);
    }
    return result;
}

extern "C" HRESULT WINAPI D3D11CreateDeviceAndSwapChain(
    IDXGIAdapter* adapter,
    D3D_DRIVER_TYPE driverType,
    HMODULE software,
    UINT flags,
    const D3D_FEATURE_LEVEL* featureLevels,
    UINT featureLevelCount,
    UINT sdkVersion,
    const DXGI_SWAP_CHAIN_DESC* swapChainDescription,
    IDXGISwapChain** swapChain,
    ID3D11Device** device,
    D3D_FEATURE_LEVEL* createdFeatureLevel,
    ID3D11DeviceContext** immediateContext)
{
    using Function = decltype(&D3D11CreateDeviceAndSwapChain);
    const auto real = reinterpret_cast<Function>(
        RasterD3D11ResolveExport(7u));
    IDXGIAdapter* sourceAdapter = nullptr;
    if (adapter) {
        RasterGameProxyUnwrapAdapter(adapter, &sourceAdapter);
    }
    const HRESULT result = real(
        sourceAdapter ? sourceAdapter : adapter,
        driverType, software, flags, featureLevels,
        featureLevelCount, sdkVersion, swapChainDescription, swapChain,
        device, createdFeatureLevel, immediateContext);
    if (sourceAdapter) sourceAdapter->Release();
    if (SUCCEEDED(result)) {
        RasterGameProxyProcessDeviceCreation(
            device, immediateContext, swapChain);
    }
    return result;
}

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(module);
    return TRUE;
}
