
#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <orbis/Pad.h>
#include <orbis/UserService.h>

class Controller {
private:
    int handle;
    OrbisPadData data;
    unsigned int previousButtons;
    unsigned int currentButtons;

public:
    Controller();

    bool initialize();
    bool poll();

    bool up() const;
    bool down() const;
    bool left() const;
    bool right() const;

    bool confirm() const;
    bool back() const;
    bool options() const;
};

#endif
