// Real D3D11 implementation of C4JRender for Windows64.
// Replaces the VS2012 prebuilt 4J_Render_PC_d.lib.
#include "stdafx.h"
#include <d3dcompiler.h>
#include <wincodec.h>
#include <map>
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "windowscodecs.lib")

// External D3D11 objects initialised by Windows64_Minecraft.cpp
extern ID3D11DeviceContext*    g_pImmediateContext;
extern ID3D11RenderTargetView* g_pRenderTargetView;
extern ID3D11DepthStencilView* g_pDepthStencilView;

// ============================================================
// HLSL shader sources (row_major matrices = DirectXMath layout)
// ============================================================

static const char s_vsSource[] = R"HLSL(
cbuffer CB : register(b0) {
    row_major matrix matMV;
    row_major matrix matProj;
    float4 fogParams;    // x=near, y=far, z=density, w=unused
    float4 fogColor;
    float4 globalColor;
    float4 ambient;
    float4 lightDir0;
    float4 lightDir1;
    float4 lightColor0;
    float4 lightColor1;
    int    fogEnable;
    int    lightEnable;
    int    alphaTest;
    float  alphaRef;
    float  forceLOD;
    float3 _pad;
};
struct VSIn  { float3 pos:POSITION; float2 uv:TEXCOORD; float4 col:COLOR; float4 norm:NORMAL; };
struct VSOut { float4 pos:SV_POSITION; float2 uv:TEXCOORD0; float4 col:COLOR0; float fog:TEXCOORD1; };
VSOut main(VSIn v) {
    float4 eye  = mul(float4(v.pos,1), matMV);
    float4 clip = mul(eye, matProj);
    float3 N  = normalize(v.norm.xyz);
    float3 lit = ambient.rgb;
    if (lightEnable) {
        lit += saturate(dot(N, -lightDir0.xyz)) * lightColor0.rgb;
        lit += saturate(dot(N, -lightDir1.xyz)) * lightColor1.rgb;
    }
    float4 c = float4(saturate(v.col.rgb * lit), v.col.a) * globalColor;
    float dist   = length(eye.xyz);
    float fogFac = fogEnable ? saturate((fogParams.y - dist) /
                  max(fogParams.y - fogParams.x, 0.0001f)) : 1.0f;
    VSOut o; o.pos = clip; o.uv = v.uv; o.col = c; o.fog = fogFac;
    return o;
})HLSL";

static const char s_psStdSource[] = R"HLSL(
cbuffer CB : register(b0) {
    row_major matrix matMV; row_major matrix matProj;
    float4 fogParams; float4 fogColor; float4 globalColor; float4 ambient;
    float4 lightDir0; float4 lightDir1; float4 lightColor0; float4 lightColor1;
    int fogEnable; int lightEnable; int alphaTest; float alphaRef;
    float forceLOD; float3 _pad;
};
struct VSOut { float4 pos:SV_POSITION; float2 uv:TEXCOORD0; float4 col:COLOR0; float fog:TEXCOORD1; };
Texture2D g_tex:register(t0); SamplerState g_smp:register(s0);
float4 main(VSOut i):SV_TARGET {
    float4 c = g_tex.Sample(g_smp, i.uv) * i.col;
    if (alphaTest && c.a < alphaRef) discard;
    return lerp(fogColor, c, i.fog);
})HLSL";

static const char s_psLodSource[] = R"HLSL(
cbuffer CB : register(b0) {
    row_major matrix matMV; row_major matrix matProj;
    float4 fogParams; float4 fogColor; float4 globalColor; float4 ambient;
    float4 lightDir0; float4 lightDir1; float4 lightColor0; float4 lightColor1;
    int fogEnable; int lightEnable; int alphaTest; float alphaRef;
    float forceLOD; float3 _pad;
};
struct VSOut { float4 pos:SV_POSITION; float2 uv:TEXCOORD0; float4 col:COLOR0; float fog:TEXCOORD1; };
Texture2D g_tex:register(t0); SamplerState g_smp:register(s0);
float4 main(VSOut i):SV_TARGET {
    float4 c = g_tex.SampleLevel(g_smp, i.uv, forceLOD) * i.col;
    if (alphaTest && c.a < alphaRef) discard;
    return lerp(fogColor, c, i.fog);
})HLSL";

// ============================================================
// Constant buffer layout (matches HLSL above, 288 bytes)
// ============================================================
struct alignas(16) CBData {
    XMMATRIX matMV;        // 64
    XMMATRIX matProj;      // 64
    float fogParams[4];    // 16
    float fogColor[4];     // 16
    float globalColor[4];  // 16
    float ambient[4];      // 16
    float lightDir0[4];    // 16
    float lightDir1[4];    // 16
    float lightColor0[4];  // 16
    float lightColor1[4];  // 16
    int   fogEnable;       // } 16
    int   lightEnable;     // }
    int   alphaTest;       // }
    float alphaRef;        // }
    float forceLOD;        // } 16
    float _pad[3];         // }
};
static_assert(sizeof(CBData) == 288, "CBData size mismatch");

// ============================================================
// Internal render state
// ============================================================
struct RenderState {
    float clearColor[4]    = {0,0,0,1};
    float globalColor[4]   = {1,1,1,1};
    float fogColor[4]      = {1,1,1,1};
    float fogNear          = 0.0f;
    float fogFar           = 100.0f;
    bool  fogEnable        = false;
    float ambient[4]       = {0.5f,0.5f,0.5f,1.0f};
    bool  lightEnable      = false;
    struct Light { bool en=false; float dir[4]={0,-1,0,0}; float col[4]={1,1,1,1}; } lights[2];
    bool  alphaTest        = false;
    float alphaRef         = 0.0f;
    bool  depthTest        = true;
    bool  depthWrite       = true;
    int   depthFunc        = D3D11_COMPARISON_LESS_EQUAL;
    bool  blendEnable      = false;
    int   blendSrc         = D3D11_BLEND_ONE;
    int   blendDst         = D3D11_BLEND_ZERO;
    bool  writeR=true, writeG=true, writeB=true, writeA=true;
    bool  cullEnable       = false;
    bool  cullCW           = false;
    int   forceLOD         = 0;
    C4JRender::eViewportType viewport = C4JRender::VIEWPORT_TYPE_FULLSCREEN;
};

// State cache keys
struct BlendKey {
    bool en; int src,dst; bool r,g,b,a;
    bool operator<(const BlendKey& o) const { return memcmp(this,&o,sizeof(*this))<0; }
};
struct DepthKey {
    bool test,write; int func;
    bool operator<(const DepthKey& o) const { return memcmp(this,&o,sizeof(*this))<0; }
};
struct RasterKey {
    bool cull,cw;
    bool operator<(const RasterKey& o) const { return memcmp(this,&o,sizeof(*this))<0; }
};

// ============================================================
// Draw command for command buffers
// ============================================================
struct DrawCmd {
    C4JRender::ePrimitiveType   prim;
    int                         count;
    std::vector<uint8_t>        vdata;
    C4JRender::eVertexType      vtype;
    C4JRender::ePixelShaderType pstype;
    RenderState                 state;
    XMMATRIX                    mv, proj;
};
struct CBufEntry {
    std::vector<DrawCmd> cmds;
    bool recording = false;
};

// ============================================================
// Module-level state (singleton)
// ============================================================
static ID3D11Device*            s_dev  = nullptr;
static ID3D11DeviceContext*     s_ctx  = nullptr;
static IDXGISwapChain*          s_swap = nullptr;
static ID3D11VertexShader*      s_vs   = nullptr;
static ID3D11PixelShader*       s_ps[C4JRender::PIXEL_SHADER_COUNT] = {};
static ID3D11InputLayout*       s_layout  = nullptr;
static ID3D11Buffer*            s_vb      = nullptr;  // dynamic VB
static ID3D11Buffer*            s_cb      = nullptr;  // constant buffer
static ID3D11SamplerState*      s_sampler = nullptr;
static ID3D11ShaderResourceView* s_whiteSRV = nullptr; // 1×1 white fallback texture
static UINT                     s_bbWidth = 1920, s_bbHeight = 1080;

// Matrix stacks (3 modes: 0=MODELVIEW, 1=PROJECTION, 2=TEXTURE)
static XMMATRIX s_matStack[3][64];
static int      s_matTop[3] = {};
static int      s_matMode   = 0;

// Render state and caches
static RenderState s_st;
static std::map<BlendKey,  ID3D11BlendState*>        s_blendCache;
static std::map<DepthKey,  ID3D11DepthStencilState*> s_depthCache;
static std::map<RasterKey, ID3D11RasterizerState*>   s_rasterCache;

// Texture pool
struct TexEntry { ID3D11Texture2D* tex; ID3D11ShaderResourceView* srv; bool used; int levels; };
static std::vector<TexEntry> s_textures;
static int  s_boundTexIdx  = -1;
static int  s_nextTexLevels = 1;

// Command buffers
static std::vector<CBufEntry> s_cbufs;
static int s_recordingCBuf = -1;

// Vertex conversion temp buffer
static std::vector<uint8_t> s_tempVerts;

// Suspended flag
static bool s_suspended = false;

// Screen-grab on next present
static bool s_doScreenGrab = false;

// ============================================================
// Helpers
// ============================================================

static ID3D11BlendState* GetOrCreateBlend(const BlendKey& k)
{
    auto it = s_blendCache.find(k);
    if (it != s_blendCache.end()) return it->second;
    D3D11_BLEND_DESC d = {};
    d.RenderTarget[0].BlendEnable           = k.en ? TRUE : FALSE;
    d.RenderTarget[0].SrcBlend              = (D3D11_BLEND)k.src;
    d.RenderTarget[0].DestBlend             = (D3D11_BLEND)k.dst;
    d.RenderTarget[0].BlendOp               = D3D11_BLEND_OP_ADD;
    d.RenderTarget[0].SrcBlendAlpha         = D3D11_BLEND_ONE;
    d.RenderTarget[0].DestBlendAlpha        = D3D11_BLEND_ZERO;
    d.RenderTarget[0].BlendOpAlpha          = D3D11_BLEND_OP_ADD;
    d.RenderTarget[0].RenderTargetWriteMask =
        (k.r ? D3D11_COLOR_WRITE_ENABLE_RED   : 0) |
        (k.g ? D3D11_COLOR_WRITE_ENABLE_GREEN : 0) |
        (k.b ? D3D11_COLOR_WRITE_ENABLE_BLUE  : 0) |
        (k.a ? D3D11_COLOR_WRITE_ENABLE_ALPHA : 0);
    ID3D11BlendState* bs = nullptr;
    s_dev->CreateBlendState(&d, &bs);
    return s_blendCache[k] = bs;
}

static ID3D11DepthStencilState* GetOrCreateDepth(const DepthKey& k)
{
    auto it = s_depthCache.find(k);
    if (it != s_depthCache.end()) return it->second;
    D3D11_DEPTH_STENCIL_DESC d = {};
    d.DepthEnable    = k.test  ? TRUE : FALSE;
    d.DepthWriteMask = k.write ? D3D11_DEPTH_WRITE_MASK_ALL : D3D11_DEPTH_WRITE_MASK_ZERO;
    d.DepthFunc      = (D3D11_COMPARISON_FUNC)k.func;
    d.StencilEnable  = FALSE;
    ID3D11DepthStencilState* ds = nullptr;
    s_dev->CreateDepthStencilState(&d, &ds);
    return s_depthCache[k] = ds;
}

static ID3D11RasterizerState* GetOrCreateRaster(const RasterKey& k)
{
    auto it = s_rasterCache.find(k);
    if (it != s_rasterCache.end()) return it->second;
    D3D11_RASTERIZER_DESC d = {};
    d.FillMode              = D3D11_FILL_SOLID;
    d.CullMode              = k.cull ? (k.cw ? D3D11_CULL_FRONT : D3D11_CULL_BACK)
                                     : D3D11_CULL_NONE;
    d.FrontCounterClockwise = FALSE; // D3D: front face = CW
    d.DepthClipEnable       = TRUE;
    d.ScissorEnable         = FALSE;
    d.MultisampleEnable     = FALSE;
    d.AntialiasedLineEnable = FALSE;
    ID3D11RasterizerState* rs = nullptr;
    s_dev->CreateRasterizerState(&d, &rs);
    return s_rasterCache[k] = rs;
}

// Upload constant buffer from current state + matrices
static void UpdateCB()
{
    if (!s_ctx || !s_cb) return;
    CBData cb = {};
    cb.matMV   = s_matStack[0][s_matTop[0]]; // GL_MODELVIEW
    cb.matProj = s_matStack[1][s_matTop[1]]; // GL_PROJECTION

    float fogP[4] = { s_st.fogNear, s_st.fogFar, 0, 0 };
    memcpy(cb.fogParams, fogP, 16);
    memcpy(cb.fogColor,    s_st.fogColor,    16);
    memcpy(cb.globalColor, s_st.globalColor, 16);
    memcpy(cb.ambient,     s_st.ambient,     16);
    memcpy(cb.lightDir0,   s_st.lights[0].dir, 16);
    memcpy(cb.lightDir1,   s_st.lights[1].dir, 16);
    memcpy(cb.lightColor0, s_st.lights[0].col, 16);
    memcpy(cb.lightColor1, s_st.lights[1].col, 16);
    cb.fogEnable    = s_st.fogEnable   ? 1 : 0;
    cb.lightEnable  = s_st.lightEnable ? 1 : 0;
    cb.alphaTest    = s_st.alphaTest   ? 1 : 0;
    cb.alphaRef     = s_st.alphaRef;
    cb.forceLOD     = (float)s_st.forceLOD;

    D3D11_MAPPED_SUBRESOURCE mapped;
    if (SUCCEEDED(s_ctx->Map(s_cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
    {
        memcpy(mapped.pData, &cb, sizeof(cb));
        s_ctx->Unmap(s_cb, 0);
    }
    s_ctx->VSSetConstantBuffers(0, 1, &s_cb);
    s_ctx->PSSetConstantBuffers(0, 1, &s_cb);
}

// Apply current D3D11 render state
static void ApplyState()
{
    // Blend
    BlendKey bk = { s_st.blendEnable, s_st.blendSrc, s_st.blendDst,
                    s_st.writeR, s_st.writeG, s_st.writeB, s_st.writeA };
    float bf[4] = {1,1,1,1};
    auto* bs = GetOrCreateBlend(bk);
    s_ctx->OMSetBlendState(bs, bf, 0xFFFFFFFF);

    // Depth-stencil
    DepthKey dk = { s_st.depthTest, s_st.depthWrite, s_st.depthFunc };
    s_ctx->OMSetDepthStencilState(GetOrCreateDepth(dk), 0);

    // Rasterizer
    RasterKey rk = { s_st.cullEnable, s_st.cullCW };
    s_ctx->RSSetState(GetOrCreateRaster(rk));

    // Viewport
    FLOAT w = (FLOAT)s_bbWidth, h = (FLOAT)s_bbHeight;
    D3D11_VIEWPORT vp = {};
    vp.MinDepth = 0.0f; vp.MaxDepth = 1.0f;
    switch (s_st.viewport)
    {
    default:
    case C4JRender::VIEWPORT_TYPE_FULLSCREEN:       vp.Width=w; vp.Height=h; break;
    case C4JRender::VIEWPORT_TYPE_SPLIT_TOP:        vp.Width=w; vp.Height=h/2; break;
    case C4JRender::VIEWPORT_TYPE_SPLIT_BOTTOM:     vp.TopLeftY=h/2; vp.Width=w; vp.Height=h/2; break;
    case C4JRender::VIEWPORT_TYPE_SPLIT_LEFT:       vp.Width=w/2; vp.Height=h; break;
    case C4JRender::VIEWPORT_TYPE_SPLIT_RIGHT:      vp.TopLeftX=w/2; vp.Width=w/2; vp.Height=h; break;
    case C4JRender::VIEWPORT_TYPE_QUADRANT_TOP_LEFT:    vp.Width=w/2; vp.Height=h/2; break;
    case C4JRender::VIEWPORT_TYPE_QUADRANT_TOP_RIGHT:   vp.TopLeftX=w/2; vp.Width=w/2; vp.Height=h/2; break;
    case C4JRender::VIEWPORT_TYPE_QUADRANT_BOTTOM_LEFT: vp.TopLeftY=h/2; vp.Width=w/2; vp.Height=h/2; break;
    case C4JRender::VIEWPORT_TYPE_QUADRANT_BOTTOM_RIGHT:vp.TopLeftX=w/2; vp.TopLeftY=h/2; vp.Width=w/2; vp.Height=h/2; break;
    }
    s_ctx->RSSetViewports(1, &vp);

    // Sampler + texture
    s_ctx->PSSetSamplers(0, 1, &s_sampler);
    ID3D11ShaderResourceView* srv = s_whiteSRV; // default: white 1×1
    if (s_boundTexIdx >= 0 && s_boundTexIdx < (int)s_textures.size() && s_textures[s_boundTexIdx].srv)
        srv = s_textures[s_boundTexIdx].srv;
    s_ctx->PSSetShaderResources(0, 1, &srv);
}

// Convert primitives to TRIANGLE_LIST and fill s_tempVerts.
// Returns number of output triangles * 3 vertices.
static int ConvertPrimitives(C4JRender::ePrimitiveType prim, int inCount,
                              const uint8_t* src, int vertStride)
{
    // For primitives already compatible, just copy
    if (prim == C4JRender::PRIMITIVE_TYPE_TRIANGLE_LIST ||
        prim == C4JRender::PRIMITIVE_TYPE_LINE_LIST ||
        prim == C4JRender::PRIMITIVE_TYPE_LINE_STRIP ||
        prim == C4JRender::PRIMITIVE_TYPE_TRIANGLE_STRIP)
    {
        s_tempVerts.assign(src, src + (size_t)inCount * vertStride);
        return inCount;
    }
    if (prim == C4JRender::PRIMITIVE_TYPE_QUAD_LIST)
    {
        // Each quad = 4 vertices → 2 triangles = 6 vertices
        int quadCount = inCount / 4;
        s_tempVerts.resize((size_t)quadCount * 6 * vertStride);
        uint8_t* dst = s_tempVerts.data();
        for (int q = 0; q < quadCount; ++q)
        {
            const uint8_t* v0 = src + (size_t)(q*4+0) * vertStride;
            const uint8_t* v1 = src + (size_t)(q*4+1) * vertStride;
            const uint8_t* v2 = src + (size_t)(q*4+2) * vertStride;
            const uint8_t* v3 = src + (size_t)(q*4+3) * vertStride;
            memcpy(dst, v0, vertStride); dst += vertStride;
            memcpy(dst, v1, vertStride); dst += vertStride;
            memcpy(dst, v2, vertStride); dst += vertStride;
            memcpy(dst, v0, vertStride); dst += vertStride;
            memcpy(dst, v2, vertStride); dst += vertStride;
            memcpy(dst, v3, vertStride); dst += vertStride;
        }
        return quadCount * 6;
    }
    if (prim == C4JRender::PRIMITIVE_TYPE_TRIANGLE_FAN)
    {
        // [0, i, i+1] for i = 1 .. N-2
        if (inCount < 3) { s_tempVerts.clear(); return 0; }
        int triCount = inCount - 2;
        s_tempVerts.resize((size_t)triCount * 3 * vertStride);
        uint8_t* dst = s_tempVerts.data();
        const uint8_t* v0 = src;
        for (int i = 1; i < inCount - 1; ++i)
        {
            memcpy(dst, v0, vertStride);                          dst += vertStride;
            memcpy(dst, src + (size_t)i     * vertStride, vertStride); dst += vertStride;
            memcpy(dst, src + (size_t)(i+1) * vertStride, vertStride); dst += vertStride;
        }
        return triCount * 3;
    }
    // Fallback
    s_tempVerts.assign(src, src + (size_t)inCount * vertStride);
    return inCount;
}

// Execute a single draw with the current state
static void ExecuteDraw(C4JRender::ePrimitiveType prim, int count,
                        const uint8_t* vdata, C4JRender::eVertexType vtype,
                        C4JRender::ePixelShaderType pstype)
{
    if (!s_ctx || !s_vb || !s_cb || !s_vs || !s_layout) return;

    // gdraw's ClearState() may have unbound our render targets — restore them.
    s_ctx->OMSetRenderTargets(1, &g_pRenderTargetView, g_pDepthStencilView);

    int stride = 32; // VERTEX_TYPE_PF3_TF2_CB4_NB4_XW1 = 32 bytes

    int outCount = ConvertPrimitives(prim, count, vdata, stride);
    if (outCount <= 0) return;

    // Upload vertex data to the dynamic VB
    size_t dataSize = (size_t)outCount * stride;
    D3D11_MAPPED_SUBRESOURCE mapped;
    if (FAILED(s_ctx->Map(s_vb, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
        return;
    memcpy(mapped.pData, s_tempVerts.data(), dataSize);
    s_ctx->Unmap(s_vb, 0);

    // Set shaders and layout
    s_ctx->VSSetShader(s_vs, nullptr, 0);
    int psIdx = (pstype >= 0 && pstype < C4JRender::PIXEL_SHADER_COUNT) ? pstype : 0;
    s_ctx->PSSetShader(s_ps[psIdx], nullptr, 0);
    s_ctx->IASetInputLayout(s_layout);

    // Set VB
    UINT strd = stride, offset = 0;
    s_ctx->IASetVertexBuffers(0, 1, &s_vb, &strd, &offset);

    // Set primitive topology
    D3D11_PRIMITIVE_TOPOLOGY topo = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
    switch (prim)
    {
    case C4JRender::PRIMITIVE_TYPE_TRIANGLE_STRIP: topo = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP; break;
    case C4JRender::PRIMITIVE_TYPE_LINE_LIST:      topo = D3D11_PRIMITIVE_TOPOLOGY_LINELIST;      break;
    case C4JRender::PRIMITIVE_TYPE_LINE_STRIP:     topo = D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP;     break;
    default:                                       topo = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;  break;
    }
    s_ctx->IASetPrimitiveTopology(topo);

    // Apply state, update CB, draw
    ApplyState();
    UpdateCB();
    s_ctx->Draw(outCount, 0);
}

// ============================================================
// C4JRender methods
// ============================================================

void C4JRender::Initialise(ID3D11Device* pDevice, IDXGISwapChain* pSwapChain)
{
    s_dev  = pDevice;
    s_swap = pSwapChain;
    s_ctx  = g_pImmediateContext;

    // Get backbuffer dimensions
    DXGI_SWAP_CHAIN_DESC scd = {};
    if (pSwapChain) { pSwapChain->GetDesc(&scd); s_bbWidth = scd.BufferDesc.Width; s_bbHeight = scd.BufferDesc.Height; }

    // Init matrix stacks to identity
    for (int m = 0; m < 3; ++m)
        for (int i = 0; i < 64; ++i)
            s_matStack[m][i] = XMMatrixIdentity();

    // Compile vertex shader
    ID3DBlob* vsBlob = nullptr, *errBlob = nullptr;
    if (FAILED(D3DCompile(s_vsSource, strlen(s_vsSource), "VS", nullptr, nullptr, "main",
                          "vs_5_0", 0, 0, &vsBlob, &errBlob)))
    {
        if (errBlob) { OutputDebugStringA((char*)errBlob->GetBufferPointer()); errBlob->Release(); }
        return;
    }
    pDevice->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &s_vs);

    // Create input layout
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,    0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,        0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR",    0, DXGI_FORMAT_R8G8B8A8_UNORM,      0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL",   0, DXGI_FORMAT_R8G8B8A8_SNORM,      0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    pDevice->CreateInputLayout(layout, 4, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), &s_layout);
    vsBlob->Release();

    // Compile pixel shaders
    const char* psSources[PIXEL_SHADER_COUNT] = { s_psStdSource, s_psStdSource, s_psLodSource };
    for (int i = 0; i < PIXEL_SHADER_COUNT; ++i)
    {
        ID3DBlob* psBlob = nullptr;
        if (SUCCEEDED(D3DCompile(psSources[i], strlen(psSources[i]), "PS", nullptr, nullptr,
                                 "main", "ps_5_0", 0, 0, &psBlob, &errBlob)))
        {
            pDevice->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &s_ps[i]);
            psBlob->Release();
        }
        else if (errBlob) { OutputDebugStringA((char*)errBlob->GetBufferPointer()); errBlob->Release(); errBlob=nullptr; }
    }

    // Dynamic vertex buffer (4 MB)
    D3D11_BUFFER_DESC vbd = {};
    vbd.ByteWidth      = 4 * 1024 * 1024;
    vbd.Usage          = D3D11_USAGE_DYNAMIC;
    vbd.BindFlags      = D3D11_BIND_VERTEX_BUFFER;
    vbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    pDevice->CreateBuffer(&vbd, nullptr, &s_vb);

    // Constant buffer (288 bytes)
    D3D11_BUFFER_DESC cbd = {};
    cbd.ByteWidth      = sizeof(CBData);
    cbd.Usage          = D3D11_USAGE_DYNAMIC;
    cbd.BindFlags      = D3D11_BIND_CONSTANT_BUFFER;
    cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    pDevice->CreateBuffer(&cbd, nullptr, &s_cb);

    // Default sampler (bilinear, wrap)
    D3D11_SAMPLER_DESC sd = {};
    sd.Filter         = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sd.AddressU       = D3D11_TEXTURE_ADDRESS_WRAP;
    sd.AddressV       = D3D11_TEXTURE_ADDRESS_WRAP;
    sd.AddressW       = D3D11_TEXTURE_ADDRESS_WRAP;
    sd.MaxAnisotropy  = 1;
    sd.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
    sd.MaxLOD         = D3D11_FLOAT32_MAX;
    pDevice->CreateSamplerState(&sd, &s_sampler);

    // 1×1 white fallback texture
    D3D11_TEXTURE2D_DESC td = {};
    td.Width=1; td.Height=1; td.MipLevels=1; td.ArraySize=1;
    td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count=1; td.Usage=D3D11_USAGE_IMMUTABLE;
    td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    uint32_t white = 0xFFFFFFFF;
    D3D11_SUBRESOURCE_DATA srd = { &white, 4, 4 };
    ID3D11Texture2D* whiteTex = nullptr;
    if (SUCCEEDED(pDevice->CreateTexture2D(&td, &srd, &whiteTex)))
    {
        pDevice->CreateShaderResourceView(whiteTex, nullptr, &s_whiteSRV);
        whiteTex->Release();
    }
}

void C4JRender::InitialiseContext()
{
    // Using the shared immediate context — nothing extra needed
    s_ctx = g_pImmediateContext;
}

void C4JRender::StartFrame()
{
    if (!s_ctx) return;
    // Re-bind our render targets (Iggy UI may have changed them)
    s_ctx->OMSetRenderTargets(1, &g_pRenderTargetView, g_pDepthStencilView);
    // Default fullscreen viewport
    D3D11_VIEWPORT vp = { 0,0,(FLOAT)s_bbWidth,(FLOAT)s_bbHeight,0,1 };
    s_ctx->RSSetViewports(1, &vp);
}

void C4JRender::Tick() {}

void C4JRender::UpdateGamma(unsigned short) {}

void C4JRender::Present()
{
    // SyncInterval=0: no VSync blocking — avoids indefinite hang on GPU TDR
    if (s_swap) s_swap->Present(0, 0);
}

void C4JRender::Clear(int flags, D3D11_RECT* /*pRect*/)
{
    if (!s_ctx) return;
    if (flags & CLEAR_COLOUR_FLAG)
        s_ctx->ClearRenderTargetView(g_pRenderTargetView, s_st.clearColor);
    if (flags & CLEAR_DEPTH_FLAG)
        s_ctx->ClearDepthStencilView(g_pDepthStencilView,
                                      D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
}

void C4JRender::SetClearColour(const float rgba[4])
{
    memcpy(s_st.clearColor, rgba, 16);
}

bool C4JRender::IsWidescreen() { return true; }
bool C4JRender::IsHiDef()      { return true; }

void C4JRender::DoScreenGrabOnNextPresent() { s_doScreenGrab = true; }
void C4JRender::CaptureThumbnail(ImageFileBuffer*) {}
void C4JRender::CaptureScreen(ImageFileBuffer*, XSOCIAL_PREVIEWIMAGE*) {}
void C4JRender::BeginConditionalSurvey(int)   {}
void C4JRender::EndConditionalSurvey()        {}
void C4JRender::BeginConditionalRendering(int){}
void C4JRender::EndConditionalRendering()     {}

// ============================================================
// Matrix stack
// ============================================================

void C4JRender::MatrixMode(int type)
{
    if (type >= 0 && type < 3) s_matMode = type;
}

void C4JRender::MatrixSetIdentity()
{
    s_matStack[s_matMode][s_matTop[s_matMode]] = XMMatrixIdentity();
}

void C4JRender::MatrixPush()
{
    int& top = s_matTop[s_matMode];
    if (top < 63) { s_matStack[s_matMode][top+1] = s_matStack[s_matMode][top]; ++top; }
}

void C4JRender::MatrixPop()
{
    if (s_matTop[s_matMode] > 0) --s_matTop[s_matMode];
}

void C4JRender::MatrixTranslate(float x, float y, float z)
{
    XMMATRIX& m = s_matStack[s_matMode][s_matTop[s_matMode]];
    m = XMMatrixMultiply(m, XMMatrixTranslation(x, y, z));
}

void C4JRender::MatrixRotate(float angle, float x, float y, float z)
{
    XMVECTOR axis = XMVectorSet(x, y, z, 0);
    XMMATRIX& m = s_matStack[s_matMode][s_matTop[s_matMode]];
    m = XMMatrixMultiply(m, XMMatrixRotationAxis(axis, XMConvertToRadians(angle)));
}

void C4JRender::MatrixScale(float x, float y, float z)
{
    XMMATRIX& m = s_matStack[s_matMode][s_matTop[s_matMode]];
    m = XMMatrixMultiply(m, XMMatrixScaling(x, y, z));
}

void C4JRender::MatrixPerspective(float fovy, float aspect, float zNear, float zFar)
{
    XMMATRIX& m = s_matStack[s_matMode][s_matTop[s_matMode]];
    m = XMMatrixMultiply(m, XMMatrixPerspectiveFovRH(XMConvertToRadians(fovy), aspect, zNear, zFar));
}

void C4JRender::MatrixOrthogonal(float left, float right, float bottom, float top, float zNear, float zFar)
{
    XMMATRIX& m = s_matStack[s_matMode][s_matTop[s_matMode]];
    m = XMMatrixMultiply(m, XMMatrixOrthographicOffCenterRH(left, right, bottom, top, zNear, zFar));
}

void C4JRender::MatrixMult(float* mat)
{
    XMMATRIX ext;
    memcpy(&ext, mat, sizeof(XMMATRIX));
    XMMATRIX& m = s_matStack[s_matMode][s_matTop[s_matMode]];
    m = XMMatrixMultiply(m, ext);
}

const float* C4JRender::MatrixGet(int type)
{
    if (type < 0 || type > 2) type = 0;
    return reinterpret_cast<const float*>(&s_matStack[type][s_matTop[type]]);
}

void C4JRender::Set_matrixDirty() {}

// ============================================================
// Vertex drawing
// ============================================================

void C4JRender::DrawVertices(ePrimitiveType prim, int count, void* dataIn,
                              eVertexType /*vType*/, ePixelShaderType psType)
{
    if (!dataIn || count <= 0 || !s_ctx) return;

    if (s_recordingCBuf >= 0 && s_recordingCBuf < (int)s_cbufs.size())
    {
        // Recording into a command buffer — store a snapshot
        DrawCmd cmd;
        cmd.prim   = prim;
        cmd.count  = count;
        cmd.vtype  = VERTEX_TYPE_PF3_TF2_CB4_NB4_XW1;
        cmd.pstype = psType;
        cmd.state  = s_st;
        cmd.mv     = s_matStack[0][s_matTop[0]];
        cmd.proj   = s_matStack[1][s_matTop[1]];
        size_t bytes = (size_t)count * 32;
        cmd.vdata.assign((uint8_t*)dataIn, (uint8_t*)dataIn + bytes);
        s_cbufs[s_recordingCBuf].cmds.push_back(std::move(cmd));
        return;
    }

    ExecuteDraw(prim, count, (const uint8_t*)dataIn, VERTEX_TYPE_PF3_TF2_CB4_NB4_XW1, psType);
}

void C4JRender::DrawVertexBuffer(ePrimitiveType prim, int count, ID3D11Buffer* buffer,
                                  eVertexType /*vType*/, ePixelShaderType psType)
{
    if (!buffer || count <= 0 || !s_ctx) return;
    UINT stride = 32, offset = 0;
    s_ctx->IASetVertexBuffers(0, 1, &buffer, &stride, &offset);
    s_ctx->IASetInputLayout(s_layout);
    s_ctx->VSSetShader(s_vs, nullptr, 0);
    int psIdx = (psType >= 0 && psType < PIXEL_SHADER_COUNT) ? psType : 0;
    s_ctx->PSSetShader(s_ps[psIdx], nullptr, 0);

    D3D11_PRIMITIVE_TOPOLOGY topo = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
    if (prim == PRIMITIVE_TYPE_TRIANGLE_STRIP) topo = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
    if (prim == PRIMITIVE_TYPE_LINE_LIST)      topo = D3D11_PRIMITIVE_TOPOLOGY_LINELIST;
    s_ctx->IASetPrimitiveTopology(topo);

    ApplyState();
    UpdateCB();
    s_ctx->Draw(count, 0);
}

// ============================================================
// Command buffers
// ============================================================

void C4JRender::CBuffLockStaticCreations() {}

int C4JRender::CBuffCreate(int count)
{
    int first = (int)s_cbufs.size();
    s_cbufs.resize(first + count);
    return first;
}

void C4JRender::CBuffDelete(int first, int count)
{
    for (int i = first; i < first + count && i < (int)s_cbufs.size(); ++i)
        s_cbufs[i].cmds.clear();
}

void C4JRender::CBuffStart(int index, bool full)
{
    if (index < 0 || index >= (int)s_cbufs.size()) return;
    if (full) s_cbufs[index].cmds.clear();
    s_cbufs[index].recording = true;
    s_recordingCBuf = index;
}

void C4JRender::CBuffClear(int index)
{
    if (index >= 0 && index < (int)s_cbufs.size())
        s_cbufs[index].cmds.clear();
}

int C4JRender::CBuffSize(int index)
{
    if (index < 0) return 0; // "immediate mode"
    if (index >= (int)s_cbufs.size()) return 0;
    return (int)s_cbufs[index].cmds.size();
}

void C4JRender::CBuffEnd()
{
    if (s_recordingCBuf >= 0 && s_recordingCBuf < (int)s_cbufs.size())
        s_cbufs[s_recordingCBuf].recording = false;
    s_recordingCBuf = -1;
}

bool C4JRender::CBuffCall(int index, bool /*full*/)
{
    if (index < 0 || index >= (int)s_cbufs.size()) return false;
    // Save current matrices and state
    XMMATRIX savedMV   = s_matStack[0][s_matTop[0]];
    XMMATRIX savedProj = s_matStack[1][s_matTop[1]];
    RenderState savedState = s_st;

    for (auto& cmd : s_cbufs[index].cmds)
    {
        s_matStack[0][s_matTop[0]] = cmd.mv;
        s_matStack[1][s_matTop[1]] = cmd.proj;
        s_st = cmd.state;
        ExecuteDraw(cmd.prim, cmd.count, cmd.vdata.data(),
                    cmd.vtype, cmd.pstype);
    }

    // Restore
    s_matStack[0][s_matTop[0]] = savedMV;
    s_matStack[1][s_matTop[1]] = savedProj;
    s_st = savedState;
    return !s_cbufs[index].cmds.empty();
}

void C4JRender::CBuffTick()           {}
void C4JRender::CBuffDeferredModeStart() {}
void C4JRender::CBuffDeferredModeEnd()   {}

// ============================================================
// Texture management
// ============================================================

int C4JRender::TextureCreate()
{
    // Find a free slot
    for (int i = 0; i < (int)s_textures.size(); ++i)
        if (!s_textures[i].used) { s_textures[i].used=true; s_textures[i].levels=1; return i; }
    s_textures.push_back({nullptr, nullptr, true, 1});
    return (int)s_textures.size() - 1;
}

void C4JRender::TextureFree(int idx)
{
    if (idx < 0 || idx >= (int)s_textures.size()) return;
    auto& te = s_textures[idx];
    if (te.srv) { te.srv->Release(); te.srv = nullptr; }
    if (te.tex) { te.tex->Release(); te.tex = nullptr; }
    te.used   = false;
    te.levels = 1;
    if (s_boundTexIdx == idx) s_boundTexIdx = -1;
}

void C4JRender::TextureBind(int idx)       { s_boundTexIdx = idx; }
void C4JRender::TextureBindVertex(int idx)
{
    // Bind to VS texture slot 1
    ID3D11ShaderResourceView* srv = nullptr;
    if (idx >= 0 && idx < (int)s_textures.size()) srv = s_textures[idx].srv;
    if (s_ctx) s_ctx->VSSetShaderResources(1, 1, &srv);
}

void C4JRender::TextureSetTextureLevels(int levels) { s_nextTexLevels = (levels > 0) ? levels : 1; }
int  C4JRender::TextureGetTextureLevels()           { return s_nextTexLevels; }

void C4JRender::TextureData(int width, int height, void* data, int level, eTextureFormat /*format*/)
{
    if (s_boundTexIdx < 0 || s_boundTexIdx >= (int)s_textures.size()) return;
    auto& te = s_textures[s_boundTexIdx];

    if (level == 0)
    {
        // (Re)create the texture
        if (te.srv) { te.srv->Release(); te.srv = nullptr; }
        if (te.tex) { te.tex->Release(); te.tex = nullptr; }

        int mips = s_nextTexLevels;
        te.levels = mips;

        D3D11_TEXTURE2D_DESC td = {};
        td.Width          = width;
        td.Height         = height;
        td.MipLevels      = mips;
        td.ArraySize      = 1;
        td.Format         = DXGI_FORMAT_R8G8B8A8_UNORM;
        td.SampleDesc.Count = 1;
        td.Usage          = D3D11_USAGE_DEFAULT;
        td.BindFlags      = D3D11_BIND_SHADER_RESOURCE;
        td.CPUAccessFlags = 0;

        // Always create without initial data: D3D11 expects pInitialData[0..MipLevels-1]
        // but we upload level-by-level via UpdateSubresource to avoid stack-buffer overread.
        s_dev->CreateTexture2D(&td, nullptr, &te.tex);

        if (te.tex)
        {
            D3D11_SHADER_RESOURCE_VIEW_DESC srvd = {};
            srvd.Format              = DXGI_FORMAT_R8G8B8A8_UNORM;
            srvd.ViewDimension       = D3D11_SRV_DIMENSION_TEXTURE2D;
            srvd.Texture2D.MipLevels = mips;
            s_dev->CreateShaderResourceView(te.tex, &srvd, &te.srv);

            // Upload level 0 immediately
            if (data)
                s_ctx->UpdateSubresource(te.tex, 0, nullptr, data, (UINT)(width * 4), 0);
        }
    }
    else if (te.tex && data)
    {
        // Upload mip level > 0
        s_ctx->UpdateSubresource(te.tex, level, nullptr, data, (UINT)(width * 4), 0);
    }
}

void C4JRender::TextureDataUpdate(int xoffset, int yoffset, int width, int height, void* data, int level)
{
    if (s_boundTexIdx < 0 || s_boundTexIdx >= (int)s_textures.size()) return;
    auto& te = s_textures[s_boundTexIdx];
    if (!te.tex || !data) return;
    D3D11_BOX box = { (UINT)xoffset, (UINT)yoffset, 0,
                      (UINT)(xoffset+width), (UINT)(yoffset+height), 1 };
    s_ctx->UpdateSubresource(te.tex, level, &box, data, width * 4, 0);
}

void C4JRender::TextureSetParam(int /*param*/, int /*value*/) {}
void C4JRender::TextureDynamicUpdateStart() {}
void C4JRender::TextureDynamicUpdateEnd()   {}
void C4JRender::TextureGetStats()           {}

ID3D11ShaderResourceView* C4JRender::TextureGetTexture(int idx)
{
    if (idx >= 0 && idx < (int)s_textures.size() && s_textures[idx].srv)
        return s_textures[idx].srv;
    return s_whiteSRV; // Fallback: jamais null (getSubstitutionTexture déréférence sans vérif)
}

// ============================================================
// LoadTextureData / SaveTextureData (WIC)
// ============================================================

static IWICImagingFactory* GetWICFactory()
{
    static IWICImagingFactory* s_factory = nullptr;
    if (!s_factory)
        CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                         IID_PPV_ARGS(&s_factory));
    return s_factory;
}

static HRESULT DecodeWIC(IWICBitmapSource* src, D3DXIMAGE_INFO* info, int** ppOut)
{
    IWICBitmapSource* converted = nullptr;
    HRESULT hr = WICConvertBitmapSource(GUID_WICPixelFormat32bppRGBA, src, &converted);
    if (FAILED(hr)) return hr;

    UINT w, h;
    converted->GetSize(&w, &h);
    if (info) { info->Width = (int)w; info->Height = (int)h; }

    UINT stride = w * 4;
    UINT total  = stride * h;
    int* pData = (int*)malloc(total);
    hr = converted->CopyPixels(nullptr, stride, total, (BYTE*)pData);
    converted->Release();
    if (FAILED(hr)) { free(pData); return hr; }

    *ppOut = pData;
    return S_OK;
}

HRESULT C4JRender::LoadTextureData(const char* szFilename, D3DXIMAGE_INFO* pSrcInfo, int** ppDataOut)
{
    IWICImagingFactory* fac = GetWICFactory();
    if (!fac) return E_FAIL;

    // Convert filename to wide
    wchar_t wpath[MAX_PATH];
    MultiByteToWideChar(CP_UTF8, 0, szFilename, -1, wpath, MAX_PATH);

    IWICBitmapDecoder* dec = nullptr;
    HRESULT hr = fac->CreateDecoderFromFilename(wpath, nullptr, GENERIC_READ,
                                                 WICDecodeMetadataCacheOnDemand, &dec);
    if (FAILED(hr)) return hr;

    IWICBitmapFrameDecode* frame = nullptr;
    hr = dec->GetFrame(0, &frame);
    dec->Release();
    if (FAILED(hr)) return hr;

    hr = DecodeWIC(frame, pSrcInfo, ppDataOut);
    frame->Release();
    return hr;
}

HRESULT C4JRender::LoadTextureData(BYTE* pbData, DWORD dwBytes, D3DXIMAGE_INFO* pSrcInfo, int** ppDataOut)
{
    IWICImagingFactory* fac = GetWICFactory();
    if (!fac) return E_FAIL;

    IWICStream* stream = nullptr;
    fac->CreateStream(&stream);
    stream->InitializeFromMemory(pbData, dwBytes);

    IWICBitmapDecoder* dec = nullptr;
    HRESULT hr = fac->CreateDecoderFromStream(stream, nullptr,
                                               WICDecodeMetadataCacheOnDemand, &dec);
    stream->Release();
    if (FAILED(hr)) return hr;

    IWICBitmapFrameDecode* frame = nullptr;
    hr = dec->GetFrame(0, &frame);
    dec->Release();
    if (FAILED(hr)) return hr;

    hr = DecodeWIC(frame, pSrcInfo, ppDataOut);
    frame->Release();
    return hr;
}

HRESULT C4JRender::SaveTextureData(const char* /*szFilename*/, D3DXIMAGE_INFO* /*pSrcInfo*/, int* /*ppDataOut*/)
{
    return E_FAIL; // Not implemented
}

HRESULT C4JRender::SaveTextureDataToMemory(void* pOutput, int outputCapacity, int* outputLength,
                                            int width, int height, int* ppDataIn)
{
    if (!pOutput || !ppDataIn || outputCapacity <= 0) return E_INVALIDARG;

    IWICImagingFactory* fac = GetWICFactory();
    if (!fac) return E_FAIL;

    // Encode as PNG to an in-memory stream
    IWICStream* wicStream = nullptr;
    fac->CreateStream(&wicStream);
    wicStream->InitializeFromMemory((BYTE*)pOutput, (DWORD)outputCapacity);

    IWICBitmapEncoder* enc = nullptr;
    HRESULT hr = fac->CreateEncoder(GUID_ContainerFormatPng, nullptr, &enc);
    if (FAILED(hr)) { wicStream->Release(); return hr; }

    enc->Initialize(wicStream, WICBitmapEncoderNoCache);

    IWICBitmapFrameEncode* frame = nullptr;
    IPropertyBag2* props = nullptr;
    enc->CreateNewFrame(&frame, &props);
    frame->Initialize(props);
    frame->SetSize(width, height);

    WICPixelFormatGUID fmt = GUID_WICPixelFormat32bppRGBA;
    frame->SetPixelFormat(&fmt);
    frame->WritePixels(height, width*4, width*height*4, (BYTE*)ppDataIn);
    frame->Commit();
    enc->Commit();

    ULARGE_INTEGER pos;
    LARGE_INTEGER seek = {};
    wicStream->Seek(seek, STREAM_SEEK_CUR, &pos);
    if (outputLength) *outputLength = (int)pos.QuadPart;

    frame->Release();
    if (props) props->Release();
    enc->Release();
    wicStream->Release();
    return S_OK;
}

// ============================================================
// State setters
// ============================================================

void C4JRender::StateSetColour(float r, float g, float b, float a)
{
    s_st.globalColor[0]=r; s_st.globalColor[1]=g; s_st.globalColor[2]=b; s_st.globalColor[3]=a;
}
void C4JRender::StateSetDepthMask(bool en)      { s_st.depthWrite = en; }
void C4JRender::StateSetBlendEnable(bool en)    { s_st.blendEnable = en; }
void C4JRender::StateSetBlendFunc(int src, int dst) { s_st.blendSrc = src; s_st.blendDst = dst; }
void C4JRender::StateSetBlendFactor(unsigned int) {}
void C4JRender::StateSetAlphaFunc(int /*func*/, float param) { s_st.alphaRef = param; }
void C4JRender::StateSetDepthFunc(int func)     { s_st.depthFunc = func; }
void C4JRender::StateSetFaceCull(bool en)       { s_st.cullEnable = en; }
void C4JRender::StateSetFaceCullCW(bool cw)     { s_st.cullCW = cw; }
void C4JRender::StateSetLineWidth(float)        {}
void C4JRender::StateSetWriteEnable(bool r, bool g, bool b, bool a)
{ s_st.writeR=r; s_st.writeG=g; s_st.writeB=b; s_st.writeA=a; }
void C4JRender::StateSetDepthTestEnable(bool en)  { s_st.depthTest = en; }
void C4JRender::StateSetAlphaTestEnable(bool en)  { s_st.alphaTest = en; }
void C4JRender::StateSetDepthSlopeAndBias(float, float) {}
void C4JRender::StateSetFogEnable(bool en)        { s_st.fogEnable = en; }
void C4JRender::StateSetFogMode(int)              {}
void C4JRender::StateSetFogNearDistance(float d)  { s_st.fogNear = d; }
void C4JRender::StateSetFogFarDistance(float d)   { s_st.fogFar  = d; }
void C4JRender::StateSetFogDensity(float)         {}
void C4JRender::StateSetFogColour(float r, float g, float b)
{ s_st.fogColor[0]=r; s_st.fogColor[1]=g; s_st.fogColor[2]=b; s_st.fogColor[3]=1; }
void C4JRender::StateSetLightingEnable(bool en)   { s_st.lightEnable = en; }
void C4JRender::StateSetVertexTextureUV(float, float) {}
void C4JRender::StateSetLightColour(int light, float r, float g, float b)
{
    if (light>=0 && light<2) { s_st.lights[light].col[0]=r; s_st.lights[light].col[1]=g; s_st.lights[light].col[2]=b; }
}
void C4JRender::StateSetLightAmbientColour(float r, float g, float b)
{ s_st.ambient[0]=r; s_st.ambient[1]=g; s_st.ambient[2]=b; }
void C4JRender::StateSetLightDirection(int light, float x, float y, float z)
{
    if (light>=0 && light<2) { s_st.lights[light].dir[0]=x; s_st.lights[light].dir[1]=y; s_st.lights[light].dir[2]=z; }
}
void C4JRender::StateSetLightEnable(int light, bool en)
{ if (light>=0 && light<2) s_st.lights[light].en = en; }
void C4JRender::StateSetViewport(eViewportType vt) { s_st.viewport = vt; }
void C4JRender::StateSetEnableViewportClipPlanes(bool) {}
void C4JRender::StateSetTexGenCol(int, float, float, float, float, bool) {}
void C4JRender::StateSetStencil(int Function, uint8_t, uint8_t, uint8_t) {}
void C4JRender::StateSetForceLOD(int lod) { s_st.forceLOD = lod; }

// ============================================================
// Event tracking / PLM
// ============================================================

void C4JRender::BeginEvent(LPCWSTR) {}
void C4JRender::EndEvent()          {}
void C4JRender::Suspend()           { s_suspended = true; }
bool C4JRender::Suspended()         { return s_suspended; }
void C4JRender::Resume()            { s_suspended = false; }

// Global singleton
C4JRender RenderManager;
