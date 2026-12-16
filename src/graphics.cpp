#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>

#include "graphics.h"
#include "diagnostics.h"

// Fonte bitmap 3x5: letras A-Z e numeros 0-9.
static const uint8_t font[36][5] =
{
    {2,5,7,5,5}, {6,5,6,5,6}, {3,4,4,4,3}, {6,5,5,5,6},
    {7,4,6,4,7}, {7,4,6,4,4}, {3,4,5,5,3}, {5,5,7,5,5},
    {7,2,2,2,7}, {1,1,1,5,2}, {5,5,6,5,5}, {4,4,4,4,7},
    {5,7,7,5,5}, {5,7,7,7,5}, {2,5,5,5,2}, {6,5,6,4,4},
    {2,5,5,7,3}, {6,5,6,5,5}, {3,4,2,1,6}, {7,2,2,2,2},
    {5,5,5,5,7}, {5,5,5,5,2}, {5,5,7,7,5}, {5,5,2,5,5},
    {5,5,2,2,2}, {7,1,2,4,7},
    {7,5,5,5,7}, {2,6,2,2,7}, {6,1,2,4,7}, {6,1,2,1,6},
    {5,5,7,1,1}, {7,4,6,1,6}, {3,4,6,5,2}, {7,1,2,2,2},
    {2,5,2,5,2}, {2,5,3,1,6}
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
    if (width <= 0 || height <= 0 || depth != 4 ||
        numFrameBuffers < 1 || frameBufferSize <= 0 ||
        memSize < (size_t)frameBufferSize * (size_t)numFrameBuffers)
        return false;

    gtmmLog("GTMM: opening video output");
    video = sceVideoOutOpen(ORBIS_VIDEO_USER_MAIN, ORBIS_VIDEO_OUT_BUS_MAIN, 0, 0);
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

    int rc = sceVideoOutSetFlipRate(video, 0);
    if (rc < 0)
        gtmmLogCode("GTMM: sceVideoOutSetFlipRate failed", rc);

    gtmmLog("GTMM: graphics initialized");
    return true;
}

bool Scene2D::initFlipQueue()
{
    int rc = sceKernelCreateEqueue(&flipQueue, "GTMM flip queue");
    if (rc < 0) {
        gtmmLogCode("GTMM: sceKernelCreateEqueue failed", rc);
        return false;
    }

    rc = sceVideoOutAddFlipEvent(flipQueue, video, 0);
    if (rc < 0)
        gtmmLogCode("GTMM: sceVideoOutAddFlipEvent failed", rc);
    return rc >= 0;
}

bool Scene2D::allocateFrameBuffers(int num)
{
    frameBuffers = new char*[num]();
    if (!frameBuffers)
        return false;

    for (int i = 0; i < num; ++i) {
        frameBuffers[i] = allocateDisplayMem((size_t)frameBufferSize);
        if (!frameBuffers[i])
            return false;
    }

    frameBufferCount = num;
    activeFrameBufferIdx = 0;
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

    int rc = sceVideoOutRegisterBuffers(video, 0, (void**)frameBuffers, num, &attr);
    buffersRegistered = (rc == 0);
    if (rc < 0)
        gtmmLogCode("GTMM: sceVideoOutRegisterBuffers failed", rc);
    return buffersRegistered;
}

char* Scene2D::allocateDisplayMem(size_t size)
{
    if (!videoMem || !videoMemSP)
        return nullptr;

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

    videoMemSP = aligned + size;
    return (char*)aligned;
}

bool Scene2D::allocateVideoMem(size_t size, int alignment)
{
    if (alignment <= 0)
        return false;

    directMemAllocationSize = (size + alignment - 1) / alignment * alignment;
    int rc = sceKernelAllocateDirectMemory(
        0, sceKernelGetDirectMemorySize(), directMemAllocationSize,
        alignment, 3, &directMemOff
    );
    if (rc < 0) {
        gtmmLogCode("GTMM: sceKernelAllocateDirectMemory failed", rc);
        directMemAllocationSize = 0;
        return false;
    }

    rc = sceKernelMapDirectMemory(
        &videoMem, directMemAllocationSize, 0x33, 0,
        directMemOff, alignment
    );
    if (rc < 0) {
        gtmmLogCode("GTMM: sceKernelMapDirectMemory failed", rc);
        sceKernelReleaseDirectMemory(directMemOff, directMemAllocationSize);
        directMemAllocationSize = 0;
        videoMem = nullptr;
        return false;
    }

    videoMemSP = (uintptr_t)videoMem;
    return true;
}

void Scene2D::deallocateVideoMem()
{
    if (buffersRegistered && video >= 0) {
        int rc = sceVideoOutUnregisterBuffers(video, 0);
        if (rc < 0)
            gtmmLogCode("GTMM: sceVideoOutUnregisterBuffers failed", rc);
        buffersRegistered = false;
    }

    if (flipQueue) {
        sceKernelDeleteEqueue(flipQueue);
        flipQueue = 0;
    }
    if (video >= 0) {
        sceVideoOutClose(video);
        video = -1;
    }
    if (videoMem && directMemAllocationSize > 0) {
        int rc = sceKernelMunmap(videoMem, directMemAllocationSize);
        if (rc < 0)
            gtmmLogCode("GTMM: sceKernelMunmap failed", rc);
        videoMem = nullptr;
    }
    if (directMemAllocationSize > 0) {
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
    activeFrameBufferIdx = 0;
}

void Scene2D::SetActiveFrameBuffer(int index)
{
    if (index >= 0 && index < frameBufferCount)
        activeFrameBufferIdx = index;
}

void Scene2D::SubmitFlip(int frameID)
{
    if (!frameBuffers || frameBufferCount <= 0 || video < 0)
        return;

    int rc = sceVideoOutSubmitFlip(
        video, activeFrameBufferIdx, ORBIS_VIDEO_OUT_FLIP_VSYNC, frameID
    );
    if (rc < 0)
        gtmmLogCode("GTMM: sceVideoOutSubmitFlip failed", rc);
}

void Scene2D::FrameWait(int frameID)
{
    if (video < 0 || !flipQueue)
        return;

    for (;;) {
        OrbisVideoOutFlipStatus status;
        int statusResult = sceVideoOutGetFlipStatus(video, &status);
        if (statusResult < 0) {
            gtmmLogCode("GTMM: sceVideoOutGetFlipStatus failed", statusResult);
            return;
        }
        if (status.flipArg == frameID)
            return;

        OrbisKernelEvent evt;
        int count = 0;
        OrbisKernelUseconds timeout = 250000;
        int waitResult = sceKernelWaitEqueue(
            flipQueue, &evt, 1, &count, &timeout
        );
        if (waitResult != 0) {
            gtmmLogCode("GTMM: flip event wait failed", waitResult);
            return;
        }
        if (count <= 0) {
            gtmmLog("GTMM: flip event returned without an event");
            return;
        }
    }
}

void Scene2D::FrameBufferSwap()
{
    if (frameBufferCount > 0)
        activeFrameBufferIdx = (activeFrameBufferIdx + 1) % frameBufferCount;
}

void Scene2D::FrameBufferClear()
{
    FrameBufferFill({0, 0, 0});
}

void Scene2D::FrameBufferFill(Color color)
{
    if (frameBuffers && frameBufferCount > 0)
        DrawRectangle(0, 0, width, height, color);
}

void Scene2D::DrawPixel(int x, int y, Color color)
{
    if (!frameBuffers || frameBufferCount <= 0 ||
        x < 0 || y < 0 || x >= width || y >= height)
        return;

    uint32_t pixel = (uint32_t)(y * width + x);
    uint32_t encodedColor = 0x80000000 |
        ((uint32_t)color.r << 16) |
        ((uint32_t)color.g << 8) | (uint32_t)color.b;
    ((uint32_t*)frameBuffers[activeFrameBufferIdx])[pixel] = encodedColor;
}

void Scene2D::DrawRectangle(int x, int y, int w, int h, Color color)
{
    if (!frameBuffers || frameBufferCount <= 0 || w <= 0 || h <= 0)
        return;

    const int64_t right = (int64_t)x + w;
    const int64_t bottom = (int64_t)y + h;
    const int x0 = x < 0 ? 0 : x;
    const int y0 = y < 0 ? 0 : y;
    const int x1 = right > width ? width : (int)right;
    const int y1 = bottom > height ? height : (int)bottom;
    if (x0 >= x1 || y0 >= y1)
        return;

    const uint32_t encodedColor = 0x80000000 |
        ((uint32_t)color.r << 16) |
        ((uint32_t)color.g << 8) | (uint32_t)color.b;
    uint32_t* pixels = (uint32_t*)frameBuffers[activeFrameBufferIdx];
    for (int row = y0; row < y1; ++row) {
        uint32_t* line = pixels + (size_t)row * (size_t)width + x0;
        for (int col = x0; col < x1; ++col)
            *line++ = encodedColor;
    }
}

void Scene2D::DrawText(int x, int y, const char *text, int scale, Color color)
{
    if (!text || scale < 1)
        return;

    int cursorX = x;
    while (*text) {
        char c = *text;
        if (c >= 'a' && c <= 'z')
            c = (char)(c - 'a' + 'A');

        if (c == ' ') {
            cursorX += 4 * scale;
            ++text;
            continue;
        }

        uint8_t symbol[5] = {0, 0, 0, 0, 0};
        const uint8_t* glyph = nullptr;
        if (c >= 'A' && c <= 'Z')
            glyph = font[c - 'A'];
        else if (c >= '0' && c <= '9')
            glyph = font[26 + c - '0'];
        else {
            if (c == '-') symbol[2] = 7;
            else if (c == '.') symbol[4] = 2;
            else if (c == ':') { symbol[1] = 2; symbol[3] = 2; }
            else if (c == '/') { symbol[0] = 1; symbol[1] = 1; symbol[2] = 2; symbol[3] = 4; symbol[4] = 4; }
            else if (c == '>') { symbol[1] = 4; symbol[2] = 2; symbol[3] = 4; }
            else if (c == '<') { symbol[1] = 1; symbol[2] = 2; symbol[3] = 1; }
            else if (c == '_') symbol[4] = 7;
            else if (c == '?') { symbol[0] = 6; symbol[1] = 1; symbol[2] = 2; symbol[4] = 2; }
            else if (c == '!') { symbol[0] = 2; symbol[1] = 2; symbol[2] = 2; symbol[4] = 2; }
            glyph = symbol;
        }

        for (int row = 0; row < 5; ++row) {
            for (int col = 0; col < 3; ++col) {
                if (glyph[row] & (1 << (2 - col)))
                    DrawRectangle(cursorX + col * scale, y + row * scale, scale, scale, color);
            }
        }
        cursorX += 4 * scale;
        ++text;
    }
}
