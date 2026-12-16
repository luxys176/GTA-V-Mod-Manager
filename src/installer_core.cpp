#include "installer_core.h"
#include "embedded_assets.h"
#include "third_party/miniz.h"
#include "third_party/miniz_tinfl.h"
#include "third_party/miniz_zip.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <new>
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>
#include <cerrno>

namespace {
const char* kRoot = "/data/GTAVModManager";
const char* kStage = "/data/GTAVModManager/staging/Velora";
const char* kData = "/data/Velora";
const char* kPlugin = "/data/GoldHEN/plugins/Velora.sprx";
const char* kIni = "/data/GoldHEN/plugins.ini";
const char* kDataBackup = "/data/GTAVModManager/backups/Velora.data";
const char* kPluginBackup = "/data/GTAVModManager/backups/Velora.sprx";
const char* kIniEntryBackup = "/data/GTAVModManager/backups/Velora.plugins-entry";

bool exists(const char* path) {
    struct stat st;
    return stat(path, &st) == 0;
}
bool isDirectory(const char* path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}
bool makeDir(const char* path) {
    if (isDirectory(path)) return true;
    if (mkdir(path, 0777) == 0) return true;
    return errno == EEXIST && isDirectory(path);
}
bool makeParents(const std::string& path) {
    std::string current;
    for (size_t i = 0; i < path.size(); ++i) {
        current += path[i];
        if (path[i] == '/' && current.size() > 1 && !makeDir(current.c_str()))
            return false;
    }
    return true;
}
bool removeTree(const char* path) {
    struct stat st;
    if (lstat(path, &st) != 0) return errno == ENOENT;
    if (!S_ISDIR(st.st_mode)) return unlink(path) == 0;
    DIR* dir = opendir(path);
    if (!dir) return false;
    bool ok = true;
    struct dirent* ent;
    while ((ent = readdir(dir)) != nullptr) {
        if (!strcmp(ent->d_name, ".") || !strcmp(ent->d_name, "..")) continue;
        std::string child = std::string(path) + "/" + ent->d_name;
        if (!removeTree(child.c_str())) ok = false;
    }
    closedir(dir);
    return ok && rmdir(path) == 0;
}
bool validTitle(const std::string& id) {
    return id == "CUSA00419" || id == "CUSA00411";
}
bool safeArchivePath(const char* name, std::string& relative) {
    if (!name || !*name || name[0] == '/' || strchr(name, '\\') || strchr(name, ':'))
        return false;
    std::string p(name);
    if (p == "Velora/" || p == "Velora") { relative.clear(); return true; }
    if (p.compare(0, 7, "Velora/") != 0) return false;
    p.erase(0, 7);
    if (!p.empty() && p.back() == '/') p.pop_back();
    if (p.empty()) { relative.clear(); return true; }
    size_t start = 0;
    while (start <= p.size()) {
        size_t end = p.find('/', start);
        std::string part = p.substr(start, end == std::string::npos ? std::string::npos : end - start);
        if (part.empty() || part == "." || part == "..") return false;
        if (end == std::string::npos) break;
        start = end + 1;
    }
    relative = p;
    return true;
}
bool writeFile(const char* path, const void* data, size_t size) {
    if (!path || !makeParents(path)) return false;
    const std::string tempPath = std::string(path) + ".gtmm-tmp";
    FILE* f = fopen(tempPath.c_str(), "wb");
    if (!f) return false;
    bool ok = size == 0 || fwrite(data, 1, size, f) == size;
    if (fflush(f) != 0) ok = false;
    if (fclose(f) != 0) ok = false;
    if (ok && rename(tempPath.c_str(), path) == 0) return true;
    unlink(tempPath.c_str());
    return false;
}
bool readText(const char* path, std::string& out) {
    FILE* f = fopen(path, "rb");
    if (!f) {
        if (errno == ENOENT) { out.clear(); return true; }
        return false;
    }
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return false; }
    long n = ftell(f);
    if (n < 0 || n > 256 * 1024) { fclose(f); return false; }
    rewind(f);
    out.resize((size_t)n);
    bool ok = n == 0 || fread(&out[0], 1, (size_t)n, f) == (size_t)n;
    fclose(f);
    return ok;
}
bool updatePluginIni(const std::string& titleId, bool install) {
    std::string original;
    if (!readText(kIni, original)) return false;
    const std::string section = "[" + titleId + "]";
    const std::string entry = kPlugin;
    std::vector<std::string> lines;
    size_t pos = 0;
    while (pos < original.size()) {
        size_t end = original.find('\n', pos);
        std::string line = original.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(line);
        if (end == std::string::npos) { pos = original.size(); break; }
        pos = end + 1;
    }
    if (original.empty()) lines.clear();
    bool inSection = false, foundSection = false, foundEntry = false;
    size_t sectionEnd = lines.size();
    for (size_t i = 0; i < lines.size(); ++i) {
        if (!lines[i].empty() && lines[i][0] == '[') {
            if (inSection) { sectionEnd = i; break; }
            inSection = lines[i] == section;
            if (inSection) { foundSection = true; sectionEnd = lines.size(); }
        } else if (inSection && lines[i] == entry) {
            foundEntry = true;
            if (!install) lines[i].clear();
        }
    }
    if (install && !foundEntry) {
        if (!foundSection) {
            if (!lines.empty() && !lines.back().empty()) lines.push_back("");
            lines.push_back(section);
            lines.push_back(entry);
        } else {
            lines.insert(lines.begin() + sectionEnd, entry);
        }
    }
    std::string result;
    for (size_t i = 0; i < lines.size(); ++i) {
        if (lines[i].empty() && i + 1 == lines.size()) continue;
        result += lines[i];
        result += "\n";
    }
    return writeFile(kIni, result.data(), result.size());
}
bool pluginEntryExists(const std::string& contents, const std::string& titleId) {
    const std::string section = "[" + titleId + "]";
    size_t pos = 0;
    bool inSection = false;
    while (pos < contents.size()) {
        size_t end = contents.find('\n', pos);
        std::string line = contents.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty() && line[0] == '[')
            inSection = (line == section);
        else if (inSection && line == kPlugin)
            return true;
        if (end == std::string::npos) break;
        pos = end + 1;
    }
    return false;
}
InstallerStatus extractArchive() {
    mz_zip_archive zip;
    mz_zip_zero_struct(&zip);
    if (!g_velora_zip_size ||
        !mz_zip_reader_init_mem(&zip, g_velora_zip, g_velora_zip_size, 0))
        return InstallerStatus::ARCHIVE_INVALID;

    InstallerStatus result = InstallerStatus::OK;
    const mz_uint count = mz_zip_reader_get_num_files(&zip);
    const mz_uint64 maxTotalUncompressed = 128ULL * 1024ULL * 1024ULL;
    mz_uint64 totalUncompressed = 0;
    mz_uint extractedFiles = 0;
    if (count == 0 || count > 10000)
        result = InstallerStatus::ARCHIVE_INVALID;

    for (mz_uint i = 0; result == InstallerStatus::OK && i < count; ++i) {
        mz_zip_archive_file_stat st;
        if (!mz_zip_reader_file_stat(&zip, i, &st)) {
            result = InstallerStatus::ARCHIVE_INVALID;
            break;
        }
        std::string relative;
        if (!safeArchivePath(st.m_filename, relative)) {
            result = InstallerStatus::ARCHIVE_UNSAFE_PATH;
            break;
        }
        if (relative.empty()) continue;

        std::string target = std::string(kStage) + "/" + relative;
        if (st.m_is_directory) {
            if (!makeParents(target + "/")) result = InstallerStatus::IO_ERROR;
            continue;
        }
        if (st.m_uncomp_size > 32ULL * 1024ULL * 1024ULL ||
            st.m_uncomp_size > (mz_uint64)SIZE_MAX ||
            st.m_uncomp_size > maxTotalUncompressed - totalUncompressed) {
            result = InstallerStatus::ARCHIVE_INVALID;
            break;
        }
        totalUncompressed += st.m_uncomp_size;
        if (!makeParents(target)) {
            result = InstallerStatus::IO_ERROR;
            break;
        }

        size_t n = (size_t)st.m_uncomp_size;
        unsigned char* buffer = new (std::nothrow) unsigned char[n ? n : 1];
        if (!buffer) {
            result = InstallerStatus::IO_ERROR;
            break;
        }
        if (!mz_zip_reader_extract_to_mem(&zip, i, buffer, n, 0))
            result = InstallerStatus::ARCHIVE_INVALID;
        else if (!writeFile(target.c_str(), buffer, n))
            result = InstallerStatus::IO_ERROR;
        else
            ++extractedFiles;
        delete[] buffer;
    }

    mz_zip_reader_end(&zip);
    if (result == InstallerStatus::OK && extractedFiles == 0)
        result = InstallerStatus::ARCHIVE_INVALID;
    return result;
}
}

InstallerStatus installVelora(const std::string& titleId) {
    if (!validTitle(titleId)) return InstallerStatus::INVALID_TITLE_ID;
    if (!g_velora_sprx_size || !g_velora_zip_size) return InstallerStatus::ARCHIVE_INVALID;
    if (!makeDir(kRoot) || !makeDir("/data/GTAVModManager/staging") ||
        !makeDir("/data/GTAVModManager/backups") || !makeDir("/data/GoldHEN") ||
        !makeDir("/data/GoldHEN/plugins"))
        return InstallerStatus::IO_ERROR;
    if (exists(kDataBackup) || exists(kPluginBackup) || exists(kIniEntryBackup)) return InstallerStatus::BACKUP_EXISTS;

    removeTree(kStage);
    if (!makeDir(kStage)) return InstallerStatus::IO_ERROR;
    InstallerStatus archiveStatus = extractArchive();
    if (archiveStatus != InstallerStatus::OK) {
        removeTree(kStage);
        return archiveStatus;
    }

    const char* stagedPlugin = "/data/GTAVModManager/staging/Velora.sprx";
    if (!writeFile(stagedPlugin, g_velora_sprx, g_velora_sprx_size)) {
        removeTree(kStage);
        unlink(stagedPlugin);
        return InstallerStatus::IO_ERROR;
    }

    bool hadData = exists(kData);
    bool hadPlugin = exists(kPlugin);
    bool hadIni = exists(kIni);
    std::string originalIni;
    if (!readText(kIni, originalIni)) {
        removeTree(kStage);
        unlink(stagedPlugin);
        return InstallerStatus::CONFIG_ERROR;
    }

    // Registre se essa entrada ja existia antes da instalacao. Assim, ao
    // desinstalar, nao removemos uma configuracao que pertencia ao usuario.
    const char hadPluginEntry = pluginEntryExists(originalIni, titleId) ? '1' : '0';
    if (!writeFile(kIniEntryBackup, &hadPluginEntry, 1)) {
        removeTree(kStage);
        unlink(stagedPlugin);
        return InstallerStatus::IO_ERROR;
    }

    if (hadData && rename(kData, kDataBackup) != 0) {
        unlink(kIniEntryBackup);
        removeTree(kStage); unlink(stagedPlugin);
        return InstallerStatus::IO_ERROR;
    }
    if (hadPlugin && rename(kPlugin, kPluginBackup) != 0) {
        if (hadData) rename(kDataBackup, kData);
        unlink(kIniEntryBackup);
        removeTree(kStage); unlink(stagedPlugin);
        return InstallerStatus::IO_ERROR;
    }

    bool ok = rename(kStage, kData) == 0 && rename(stagedPlugin, kPlugin) == 0;
    if (ok) ok = updatePluginIni(titleId, true);
    if (!ok) {
        unlink(kPlugin);
        removeTree(kData);
        if (hadData) rename(kDataBackup, kData);
        if (hadPlugin) rename(kPluginBackup, kPlugin);
        if (hadIni) writeFile(kIni, originalIni.data(), originalIni.size());
        else unlink(kIni);
        unlink(kIniEntryBackup);
        removeTree(kStage);
        unlink(stagedPlugin);
        return InstallerStatus::IO_ERROR;
    }
    return InstallerStatus::OK;
}

InstallerStatus uninstallVelora(const std::string& titleId) {
    if (!validTitle(titleId))
        return InstallerStatus::INVALID_TITLE_ID;

    const char* dataQuarantine = "/data/GTAVModManager/staging/Velora.uninstall-data";
    const char* pluginQuarantine = "/data/GTAVModManager/staging/Velora.uninstall.sprx";
    const bool hasData = exists(kData);
    const bool hasPlugin = exists(kPlugin);
    const bool hasDataBackup = exists(kDataBackup);
    const bool hasPluginBackup = exists(kPluginBackup);
    bool hadPluginEntry = false;
    if (exists(kIniEntryBackup)) {
        FILE* marker = fopen(kIniEntryBackup, "rb");
        if (!marker)
            return InstallerStatus::CONFIG_ERROR;
        int markerValue = fgetc(marker);
        fclose(marker);
        if (markerValue != '0' && markerValue != '1')
            return InstallerStatus::CONFIG_ERROR;
        hadPluginEntry = markerValue == '1';
    }

    // Permite recuperar os backups mesmo se uma tentativa anterior deixou
    // os arquivos ativos ausentes.
    if (!hasData && !hasPlugin && !hasDataBackup && !hasPluginBackup)
        return InstallerStatus::NOT_INSTALLED;

    if (!makeDir(kRoot) || !makeDir("/data/GTAVModManager/staging") ||
        !makeDir("/data/GTAVModManager/backups"))
        return InstallerStatus::IO_ERROR;

    // Nunca sobrescreva uma quarentena deixada por uma operacao interrompida.
    if (exists(dataQuarantine) || exists(pluginQuarantine))
        return InstallerStatus::BACKUP_EXISTS;

    const bool hadIni = exists(kIni);
    std::string originalIni;
    if (!readText(kIni, originalIni))
        return InstallerStatus::CONFIG_ERROR;

    bool movedData = false;
    bool movedPlugin = false;
    bool restoredData = false;
    bool restoredPlugin = false;

    if (hasData) {
        if (rename(kData, dataQuarantine) != 0)
            return InstallerStatus::IO_ERROR;
        movedData = true;
    }
    if (hasPlugin) {
        if (rename(kPlugin, pluginQuarantine) != 0) {
            if (movedData) rename(dataQuarantine, kData);
            return InstallerStatus::IO_ERROR;
        }
        movedPlugin = true;
    }

    if (hasDataBackup) {
        if (rename(kDataBackup, kData) != 0)
            goto rollback_uninstall;
        restoredData = true;
    }
    if (hasPluginBackup) {
        if (rename(kPluginBackup, kPlugin) != 0)
            goto rollback_uninstall;
        restoredPlugin = true;
    }

    // Se a linha ja existia antes, mantenha-a para o plugin original que
    // foi restaurado do backup. Caso contrario, remova apenas nossa entrada.
    if (!updatePluginIni(titleId, hadPluginEntry))
        goto rollback_uninstall;

    // A desinstalacao ja esta confirmada; agora descarte somente os arquivos
    // da instalacao atual, nunca os backups do usuario que foram restaurados.
    if (movedPlugin && unlink(pluginQuarantine) != 0)
        return InstallerStatus::IO_ERROR;
    if (movedData && !removeTree(dataQuarantine))
        return InstallerStatus::IO_ERROR;
    if (exists(kIniEntryBackup))
        unlink(kIniEntryBackup);
    return InstallerStatus::OK;

rollback_uninstall:
    if (restoredPlugin) rename(kPlugin, kPluginBackup);
    if (restoredData) rename(kData, kDataBackup);
    if (movedPlugin) rename(pluginQuarantine, kPlugin);
    if (movedData) rename(dataQuarantine, kData);
    if (hadIni)
        writeFile(kIni, originalIni.data(), originalIni.size());
    else
        unlink(kIni);
    return InstallerStatus::IO_ERROR;
}

const char* installerStatusText(InstallerStatus status) {
    switch (status) {
        case InstallerStatus::OK: return "Operacao concluida.";
        case InstallerStatus::INVALID_TITLE_ID: return "Regiao do GTA V invalida.";
        case InstallerStatus::ARCHIVE_INVALID: return "Arquivo Velora invalido.";
        case InstallerStatus::ARCHIVE_UNSAFE_PATH: return "Caminho inseguro no ZIP.";
        case InstallerStatus::IO_ERROR: return "Falha de leitura ou gravacao.";
        case InstallerStatus::BACKUP_EXISTS: return "Backup anterior encontrado; remova manualmente apos verificar.";
        case InstallerStatus::NOT_INSTALLED: return "Velora nao esta instalado.";
        case InstallerStatus::CONFIG_ERROR: return "Nao foi possivel atualizar plugins.ini.";
    }
    return "Erro desconhecido.";
}
