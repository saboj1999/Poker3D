#include "ChessPgnFiles.h"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <shlobj.h>
#endif
namespace chess::pgnfiles {
std::filesystem::path defaultFolder() {
#ifdef _WIN32
    PWSTR documents=nullptr;
    const auto h=SHGetKnownFolderPath(FOLDERID_Documents,0,nullptr,&documents);
    std::filesystem::path result;
    if(SUCCEEDED(h) && documents) result=documents;
    CoTaskMemFree(documents);
    if(!result.empty()) return result/"Poker3D"/"Chess";
#else
    if(const char* home=std::getenv("HOME");home && *home)
        return std::filesystem::path(home)/"Documents"/"Poker3D"/"Chess";
#endif
    return std::filesystem::current_path()/"Chess Exports";
}
}
