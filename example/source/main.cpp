/*
** dksc Nintendo Switch test app
** Compiles GLSL shaders at runtime with dksc and renders a spinning textured cube.
*/

#include "SampleFramework/CApplication.h"
#include "SampleFramework/CCmdMemRing.h"
#include "SampleFramework/CDescriptorSet.h"
#include "SampleFramework/CMemPool.h"

#include <dksc/dksc.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <string>

#define GLM_FORCE_DEFAULT_ALIGNED_GENTYPES
#define GLM_FORCE_INTRINSICS
#include <glm/gtc/matrix_transform.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include "rika_texture.h"
#include "reflection_dump.h"

namespace
{

constexpr char const* VertexShaderPath = "romfs:/shaders/cube_vsh.glsl";
constexpr char const* FragmentShaderPath = "romfs:/shaders/cube_fsh.glsl";

constexpr uint32_t TextureWidth = 512;
constexpr uint32_t TextureHeight = 512;

struct Vertex
{
    float position[3];
    float normal[3];
    float texCoord[2];
};

constexpr std::array<Vertex, 24> CubeVertexData = { {
    // +X face
    { { +1.0f, +1.0f, +1.0f }, { +1.0f,  0.0f,  0.0f }, { 0.0f, 0.0f } },
    { { +1.0f, -1.0f, +1.0f }, { +1.0f,  0.0f,  0.0f }, { 0.0f, 1.0f } },
    { { +1.0f, -1.0f, -1.0f }, { +1.0f,  0.0f,  0.0f }, { 1.0f, 1.0f } },
    { { +1.0f, +1.0f, -1.0f }, { +1.0f,  0.0f,  0.0f }, { 1.0f, 0.0f } },

    // -X face
    { { -1.0f, +1.0f, -1.0f }, { -1.0f,  0.0f,  0.0f }, { 0.0f, 0.0f } },
    { { -1.0f, -1.0f, -1.0f }, { -1.0f,  0.0f,  0.0f }, { 0.0f, 1.0f } },
    { { -1.0f, -1.0f, +1.0f }, { -1.0f,  0.0f,  0.0f }, { 1.0f, 1.0f } },
    { { -1.0f, +1.0f, +1.0f }, { -1.0f,  0.0f,  0.0f }, { 1.0f, 0.0f } },

    // +Y face
    { { -1.0f, +1.0f, -1.0f }, {  0.0f, +1.0f,  0.0f }, { 0.0f, 0.0f } },
    { { -1.0f, +1.0f, +1.0f }, {  0.0f, +1.0f,  0.0f }, { 0.0f, 1.0f } },
    { { +1.0f, +1.0f, +1.0f }, {  0.0f, +1.0f,  0.0f }, { 1.0f, 1.0f } },
    { { +1.0f, +1.0f, -1.0f }, {  0.0f, +1.0f,  0.0f }, { 1.0f, 0.0f } },

    // -Y face
    { { -1.0f, -1.0f, +1.0f }, {  0.0f, -1.0f,  0.0f }, { 0.0f, 0.0f } },
    { { -1.0f, -1.0f, -1.0f }, {  0.0f, -1.0f,  0.0f }, { 0.0f, 1.0f } },
    { { +1.0f, -1.0f, -1.0f }, {  0.0f, -1.0f,  0.0f }, { 1.0f, 1.0f } },
    { { +1.0f, -1.0f, +1.0f }, {  0.0f, -1.0f,  0.0f }, { 1.0f, 0.0f } },

    // +Z face
    { { -1.0f, +1.0f, +1.0f }, {  0.0f,  0.0f, +1.0f }, { 0.0f, 0.0f } },
    { { -1.0f, -1.0f, +1.0f }, {  0.0f,  0.0f, +1.0f }, { 0.0f, 1.0f } },
    { { +1.0f, -1.0f, +1.0f }, {  0.0f,  0.0f, +1.0f }, { 1.0f, 1.0f } },
    { { +1.0f, +1.0f, +1.0f }, {  0.0f,  0.0f, +1.0f }, { 1.0f, 0.0f } },

    // -Z face
    { { +1.0f, +1.0f, -1.0f }, {  0.0f,  0.0f, -1.0f }, { 0.0f, 0.0f } },
    { { +1.0f, -1.0f, -1.0f }, {  0.0f,  0.0f, -1.0f }, { 0.0f, 1.0f } },
    { { -1.0f, -1.0f, -1.0f }, {  0.0f,  0.0f, -1.0f }, { 1.0f, 1.0f } },
    { { -1.0f, +1.0f, -1.0f }, {  0.0f,  0.0f, -1.0f }, { 1.0f, 0.0f } },
} };

constexpr std::array<DkVtxAttribState, 3> VertexAttribState = {
    DkVtxAttribState{ 0, 0, offsetof(Vertex, position), DkVtxAttribSize_3x32, DkVtxAttribType_Float, 0 },
    DkVtxAttribState{ 0, 0, offsetof(Vertex, normal), DkVtxAttribSize_3x32, DkVtxAttribType_Float, 0 },
    DkVtxAttribState{ 0, 0, offsetof(Vertex, texCoord), DkVtxAttribSize_2x32, DkVtxAttribType_Float, 0 },
};

constexpr std::array<DkVtxBufferState, 1> VertexBufferState = {
    DkVtxBufferState{ sizeof(Vertex), 0 },
};

struct Transformation
{
    glm::mat4 model;
    glm::mat4 viewProj;
};

static_assert(sizeof(Vertex) == 32, "Vertex layout must match the attribute state");
static_assert(sizeof(Transformation) == 128, "UBO layout must match the std140 shader block");

[[noreturn]] void fatal_error()
{
    diagAbortWithResult(MAKERESULT(Module_Libnx, LibnxError_OutOfMemory));
    std::abort();
}

bool read_text_file(char const* path, std::string& out)
{
    FILE* file = fopen(path, "rb");
    if (!file)
    {
        printf("Could not open %s\n", path);
        return false;
    }

    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    if (size <= 0)
    {
        fclose(file);
        printf("Empty or unreadable shader source: %s\n", path);
        return false;
    }

    rewind(file);
    out.resize(static_cast<size_t>(size));
    bool readOk = fread(out.data(), 1, out.size(), file) == out.size();
    fclose(file);

    if (!readOk)
        printf("Failed to read shader source: %s\n", path);
    return readOk;
}

void print_diagnostics(char const* label, dksc::Diagnostics const& diagnostics)
{
    if (!diagnostics.isValid())
        return;

    for (size_t i = 0; i < diagnostics.getCount(); i++)
    {
        DkscDiagnostic const& diagnostic = diagnostics.getData()[i];
        printf("dksc %s %s: %s\n", label,
            diagnostic.severity == DkscDiagnosticSeverity_Error ? "error" : "warning",
            diagnostic.message);
    }
}

bool compile_shaders(dksc::Shader& vertexShader, dksc::Shader& fragmentShader)
{
    dksc::CompilerMaker maker;
    dksc::Compiler compiler = maker.create();
    if (!compiler.isValid())
    {
        printf("dksc compiler session creation failed\n");
        return false;
    }

    std::string source;
    if (!read_text_file(VertexShaderPath, source))
        return false;

    dksc::CompileRequest vertexRequest;
    vertexRequest.setStage(DkscStage_Vertex).setSource(source.data(), source.size());

    dksc::Diagnostics vertexDiagnostics;
    DkscResult vertexResult = compiler.compile(vertexRequest, vertexShader, &vertexDiagnostics);
    print_diagnostics("vertex", vertexDiagnostics);
    if (vertexResult != DkscResult_Success)
    {
        printf("dksc vertex shader compilation failed (result %d)\n", int(vertexResult));
        return false;
    }

    if (!read_text_file(FragmentShaderPath, source))
        return false;

    dksc::CompileRequest fragmentRequest;
    fragmentRequest.setStage(DkscStage_Fragment).setSource(source.data(), source.size());

    dksc::Diagnostics fragmentDiagnostics;
    DkscResult fragmentResult = compiler.compile(fragmentRequest, fragmentShader, &fragmentDiagnostics);
    print_diagnostics("fragment", fragmentDiagnostics);
    if (fragmentResult != DkscResult_Success)
    {
        printf("dksc fragment shader compilation failed (result %d)\n", int(fragmentResult));
        return false;
    }

    return true;
}

bool wait_for_button(u64 buttonMask)
{
    PadState pad;
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&pad);

    while (appletMainLoop())
    {
        padUpdate(&pad);
        if (padGetButtonsDown(&pad) & buttonMask)
            return true;
        consoleUpdate(nullptr);
        svcSleepThread(16'000'000ULL);
    }
    return false;
}

}

class DkscCubeApp final : public CApplication
{
    static constexpr unsigned NumFramebuffers = 2;
    static constexpr unsigned StaticCmdSize = 0x10000;
    static constexpr unsigned DynamicCmdSize = 0x10000;

    PadState m_pad;

    dk::UniqueDevice m_device;
    dk::UniqueQueue m_queue;

    std::optional<CMemPool> m_poolImages;
    std::optional<CMemPool> m_poolCode;
    std::optional<CMemPool> m_poolData;

    dk::UniqueCmdBuf m_cmdbuf;
    dk::UniqueCmdBuf m_dyncmd;
    CCmdMemRing<NumFramebuffers> m_dynmem;

    CDescriptorSet<1> m_imageDescriptorSet;
    CDescriptorSet<1> m_samplerDescriptorSet;

    dk::Shader m_vertexShader;
    dk::Shader m_fragmentShader;
    CMemPool::Handle m_vertexCodeMem;
    CMemPool::Handle m_fragmentCodeMem;

    Transformation m_transform;
    CMemPool::Handle m_transformUniformBuffer;
    CMemPool::Handle m_vertexBuffer;

    dk::Image m_textureImage;
    CMemPool::Handle m_textureMem;

    uint32_t m_framebufferWidth;
    uint32_t m_framebufferHeight;

    CMemPool::Handle m_depthBufferMem;
    CMemPool::Handle m_framebufferMem[NumFramebuffers];

    dk::Image m_depthBuffer;
    dk::Image m_framebuffers[NumFramebuffers];
    DkCmdList m_framebufferCmdLists[NumFramebuffers];
    dk::UniqueSwapchain m_swapchain;

    DkCmdList m_renderCmdList;

    void create_dk_shader(CMemPool& pool, dksc::Shader const& source, dk::Shader& shader,
        CMemPool::Handle& codeMem)
    {
        const auto [code, codeSize] = source.getDkshCode();
        const auto [control, _] = source.getDkshControl();
        if (!code || !control || !codeSize)
            fatal_error();

        codeMem = pool.allocate(static_cast<uint32_t>(codeSize), DK_SHADER_CODE_ALIGNMENT);
        if (!codeMem)
            fatal_error();

        memcpy(codeMem.getCpuAddr(), code, codeSize);
        dk::ShaderMaker{ codeMem.getMemBlock(), codeMem.getOffset() }
            .setControl(control)
            .setProgramId(0)
            .initialize(shader);
    }

    void upload_texture()
    {
        if (rika_texture_width() != TextureWidth || rika_texture_height() != TextureHeight)
            fatal_error();

        uint8_t const* source = rika_texture_pixels();

        dk::ImageLayout layout;
        dk::ImageLayoutMaker{ m_device }
            .setFormat(DkImageFormat_RGBA8_Unorm)
            .setDimensions(TextureWidth, TextureHeight)
            .initialize(layout);

        m_textureMem = m_poolImages->allocate(layout.getSize(), layout.getAlignment());
        if (!m_textureMem)
            fatal_error();
        m_textureImage.initialize(layout, m_textureMem.getMemBlock(), m_textureMem.getOffset());

        constexpr uint32_t stagingSize = TextureWidth * TextureHeight * 4;
        CMemPool::Handle staging = m_poolData->allocate(stagingSize, DK_IMAGE_LINEAR_STRIDE_ALIGNMENT);
        if (!staging)
            fatal_error();

        uint8_t* destination = static_cast<uint8_t*>(staging.getCpuAddr());
        for (uint32_t i = 0; i < TextureWidth * TextureHeight; i++)
        {
            destination[i * 4 + 0] = source[i * 3 + 0];
            destination[i * 4 + 1] = source[i * 3 + 1];
            destination[i * 4 + 2] = source[i * 3 + 2];
            destination[i * 4 + 3] = 0xFF;
        }

        dk::UniqueCmdBuf tempCmdBuf = dk::CmdBufMaker{ m_device }.create();
        CMemPool::Handle tempCmdMem = m_poolData->allocate(DK_MEMBLOCK_ALIGNMENT);
        if (!tempCmdMem)
            fatal_error();
        tempCmdBuf.addMemory(tempCmdMem.getMemBlock(), tempCmdMem.getOffset(), tempCmdMem.getSize());

        dk::ImageView textureView{ m_textureImage };
        tempCmdBuf.copyBufferToImage({ staging.getGpuAddr() }, textureView,
            { 0, 0, 0, TextureWidth, TextureHeight, 1 });
        m_queue.submitCommands(tempCmdBuf.finishList());
        m_queue.waitIdle();

        tempCmdMem.destroy();
        staging.destroy();
    }

    void configure_texture_descriptors()
    {
        dk::ImageDescriptor imageDescriptor;
        imageDescriptor.initialize(m_textureImage);
        m_imageDescriptorSet.update(m_cmdbuf, 0, imageDescriptor);

        dk::Sampler sampler;
        sampler.setFilter(DkFilter_Linear, DkFilter_Linear);
        sampler.setWrapMode(DkWrapMode_ClampToEdge, DkWrapMode_ClampToEdge, DkWrapMode_ClampToEdge);

        dk::SamplerDescriptor samplerDescriptor;
        samplerDescriptor.initialize(sampler);
        m_samplerDescriptorSet.update(m_cmdbuf, 0, samplerDescriptor);

        m_imageDescriptorSet.bindForImages(m_cmdbuf);
        m_samplerDescriptorSet.bindForSamplers(m_cmdbuf);

        m_queue.submitCommands(m_cmdbuf.finishList());
        m_queue.waitIdle();
        m_cmdbuf.clear();
    }

    void recordStaticCommands()
    {
        dk::RasterizerState rasterizerState;
        dk::ColorState colorState;
        dk::ColorWriteState colorWriteState;
        dk::DepthStencilState depthStencilState;

        m_cmdbuf.setViewports(0, { { 0.0f, 0.0f, float(m_framebufferWidth), float(m_framebufferHeight), 0.0f, 1.0f } });
        m_cmdbuf.setScissors(0, { { 0, 0, m_framebufferWidth, m_framebufferHeight } });

        m_cmdbuf.clearColor(0, DkColorMask_RGBA, 0.015f, 0.015f, 0.025f, 1.0f);
        m_cmdbuf.clearDepthStencil(true, 1.0f, 0xFF, 0);

        m_cmdbuf.bindShaders(DkStageFlag_GraphicsMask, { &m_vertexShader, &m_fragmentShader });
        m_cmdbuf.bindUniformBuffer(DkStage_Vertex, 0, m_transformUniformBuffer.getGpuAddr(), m_transformUniformBuffer.getSize());
        m_cmdbuf.bindTextures(DkStage_Fragment, 0, dkMakeTextureHandle(0, 0));
        m_cmdbuf.bindRasterizerState(rasterizerState);
        m_cmdbuf.bindColorState(colorState);
        m_cmdbuf.bindColorWriteState(colorWriteState);
        m_cmdbuf.bindDepthStencilState(depthStencilState);
        m_cmdbuf.bindVtxBuffer(0, m_vertexBuffer.getGpuAddr(), m_vertexBuffer.getSize());
        m_cmdbuf.bindVtxAttribState(VertexAttribState);
        m_cmdbuf.bindVtxBufferState(VertexBufferState);

        m_cmdbuf.draw(DkPrimitive_Quads, CubeVertexData.size(), 1, 0, 0);

        m_cmdbuf.barrier(DkBarrier_Fragments, 0);
        m_cmdbuf.discardDepthStencil();

        m_renderCmdList = m_cmdbuf.finishList();
    }

public:
    DkscCubeApp(dksc::Shader const& vertexShader, dksc::Shader const& fragmentShader) :
        m_pad{}, m_transform{}, m_framebufferWidth{}, m_framebufferHeight{}
    {
        m_device = dk::DeviceMaker{}.create();
        if (!m_device)
            fatal_error();

        m_queue = dk::QueueMaker{ m_device }.setFlags(DkQueueFlags_Graphics).create();
        if (!m_queue)
            fatal_error();

        m_poolImages.emplace(m_device, DkMemBlockFlags_GpuCached | DkMemBlockFlags_Image, 16 * 1024 * 1024);
        m_poolCode.emplace(m_device, DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached | DkMemBlockFlags_Code, 128 * 1024);
        m_poolData.emplace(m_device, DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached, 4 * 1024 * 1024);

        m_cmdbuf = dk::CmdBufMaker{ m_device }.create();
        CMemPool::Handle cmdMem = m_poolData->allocate(StaticCmdSize);
        if (!cmdMem)
            fatal_error();
        m_cmdbuf.addMemory(cmdMem.getMemBlock(), cmdMem.getOffset(), cmdMem.getSize());

        m_dyncmd = dk::CmdBufMaker{ m_device }.create();
        if (!m_dynmem.allocate(*m_poolData, DynamicCmdSize))
            fatal_error();

        if (!m_imageDescriptorSet.allocate(*m_poolData) || !m_samplerDescriptorSet.allocate(*m_poolData))
            fatal_error();

        create_dk_shader(*m_poolCode, vertexShader, m_vertexShader, m_vertexCodeMem);
        create_dk_shader(*m_poolCode, fragmentShader, m_fragmentShader, m_fragmentCodeMem);

        m_transformUniformBuffer = m_poolData->allocate(sizeof(Transformation), DK_UNIFORM_BUF_ALIGNMENT);
        if (!m_transformUniformBuffer)
            fatal_error();

        m_vertexBuffer = m_poolData->allocate(sizeof(CubeVertexData), alignof(Vertex));
        if (!m_vertexBuffer)
            fatal_error();
        memcpy(m_vertexBuffer.getCpuAddr(), CubeVertexData.data(), sizeof(CubeVertexData));

        upload_texture();
        configure_texture_descriptors();

        padConfigureInput(1, HidNpadStyleSet_NpadStandard);
        padInitializeDefault(&m_pad);
    }

    ~DkscCubeApp()
    {
        destroyFramebufferResources();

        if (m_queue)
            m_queue.waitIdle();

        m_textureMem.destroy();
        m_vertexBuffer.destroy();
        m_transformUniformBuffer.destroy();
        m_vertexCodeMem.destroy();
        m_fragmentCodeMem.destroy();
    }

    void createFramebufferResources()
    {
        dk::ImageLayout layout_depthbuffer;
        dk::ImageLayoutMaker{ m_device }
            .setFlags(DkImageFlags_UsageRender | DkImageFlags_HwCompression)
            .setFormat(DkImageFormat_Z24S8)
            .setDimensions(m_framebufferWidth, m_framebufferHeight)
            .initialize(layout_depthbuffer);

        m_depthBufferMem = m_poolImages->allocate(layout_depthbuffer.getSize(), layout_depthbuffer.getAlignment());
        m_depthBuffer.initialize(layout_depthbuffer, m_depthBufferMem.getMemBlock(), m_depthBufferMem.getOffset());

        dk::ImageLayout layout_framebuffer;
        dk::ImageLayoutMaker{ m_device }
            .setFlags(DkImageFlags_UsageRender | DkImageFlags_UsagePresent | DkImageFlags_HwCompression)
            .setFormat(DkImageFormat_RGBA8_Unorm)
            .setDimensions(m_framebufferWidth, m_framebufferHeight)
            .initialize(layout_framebuffer);

        std::array<DkImage const*, NumFramebuffers> fbArray;
        for (unsigned i = 0; i < NumFramebuffers; i++)
        {
            m_framebufferMem[i] = m_poolImages->allocate(layout_framebuffer.getSize(), layout_framebuffer.getAlignment());
            m_framebuffers[i].initialize(layout_framebuffer, m_framebufferMem[i].getMemBlock(), m_framebufferMem[i].getOffset());

            dk::ImageView colorTarget{ m_framebuffers[i] };
            dk::ImageView depthTarget{ m_depthBuffer };
            m_cmdbuf.bindRenderTargets(&colorTarget, &depthTarget);
            m_framebufferCmdLists[i] = m_cmdbuf.finishList();

            fbArray[i] = &m_framebuffers[i];
        }

        m_swapchain = dk::SwapchainMaker{ m_device, nwindowGetDefault(), fbArray }.create();

        const float aspect = float(m_framebufferWidth) / float(m_framebufferHeight);
        m_transform.viewProj = glm::perspectiveRH_ZO(glm::radians(45.0f), aspect, 0.1f, 100.0f) *
            glm::translate(glm::mat4{ 1.0f }, glm::vec3{ 0.0f, 0.0f, -3.5f });
        m_transform.model = glm::mat4{ 1.0f };

        recordStaticCommands();
    }

    void destroyFramebufferResources()
    {
        if (!m_swapchain)
            return;

        m_queue.waitIdle();
        m_cmdbuf.clear();

        m_swapchain.destroy();

        for (unsigned i = 0; i < NumFramebuffers; i++)
            m_framebufferMem[i].destroy();

        m_depthBufferMem.destroy();
    }

    void render()
    {
        m_dynmem.begin(m_dyncmd);

        m_dyncmd.pushConstants(m_transformUniformBuffer.getGpuAddr(), m_transformUniformBuffer.getSize(),
            0, sizeof(m_transform), &m_transform);

        m_queue.submitCommands(m_dynmem.end(m_dyncmd));

        int slot = m_queue.acquireImage(m_swapchain);
        m_queue.submitCommands(m_framebufferCmdLists[slot]);
        m_queue.submitCommands(m_renderCmdList);
        m_queue.presentImage(m_swapchain, slot);
    }

    void onOperationMode(AppletOperationMode mode) override
    {
        destroyFramebufferResources();
        chooseFramebufferSize(m_framebufferWidth, m_framebufferHeight, mode);
        createFramebufferResources();
    }

    bool onFrame(u64 ns) override
    {
        padUpdate(&m_pad);
        if (padGetButtonsDown(&m_pad) & HidNpadButton_Plus)
            return false;

        const float time = float(ns / 1000000000.0);
        const float angleY = time * 0.8f;
        const float angleX = sinf(time * 0.55f) * 0.35f;

        m_transform.model = glm::rotate(glm::mat4{ 1.0f }, angleY, glm::vec3{ 0.0f, 1.0f, 0.0f });
        m_transform.model = glm::rotate(m_transform.model, angleX, glm::vec3{ 1.0f, 0.0f, 0.0f });
        m_transform.model = glm::scale(m_transform.model, glm::vec3{ 0.7f });

        render();
        return true;
    }
};

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;

    consoleInit(nullptr);
    printf("dksc shader compilation test\n");
    printf("Compiling GLSL shaders...\n");
    consoleUpdate(nullptr);

    u64 start = armGetSystemTick();
    dksc::Shader vertexShader;
    dksc::Shader fragmentShader;
    bool compiled = compile_shaders(vertexShader, fragmentShader);

    if (!compiled)
    {
        printf("\nShader compilation failed. Press (+) to exit.\n");
        consoleUpdate(nullptr);
        wait_for_button(HidNpadButton_Plus);
        consoleExit(nullptr);
        return 1;
    }

    u64 compileTimeNs = armTicksToNs(armGetSystemTick() - start);
    printf("Runtime compilation succeeded in %.2f ms\n", double(compileTimeNs) / 1000000.0);
    printf("\n");
    print_shader_reflection("Vertex", vertexShader);
    printf("\n");
    print_shader_reflection("Fragment", fragmentShader);
    printf("\nPress (A) to start the spinning cube. Press (+) to exit once it starts.\n");
    consoleUpdate(nullptr);
    bool startCube = wait_for_button(HidNpadButton_A);
    consoleExit(nullptr);
    if (!startCube)
        return 0;

    DkscCubeApp app{ vertexShader, fragmentShader };

    // The deko3d shaders now own copies of their code sections. The DKSH
    // images can be released before the render loop starts.
    vertexShader.destroy();
    fragmentShader.destroy();

    app.run();
    return 0;
}
