
#include "controller.h"

Controller::Controller()
    : handle(-1),
      previousButtons(0),
      currentButtons(0) {
}

bool Controller::initialize() {
    if (scePadInit() != 0)
        return false;

    OrbisUserServiceInitializeParams params = {};
    params.priority = ORBIS_KERNEL_PRIO_FIFO_LOWEST;

    if (sceUserServiceInitialize(&params) != 0)
        return false;

    int userID = -1;

    if (sceUserServiceGetInitialUser(&userID) != 0)
        return false;

    handle = scePadOpen(userID, 0, 0, nullptr);

    return handle >= 0;
}

bool Controller::poll() {
    if (handle < 0)
        return false;

    previousButtons = currentButtons;

    if (scePadReadState(handle, &data) != 0)
        return false;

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
