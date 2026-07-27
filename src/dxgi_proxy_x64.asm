OPTION CASEMAP:NONE

EXTERN RasterDxgiResolveExport:PROC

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
    call RasterDxgiResolveExport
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

FORWARD_EXPORT ApplyCompatResolutionQuirking, 0
FORWARD_EXPORT CompatString, 1
FORWARD_EXPORT CompatValue, 2
FORWARD_EXPORT DXGID3D10CreateDevice, 6
FORWARD_EXPORT DXGID3D10CreateLayeredDevice, 7
FORWARD_EXPORT DXGID3D10GetLayeredDeviceSize, 8
FORWARD_EXPORT DXGID3D10RegisterLayers, 9
FORWARD_EXPORT DXGIDeclareAdapterRemovalSupport, 10
FORWARD_EXPORT DXGIDisableVBlankVirtualization, 11
FORWARD_EXPORT DXGIDumpJournal, 12
FORWARD_EXPORT DXGIGetDebugInterface1, 13
FORWARD_EXPORT DXGIReportAdapterConfiguration, 14
FORWARD_EXPORT PIXBeginCapture, 15
FORWARD_EXPORT PIXEndCapture, 16
FORWARD_EXPORT PIXGetCaptureState, 17
FORWARD_EXPORT UpdateHMDEmulationStatus, 19

END
