
#include "config.h"
#include <cstdio>
#include <cstring>

static const char* CONFIG_PATH = "/data/GTAVModManager.cfg";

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

bool Config::load() {
    FILE* file = fopen(CONFIG_PATH, "r");

    if (!file)
        return false;

    char value[16] = {};

    if (!fgets(value, sizeof(value), file)) {
        fclose(file);
        return false;
    }

    fclose(file);

    if (strcmp(value, "USA\n") == 0 ||
        strcmp(value, "USA") == 0) {
        region = GameRegion::USA;
        return true;
    }

    if (strcmp(value, "EUR\n") == 0 ||
        strcmp(value, "EUR") == 0) {
        region = GameRegion::EUR;
        return true;
    }

    region = GameRegion::UNKNOWN;
    return false;
}

bool Config::save() const {
    const char* value = "UNKNOWN";
    if (region == GameRegion::USA)
        value = "USA";
    else if (region == GameRegion::EUR)
        value = "EUR";

    // Nao trunque a configuracao valida se a gravacao for interrompida.
    const char* tempPath = "/data/GTAVModManager.cfg.tmp";
    FILE* file = fopen(tempPath, "wb");
    if (!file)
        return false;

    bool success = fprintf(file, "%s\n", value) > 0;
    if (fflush(file) != 0)
        success = false;
    if (fclose(file) != 0)
        success = false;

    if (success && rename(tempPath, CONFIG_PATH) == 0)
        return true;

    remove(tempPath);
    return false;
}
