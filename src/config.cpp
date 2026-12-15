
#include "config.h"

Config::Config() {
    region = GameRegion::UNKNOWN;
}

void Config::setRegion(GameRegion newRegion) {
    region = newRegion;
}

std::string Config::getRegionName() const {
    switch (region) {
        case GameRegion::USA:
            return "USA";

        case GameRegion::EUR:
            return "Europa";

        default:
            return "Nao selecionada";
    }
}

std::string Config::getTitleID() const {
    switch (region) {
        case GameRegion::USA:
            return "CUSA00419";

        case GameRegion::EUR:
            return "CUSA00411";

        default:
            return "";
    }
}

