; x64 tail-jump trampolines for forwarded dxgi.dll exports
.data
extern orig_ApplyCompatResolutionQuirking : qword
extern orig_CompatString : qword
extern orig_CompatValue : qword
extern orig_DXGID3D10CreateDevice : qword
extern orig_DXGID3D10CreateLayeredDevice : qword
extern orig_DXGID3D10GetLayeredDeviceSize : qword
extern orig_DXGID3D10RegisterLayers : qword
extern orig_DXGIDeclareAdapterRemovalSupport : qword
extern orig_DXGIDumpJournal : qword
extern orig_DXGIGetDebugInterface1 : qword
extern orig_DXGIReportAdapterConfiguration : qword
extern orig_PIXBeginCapture : qword
extern orig_PIXEndCapture : qword
extern orig_PIXGetCaptureState : qword
extern orig_SetAppCompatStringPointer : qword
extern orig_UpdateHMDEmulationStatus : qword

.code
proxy_ApplyCompatResolutionQuirking proc
    jmp qword ptr [orig_ApplyCompatResolutionQuirking]
proxy_ApplyCompatResolutionQuirking endp

proxy_CompatString proc
    jmp qword ptr [orig_CompatString]
proxy_CompatString endp

proxy_CompatValue proc
    jmp qword ptr [orig_CompatValue]
proxy_CompatValue endp

proxy_DXGID3D10CreateDevice proc
    jmp qword ptr [orig_DXGID3D10CreateDevice]
proxy_DXGID3D10CreateDevice endp

proxy_DXGID3D10CreateLayeredDevice proc
    jmp qword ptr [orig_DXGID3D10CreateLayeredDevice]
proxy_DXGID3D10CreateLayeredDevice endp

proxy_DXGID3D10GetLayeredDeviceSize proc
    jmp qword ptr [orig_DXGID3D10GetLayeredDeviceSize]
proxy_DXGID3D10GetLayeredDeviceSize endp

proxy_DXGID3D10RegisterLayers proc
    jmp qword ptr [orig_DXGID3D10RegisterLayers]
proxy_DXGID3D10RegisterLayers endp

proxy_DXGIDeclareAdapterRemovalSupport proc
    jmp qword ptr [orig_DXGIDeclareAdapterRemovalSupport]
proxy_DXGIDeclareAdapterRemovalSupport endp

proxy_DXGIDumpJournal proc
    jmp qword ptr [orig_DXGIDumpJournal]
proxy_DXGIDumpJournal endp

proxy_DXGIGetDebugInterface1 proc
    jmp qword ptr [orig_DXGIGetDebugInterface1]
proxy_DXGIGetDebugInterface1 endp

proxy_DXGIReportAdapterConfiguration proc
    jmp qword ptr [orig_DXGIReportAdapterConfiguration]
proxy_DXGIReportAdapterConfiguration endp

proxy_PIXBeginCapture proc
    jmp qword ptr [orig_PIXBeginCapture]
proxy_PIXBeginCapture endp

proxy_PIXEndCapture proc
    jmp qword ptr [orig_PIXEndCapture]
proxy_PIXEndCapture endp

proxy_PIXGetCaptureState proc
    jmp qword ptr [orig_PIXGetCaptureState]
proxy_PIXGetCaptureState endp

proxy_SetAppCompatStringPointer proc
    jmp qword ptr [orig_SetAppCompatStringPointer]
proxy_SetAppCompatStringPointer endp

proxy_UpdateHMDEmulationStatus proc
    jmp qword ptr [orig_UpdateHMDEmulationStatus]
proxy_UpdateHMDEmulationStatus endp

end
