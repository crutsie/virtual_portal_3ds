#include "sd_browser.hpp"
#include "types.hpp"
#include <CTRPluginFramework.hpp>
#include <algorithm>
#include <vector>

namespace SkylandersPortal {

using namespace CTRPluginFramework;

static bool HasSupportedExtension(const std::string& name) {
    auto dot = name.find_last_of('.');
    if (dot == std::string::npos) return false;
    std::string ext = name.substr(dot);
    for (char& c : ext) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return ext == ".bin" || ext == ".dmp" || ext == ".dump" || ext == ".sky";
}

bool BrowseSkylanderDump(std::string& outSelectedPath) {
    if (!Directory::IsExists(SKYLANDERS_SD_DIR)) {
        Directory::Create(SKYLANDERS_SD_DIR);
        MessageBox(
            "Carpeta creada",
            "No existía /3ds/Skylanders/. Se ha creado la carpeta en la SD. Copia tus dumps (.bin/.dump/.sky) de 1024 bytes ahí."
        )();
        return false;
    }

    std::string currentDir = SKYLANDERS_SD_DIR;

    while (true) {
        Directory dir;
        if (Directory::Open(dir, currentDir) != 0) {
            MessageBox("Error de SD", "No se pudo abrir el directorio: " + currentDir)();
            return false;
        }

        std::vector<std::string> subdirs;
        std::vector<std::string> files;
        dir.ListDirectories(subdirs);
        dir.ListFiles(files);

        std::sort(subdirs.begin(), subdirs.end());
        std::sort(files.begin(), files.end());

        std::vector<std::string> labels;
        std::vector<std::string> paths;
        std::vector<bool> isDirectory;

        if (currentDir != SKYLANDERS_SD_DIR) {
            labels.push_back(".. (Subir carpeta)");
            auto slash = currentDir.find_last_of('/');
            paths.push_back(slash != std::string::npos ? currentDir.substr(0, slash) : SKYLANDERS_SD_DIR);
            isDirectory.push_back(true);
        }

        for (const auto& d : subdirs) {
            labels.push_back("[DIR] " + d);
            paths.push_back(currentDir + "/" + d);
            isDirectory.push_back(true);
        }

        for (const auto& f : files) {
            if (HasSupportedExtension(f)) {
                labels.push_back(f);
                paths.push_back(currentDir + "/" + f);
                isDirectory.push_back(false);
            }
        }

        if (labels.empty()) {
            MessageBox(
                "Sin dumps compatibles",
                "No se encontraron archivos .bin, .dmp, .dump o .sky en " + currentDir
            )();
            return false;
        }

        Keyboard kb("Skylanders SD: " + currentDir);
        kb.Populate(labels);
        int choice = kb.Open();
        if (choice < 0 || choice >= static_cast<int>(paths.size())) {
            return false; // Usuario canceló con B
        }

        if (isDirectory[choice]) {
            currentDir = paths[choice];
            continue;
        }

        outSelectedPath = paths[choice];
        return true;
    }
}

} // namespace SkylandersPortal
