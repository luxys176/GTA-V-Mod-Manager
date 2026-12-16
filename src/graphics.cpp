
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>

#include "graphics.h"
#include "diagnostics.h"

// Fonte bitmap 3x5: letras A-Z e numeros 0-9.
static const uint8_t font[36][5] =
{
    {2,5,7,5,5}, // A
    {6,5,6,5,6}, // B
    {3,4,4,4,3}, // C
    {6,5,5,5,6}, // D
    {7,4,6,4,7}, // E
    {7,4,6,4,4}, // F
    {3,4,5,5,3}, // G
    {5,5,7,5,5}, // H
    {7,2,2,2,7}, // I
    {1,1,1,5,2}, // J
    {5,5,6,5,5}, // K
    {4,4,4,4,7}, // L
    {5,7,7,5,5}, // M
    {5,7,7,7,5}, // N
    {2,5,5,5,2}, // O
    {6,5,6,4,4}, // P
    {2,5,5,7,3}, // Q
    {6,5,6,5,5}, // R
    {3,4,2,1,6}, // S
    {7,2,2,2,2}, // T
    {5,5,5,5,7}, // U
    {5,5,5,5,2}, // V
    {5,5,7,7,5}, // W
    {5,5,2,5,5}, // X
    {5,5,2,2,2}, // Y
    {7,1,2,4,7}, // Z

    {7,5,5,5,7}, // 0
    {2,6,2,2,7}, // 1
    {6,1,2,4,7}, // 2
    {6,1,2,1,6}, // 3
    {5,5,7,1,1}, // 4
    {7,4,6,1,6}, // 5
    {3,4,6,5,2}, // 6
    {7,1,2,2,2}, // 7
    {2,5,2,5,2}, // 8
    {2,5,3,1,6}  // 9
};

Scene2D::Scene2D(int w, int h, int pixelDepth)
{
    width = w;
    height = h;
    depth = pixelDepth;

    video = -1;

    directMemOff = 0;
    directMemAllocationSize = 0;

    videoMemSP = 0;
    videoMem = nullptr;

    frameBuffers = nullptr;
    flipQueue = 0;
    buffersRegistered = false;

    frameBufferSize = 0;
    frameBufferCount = 0;
    activeFrameBufferIdx = 0;

    if (w > 0 && h > 0 && pixelDepth > 0)
        frameBufferSize = w * h * pixelDepth;
}

Scene2D::~Scene2D()
{
    deallocateVideoMem();
}

bool Scene2D::Init(size_t memSize, int numFrameBuffers)
{
    if (width <= 0 || height <= 0 || depth != 4)
        return false;

    if (numFrameBuffers < 1 || frameBufferSize <= 0)
        return false;

    if (memSize < (size_t)frameBufferSize * numFrameBuffers)
        return false;

    // libSceVideoOut precisa estar carregada antes de abrir a saida.
    uint32_t moduleResult = sceSysmoduleLoadModuleInternal(
        ORBIS_SYSMODULE_INTERNAL_VIDEO_OUT
    );
    if (moduleResult != 0) {
        gtmmLogCode("GTMM: load VIDEO_OUT module failed", (int)moduleResult);
        return false;
    }

    video = sceVideoOutOpen(
        ORBIS_VIDEO_USER_MAIN,
        ORBIS_VIDEO_OUT_BUS_MAIN,
        0,
        0
    );

    if (video < 0) {
        gtmmLogCode("GTMM: sceVideoOutOpen failed", video);
        return false;
    }
    gtmmLogCode("GTMM: video output handle", video);

    if (!initFlipQueue()) {
        gtmmLog("GTMM: flip queue initialization failed");
        return false;
    }

    if (!allocateVideoMem(memSize, 0x200000)) {
        gtmmLog("GTMM: direct video memory allocation failed");
        return false;
    }

    if (!allocateFrameBuffers(numFrameBuffers)) {
        gtmmLog("GTMM: framebuffer allocation or registration failed");
        return false;
    }

    int flipRateResult = sceVideoOutSetFlipRate(video, 0);
    if (flipRateResult < 0)
        gtmmLogCode("GTMM: sceVideoOutSetFlipRate failed", flipRateResult);

    gtmmLog("GTMM: graphics initialized");
    return true;
}

bool Scene2D::initFlipQueue()
{
    int rc = sceKernelCreateEqueue(
        &flipQueue,
        "GTMM flip queue"
    );

    if (rc < 0) {
        gtmmLogCode("GTMM: sceKernelCreateEqueue failed", rc);
        return false;
    }

    rc = sceVideoOutAddFlipEvent(
        flipQueue,
        video,
        0
    );

    if (rc < 0)
        gtmmLogCode("GTMM: sceVideoOutAddFlipEvent failed", rc);
    return rc >= 0;
}

bool Scene2D::allocateFrameBuffers(int num)
{
    frameBuffers = new char*[num];

    if (!frameBuffers)
        return false;

    for (int i = 0; i < num; i++)
    {
        frameBuffers[i] = allocateDisplayMem(frameBufferSize);

        if (!frameBuffers[i])
            return false;
    }

    frameBufferCount = num;
    activeFrameBufferIdx = 0;

    // Os pixels sao escritos pela CPU em layout linear.
    // No OpenOrbis: TILE = 0 e LINEAR = 1.
    attr = {};
    sceVideoOutSetBufferAttribute(
        &attr,
        0x80000000,
        ORBIS_VIDEO_OUT_TILING_MODE_LINEAR,
        ORBIS_VIDEO_OUT_ASPECT_RATIO_16_9,
        width,
        height,
        width
    );

    int rc = sceVideoOutRegisterBuffers(
        video,
        0,
        (void**)frameBuffers,
        num,
        &attr
    );
    buffersRegistered = (rc == 0);
    if (rc < 0)
        gtmmLogCode("GTMM: sceVideoOutRegisterBuffers failed", rc);
    return buffersRegistered;
}

char* Scene2D::allocateDisplayMem(size_t size)
{
    if (!videoMem || !videoMemSP)
        return nullptr;

    // VideoOut buffers precisam começar em enderecos alinhados a 2 MiB.
    const uintptr_t alignment = 0x200000;
    uintptr_t start = (uintptr_t)videoMem;
    uintptr_t current = videoMemSP;

    if (current < start)
        return nullptr;

    uintptr_t aligned = (current + alignment - 1) & ~(alignment - 1);

    if (aligned < current || aligned - start > directMemAllocationSize)
        return nullptr;

    if (size > directMemAllocationSize - (aligned - start))
        return nullptr;

    char* allocatedPtr = (char*)aligned;
    videoMemSP = aligned + size;

    return allocatedPtr;
}

bool Scene2D::allocateVideoMem(size_t size, int alignment)
{
    if (alignment <= 0)
        return false;

    directMemAllocationSize =
        (size + alignment - 1) / alignment * alignment;

    int rc = sceKernelAllocateDirectMemory(
        0,
        sceKernelGetDirectMemorySize(),
        directMemAllocationSize,
        alignment,
        3,
        &directMemOff
    );

    if (rc < 0)
    {
        gtmmLogCode("GTMM: sceKernelAllocateDirectMemory failed", rc);
        directMemAllocationSize = 0;
        return false;
    }

    rc = sceKernelMapDirectMemory(
        &videoMem,
        directMemAllocationSize,
        0x33,
        0,
        directMemOff,
        alignment
    );

    if (rc < 0)
    {
        gtmmLogCode("GTMM: sceKernelMapDirectMemory failed", rc);
        sceKernelReleaseDirectMemory(
            directMemOff,
            directMemAllocationSize
        );

        directMemAllocationSize = 0;
        videoMem = nullptr;

        return false;
    }

    videoMemSP = (uintptr_t)videoMem;

    return true;
}

void Scene2D::deallocateVideoMem()
{
    // Desregistre os buffers antes de liberar a memoria que os sustenta.
    if (buffersRegistered && video >= 0)
    {
        int rc = sceVideoOutUnregisterBuffers(video, 0);
        if (rc < 0)
            gtmmLogCode("GTMM: sceVideoOutUnregisterBuffers failed", rc);
        buffersRegistered = false;
    }

    if (flipQueue)
    {
        sceKernelDeleteEqueue(flipQueue);
        flipQueue = 0;
    }

    if (video >= 0)
    {
        sceVideoOutClose(video);
        video = -1;
    }

    // A area virtual precisa ser desmapeada antes de liberar a memoria fisica.
    if (videoMem && directMemAllocationSize > 0)
    {
        int rc = sceKernelMunmap(videoMem, directMemAllocationSize);
        if (rc < 0)
            gtmmLogCode("GTMM: sceKernelMunmap failed", rc);
        videoMem = nullptr;
    }

    if (directMemAllocationSize > 0)
    {
        int rc = sceKernelReleaseDirectMemory(directMemOff, directMemAllocationSize);
        if (rc < 0)
            gtmmLogCode("GTMM: sceKernelReleaseDirectMemory failed", rc);
        directMemAllocationSize = 0;
    }

    delete[] frameBuffers;
    frameBuffers = nullptr;
    videoMem = nullptr;
    videoMemSP = 0;
    frameBufferCount = 0;
}

void Scene2D::SetActiveFrameBuffer(int index)
{
    if (index >= 0 && index < frameBufferCount)
        activeFrameBufferIdx = index;
}

void Scene2D::SubmitFlip(int frameID)
{
    if (!frameBuffers || frameBufferCount <= 0)
        return;

    sceVideoOutSubmitFlip(
        video,
        activeFrameBufferIdx,
        ORBIS_VIDEO_OUT_FLIP_VSYNC,
        frameID
    );
}

void Scene2D::FrameWait(int frameID)
{
    if (video < 0)
        return;

    OrbisKernelEvent evt;
    int count = 0;

    for (;;)
    {
        OrbisVideoOutFlipStatus flipStatus;

        if (sceVideoOutGetFlipStatus(video, &flipStatus) < 0)
            break;

        if (flipStatus.flipArg == frameID)
            break;

        if (sceKernelWaitEqueue(
            flipQueue,
            &evt,
            1,
            &count,
            0
        ) != 0)
            sceKernelUsleep(1000);
    }
}

void Scene2D::FrameBufferSwap()
{
    if (frameBufferCount <= 0)
        return;

    activeFrameBufferIdx =
        (activeFrameBufferIdx + 1) % frameBufferCount;
}

void Scene2D::FrameBufferClear()
{
    FrameBufferFill({0, 0, 0});
}

void Scene2D::FrameBufferFill(Color color)
{
    if (!frameBuffers || frameBufferCount <= 0)
        return;

    DrawRectangle(0, 0, width, height, color);
}

void Scene2D::DrawPixel(int x, int y, Color color)
{
    if (!frameBuffers || frameBufferCount <= 0)
        return;

    if (x < 0 || y < 0 || x >= width || y >= height)
        return;

    uint32_t pixel = (uint32_t)(y * width + x);

    uint32_t encodedColor =
        0x80000000 |
        ((uint32_t)color.r << 16) |
        ((uint32_t)color.g << 8) |
        (uint32_t)color.b;

    ((uint32_t*)frameBuffers[activeFrameBufferIdx])[pixel] =
        encodedColor;
}

void Scene2D::DrawRectangle(
    int x,
    int y,
    int w,
    int h,
    Color color
)
{
    if (!frameBuffers || frameBufferCount <= 0 || w <= 0 || h <= 0)
        return;

    // Recorta o retangulo uma vez e escreve linhas contiguas diretamente.
    const int x0 = x < 0 ? 0 : x;
    const int y0 = y < 0 ? 0 : y;
    const int x1 = (x + w) > width ? width : (x + w);
    const int y1 = (y + h) > height ? height : (y + h);
    if (x0 >= x1 || y0 >= y1)
        return;

    const uint32_t encodedColor = 0x80000000 |
        ((uint32_t)color.r << 16) |
        ((uint32_t)color.g << 8) | (uint32_t)color.b;
    uint32_t* pixels = (uint32_t*)frameBuffers[activeFrameBufferIdx];
    for (int row = y0; row < y1; ++row)
    {
        uint32_t* line = pixels + (size_t)row * (size_t)width + x0;
        for (int col = x0; col < x1; ++col)
            *line++ = encodedColor;
    }
}

void Scene2D::DrawText(
    int x,
    int y,
    const char *text,
    int scale,
    Color color
)
{
    if (!text || scale < 1)
        return;

    int cursorX = x;

    while (*text)
    {
        char c = *text;

        if (c >= 'a' && c <= 'z')
            c = c - 'a' + 'A';

        if (c == ' ')
        {
            cursorX += 4 * scale;
            text++;
            continue;
        }

        if (c >= 'A' && c <= 'Z')
        {
            const uint8_t *glyph = font[c - 'A'];

            for (int row = 0; row < 5; row++)
            {
                for (int col = 0; col < 3; col++)
                {
                    if (glyph[row] & (1 << (2 - col)))
                    {
                        DrawRectangle(
                            cursorX + col * scale,
                            y + row * scale,
                            scale,
                            scale,
                            color
                        );
                    }
                }
            }
        }
        else if (c >= '0' && c <= '9')
        {
            const uint8_t *glyph = font[26 + c - '0'];

            for (int row = 0; row < 5; row++)
            {
                for (int col = 0; col < 3; col++)
                {
                    if (glyph[row] & (1 << (2 - col)))
                    {
                        DrawRectangle(
                            cursorX + col * scale,
                            y + row * scale,
                            scale,
                            scale,
                            color
                        );
                    }
                }
            }
        }
        else
        {
            uint8_t symbol[5] = {0,0,0,0,0};

            if (c == '-')
            {
                symbol[2] = 7;
            }
            else if (c == '.')
            {
                symbol[4] = 2;
            }
            else if (c == ':')
            {
                symbol[1] = 2;
                symbol[3] = 2;
            }
            else if (c == '/')
            {
                symbol[0] = 1;
                symbol[1] = 1;
                symbol[2] = 2;
                symbol[3] = 4;
                symbol[4] = 4;
            }
            else if (c == '>')
            {
                symbol[1] = 4;
                symbol[2] = 2;
                symbol[3] = 4;
            }
            else if (c == '<')
            {
                symbol[1] = 1;
                symbol[2] = 2;
                symbol[3] = 1;
            }
            else if (c == '_')
            {
                symbol[4] = 7;
            }
            else if (c == '?')
            {
                symbol[0] = 6;
                symbol[1] = 1;
                symbol[2] = 2;
                symbol[4] = 2;
            }
            else if (c == '!')
            {
                symbol[0] = 2;
                symbol[1] = 2;
                symbol[2] = 2;
                symbol[4] = 2;
            }

            for (int row = 0; row < 5; row++)
            {
                for (int col = 0; col < 3; col++)
                {
                    if (symbol[row] & (1 << (2 - col)))
                    {
                        DrawRectangle(
                            cursorX + col * scale,
                            y + row * scale,
                            scale,
                            scale,
                            color
                        );
                    }
                }
            }
        }

        cursorX += 4 * scale;
        text++;
    }
}
