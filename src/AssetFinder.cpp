#include "AssetFinder.hpp"
#include <cctype>
#include <raylib.h>

namespace {
 
    std::string Normalize(const std::string& s) {
        std::string out;
        int depth = 0;
        for (char c : s) {
            if (c == '(') { ++depth; continue; }
            if (c == ')') { if (depth > 0) --depth; continue; }
            if (depth > 0) continue;
            if (c == ' ' || c == '_' || c == '-') continue;
            out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
        }
        return out;
    }
}

std::string FindAsset(const std::string& root, const std::string& baseName,
                      const char* extensions) {
    const std::string wanted = Normalize(baseName);
    std::string found;

    FilePathList files = LoadDirectoryFilesEx(root.c_str(), extensions, true);
    for (unsigned int i = 0; i < files.count && found.empty(); ++i) {
        const std::string name = GetFileNameWithoutExt(files.paths[i]);
        if (Normalize(name) == wanted) found = files.paths[i];
    }
    const unsigned int scanned = files.count;
    UnloadDirectoryFiles(files);   // always release the list

    if (found.empty())
        TraceLog(LOG_WARNING, "Asset NOT found: '%s' in %s (scanned %u files)",
                 baseName.c_str(), root.c_str(), scanned);
    else
        TraceLog(LOG_INFO, "Asset found: '%s' -> %s", baseName.c_str(), found.c_str());
    return found;
}