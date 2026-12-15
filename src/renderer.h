
#ifndef RENDERER_H
#define RENDERER_H

#include "graphics.h"

class Renderer
{
private:
    Scene2D* scene;
    int frameID;

public:
    Renderer();

    bool initialize();
    void draw(int selectedItem, int currentPage);
    void shutdown();
};

#endif
