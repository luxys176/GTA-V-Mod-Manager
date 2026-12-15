
#ifndef GTAV_CONFIG_H
#define GTAV_CONFIG_H

#include <string>

enum class GameRegion {
    UNKNOWN,
    USA,
    EUR
};

class Config {
public:
    GameRegion region;

    Config();

    void setRegion(GameRegion newRegion);
    std::string getRegionName() const;
    std::string getTitleID() const;

    bool load();
    bool save() const;
};

#endif
