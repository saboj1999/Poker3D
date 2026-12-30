#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <mmsystem.h>
// Win32 compatibility aliases conflict with normal casino geometry names.
#ifdef near
#undef near
#endif
#ifdef far
#undef far
#endif
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace workshop {
namespace arcadefs=std::filesystem;
class ArcadeSession {
    using Clock=std::chrono::steady_clock;
    static constexpr uint32_t Width=1280, Height=960, Bytes=Width*Height*4;
    static constexpr uint32_t Header=32;
    PROCESS_INFORMATION child_{};
    HANDLE job_{};
    arcadefs::path base_;
    arcadefs::path session_;
    bool running_{},active_{},left_{},right_{},up_{},down_{},ready_{},haveFrame_{};
    uint32_t sent_{},ack_{},frameSeq_{},soundWord_{},inFlightEdge_{};
    uint8_t queuedEdge_{};
    ULONGLONG written_{};
    Clock::time_point heartbeat_{};
    std::vector<uint8_t> file_=std::vector<uint8_t>(Header+Bytes);
    std::vector<uint8_t> current_=std::vector<uint8_t>(Bytes);

    static uint32_t u32(const uint8_t* b) {
        return uint32_t(b[0])|uint32_t(b[1])<<8|uint32_t(b[2])<<16|uint32_t(b[3])<<24;
    }
    static std::wstring quote(const arcadefs::path& p) {
        // Paths are validated as existing files/dirs, and none is passed via a shell.
        const auto s=p.wstring();
        if(s.find(L'"')!=std::wstring::npos || s.ends_with(L"\\"))
            throw std::runtime_error("Invalid arcade path");
        return L"\""+s+L"\"";
    }
    static arcadefs::path nodePath() {
        // Consult SearchPath explicitly using PATH, not the working directory.
        const auto size=GetEnvironmentVariableW(L"PATH",nullptr,0);
        if(!size)throw std::runtime_error("Node.js not available in PATH");
        std::wstring env(size,L'\0');
        GetEnvironmentVariableW(L"PATH",env.data(),size);
        std::wstring found(32768,L'\0');
        const auto n=SearchPathW(env.c_str(),L"node.exe",nullptr,DWORD(found.size()),found.data(),nullptr);
        if(!n||n>=found.size())throw std::runtime_error("Install Node.js or add it to PATH to play the arcade");
        found.resize(n);return arcadefs::canonical(arcadefs::path(found));
    }
    bool write(bool active,bool left,bool right,uint8_t edge,bool up=false,bool down=false) {
        if(!running_||sent_==std::numeric_limits<uint32_t>::max())return false;
        const auto tmp=session_/L"input.tmp",dest=session_/L"input.json";
        std::ofstream out(tmp,std::ios::binary|std::ios::trunc);
        if(!out)return false;
        const auto b=[](bool v){return v?"true":"false";};
        out<<"{\"seq\":"<<sent_+1<<",\"active\":"<<b(active)<<",\"down\":{\"left\":"<<b(left)
           <<",\"right\":"<<b(right)<<",\"up\":"<<b(up)<<",\"down\":"<<b(down)<<"},\"pressed\":{\"start\":"<<b(edge&1)
           <<",\"reset\":"<<b(edge&2)<<",\"pause\":"<<b(edge&4)<<",\"jam\":"<<b(edge&8)<<"}}";
        out.close();
        if(!out || !MoveFileExW(tmp.c_str(),dest.c_str(),MOVEFILE_REPLACE_EXISTING))return false;
        ++sent_;if(edge)inFlightEdge_=sent_;
        active_=active;left_=left;right_=right;up_=up;down_=down;heartbeat_=Clock::now();return true;
    }
public:
    ArcadeSession()=default;
    ArcadeSession(const ArcadeSession&)=delete;
    ArcadeSession& operator=(const ArcadeSession&)=delete;
    ~ArcadeSession(){stop();}
    bool running() const {return running_&&WaitForSingleObject(child_.hProcess,0)==WAIT_TIMEOUT;}
    bool ready() const {return running()&&ready_;}
    uint32_t ack() const {return ack_;}
    uint32_t frameSeq() const {return frameSeq_;}
    uint32_t soundWord() const {return soundWord_;}
    uint32_t inputSeq() const {return sent_;}
    const auto& frame() const {return current_;}
    const auto& sessionPath() const {return session_;}
    void start(const arcadefs::path& base,const arcadefs::path& selected) {
        if(running_)throw std::runtime_error("Arcade process already started");
        const auto bridge=arcadefs::canonical(base/L"bridge"/L"Bridge.cjs");
        const auto project=arcadefs::canonical(selected);
        if(!arcadefs::is_regular_file(project/L"cartridge.json") || !arcadefs::is_regular_file(project/L"src"/L"game.js"))
            throw std::runtime_error("Choose a trusted local folder containing cartridge.json and src/game.js");
        if(project.root_name().wstring().starts_with(L"\\")||!arcadefs::is_directory(project))
            throw std::runtime_error("Only an explicit local cartridge folder can run");
        const auto node=nodePath();
        base_=arcadefs::canonical(base);
        session_=base_/(L"arcade-session-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
        if(!arcadefs::create_directory(session_))throw std::runtime_error("Could not create isolated arcade session");
        auto command=quote(node)+L" "+quote(bridge)+L" --project "+quote(project)+L" --session "+quote(session_);
        STARTUPINFOW info{};info.cb=sizeof(info);
        job_=CreateJobObjectW(nullptr,nullptr);
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if(job_&&!SetInformationJobObject(job_,JobObjectExtendedLimitInformation,&limits,sizeof(limits))){
            CloseHandle(job_);job_=nullptr;
        }
        if(!CreateProcessW(node.c_str(),command.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW|CREATE_SUSPENDED,nullptr,
            base.c_str(),&info,&child_)){
            if(job_){CloseHandle(job_);job_=nullptr;}
            std::error_code ignored;arcadefs::remove(session_,ignored); // created, still empty
            throw std::runtime_error("Could not start hidden arcade host");
        }
        if(job_&&!AssignProcessToJobObject(job_,child_.hProcess)){CloseHandle(job_);job_=nullptr;}
        running_=true;
        if(ResumeThread(child_.hThread)==DWORD(-1)){TerminateProcess(child_.hProcess,1);stop();throw std::runtime_error("Could not resume arcade host");}
        write(false,false,false,0);
    }
    bool poll() {
        if(!running())return false;
        const auto p=session_/L"frame.rgba";WIN32_FILE_ATTRIBUTE_DATA meta{};
        if(!GetFileAttributesExW(p.c_str(),GetFileExInfoStandard,&meta))return false;
        const ULONGLONG stamp=(ULONGLONG(meta.ftLastWriteTime.dwHighDateTime)<<32)|meta.ftLastWriteTime.dwLowDateTime;
        if(stamp==written_||meta.nFileSizeHigh!=0||meta.nFileSizeLow!=Header+Bytes)return false;
        HANDLE h=CreateFileW(p.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
            nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
        if(h==INVALID_HANDLE_VALUE)return false;
        BY_HANDLE_FILE_INFORMATION actual{};DWORD used=0;
        const bool ok=GetFileInformationByHandle(h,&actual)&&actual.nFileSizeHigh==0&&
            actual.nFileSizeLow==Header+Bytes && ReadFile(h,file_.data(),Header+Bytes,&used,nullptr)&&used==Header+Bytes;
        CloseHandle(h);
        if(!ok)return false;
        const auto* b=file_.data();
        if(std::memcmp(b,"AWF1",4)!=0||u32(b+12)!=Width||u32(b+16)!=Height||u32(b+20)!=Width*4||
            u32(b+24)!=Bytes||(u32(b+28)&255)>7||u32(b+4)<=frameSeq_||u32(b+8)>sent_)return false;
        written_=(ULONGLONG(actual.ftLastWriteTime.dwHighDateTime)<<32)|actual.ftLastWriteTime.dwLowDateTime;
        frameSeq_=u32(b+4);soundWord_=u32(b+28);ack_=std::max(ack_,u32(b+8));ready_=true;
        std::memcpy(current_.data(),b+Header,Bytes);haveFrame_=true;
        return true;
    }
    void input(bool active,bool left,bool right,uint8_t edge,bool up=false,bool down=false) {
        if(!running())return;
        if(!active){
            queuedEdge_=0;
            if(active_||left_||right_||up_||down_)
                write(false,false,false,0);
            return;
        }
        queuedEdge_|=edge;
        // Never overwrite an unacknowledged edge; exit/focus loss deliberately cancels it.
        if(inFlightEdge_>ack_)return;
        if(queuedEdge_||left!=left_||right!=right_||up!=up_||down!=down_||active!=active_||
           Clock::now()-heartbeat_>std::chrono::milliseconds(450)){
            if(write(true,left,right,queuedEdge_,up,down))queuedEdge_=0;
        }
    }
    std::string errorText() const {
        if(session_.empty())return {};
        std::error_code ec;
        const auto f=session_/L"status.json";
        if(arcadefs::file_size(f,ec)>8192 || ec)return {};
        std::ifstream in(f,std::ios::binary);
        return {std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>()};
    }
    void stop() noexcept {
        if(!running_)return;
        try{
            std::ofstream stop(session_/L"stop",std::ios::binary|std::ios::trunc);
            stop<<"stop\n";stop.close();
        }catch(...){}
        if(WaitForSingleObject(child_.hProcess,2500)==WAIT_TIMEOUT)
            TerminateProcess(child_.hProcess,1); // only the hidden child created above
        CloseHandle(child_.hThread);CloseHandle(child_.hProcess);
        child_={};running_=false;
        if(job_){CloseHandle(job_);job_=nullptr;}
        // Only retire the unique session tree created and owned above.
        // Never traverse a replaced reparse point.
        try {
            if(session_.parent_path()==base_&&session_.filename().wstring().starts_with(L"arcade-session-")&&
               arcadefs::canonical(session_)==session_){
                const DWORD attributes=GetFileAttributesW(session_.c_str());
                if(attributes!=INVALID_FILE_ATTRIBUTES&&!(attributes&FILE_ATTRIBUTE_REPARSE_POINT)){
                    std::error_code ignored;arcadefs::remove_all(session_,ignored);
                }
            }
        } catch(...){}
    }
};
}
