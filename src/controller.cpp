#include "controller.h"
#include "diagnostics.h"

Controller::Controller()
    : handle(-1),
      previousButtons(0),
      currentButtons(0) {
    data = {};
}

bool Controller::initialize() {
    // Segue a ordem do exemplo oficial OpenOrbis:
    // scePadInit -> UserService -> obter usuario -> scePadOpen.
    gtmmLog("GTMM: calling scePadInit");
    int rc = scePadInit();
    if (rc != 0) {
        gtmmLogCode("GTMM: scePadInit failed", rc);
        return false;
    }

    OrbisUserServiceInitializeParams params = {};
    params.priority = ORBIS_KERNEL_PRIO_FIFO_LOWEST;

    gtmmLog("GTMM: calling sceUserServiceInitialize");
    rc = sceUserServiceInitialize(&params);
    if (rc != 0) {
        gtmmLogCode("GTMM: sceUserServiceInitialize failed", rc);
        return false;
    }

    int userID = -1;
    gtmmLog("GTMM: calling sceUserServiceGetInitialUser");
    rc = sceUserServiceGetInitialUser(&userID);
    if (rc != 0) {
        gtmmLogCode("GTMM: sceUserServiceGetInitialUser failed", rc);
        return false;
    }

    gtmmLogCode("GTMM: initial user ID", userID);

    gtmmLog("GTMM: calling scePadOpen");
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
