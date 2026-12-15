
#include "renderer.h"
#include "controller.h"
#include "ui.h"
#include "config.h"
#include "installer_core.h"

int main()
{
    Controller controller;
    UI ui;
    Renderer renderer;
    Config config;

    ui.initialize();

    bool saveStatus = config.load();
    std::string operationStatus;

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
            {
                if (ui.getCurrentPage() != ui.getSelectedItem())
                {
                    ui.confirm();
                }
                else if (ui.getCurrentPage() == 3)
                {
                    operationStatus = installerStatusText(installVelora(config.getTitleID()));
                }
                else if (ui.getCurrentPage() == 2)
                {
                    operationStatus = installerStatusText(uninstallVelora(config.getTitleID()));
                }
            }

            if (controller.back())
                ui.back();

            if (ui.getCurrentPage() == 4)
            {
                if (controller.left())
                {
                    config.setRegion(GameRegion::USA);
                    saveStatus = config.save();
                }

                if (controller.right())
                {
                    config.setRegion(GameRegion::EUR);
                    saveStatus = config.save();
                }
            }
        }

        renderer.draw(
            ui.getSelectedItem(),
            ui.getCurrentPage(),
            config,
            saveStatus,
            operationStatus
        );
    }

    renderer.shutdown();

    return 0;
}
