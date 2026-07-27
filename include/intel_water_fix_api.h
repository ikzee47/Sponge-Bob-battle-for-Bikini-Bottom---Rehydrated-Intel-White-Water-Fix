#pragma once

#include <Windows.h>
#include <d3d11.h>
#include <dxgi.h>

#if defined(INTEL_WATER_FIX_BUILD)
#define INTEL_WATER_FIX_API __declspec(dllexport)
#else
#define INTEL_WATER_FIX_API __declspec(dllimport)
#endif

extern "C" {

INTEL_WATER_FIX_API int RasterGameProxyIsEnabled(void);

INTEL_WATER_FIX_API HRESULT RasterGameProxyProcessDeviceCreation(
    ID3D11Device** inOutDevice,
    ID3D11DeviceContext** inOutImmediateContext,
    IDXGISwapChain** inOutSwapChain);

INTEL_WATER_FIX_API HRESULT RasterGameProxyUnwrapAdapter(
    IDXGIAdapter* requestedAdapter,
    IDXGIAdapter** outSourceAdapter);

INTEL_WATER_FIX_API HRESULT RasterGameProxyWrapFactory(
    REFIID requestedInterface,
    void** inOutFactory);

INTEL_WATER_FIX_API const wchar_t* RasterGameProxyGetLastError(void);

}
