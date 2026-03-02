// Stub implementation of 4J_Render (C4JRender) for Windows64 with VS2015+ toolset.
// Replaces the prebuilt 4J_Render_PC_d.lib compiled with VS2012 (MSC_VER 1700).
#include "stdafx.h"

// --- C4JRender methods ---

void C4JRender::Tick() {}
void C4JRender::UpdateGamma(unsigned short) {}

// Matrix stack
void C4JRender::MatrixMode(int) {}
void C4JRender::MatrixSetIdentity() {}
void C4JRender::MatrixTranslate(float, float, float) {}
void C4JRender::MatrixRotate(float, float, float, float) {}
void C4JRender::MatrixScale(float, float, float) {}
void C4JRender::MatrixPerspective(float, float, float, float) {}
void C4JRender::MatrixOrthogonal(float, float, float, float, float, float) {}
void C4JRender::MatrixPop() {}
void C4JRender::MatrixPush() {}
void C4JRender::MatrixMult(float*) {}
const float* C4JRender::MatrixGet(int) { static float m[16] = {}; return m; }
void C4JRender::Set_matrixDirty() {}

// Core
void C4JRender::Initialise(ID3D11Device*, IDXGISwapChain*) {}
void C4JRender::InitialiseContext() {}
void C4JRender::StartFrame() {}
void C4JRender::DoScreenGrabOnNextPresent() {}
void C4JRender::Present() {}
void C4JRender::Clear(int, D3D11_RECT*) {}
void C4JRender::SetClearColour(const float[4]) {}
bool C4JRender::IsWidescreen() { return false; }
bool C4JRender::IsHiDef() { return false; }
void C4JRender::CaptureThumbnail(ImageFileBuffer*) {}
void C4JRender::CaptureScreen(ImageFileBuffer*, XSOCIAL_PREVIEWIMAGE*) {}
void C4JRender::BeginConditionalSurvey(int) {}
void C4JRender::EndConditionalSurvey() {}
void C4JRender::BeginConditionalRendering(int) {}
void C4JRender::EndConditionalRendering() {}

// Vertex data
void C4JRender::DrawVertices(ePrimitiveType, int, void*, eVertexType, ePixelShaderType) {}
void C4JRender::DrawVertexBuffer(ePrimitiveType, int, ID3D11Buffer*, eVertexType, ePixelShaderType) {}

// Command buffers
void C4JRender::CBuffLockStaticCreations() {}
int  C4JRender::CBuffCreate(int) { return 0; }
void C4JRender::CBuffDelete(int, int) {}
void C4JRender::CBuffStart(int, bool) {}
void C4JRender::CBuffClear(int) {}
int  C4JRender::CBuffSize(int) { return 0; }
void C4JRender::CBuffEnd() {}
bool C4JRender::CBuffCall(int, bool) { return false; }
void C4JRender::CBuffTick() {}
void C4JRender::CBuffDeferredModeStart() {}
void C4JRender::CBuffDeferredModeEnd() {}

// Textures
int  C4JRender::TextureCreate() { return 0; }
void C4JRender::TextureFree(int) {}
void C4JRender::TextureBind(int) {}
void C4JRender::TextureBindVertex(int) {}
void C4JRender::TextureSetTextureLevels(int) {}
int  C4JRender::TextureGetTextureLevels() { return 0; }
void C4JRender::TextureData(int, int, void*, int, eTextureFormat) {}
void C4JRender::TextureDataUpdate(int, int, int, int, void*, int) {}
void C4JRender::TextureSetParam(int, int) {}
void C4JRender::TextureDynamicUpdateStart() {}
void C4JRender::TextureDynamicUpdateEnd() {}
HRESULT C4JRender::LoadTextureData(const char*, D3DXIMAGE_INFO*, int**) { return E_FAIL; }
HRESULT C4JRender::LoadTextureData(BYTE*, DWORD, D3DXIMAGE_INFO*, int**) { return E_FAIL; }
HRESULT C4JRender::SaveTextureData(const char*, D3DXIMAGE_INFO*, int*) { return E_FAIL; }
HRESULT C4JRender::SaveTextureDataToMemory(void*, int, int*, int, int, int*) { return E_FAIL; }
void C4JRender::TextureGetStats() {}
ID3D11ShaderResourceView* C4JRender::TextureGetTexture(int) { return nullptr; }

// State control
void C4JRender::StateSetColour(float, float, float, float) {}
void C4JRender::StateSetDepthMask(bool) {}
void C4JRender::StateSetBlendEnable(bool) {}
void C4JRender::StateSetBlendFunc(int, int) {}
void C4JRender::StateSetBlendFactor(unsigned int) {}
void C4JRender::StateSetAlphaFunc(int, float) {}
void C4JRender::StateSetDepthFunc(int) {}
void C4JRender::StateSetFaceCull(bool) {}
void C4JRender::StateSetFaceCullCW(bool) {}
void C4JRender::StateSetLineWidth(float) {}
void C4JRender::StateSetWriteEnable(bool, bool, bool, bool) {}
void C4JRender::StateSetDepthTestEnable(bool) {}
void C4JRender::StateSetAlphaTestEnable(bool) {}
void C4JRender::StateSetDepthSlopeAndBias(float, float) {}
void C4JRender::StateSetFogEnable(bool) {}
void C4JRender::StateSetFogMode(int) {}
void C4JRender::StateSetFogNearDistance(float) {}
void C4JRender::StateSetFogFarDistance(float) {}
void C4JRender::StateSetFogDensity(float) {}
void C4JRender::StateSetFogColour(float, float, float) {}
void C4JRender::StateSetLightingEnable(bool) {}
void C4JRender::StateSetVertexTextureUV(float, float) {}
void C4JRender::StateSetLightColour(int, float, float, float) {}
void C4JRender::StateSetLightAmbientColour(float, float, float) {}
void C4JRender::StateSetLightDirection(int, float, float, float) {}
void C4JRender::StateSetLightEnable(int, bool) {}
void C4JRender::StateSetViewport(eViewportType) {}
void C4JRender::StateSetEnableViewportClipPlanes(bool) {}
void C4JRender::StateSetTexGenCol(int, float, float, float, float, bool) {}
void C4JRender::StateSetStencil(int, uint8_t, uint8_t, uint8_t) {}
void C4JRender::StateSetForceLOD(int) {}

// Event tracking
void C4JRender::BeginEvent(LPCWSTR) {}
void C4JRender::EndEvent() {}

// PLM event handling
void C4JRender::Suspend() {}
bool C4JRender::Suspended() { return false; }
void C4JRender::Resume() {}

// Global singleton
C4JRender RenderManager;
