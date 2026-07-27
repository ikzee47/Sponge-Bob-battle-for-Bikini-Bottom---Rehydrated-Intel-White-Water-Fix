#include "../include/intel_water_fix_api.h"

#include <Windows.h>
#include <dxgi1_3.h>

#include <array>
#include <atomic>
#include <filesystem>
#include <mutex>
#include <string>

namespace
{

constexpr std::array<const char*, 20> kExportNames = {
    "ApplyCompatResolutionQuirking",
    "CompatString",
    "CompatValue",
    "CreateDXGIFactory",
    "CreateDXGIFactory1",
    "CreateDXGIFactory2",
    "DXGID3D10CreateDevice",
    "DXGID3D10CreateLayeredDevice",
    "DXGID3D10GetLayeredDeviceSize",
    "DXGID3D10RegisterLayers",
    "DXGIDeclareAdapterRemovalSupport",
    "DXGIDisableVBlankVirtualization",
    "DXGIDumpJournal",
    "DXGIGetDebugInterface1",
    "DXGIReportAdapterConfiguration",
    "PIXBeginCapture",
    "PIXEndCapture",
    "PIXGetCaptureState",
    "SetAppCompatStringPointer",
    "UpdateHMDEmulationStatus",
};

// Native DXGI ordinals are not alphabetical. Older games and the system
// D3D11 runtime import several compatibility exports by ordinal, and some
// Windows builds do not expose those private entries to GetProcAddress by
// name even though the PE export table carries a label.
constexpr std::array<WORD, 20> kExportOrdinals = {
    1u, 2u, 3u, 10u, 11u, 12u, 13u, 14u, 15u, 16u,
    17u, 18u, 4u, 19u, 20u, 5u, 6u, 7u, 8u, 9u,
};

HMODULE g_realDxgi = nullptr;
HMODULE g_proxyDxgi = nullptr;
DWORD g_realDxgiLoadError = ERROR_SUCCESS;
std::wstring g_realDxgiPath;
std::atomic<void*> g_pendingAppCompatFirst = nullptr;
std::atomic<void*> g_pendingAppCompatSecond = nullptr;
std::atomic<bool> g_pendingAppCompatCall = false;
std::once_flag g_realDxgiOnce;
std::array<std::atomic<void*>, kExportNames.size()> g_exports = {};

void ForwardPendingAppCompatString() noexcept
{
    if (!g_realDxgi ||
        !g_pendingAppCompatCall.exchange(false, std::memory_order_acq_rel)) {
        return;
    }
    using Function = void (WINAPI*)(void*, void*);
    const auto real = reinterpret_cast<Function>(GetProcAddress(
        g_realDxgi, MAKEINTRESOURCEA(kExportOrdinals[18u])));
    if (!real) {
        g_pendingAppCompatCall.store(true, std::memory_order_release);
        return;
    }
    real(
        g_pendingAppCompatFirst.load(std::memory_order_acquire),
        g_pendingAppCompatSecond.load(std::memory_order_acquire));
}

void AppendLoaderDiagnostic(UINT index) noexcept
{
    try {
        std::array<wchar_t, 32768> modulePath = {};
        const DWORD moduleLength = GetModuleFileNameW(
            g_proxyDxgi, modulePath.data(),
            static_cast<DWORD>(modulePath.size()));
        if (moduleLength == 0u || moduleLength >= modulePath.size()) return;
        const std::filesystem::path logPath =
            std::filesystem::path(
                std::wstring(modulePath.data(), moduleLength)).parent_path() /
            L"raster_dxgi_loader.log";

        std::wstring exportName = L"out-of-range";
        if (index < kExportNames.size()) {
            const char* source = kExportNames[index];
            const int count = MultiByteToWideChar(
                CP_UTF8, 0u, source, -1, nullptr, 0);
            if (count > 1) {
                exportName.resize(static_cast<size_t>(count));
                MultiByteToWideChar(
                    CP_UTF8, 0u, source, -1,
                    exportName.data(), count);
                exportName.resize(static_cast<size_t>(count - 1));
            }
        }

        std::wstring message =
            L"DXGI forwarder failure: index=" + std::to_wstring(index) +
            L", ordinal=" +
            (index < kExportOrdinals.size()
                ? std::to_wstring(kExportOrdinals[index])
                : L"out-of-range") +
            L", export=" + exportName +
            L", load_error=" + std::to_wstring(g_realDxgiLoadError) +
            L", real_path=" +
            (g_realDxgiPath.empty() ? L"<none>" : g_realDxgiPath) + L"\r\n";
        OutputDebugStringW(message.c_str());

        const int utf8Size = WideCharToMultiByte(
            CP_UTF8, 0u, message.data(), static_cast<int>(message.size()),
            nullptr, 0, nullptr, nullptr);
        if (utf8Size <= 0) return;
        std::string utf8(static_cast<size_t>(utf8Size), '\0');
        WideCharToMultiByte(
            CP_UTF8, 0u, message.data(), static_cast<int>(message.size()),
            utf8.data(), utf8Size, nullptr, nullptr);
        const HANDLE file = CreateFileW(
            logPath.c_str(), FILE_APPEND_DATA,
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
            FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) return;
        DWORD written = 0u;
        WriteFile(
            file, utf8.data(), static_cast<DWORD>(utf8.size()),
            &written, nullptr);
        CloseHandle(file);
    }
    catch (...) {
    }
}

void LoadRealDxgi()
{
    std::array<wchar_t, MAX_PATH> systemDirectory = {};
    const UINT length = GetSystemDirectoryW(
        systemDirectory.data(), static_cast<UINT>(systemDirectory.size()));
    if (length == 0u || length >= systemDirectory.size()) return;
    std::filesystem::path path(systemDirectory.data());
    path /= L"dxgi.dll";
    g_realDxgiPath = path.wstring();

    // LOAD_WITH_ALTERED_SEARCH_PATH is the long-supported full-path proxy
    // pattern. Some older game compatibility contexts reject the newer
    // LOAD_LIBRARY_SEARCH_SYSTEM32 flag even on a current host. Retain the
    // restricted-search form as a fallback.
    const std::array<DWORD, 2> loadFlags = {
        LOAD_WITH_ALTERED_SEARCH_PATH,
        LOAD_LIBRARY_SEARCH_SYSTEM32,
    };
    for (const DWORD flags : loadFlags) {
        SetLastError(ERROR_SUCCESS);
        HMODULE candidate = LoadLibraryExW(
            path.c_str(), nullptr, flags);
        const DWORD loadError = GetLastError();
        if (candidate && candidate != g_proxyDxgi) {
            g_realDxgi = candidate;
            g_realDxgiLoadError = ERROR_SUCCESS;
            std::array<wchar_t, 32768> actualPath = {};
            const DWORD actualLength = GetModuleFileNameW(
                candidate, actualPath.data(),
                static_cast<DWORD>(actualPath.size()));
            if (actualLength > 0u && actualLength < actualPath.size()) {
                g_realDxgiPath.assign(actualPath.data(), actualLength);
            }
            ForwardPendingAppCompatString();
            return;
        }
        if (candidate) FreeLibrary(candidate);
        g_realDxgiLoadError =
            loadError == ERROR_SUCCESS ? ERROR_INVALID_DLL : loadError;
    }
}

[[noreturn]] void MissingRealExport(UINT index)
{
    AppendLoaderDiagnostic(index);
    RaiseFailFastException(nullptr, nullptr, 0u);
    TerminateProcess(GetCurrentProcess(), ERROR_PROC_NOT_FOUND);
    __assume(0);
}

} // namespace

extern "C" void WINAPI SetAppCompatStringPointer(
    void* first,
    void* second)
{
    // Windows may call this private compatibility export while the app-local
    // DXGI proxy is still being initialized. Loading/inspecting the real DXGI
    // module recursively at that point is unsafe. Preserve both opaque values
    // and replay the notification once the System32 image is fully loaded.
    g_pendingAppCompatFirst.store(first, std::memory_order_release);
    g_pendingAppCompatSecond.store(second, std::memory_order_release);
    g_pendingAppCompatCall.store(true, std::memory_order_release);
    ForwardPendingAppCompatString();
}

extern "C" FARPROC WINAPI RasterDxgiResolveExport(UINT index)
{
    if (index >= kExportNames.size()) MissingRealExport(index);
    void* cached = g_exports[index].load(std::memory_order_acquire);
    if (cached) return reinterpret_cast<FARPROC>(cached);
    std::call_once(g_realDxgiOnce, &LoadRealDxgi);
    if (!g_realDxgi) MissingRealExport(index);
    SetLastError(ERROR_SUCCESS);
    FARPROC resolved = GetProcAddress(
        g_realDxgi, MAKEINTRESOURCEA(kExportOrdinals[index]));
    if (!resolved) {
        // Retain the named lookup for unusual vendor/runtime variants whose
        // public name is present under a different ordinal.
        resolved = GetProcAddress(g_realDxgi, kExportNames[index]);
    }
    if (!resolved) {
        g_realDxgiLoadError = GetLastError();
        MissingRealExport(index);
    }
    g_exports[index].store(
        reinterpret_cast<void*>(resolved), std::memory_order_release);
    return resolved;
}

extern "C" HRESULT WINAPI CreateDXGIFactory(REFIID iid, void** factory)
{
    using Function = HRESULT (WINAPI*)(REFIID, void**);
    const auto real = reinterpret_cast<Function>(
        RasterDxgiResolveExport(3u));
    const HRESULT result = real(iid, factory);
    if (SUCCEEDED(result)) RasterGameProxyWrapFactory(iid, factory);
    return result;
}

extern "C" HRESULT WINAPI CreateDXGIFactory1(REFIID iid, void** factory)
{
    using Function = HRESULT (WINAPI*)(REFIID, void**);
    const auto real = reinterpret_cast<Function>(
        RasterDxgiResolveExport(4u));
    const HRESULT result = real(iid, factory);
    if (SUCCEEDED(result)) RasterGameProxyWrapFactory(iid, factory);
    return result;
}

extern "C" HRESULT WINAPI CreateDXGIFactory2(
    UINT flags, REFIID iid, void** factory)
{
    using Function = HRESULT (WINAPI*)(UINT, REFIID, void**);
    const auto real = reinterpret_cast<Function>(
        RasterDxgiResolveExport(5u));
    const HRESULT result = real(flags, iid, factory);
    if (SUCCEEDED(result)) RasterGameProxyWrapFactory(iid, factory);
    return result;
}

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        g_proxyDxgi = module;
        DisableThreadLibraryCalls(module);
    }
    return TRUE;
}
