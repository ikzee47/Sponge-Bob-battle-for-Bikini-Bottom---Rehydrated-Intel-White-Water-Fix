#include <Windows.h>

#include <d3d11.h>
#include <dxgi1_6.h>
#include <wrl/client.h>

#include <iomanip>
#include <iostream>
#include <stdexcept>

using Microsoft::WRL::ComPtr;

namespace
{

void Check(HRESULT result, const char* operation)
{
    if (FAILED(result)) {
        throw std::runtime_error(operation);
    }
}

} // namespace

int wmain()
{
    try {
        ComPtr<IDXGIFactory1> factory;
        Check(
            CreateDXGIFactory1(IID_PPV_ARGS(&factory)),
            "CreateDXGIFactory1 failed");

        ComPtr<IDXGIAdapter1> reportedAdapter;
        Check(
            factory->EnumAdapters1(0u, &reportedAdapter),
            "EnumAdapters1 failed");
        DXGI_ADAPTER_DESC1 reported = {};
        Check(reportedAdapter->GetDesc1(&reported), "Reported GetDesc1 failed");

        HMODULE helper = GetModuleHandleW(L"intel_water_fix.dll");
        if (!helper) throw std::runtime_error("intel_water_fix.dll was not loaded");
        using UnwrapAdapter = HRESULT (*)(IDXGIAdapter*, IDXGIAdapter**);
        const auto unwrap = reinterpret_cast<UnwrapAdapter>(
            GetProcAddress(helper, "RasterGameProxyUnwrapAdapter"));
        if (!unwrap) throw std::runtime_error("Unwrap export was not found");

        ComPtr<IDXGIAdapter> sourceAdapter;
        Check(
            unwrap(reportedAdapter.Get(), &sourceAdapter),
            "Adapter unwrap failed");
        ComPtr<IDXGIAdapter1> sourceAdapter1;
        Check(sourceAdapter.As(&sourceAdapter1), "Source adapter1 query failed");
        DXGI_ADAPTER_DESC1 source = {};
        Check(sourceAdapter1->GetDesc1(&source), "Source GetDesc1 failed");

        const UINT expectedVendor = source.VendorId == 0x8086u
            ? 0u
            : source.VendorId;
        if (reported.VendorId != expectedVendor ||
            reported.DeviceId != source.DeviceId ||
            reported.AdapterLuid.HighPart != source.AdapterLuid.HighPart ||
            reported.AdapterLuid.LowPart != source.AdapterLuid.LowPart) {
            throw std::runtime_error(
                "The game-facing adapter description changed unexpected fields");
        }

        const D3D_FEATURE_LEVEL requested = D3D_FEATURE_LEVEL_11_0;
        D3D_FEATURE_LEVEL created = D3D_FEATURE_LEVEL_9_1;
        ComPtr<ID3D11Device> device;
        ComPtr<ID3D11DeviceContext> context;
        Check(
            D3D11CreateDevice(
                reportedAdapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr, 0u,
                &requested, 1u, D3D11_SDK_VERSION,
                &device, &created, &context),
            "D3D11CreateDevice failed through the compatibility adapter");
        if (created != D3D_FEATURE_LEVEL_11_0) {
            throw std::runtime_error("Unexpected D3D feature level");
        }

        ComPtr<IDXGIDevice> dxgiDevice;
        Check(device.As(&dxgiDevice), "Device DXGI query failed");
        ComPtr<IDXGIAdapter> deviceAdapter;
        Check(dxgiDevice->GetAdapter(&deviceAdapter), "Device GetAdapter failed");
        DXGI_ADAPTER_DESC deviceDescription = {};
        Check(
            deviceAdapter->GetDesc(&deviceDescription),
            "Device adapter GetDesc failed");

        std::wcout
            << L"Intel water fix smoke PASS: source vendor 0x"
            << std::hex << std::setw(4) << std::setfill(L'0')
            << source.VendorId
            << L", game-facing vendor 0x" << std::setw(4)
            << reported.VendorId
            << L", real D3D11 device vendor 0x" << std::setw(4)
            << deviceDescription.VendorId << L".\n";
        return 0;
    }
    catch (const std::exception& error) {
        std::cerr << "Intel water fix smoke FAILED: " << error.what() << '\n';
        return 1;
    }
}
