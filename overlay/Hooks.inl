// Private unity fragment; included by AC4Tools.cpp inside its namespace.
// DXGI can expose several swap-chain tables for the same Present entry.
// Keep the entry itself untouched: another overlay may restore its prologue.
// All slot changes are serialized by g_stateLock.
class PresentSlots {
public:
    bool Install(void** slot, void* original, void* detour) {
        for (std::size_t i = 0; i < count_; ++i) {
            if (slots_[i] == slot) return *slot == detour;
        }
        if (count_ == _countof(slots_) || *slot != original) return false;
        DWORD protection;
        if (!VirtualProtect(slot, sizeof(*slot), PAGE_READWRITE, &protection)) return false;
        const bool installed = InterlockedCompareExchangePointer(slot, detour, original) == original;
        DWORD ignored;
        const bool restored = VirtualProtect(slot, sizeof(*slot), protection, &ignored) != FALSE;
        if (installed) {
            original_ = original;
            slots_[count_++] = slot;
        }
        return installed && restored;
    }

    bool Restore(void* detour) {
        bool ok = true;
        while (count_) {
            void** slot = slots_[--count_];
            if (*slot != detour) continue;
            DWORD protection;
            if (!VirtualProtect(slot, sizeof(*slot), PAGE_READWRITE, &protection)) {
                ok = false;
                continue;
            }
            InterlockedCompareExchangePointer(slot, original_, detour);
            DWORD ignored;
            if (!VirtualProtect(slot, sizeof(*slot), protection, &ignored)) ok = false;
        }
        return ok;
    }

private:
    void** slots_[8]{};
    std::size_t count_ = 0;
    void* original_ = nullptr;
};

PresentSlots g_presentSlots;

bool InstallPresentSlot(IDXGISwapChain* swapChain) {
    void** table = *reinterpret_cast<void***>(swapChain);
    return g_presentSlots.Install(&table[8], reinterpret_cast<void*>(g_originalPresent),
                                 reinterpret_cast<void*>(&HookPresent));
}

LRESULT CALLBACK DummyWndProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

bool InstallDx11Hook() {
    WNDCLASSA wc{};
    wc.lpfnWndProc = DummyWndProc;
    wc.hInstance = GetModuleHandleA(nullptr);
    wc.lpszClassName = "AC4ToolsDummyWindow";
    RegisterClassA(&wc);
    HWND hwnd = CreateWindowA(wc.lpszClassName, "", WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, nullptr, nullptr, wc.hInstance, nullptr);

    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 1;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    IDXGISwapChain* swapChain = nullptr;
    D3D_FEATURE_LEVEL featureLevel{};
    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0};
    HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr,
                                               D3D_DRIVER_TYPE_HARDWARE,
                                               nullptr,
                                               0,
                                               levels,
                                               2,
                                               D3D11_SDK_VERSION,
                                               &sd,
                                               &swapChain,
                                               &device,
                                               &featureLevel,
                                               &context);
    if (FAILED(hr)) {
        DestroyWindow(hwnd);
        LogError("D3D11CreateDeviceAndSwapChain dummy creation failed.");
        return false;
    }

    void** vtable = *reinterpret_cast<void***>(swapChain);
    void* present = vtable[8];
    void* resizeBuffers = vtable[13];

    if (!g_hooks.Initialize()) {
        LogError("MinHook initialize failed.");
        swapChain->Release(); context->Release(); device->Release();
        DestroyWindow(hwnd); UnregisterClassA(wc.lpszClassName, wc.hInstance);
        return false;
    }
    bool resizeReady = false;
    if (g_hooks.Create(resizeBuffers, &HookResizeBuffers, reinterpret_cast<void**>(&g_originalResizeBuffers)) != MH_OK) {
        LogWarn("MinHook CreateHook ResizeBuffers failed.");
    } else if (g_hooks.Enable(resizeBuffers) != MH_OK) {
        LogWarn("MinHook EnableHook ResizeBuffers failed.");
    } else {
        resizeReady = true;
        Log("DX11 ResizeBuffers hook queued.");
    }

    // Publish the forwarding address before exposing the callback to DXGI.
    g_originalPresent = reinterpret_cast<PresentFn>(present);
    const bool presentReady = resizeReady && InstallPresentSlot(swapChain);
    if (presentReady) Log("DX11 Present vtable hook installed.");
    else if (resizeReady) LogError("DX11 Present vtable hook failed.");

    swapChain->Release();
    context->Release();
    device->Release();
    DestroyWindow(hwnd);
    UnregisterClassA(wc.lpszClassName, wc.hInstance);
    return presentReady && resizeReady;
}
