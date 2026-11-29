#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dxgi1_6.h>
#include <wchar.h>

static HMODULE g_realDxgi = nullptr;

extern "C" {
    FARPROC orig_ApplyCompatResolutionQuirking = nullptr;
    FARPROC orig_CompatString = nullptr;
    FARPROC orig_CompatValue = nullptr;
    FARPROC orig_DXGID3D10CreateDevice = nullptr;
    FARPROC orig_DXGID3D10CreateLayeredDevice = nullptr;
    FARPROC orig_DXGID3D10GetLayeredDeviceSize = nullptr;
    FARPROC orig_DXGID3D10RegisterLayers = nullptr;
    FARPROC orig_DXGIDeclareAdapterRemovalSupport = nullptr;
    FARPROC orig_DXGIDumpJournal = nullptr;
    FARPROC orig_DXGIGetDebugInterface1 = nullptr;
    FARPROC orig_DXGIReportAdapterConfiguration = nullptr;
    FARPROC orig_PIXBeginCapture = nullptr;
    FARPROC orig_PIXEndCapture = nullptr;
    FARPROC orig_PIXGetCaptureState = nullptr;
    FARPROC orig_SetAppCompatStringPointer = nullptr;
    FARPROC orig_UpdateHMDEmulationStatus = nullptr;
}

typedef HRESULT(WINAPI* PFN_CreateDXGIFactory)(REFIID, void**);
typedef HRESULT(WINAPI* PFN_CreateDXGIFactory1)(REFIID, void**);
typedef HRESULT(WINAPI* PFN_CreateDXGIFactory2)(UINT, REFIID, void**);

static PFN_CreateDXGIFactory orig_CreateDXGIFactory = nullptr;
static PFN_CreateDXGIFactory1 orig_CreateDXGIFactory1 = nullptr;
static PFN_CreateDXGIFactory2 orig_CreateDXGIFactory2 = nullptr;

static bool PatchVtable(void* obj, size_t idx, void* hookFn, void** outOrig) {
    if (!obj) return false;
    void** vtbl = *(void***)obj;
    if (vtbl[idx] == hookFn) return false;
    DWORD oldProt = 0;
    if (!VirtualProtect(&vtbl[idx], sizeof(void*), PAGE_READWRITE, &oldProt)) return false;
    if (*outOrig == nullptr) *outOrig = vtbl[idx];
    vtbl[idx] = hookFn;
    VirtualProtect(&vtbl[idx], sizeof(void*), oldProt, &oldProt);
    return true;
}

typedef HRESULT(STDMETHODCALLTYPE* PFN_GetDesc)(IDXGIAdapter*, DXGI_ADAPTER_DESC*);
typedef HRESULT(STDMETHODCALLTYPE* PFN_GetDesc1)(IDXGIAdapter1*, DXGI_ADAPTER_DESC1*);

static PFN_GetDesc orig_GetDesc = nullptr;
static PFN_GetDesc1 orig_GetDesc1 = nullptr;

// Spoof Intel iGPUs during RenderDragon's D3D12 probe so it does not skip D3D12CreateDevice.
template <typename TDesc>
static void MaybeSpoofAdapterDesc(TDesc* pDesc) {
    if (!pDesc || GetModuleHandleW(L"d3d11.dll") != nullptr) return;
    if (pDesc->VendorId == 0x8086) {
        pDesc->VendorId = 0x1002;
        pDesc->DeviceId = 0x73FF;
        pDesc->SubSysId = 0;
        pDesc->Revision = 0;
        wcscpy_s(pDesc->Description, L"AMD Radeon RX 6600");
        pDesc->DedicatedVideoMemory = 4ULL * 1024 * 1024 * 1024;
    }
}

static HRESULT STDMETHODCALLTYPE hook_GetDesc(IDXGIAdapter* self, DXGI_ADAPTER_DESC* pDesc) {
    HRESULT hr = orig_GetDesc(self, pDesc);
    if (SUCCEEDED(hr)) MaybeSpoofAdapterDesc(pDesc);
    return hr;
}

static HRESULT STDMETHODCALLTYPE hook_GetDesc1(IDXGIAdapter1* self, DXGI_ADAPTER_DESC1* pDesc) {
    HRESULT hr = orig_GetDesc1(self, pDesc);
    if (SUCCEEDED(hr)) MaybeSpoofAdapterDesc(pDesc);
    return hr;
}

static void HookAdapter(IUnknown* adp) {
    if (!adp) return;
    IDXGIAdapter* a0 = nullptr;
    if (SUCCEEDED(adp->QueryInterface(__uuidof(IDXGIAdapter), (void**)&a0))) {
        PatchVtable(a0, 8, (void*)hook_GetDesc, (void**)&orig_GetDesc);
        a0->Release();
    }
    IDXGIAdapter1* a1 = nullptr;
    if (SUCCEEDED(adp->QueryInterface(__uuidof(IDXGIAdapter1), (void**)&a1))) {
        PatchVtable(a1, 10, (void*)hook_GetDesc1, (void**)&orig_GetDesc1);
        a1->Release();
    }
}

typedef HRESULT(STDMETHODCALLTYPE* PFN_EnumAdapters)(IDXGIFactory*, UINT, IDXGIAdapter**);
typedef HRESULT(STDMETHODCALLTYPE* PFN_EnumAdapters1)(IDXGIFactory1*, UINT, IDXGIAdapter1**);

static PFN_EnumAdapters orig_EnumAdapters = nullptr;
static PFN_EnumAdapters1 orig_EnumAdapters1 = nullptr;

static HRESULT STDMETHODCALLTYPE hook_EnumAdapters(IDXGIFactory* self, UINT Adapter, IDXGIAdapter** ppAdapter) {
    HRESULT hr = orig_EnumAdapters(self, Adapter, ppAdapter);
    if (SUCCEEDED(hr) && ppAdapter && *ppAdapter) HookAdapter(*ppAdapter);
    return hr;
}

static HRESULT STDMETHODCALLTYPE hook_EnumAdapters1(IDXGIFactory1* self, UINT Adapter, IDXGIAdapter1** ppAdapter) {
    HRESULT hr = orig_EnumAdapters1(self, Adapter, ppAdapter);
    if (SUCCEEDED(hr) && ppAdapter && *ppAdapter) HookAdapter(*ppAdapter);
    return hr;
}

static void HookFactory(IUnknown* fac) {
    if (!fac) return;
    IDXGIFactory* f0 = nullptr;
    if (SUCCEEDED(fac->QueryInterface(__uuidof(IDXGIFactory), (void**)&f0))) {
        PatchVtable(f0, 7, (void*)hook_EnumAdapters, (void**)&orig_EnumAdapters);
        f0->Release();
    }
    IDXGIFactory1* f1 = nullptr;
    if (SUCCEEDED(fac->QueryInterface(__uuidof(IDXGIFactory1), (void**)&f1))) {
        PatchVtable(f1, 12, (void*)hook_EnumAdapters1, (void**)&orig_EnumAdapters1);
        f1->Release();
    }
}

static bool EnsureRealDxgi() {
    if (g_realDxgi) return true;
    wchar_t sysPath[MAX_PATH];
    GetSystemDirectoryW(sysPath, MAX_PATH);
    wcscat_s(sysPath, L"\\dxgi.dll");
    g_realDxgi = LoadLibraryW(sysPath);
    if (!g_realDxgi) return false;

    orig_ApplyCompatResolutionQuirking = GetProcAddress(g_realDxgi, "ApplyCompatResolutionQuirking");
    orig_CompatString = GetProcAddress(g_realDxgi, "CompatString");
    orig_CompatValue = GetProcAddress(g_realDxgi, "CompatValue");
    orig_DXGID3D10CreateDevice = GetProcAddress(g_realDxgi, "DXGID3D10CreateDevice");
    orig_DXGID3D10CreateLayeredDevice = GetProcAddress(g_realDxgi, "DXGID3D10CreateLayeredDevice");
    orig_DXGID3D10GetLayeredDeviceSize = GetProcAddress(g_realDxgi, "DXGID3D10GetLayeredDeviceSize");
    orig_DXGID3D10RegisterLayers = GetProcAddress(g_realDxgi, "DXGID3D10RegisterLayers");
    orig_DXGIDeclareAdapterRemovalSupport = GetProcAddress(g_realDxgi, "DXGIDeclareAdapterRemovalSupport");
    orig_DXGIDumpJournal = GetProcAddress(g_realDxgi, "DXGIDumpJournal");
    orig_DXGIGetDebugInterface1 = GetProcAddress(g_realDxgi, "DXGIGetDebugInterface1");
    orig_DXGIReportAdapterConfiguration = GetProcAddress(g_realDxgi, "DXGIReportAdapterConfiguration");
    orig_PIXBeginCapture = GetProcAddress(g_realDxgi, "PIXBeginCapture");
    orig_PIXEndCapture = GetProcAddress(g_realDxgi, "PIXEndCapture");
    orig_PIXGetCaptureState = GetProcAddress(g_realDxgi, "PIXGetCaptureState");
    orig_SetAppCompatStringPointer = GetProcAddress(g_realDxgi, "SetAppCompatStringPointer");
    orig_UpdateHMDEmulationStatus = GetProcAddress(g_realDxgi, "UpdateHMDEmulationStatus");

    orig_CreateDXGIFactory = (PFN_CreateDXGIFactory)GetProcAddress(g_realDxgi, "CreateDXGIFactory");
    orig_CreateDXGIFactory1 = (PFN_CreateDXGIFactory1)GetProcAddress(g_realDxgi, "CreateDXGIFactory1");
    orig_CreateDXGIFactory2 = (PFN_CreateDXGIFactory2)GetProcAddress(g_realDxgi, "CreateDXGIFactory2");
    return true;
}

extern "C" HRESULT WINAPI hook_CreateDXGIFactory(REFIID riid, void** ppFactory) {
    EnsureRealDxgi();
    HRESULT hr = orig_CreateDXGIFactory ? orig_CreateDXGIFactory(riid, ppFactory) : E_FAIL;
    if (SUCCEEDED(hr) && ppFactory && *ppFactory) HookFactory((IUnknown*)*ppFactory);
    return hr;
}

extern "C" HRESULT WINAPI hook_CreateDXGIFactory1(REFIID riid, void** ppFactory) {
    EnsureRealDxgi();
    HRESULT hr = orig_CreateDXGIFactory1 ? orig_CreateDXGIFactory1(riid, ppFactory) : E_FAIL;
    if (SUCCEEDED(hr) && ppFactory && *ppFactory) HookFactory((IUnknown*)*ppFactory);
    return hr;
}

extern "C" HRESULT WINAPI hook_CreateDXGIFactory2(UINT Flags, REFIID riid, void** ppFactory) {
    EnsureRealDxgi();
    HRESULT hr = orig_CreateDXGIFactory2 ? orig_CreateDXGIFactory2(Flags, riid, ppFactory) : E_FAIL;
    if (SUCCEEDED(hr) && ppFactory && *ppFactory) HookFactory((IUnknown*)*ppFactory);
    return hr;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        EnsureRealDxgi();
    }
    return TRUE;
}
