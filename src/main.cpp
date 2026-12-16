#include "renderer.h"
#include "controller.h"
#include "ui.h"
#include "config.h"
#include "installer_core.h"
#include "diagnostics.h"

int main()
{
    gtmmLog("GTMM: boot");
    Controller controller;
    UI ui;
    Renderer renderer;
    Config config;

    ui.initialize();
    gtmmLog("GTMM: UI initialized");

    bool saveStatus = config.load();
    gtmmLog(saveStatus ? "GTMM: configuration loaded" : "GTMM: no valid saved configuration");
    std::string operationStatus;

    if (!controller.initialize())
    {
        gtmmLog("GTMM: controller initialization failed");
        return 1;
    }
    gtmmLog("GTMM: controller initialized");

    if (!renderer.initialize())
    {
        gtmmLog("GTMM: renderer initialization failed");
        return 2;
    }
    gtmmLog("GTMM: renderer initialized");

    gtmmLog("GTMM: entering main loop");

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
                    gtmmLog("GTMM: Velora install requested");
                    operationStatus = installerStatusText(installVelora(config.getTitleID()));
                    gtmmLog(operationStatus.c_str());
                }
                else if (ui.getCurrentPage() == 2)
                {
                    gtmmLog("GTMM: Velora uninstall requested");
                    operationStatus = installerStatusText(uninstallVelora(config.getTitleID()));
                    gtmmLog(operationStatus.c_str());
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
                    gtmmLog(saveStatus ? "GTMM: USA region saved" : "GTMM: failed to save USA region");
                }

                if (controller.right())
                {
                    config.setRegion(GameRegion::EUR);
                    saveStatus = config.save();
                    gtmmLog(saveStatus ? "GTMM: EUR region saved" : "GTMM: failed to save EUR region");
                }
            }
        }
        else
        {
            // Evita consumir um nucleo inteiro quando o controle nao fornece estado.
            sceKernelUsleep(8000);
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
    gtmmLog("GTMM: shutdown");
    return 0;
}
