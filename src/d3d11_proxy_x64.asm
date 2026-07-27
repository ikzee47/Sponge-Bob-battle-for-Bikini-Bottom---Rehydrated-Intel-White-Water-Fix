OPTION CASEMAP:NONE

EXTERN RasterD3D11ResolveExport:PROC

.code

FORWARD_EXPORT MACRO symbol:req, exportIndex:req
PUBLIC symbol
symbol PROC
    sub rsp, 0A8h
    mov [rsp+20h], rcx
    mov [rsp+28h], rdx
    mov [rsp+30h], r8
    mov [rsp+38h], r9
    movdqu xmmword ptr [rsp+40h], xmm0
    movdqu xmmword ptr [rsp+50h], xmm1
    movdqu xmmword ptr [rsp+60h], xmm2
    movdqu xmmword ptr [rsp+70h], xmm3
    mov ecx, exportIndex
    call RasterD3D11ResolveExport
    mov r11, rax
    mov rcx, [rsp+20h]
    mov rdx, [rsp+28h]
    mov r8, [rsp+30h]
    mov r9, [rsp+38h]
    movdqu xmm0, xmmword ptr [rsp+40h]
    movdqu xmm1, xmmword ptr [rsp+50h]
    movdqu xmm2, xmmword ptr [rsp+60h]
    movdqu xmm3, xmmword ptr [rsp+70h]
    add rsp, 0A8h
    jmp r11
symbol ENDP
ENDM

FORWARD_EXPORT CreateDirect3D11DeviceFromDXGIDevice, 0
FORWARD_EXPORT CreateDirect3D11SurfaceFromDXGISurface, 1
FORWARD_EXPORT D3D11CoreCreateDevice, 2
FORWARD_EXPORT D3D11CoreCreateLayeredDevice, 3
FORWARD_EXPORT D3D11CoreGetLayeredDeviceSize, 4
FORWARD_EXPORT D3D11CoreRegisterLayers, 5
FORWARD_EXPORT D3D11CreateDeviceForD3D12, 8
FORWARD_EXPORT D3D11On12CreateDevice, 9
FORWARD_EXPORT D3DKMTCloseAdapter, 10
FORWARD_EXPORT D3DKMTCreateAllocation, 11
FORWARD_EXPORT D3DKMTCreateContext, 12
FORWARD_EXPORT D3DKMTCreateDevice, 13
FORWARD_EXPORT D3DKMTCreateSynchronizationObject, 14
FORWARD_EXPORT D3DKMTDestroyAllocation, 15
FORWARD_EXPORT D3DKMTDestroyContext, 16
FORWARD_EXPORT D3DKMTDestroyDevice, 17
FORWARD_EXPORT D3DKMTDestroySynchronizationObject, 18
FORWARD_EXPORT D3DKMTEscape, 19
FORWARD_EXPORT D3DKMTGetContextSchedulingPriority, 20
FORWARD_EXPORT D3DKMTGetDeviceState, 21
FORWARD_EXPORT D3DKMTGetDisplayModeList, 22
FORWARD_EXPORT D3DKMTGetMultisampleMethodList, 23
FORWARD_EXPORT D3DKMTGetRuntimeData, 24
FORWARD_EXPORT D3DKMTGetSharedPrimaryHandle, 25
FORWARD_EXPORT D3DKMTLock, 26
FORWARD_EXPORT D3DKMTOpenAdapterFromHdc, 27
FORWARD_EXPORT D3DKMTOpenResource, 28
FORWARD_EXPORT D3DKMTPresent, 29
FORWARD_EXPORT D3DKMTQueryAdapterInfo, 30
FORWARD_EXPORT D3DKMTQueryAllocationResidency, 31
FORWARD_EXPORT D3DKMTQueryResourceInfo, 32
FORWARD_EXPORT D3DKMTRender, 33
FORWARD_EXPORT D3DKMTSetAllocationPriority, 34
FORWARD_EXPORT D3DKMTSetContextSchedulingPriority, 35
FORWARD_EXPORT D3DKMTSetDisplayMode, 36
FORWARD_EXPORT D3DKMTSetDisplayPrivateDriverFormat, 37
FORWARD_EXPORT D3DKMTSetGammaRamp, 38
FORWARD_EXPORT D3DKMTSetVidPnSourceOwner, 39
FORWARD_EXPORT D3DKMTSignalSynchronizationObject, 40
FORWARD_EXPORT D3DKMTUnlock, 41
FORWARD_EXPORT D3DKMTWaitForSynchronizationObject, 42
FORWARD_EXPORT D3DKMTWaitForVerticalBlankEvent, 43
FORWARD_EXPORT D3DPerformance_BeginEvent, 44
FORWARD_EXPORT D3DPerformance_EndEvent, 45
FORWARD_EXPORT D3DPerformance_GetStatus, 46
FORWARD_EXPORT D3DPerformance_SetMarker, 47
FORWARD_EXPORT EnableFeatureLevelUpgrade, 48
FORWARD_EXPORT OpenAdapter10, 49
FORWARD_EXPORT OpenAdapter10_2, 50

END
