
#include "renderer.h"
#include "controller.h"
#include "ui.h"

int main()
{
    Controller controller;
    UI ui;
    Renderer renderer;

    ui.initialize();

    if (!controller.initialize())
        return 1;

    if (!renderer.initialize())
        return 2;

    while (true)
    {
        if (controller.poll())
        {
            if (controller.up())
                ui.moveUp();

            if (controller.down())
                ui.moveDown();

            if (controller.confirm())
                ui.confirm();

            if (controller.back())
                ui.back();
        }

        renderer.draw(
            ui.getSelectedItem(),
            ui.getCurrentPage()
        );
    }

    renderer.shutdown();

    return 0;
}
