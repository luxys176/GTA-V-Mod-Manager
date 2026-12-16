
#ifndef RENDERER_H
#define RENDERER_H

#include "graphics.h"
#include "config.h"
#include <string>

class Renderer
{
private:
    Scene2D* scene;
    int frameID;

public:
    Renderer();

    bool initialize();
    void showFatalError(const char* message);

    void draw(
        int selectedItem,
        int currentPage,
        const Config& config,
        bool saveStatus,
        const std::string& operationStatus
    );

    void shutdown();
};

#endif
