#include "controller.h"
#include <orbis/Sysmodule.h>
#include "diagnostics.h"

Controller::Controller()
    : handle(-1),
      previousButtons(0),
      currentButtons(0) {
    data = {};
}

bool Controller::initialize() {
    // Carregue os modulos internos antes de chamar suas APIs.
    // A ordem UserService -> Pad segue exemplos reais de homebrew PS4.
    uint32_t moduleResult = sceSysmoduleLoadModuleInternal(
        ORBIS_SYSMODULE_INTERNAL_USER_SERVICE
    );
    if (moduleResult != 0) {
        gtmmLogCode("GTMM: load USER_SERVICE module failed", (int)moduleResult);
        return false;
    }

    OrbisUserServiceInitializeParams params = {};
    params.priority = ORBIS_KERNEL_PRIO_FIFO_LOWEST;

    int rc = sceUserServiceInitialize(&params);
    if (rc != 0) {
        gtmmLogCode("GTMM: sceUserServiceInitialize failed", rc);
        return false;
    }

    int userID = -1;
    rc = sceUserServiceGetInitialUser(&userID);
    if (rc != 0) {
        gtmmLogCode("GTMM: sceUserServiceGetInitialUser failed", rc);
        return false;
    }

    moduleResult = sceSysmoduleLoadModuleInternal(
        ORBIS_SYSMODULE_INTERNAL_PAD
    );
    if (moduleResult != 0) {
        gtmmLogCode("GTMM: load PAD module failed", (int)moduleResult);
        return false;
    }

    rc = scePadInit();
    if (rc != 0) {
        gtmmLogCode("GTMM: scePadInit failed", rc);
        return false;
    }

    handle = scePadOpen(userID, 0, 0, nullptr);
    if (handle < 0) {
        gtmmLogCode("GTMM: scePadOpen failed", handle);
        return false;
    }

    gtmmLogCode("GTMM: controller handle", handle);
    return true;
}

bool Controller::poll() {
    if (handle < 0)
        return false;

    previousButtons = currentButtons;

    int rc = scePadReadState(handle, &data);
    if (rc != 0) {
        currentButtons = 0;
        return false;
    }

    currentButtons = data.buttons;
    return true;
}

bool Controller::up() const {
    return (currentButtons & ORBIS_PAD_BUTTON_UP) &&
           !(previousButtons & ORBIS_PAD_BUTTON_UP);
}

bool Controller::down() const {
    return (currentButtons & ORBIS_PAD_BUTTON_DOWN) &&
           !(previousButtons & ORBIS_PAD_BUTTON_DOWN);
}

bool Controller::left() const {
    return (currentButtons & ORBIS_PAD_BUTTON_LEFT) &&
           !(previousButtons & ORBIS_PAD_BUTTON_LEFT);
}

bool Controller::right() const {
    return (currentButtons & ORBIS_PAD_BUTTON_RIGHT) &&
           !(previousButtons & ORBIS_PAD_BUTTON_RIGHT);
}

bool Controller::confirm() const {
    return (currentButtons & ORBIS_PAD_BUTTON_CROSS) &&
           !(previousButtons & ORBIS_PAD_BUTTON_CROSS);
}

bool Controller::back() const {
    return (currentButtons & ORBIS_PAD_BUTTON_CIRCLE) &&
           !(previousButtons & ORBIS_PAD_BUTTON_CIRCLE);
}

bool Controller::options() const {
    return (currentButtons & ORBIS_PAD_BUTTON_OPTIONS) &&
           !(previousButtons & ORBIS_PAD_BUTTON_OPTIONS);
}
