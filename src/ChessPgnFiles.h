#pragma once

#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <optional>
#include <string_view>
#include <string>

namespace chess::pgnfiles {
std::filesystem::path defaultFolder();
inline std::tm localTime() {
    const auto now=std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local,&now);
#else
    localtime_r(&now,&local);
#endif
    return local;
}
inline std::string dateTag() {
    const auto tm=localTime();
    char date[16]{};
    return std::strftime(date,sizeof(date),"%Y.%m.%d",&tm)?date:"????.??.??";
}
inline std::optional<std::filesystem::path> save(const std::filesystem::path& folder,
                                                 std::uint32_t match,std::string_view pgn) {
    if(pgn.empty())return std::nullopt;
    std::error_code ec;
    std::filesystem::create_directories(folder,ec);
    if(ec)return std::nullopt;
    const auto tm=localTime();
    char time[32]{};
    if(!std::strftime(time,sizeof(time),"%Y%m%d-%H%M%S",&tm))return std::nullopt;
    const std::string stem=std::string("Poker3D-Chess-")+time+"-"+std::to_string(match);
    for(unsigned i=0;i<100;++i) {
        const auto file=folder/(stem+(i?"-"+std::to_string(i):"")+".pgn");
        FILE* out=nullptr;
#ifdef _WIN32
        const int result=_wfopen_s(&out,file.c_str(),L"wbx");
#else
        out=std::fopen(file.c_str(),"wbx");
        const int result=out?0:errno;
#endif
        if(!out) {
            if(result==EEXIST || std::filesystem::exists(file,ec))continue;
            return std::nullopt;
        }
        // Exclusive creation ensures repeated exports never overwrite a game.
        const bool complete=std::fwrite(pgn.data(),1,pgn.size(),out)==pgn.size();
        const bool closed=std::fclose(out)==0;
        if(complete && closed)return file;
        std::filesystem::remove(file,ec);
        return std::nullopt;
    }
    return std::nullopt;
}
}
