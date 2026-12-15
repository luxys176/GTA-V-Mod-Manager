
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>

#include <string>

#include "graphics.h"
#include "log.h"

Scene2D::Scene2D(int w, int h, int pixelDepth)
{
    this->width = w;
    this->height = h;
    this->depth = pixelDepth;

    this->frameBufferSize = this->width * this->height * this->depth;
}

Scene2D::~Scene2D()
{
    deallocateVideoMem();
}

bool Scene2D::Init(size_t memSize, int numFrameBuffers)
{
    int rc;

    this->video = sceVideoOutOpen(
        ORBIS_VIDEO_USER_MAIN,
        ORBIS_VIDEO_OUT_BUS_MAIN,
        0,
        0
    );

    this->videoMem = NULL;

    if (this->video < 0)
        return false;

    if (!initFlipQueue())
        return false;

    if (!allocateVideoMem(memSize, 0x200000))
        return false;

    if (!allocateFrameBuffers(numFrameBuffers))
        return false;

    sceVideoOutSetFlipRate(this->video, 0);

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

    sceVideoOutAddFlipEvent(
        flipQueue,
        this->video,
        0
    );

    return true;
}

bool Scene2D::allocateFrameBuffers(int num)
{
    this->frameBufferCount = num;
    this->activeFrameBufferIdx = 0;

    this->frameBuffers = new char*[num];

    for (int i = 0; i < num; i++)
        this->frameBuffers[i] = allocateDisplayMem(frameBufferSize);

    sceVideoOutSetBufferAttribute(
        &this->attr,
        0x80000000,
        1,
        0,
        this->width,
        this->height,
        this->width
    );

    return (
        sceVideoOutRegisterBuffers(
            this->video,
            0,
            (void **)this->frameBuffers,
            num,
            &this->attr
        ) == 0
    );
}

char *Scene2D::allocateDisplayMem(size_t size)
{
    char *allocatedPtr = (char *)videoMemSP;

    videoMemSP += size;

    return allocatedPtr;
}

bool Scene2D::allocateVideoMem(size_t size, int alignment)
{
    int rc;

    directMemAllocationSize =
        (size + alignment - 1) / alignment * alignment;

    rc = sceKernelAllocateDirectMemory(
        0,
        sceKernelGetDirectMemorySize(),
        directMemAllocationSize,
        alignment,
        3,
        &directMemOff
    );

    if (rc < 0)
        return false;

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
    }

    delete[] frameBuffers;

    frameBuffers = nullptr;
    videoMem = nullptr;
}

void Scene2D::SetActiveFrameBuffer(int index)
{
    if (index >= 0 && index < frameBufferCount)
        activeFrameBufferIdx = index;
}

void Scene2D::SubmitFlip(int frameID)
{
    sceVideoOutSubmitFlip(
        video,
        activeFrameBufferIdx,
        ORBIS_VIDEO_OUT_FLIP_VSYNC,
        frameID
    );
}

void Scene2D::FrameWait(int frameID)
{
    OrbisKernelEvent evt;
    int count;

    for (;;)
    {
        OrbisVideoOutFlipStatus flipStatus;

        sceVideoOutGetFlipStatus(video, &flipStatus);

        if (flipStatus.flipArg == frameID)
            break;

        if (
            sceKernelWaitEqueue(
                flipQueue,
                &evt,
                1,
                &count,
                0
            ) != 0
        )
            break;
    }
}

void Scene2D::FrameBufferSwap()
{
    activeFrameBufferIdx =
        (activeFrameBufferIdx + 1) % frameBufferCount;
}

void Scene2D::FrameBufferClear()
{
    Color blank = {255, 255, 255};

    FrameBufferFill(blank);
}

void Scene2D::FrameBufferFill(Color color)
{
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
    if (
        x < 0 || y < 0 ||
        x >= width || y >= height
    )
        return;

    int pixel = (y * width) + x;

    uint32_t encodedColor =
        0x80000000 +
        (color.r << 16) +
        (color.g << 8) +
        color.b;

    ((uint32_t *)frameBuffers[activeFrameBufferIdx])[pixel] =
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
    for (int yPos = y; yPos < y + h; yPos++)
    {
        for (int xPos = x; xPos < x + w; xPos++)
        {
            DrawPixel(xPos, yPos, color);
        }
    }
}
