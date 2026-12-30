#include "ArcadeHighScores.h"
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <limits>
#include <random>
#include <set>
#include <sstream>
#include <system_error>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <io.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif
namespace Poker3D::ArcadeHighScores {
namespace fs=std::filesystem;
namespace {
[[noreturn]] void fail(Error e,const char* msg){throw StoreError(e,msg);}
struct Record {
    std::string id,owner,letters;
    BoardKey key;
    uint64_t score{},time{},expires{},serial{};
    Status status{};
};
using Records=std::vector<Record>;
constexpr std::size_t maxBytes=32*1024*1024;
void timeCheck(uint64_t n){if(!n||n>maxTimestamp-claimSeconds)fail(Error::Invalid,"invalid trusted UTC clock");}
std::string randomId() {
    std::random_device rd;std::string s(32,'0');
    constexpr char hex[]="0123456789abcdef";
    for(unsigned i=0;i<4;++i) {
        auto x=static_cast<uint32_t>(rd());
        for(unsigned j=0;j<8;++j){s[i*8+j]=hex[x&15];x>>=4;}
    }
    return s;
}
bool normalPath(const fs::path& p) {
    std::error_code ec;const auto s=fs::symlink_status(p,ec);
    if(ec==std::errc::no_such_file_or_directory)return true;
    if(ec)return false;
    if(fs::is_symlink(s))return false;
#ifdef _WIN32
    const auto flags=GetFileAttributesW(p.c_str());
    if(flags!=INVALID_FILE_ATTRIBUTES&&(flags&FILE_ATTRIBUTE_REPARSE_POINT))return false;
#endif
    return true;
}
void normalTree(const fs::path& p) {
    // Reject junction/symlink components to avoid redirecting the data store.
    for(fs::path part=p;!part.empty();) {
        if(!normalPath(part))fail(Error::Io,"unsafe data path");
        auto prev=part.parent_path();if(prev==part)break;part=std::move(prev);
    }
}
void ensureDirectory(const fs::path& p) {
    normalTree(p);std::error_code ec;fs::create_directories(p,ec);
    if(ec||!fs::is_directory(p,ec)||ec)fail(Error::Io,"cannot create leaderboard directory");
    normalTree(p);
}
struct Lock {
#ifdef _WIN32
    HANDLE handle=INVALID_HANDLE_VALUE;
#else
    int fd=-1;
#endif
    explicit Lock(const fs::path& p) {
        if(!normalPath(p))fail(Error::Io,"unsafe lock path");
#ifdef _WIN32
        handle=CreateFileW(p.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(handle==INVALID_HANDLE_VALUE) {
            if(GetLastError()==ERROR_SHARING_VIOLATION)fail(Error::Busy,"leaderboard busy");
            fail(Error::Io,"cannot open leaderboard lock");
        }
#else
        fd=::open(p.c_str(),O_CREAT|O_RDWR|O_CLOEXEC|O_NOFOLLOW,0600);
        if(fd<0)fail(Error::Io,"cannot open leaderboard lock");
        if(::flock(fd,LOCK_EX|LOCK_NB)!=0){const auto e=errno;::close(fd);fd=-1;fail(e==EWOULDBLOCK?Error::Busy:Error::Io,"leaderboard lock failed");}
#endif
    }
    Lock(const Lock&)=delete; Lock& operator=(const Lock&)=delete;
    ~Lock(){
#ifdef _WIN32
        if(handle!=INVALID_HANDLE_VALUE)CloseHandle(handle);
#else
        if(fd>=0)::close(fd);
#endif
    }
};
uint64_t checksum(std::string_view s) {
    // FNV-1a detects torn/corrupt snapshots; NOT an anti-cheat signature.
    uint64_t acc=14695981039346656037ULL;
    for(unsigned char c:s){acc^=c;acc*=1099511628211ULL;}
    return acc;
}
std::vector<std::string_view> fields(std::string_view line) {
    std::vector<std::string_view> a;
    while(true){auto p=line.find('\t');a.push_back(line.substr(0,p));if(p==std::string_view::npos)break;line.remove_prefix(p+1);if(a.size()>16)fail(Error::Corrupt,"too many fields");}
    return a;
}
uint64_t number(std::string_view s) {
    uint64_t n{};auto [p,e]=std::from_chars(s.data(),s.data()+s.size(),n);
    if(s.empty()||e!=std::errc{}||p!=s.data()+s.size())fail(Error::Corrupt,"bad number");
    return n;
}
char laneChar(Lane lane){return lane==Lane::Test?'T':'L';}
std::string serialize(const Records& rows,Lane lane) {
    std::ostringstream s;
    for(auto& r:rows)
        s<<r.id<<'\t'<<r.owner<<'\t'<<unsigned(r.key.variant)<<'\t'<<r.key.rules<<'\t'<<unsigned(r.key.mode)<<'\t'
         <<r.score<<'\t'<<r.time<<'\t'<<r.expires<<'\t'<<r.serial<<'\t'<<unsigned(r.status)<<'\t'<<(r.letters.empty()?"-":r.letters)<<'\n';
    const auto body=s.str();
    return "WHHS1\t"+std::string(1,laneChar(lane))+"\t"+std::to_string(rows.size())+"\t"+std::to_string(checksum(body))+"\n"+body;
}
Records load(const fs::path& p,Lane lane) {
    if(!normalPath(p))fail(Error::Io,"unsafe scoreboard file path");
    std::error_code ec;bool exists=fs::exists(p,ec);
    if(ec)fail(Error::Io,"cannot inspect scoreboard");
    if(!exists)return {};
    if(!fs::is_regular_file(p,ec)||ec)fail(Error::Io,"not a scoreboard file");
    const auto size=fs::file_size(p,ec);
    if(ec||size>maxBytes||size==0)fail(Error::Corrupt,"invalid scoreboard file size");
    std::ifstream in(p,std::ios::binary);
    std::string text(static_cast<std::size_t>(size),'\0');
    if(!in.read(text.data(),static_cast<std::streamsize>(size)))fail(Error::Io,"short scoreboard read");
    if(in.peek()!=EOF)fail(Error::Io,"scoreboard changed during read");
    std::string_view data(text);
    auto pos=data.find('\n');
    if(pos==std::string_view::npos)fail(Error::Corrupt,"missing scoreboard header");
    auto h=fields(data.substr(0,pos));data.remove_prefix(pos+1);
    if(h.size()!=4||h[0]!="WHHS1"||h[1]!=std::string(1,laneChar(lane)))fail(Error::Corrupt,"wrong scoreboard format or lane");
    const auto count=number(h[2]);
    if(count>recordLimit||number(h[3])!=checksum(data))fail(Error::Corrupt,"scoreboard checksum/count failed");
    Records rows;rows.reserve(static_cast<std::size_t>(count));std::set<std::string> ids;
    uint64_t previous=0;
    while(!data.empty()){
        auto end=data.find('\n');
        if(end==std::string_view::npos||end>512)fail(Error::Corrupt,"invalid record line");
        auto f=fields(data.substr(0,end));data.remove_prefix(end+1);
        if(f.size()!=11||!hexId(f[0])||!ownerId(f[1]))fail(Error::Corrupt,"invalid record identity");
        uint64_t v=number(f[2]),r=number(f[3]),m=number(f[4]),status=number(f[9]);
        if(v<1||v>7||r<1||r>65535||m<1||m>2||status<1||status>5)fail(Error::Corrupt,"invalid registry key or state");
        Record row{std::string(f[0]),std::string(f[1]),f[10]=="-"?"":std::string(f[10]),
             {Variant(v),uint16_t(r),Mode(m)},number(f[5]),number(f[6]),number(f[7]),number(f[8]),Status(status)};
        if(!valid(row.key)||row.score>scoreLimit(row.key)||!row.time||row.time>maxTimestamp-claimSeconds||
            row.expires!=row.time+claimSeconds||row.serial!=previous+1||!ids.insert(row.id).second||
            (row.status==Status::Saved?(!initials(row.letters)||*initials(row.letters)!=row.letters||!row.score):!row.letters.empty())||
            (row.status==Status::Pending&&!row.score))
            fail(Error::Corrupt,"invalid record payload");
        previous=row.serial;rows.push_back(std::move(row));if(rows.size()>count)fail(Error::Corrupt,"unexpected extra rows");
    }
    if(rows.size()!=count)fail(Error::Corrupt,"record count differs");
    return rows;
}
void save(const fs::path& p,const Records& rows,Lane lane) {
    if(rows.size()>recordLimit)fail(Error::Capacity,"leaderboard record capacity");
    auto data=serialize(rows,lane);if(data.size()>maxBytes)fail(Error::Capacity,"leaderboard byte capacity");
    auto temp=p;temp+=fs::path(".tmp."+randomId());
    if(!normalPath(p)||!normalPath(temp))fail(Error::Io,"unsafe scoreboard save path");
    FILE* file=nullptr;
#ifdef _WIN32
    if(_wfopen_s(&file,temp.c_str(),L"wbx")!=0)file=nullptr;
#else
    file=std::fopen(temp.c_str(),"wbx");
#endif
    if(!file)fail(Error::Io,"cannot exclusively create scoreboard temporary");
    bool ok=std::fwrite(data.data(),1,data.size(),file)==data.size()&&std::fflush(file)==0;
#ifdef _WIN32
    if(ok)ok=_commit(_fileno(file))==0;
#else
    if(ok)ok=::fsync(fileno(file))==0;
#endif
    if(std::fclose(file)!=0)ok=false;
    std::error_code ec;
    if(ok) {
#ifdef _WIN32
        ok=MoveFileExW(temp.c_str(),p.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
#else
        ok=::rename(temp.c_str(),p.c_str())==0;
        if(ok) {
            const auto fd=::open(p.parent_path().c_str(),O_RDONLY|O_DIRECTORY|O_CLOEXEC);
            if(fd<0)ok=false;else {ok=::fsync(fd)==0;::close(fd);}
        }
#endif
    }
    if(!ok){fs::remove(temp,ec);fail(Error::Io,"atomic scoreboard write failed; retry/read before reporting success");}
}
bool earlier(const Record& a,const Record& b) {
    if(a.score!=b.score)return a.score>b.score;
    // Completion serial, not client clock, breaks ties; earlier earned wins.
    return a.serial<b.serial;
}
std::vector<const Record*> ranking(const Records& rows,BoardKey k,bool includesPending,uint64_t now) {
    std::vector<const Record*> out;
    for(const auto& r:rows)if(r.key==k&&(r.status==Status::Saved||
        (includesPending&&r.status==Status::Pending&&now<r.expires)))out.push_back(&r);
    std::sort(out.begin(),out.end(),[](auto a,auto b){return earlier(*a,*b);});
    if(out.size()>topLimit)out.resize(topLimit);
    return out;
}
std::optional<std::size_t> rankOf(const Records& rows,const Record& r,uint64_t now) {
    if(r.status!=Status::Saved&&r.status!=Status::Pending)return {};
    auto list=ranking(rows,r.key,r.status==Status::Pending,now);
    for(std::size_t i=0;i<list.size();++i)if(list[i]->id==r.id)return i+1;
    return {};
}
Receipt receipt(const Records& rows,const Record& r,bool fresh,uint64_t now) {
    const auto st=r.status==Status::Pending&&now>=r.expires?Status::Expired:r.status;
    return {r.id,r.key,r.score,r.time,r.expires,st,fresh,rankOf(rows,r,now)};
}
Record* find(Records& rows,std::string_view id) {
    auto it=std::find_if(rows.begin(),rows.end(),[&](auto& r){return r.id==id;});
    return it==rows.end()?nullptr:&*it;
}
void accessCheck(std::string_view id,std::string_view owner,uint64_t now) {
    timeCheck(now);if(!hexId(id)||!ownerId(owner))fail(Error::Invalid,"invalid authenticated ticket");
}
void checkOwner(const Record& r,std::string_view owner){if(r.owner!=owner)fail(Error::NotAuthorized,"ticket owner mismatch");}
bool expire(Records& rows,uint64_t now) {
    bool changed=false;
    for(auto& r:rows)if(r.status==Status::Pending&&now>=r.expires){r.status=Status::Expired;changed=true;}
    return changed;
}
}
fs::path defaultDataRoot(){
#ifdef _WIN32
    // Wide environment path for non-ASCII Windows profile names.
    const wchar_t* p=_wgetenv(L"LOCALAPPDATA");
    if(p&&*p){fs::path root(p);if(root.is_absolute())return root/"Poker3D";}
#else
    if(const char* p=std::getenv("XDG_DATA_HOME");p&&*p){fs::path root(p);if(root.is_absolute())return root/"Poker3D";}
    if(const char* p=std::getenv("HOME");p&&*p){fs::path root(p);if(root.is_absolute())return root/".local"/"share"/"Poker3D";}
#endif
    fail(Error::Io,"no absolute per-user data root");
}
HostStore::HostStore(fs::path root,Lane lane):lane_(lane){
    if(lane!=Lane::Live&&lane!=Lane::Test)fail(Error::Invalid,"invalid data lane");
    if(!root.is_absolute()||root.lexically_normal()!=root||root==root.root_path())fail(Error::Invalid,"absolute normalized app-data root required");
    dir_=root/"WhiteHouse"/"ArcadeScores"/(lane==Lane::Live?"live":"test");
    ensureDirectory(dir_);
}
std::string HostStore::begin(BoardKey key,std::string_view owner){
    if(!valid(key)||!ownerId(owner)||active_.size()>=128)fail(Error::Invalid,"invalid run registration");
    Lock lock(dir_/"writer.lock");auto rows=load(dir_/"scores.v1",lane_);
    if(rows.size()>=recordLimit)fail(Error::Capacity,"leaderboard is full; preserve records");
    for(unsigned i=0;i<16;++i) {
        auto id=randomId();if(!active_.contains(id)&&!find(rows,id)){active_.emplace(id,Run{key,std::string(owner)});return id;}
    }
    fail(Error::Io,"cannot allocate unique host run");
}
void HostStore::abandon(std::string_view id,std::string_view owner){
    if(!hexId(id)||!ownerId(owner))fail(Error::Invalid,"invalid run");
    auto it=active_.find(std::string(id));if(it==active_.end())return;
    if(it->second.owner!=owner)fail(Error::NotAuthorized,"run owner mismatch");
    active_.erase(it);
}
Receipt HostStore::complete(std::string_view id,std::string_view owner,uint64_t score,uint64_t now){
    accessCheck(id,owner,now);Lock lock(dir_/"writer.lock");auto rows=load(dir_/"scores.v1",lane_);
    if(auto existing=find(rows,id)){
        checkOwner(*existing,owner);if(existing->score!=score)fail(Error::Invalid,"inconsistent repeated completion");
        if(expire(rows,now))save(dir_/"scores.v1",rows,lane_);
        const auto result=receipt(rows,*existing,false,now);active_.erase(std::string(id));return result;
    }
    auto it=active_.find(std::string(id));
    if(it==active_.end())fail(Error::Missing,"no trusted active run");
    if(it->second.owner!=owner)fail(Error::NotAuthorized,"run owner mismatch");
    if(score>scoreLimit(it->second.key))fail(Error::Invalid,"score outside engine cap");
    if(rows.size()>=recordLimit)fail(Error::Capacity,"leaderboard capacity; no record discarded");
    expire(rows,now);
    Record r{std::string(id),it->second.owner,"",it->second.key,score,now,now+claimSeconds,
             rows.size()+1,Status::NotQualified};
    auto ranked=ranking(rows,r.key,true,now);
    if(score && (ranked.size()<topLimit||earlier(r,*ranked.back())))r.status=Status::Pending;
    rows.push_back(std::move(r));save(dir_/"scores.v1",rows,lane_);
    active_.erase(it);return receipt(rows,rows.back(),true,now);
}
Receipt HostStore::claim(std::string_view id,std::string_view owner,std::string_view entered,uint64_t now){
    accessCheck(id,owner,now);auto set=initials(entered);if(!set)fail(Error::Invalid,"exactly three A-Z initials required");
    Lock lock(dir_/"writer.lock");auto rows=load(dir_/"scores.v1",lane_);
    auto r=find(rows,id);if(!r)fail(Error::Missing,"no completion ticket");checkOwner(*r,owner);
    bool changed=expire(rows,now);
    // An earned reserved entry survives later competition; rank may disappear
    // if 10 higher scores finish meanwhile, but the earned result remains historical.
    if(r->status==Status::Pending){r->letters=*set;r->status=Status::Saved;changed=true;}
    else if(r->status==Status::Saved&&r->letters!=*set)fail(Error::Invalid,"initials already finalized");
    if(changed)save(dir_/"scores.v1",rows,lane_);
    return receipt(rows,*r,false,now);
}
Receipt HostStore::cancel(std::string_view id,std::string_view owner,uint64_t now){
    accessCheck(id,owner,now);Lock lock(dir_/"writer.lock");auto rows=load(dir_/"scores.v1",lane_);
    auto r=find(rows,id);if(!r)fail(Error::Missing,"no completion ticket");checkOwner(*r,owner);
    bool changed=expire(rows,now);
    if(r->status==Status::Pending){r->status=Status::Cancelled;changed=true;}
    if(changed)save(dir_/"scores.v1",rows,lane_);
    return receipt(rows,*r,false,now);
}
std::vector<Receipt> HostStore::resume(std::string_view owner,uint64_t now){
    timeCheck(now);if(!ownerId(owner))fail(Error::Invalid,"invalid authenticated owner");
    Lock lock(dir_/"writer.lock");auto rows=load(dir_/"scores.v1",lane_);
    if(expire(rows,now))save(dir_/"scores.v1",rows,lane_);
    std::vector<Receipt> out;for(auto& r:rows)if(r.owner==owner&&r.status==Status::Pending)out.push_back(receipt(rows,r,false,now));
    return out;
}
std::vector<PublicScore> HostStore::leaderboard(BoardKey key,uint64_t now)const{
    timeCheck(now);if(!valid(key))fail(Error::Invalid,"invalid board key");
    Lock lock(dir_/"writer.lock");auto rows=load(dir_/"scores.v1",lane_);
    std::vector<PublicScore> out;for(auto r:ranking(rows,key,false,now))out.push_back({r->letters,r->score,r->time});
    return out;
}
}
