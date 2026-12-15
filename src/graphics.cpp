
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>

#include "graphics.h"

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

    video = sceVideoOutOpen(
        ORBIS_VIDEO_USER_MAIN,
        ORBIS_VIDEO_OUT_BUS_MAIN,
        0,
        0
    );

    if (video < 0)
        return false;

    if (!initFlipQueue())
        return false;

    if (!allocateVideoMem(memSize, 0x200000))
        return false;

    if (!allocateFrameBuffers(numFrameBuffers))
        return false;

    sceVideoOutSetFlipRate(video, 0);

    return true;
}

bool Scene2D::initFlipQueue()
{
    int rc = sceKernelCreateEqueue(
        &flipQueue,
        "homebrew flip queue"
    );

    if (rc < 0)
        return false;

    rc = sceVideoOutAddFlipEvent(
        flipQueue,
        video,
        0
    );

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

    sceVideoOutSetBufferAttribute(
        &attr,
        0x80000000,
        1,
        0,
        width,
        height,
        width
    );

    return sceVideoOutRegisterBuffers(
        video,
        0,
        (void**)frameBuffers,
        num,
        &attr
    ) == 0;
}

char* Scene2D::allocateDisplayMem(size_t size)
{
    if (!videoMem || !videoMemSP)
        return nullptr;

    uintptr_t start = (uintptr_t)videoMem;
    uintptr_t current = videoMemSP;

    if (current < start)
        return nullptr;

    if (current - start + size > directMemAllocationSize)
        return nullptr;

    char* allocatedPtr = (char*)videoMemSP;

    videoMemSP += size;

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
    if (directMemAllocationSize > 0)
    {
        sceKernelReleaseDirectMemory(
            directMemOff,
            directMemAllocationSize
        );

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
            break;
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
    Color blank = {0, 0, 0};

    FrameBufferFill(blank);
}

void Scene2D::FrameBufferFill(Color color)
{
    if (!frameBuffers || frameBufferCount <= 0)
        return;

    DrawRectangle(
        0,
        0,
        width,
        height,
        color
    );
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
    if (w <= 0 || h <= 0)
        return;

    for (int yPos = y; yPos < y + h; yPos++)
    {
        for (int xPos = x; xPos < x + w; xPos++)
        {
            DrawPixel(xPos, yPos, color);
        }
    }
}
