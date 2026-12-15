#ifndef GTAV_INSTALLER_CORE_H
#define GTAV_INSTALLER_CORE_H

#include <string>

enum class InstallerStatus {
    OK,
    INVALID_TITLE_ID,
    ARCHIVE_INVALID,
    ARCHIVE_UNSAFE_PATH,
    IO_ERROR,
    BACKUP_EXISTS,
    NOT_INSTALLED,
    CONFIG_ERROR
};

InstallerStatus installVelora(const std::string& titleId);
InstallerStatus uninstallVelora(const std::string& titleId);
const char* installerStatusText(InstallerStatus status);

#endif
