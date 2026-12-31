#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>
namespace Poker3D::QuizProvisionHealth {
// Diagnostics are local-only. Fixed enums, accepted-file counts and whole-file
// SHA-256; never file name, path, raw data, exception text or player identity.
enum class Kind {Regular,Impossible};
enum class Status {NotConfigured,PathRejected,Missing,ReadFailed,SizeRejected,SchemaRejected,PinRejected,
    ContentRejected,BankValidated,AuthorityRejected,Ready};
struct Health {
    Status state=Status::NotConfigured;
    unsigned questions{},notes{},multipleChoice{},typed{},archiveQuestions{};
    std::string sha256;
};
inline const char* reason(Status s){
    switch(s){
    case Status::NotConfigured:return "not_configured";
    case Status::PathRejected:return "path_rejected";
    case Status::Missing:return "file_missing";
    case Status::ReadFailed:return "read_failed";
    case Status::SizeRejected:return "size_rejected";
    case Status::SchemaRejected:return "schema_rejected";
    case Status::PinRejected:return "editorial_header_pin_rejected";
    case Status::ContentRejected:return "content_rejected";
    case Status::BankValidated:return "bank_validated";
    case Status::AuthorityRejected:return "authority_unavailable";
    case Status::Ready:return "ready";
    }
    return "internal_error";
}
inline void reset(Health* h){if(h)*h={};}
inline void set(Health* h,Status s){if(h)h->state=s;}
inline void authority(Health& h,bool available){
    if(h.state==Status::BankValidated)h.state=available?Status::Ready:Status::AuthorityRejected;
}
inline bool hashValid(std::string_view hash){return hash.size()==64&&std::all_of(hash.begin(),hash.end(),
    [](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');});}
// Same portable SHA-256 algorithm used by BubbleMultiAssetGate's exact asset
// catalogue. Here the diagnostic input is the already-read bounded quiz file,
// and is hashed only after the actual parser has accepted that exact buffer.
inline std::string sha256(std::vector<unsigned char> bytes) {
    static constexpr std::array<std::uint32_t,64> k{
      0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
      0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
      0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
      0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
      0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
      0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
      0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
      0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
    std::array<std::uint32_t,8> h{0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    const auto bits=std::uint64_t(bytes.size())*8;bytes.push_back(0x80);
    while(bytes.size()%64!=56)bytes.push_back(0);
    for(int i=56;i>=0;i-=8)bytes.push_back(static_cast<unsigned char>(bits>>i));
    for(std::size_t p=0;p<bytes.size();p+=64){
      std::array<std::uint32_t,64> w{};
      for(unsigned i=0;i<16;++i)for(unsigned j=0;j<4;++j)w[i]=(w[i]<<8)|bytes[p+i*4+j];
      for(unsigned i=16;i<64;++i){auto x=w[i-15],y=w[i-2];w[i]=w[i-16]+(std::rotr(x,7)^std::rotr(x,18)^(x>>3))+w[i-7]+(std::rotr(y,17)^std::rotr(y,19)^(y>>10));}
      auto [a,b,c,d,e,f,g,z]=h;
      for(unsigned i=0;i<64;++i){
        const auto t1=z+(std::rotr(e,6)^std::rotr(e,11)^std::rotr(e,25))+((e&f)^(~e&g))+k[i]+w[i];
        const auto t2=(std::rotr(a,2)^std::rotr(a,13)^std::rotr(a,22))+((a&b)^(a&c)^(b&c));
        z=g;g=f;f=e;e=d+t1;d=c;c=b;b=a;a=t1+t2;
      }
      const std::array<std::uint32_t,8> end{a,b,c,d,e,f,g,z};
      for(unsigned i=0;i<8;++i)h[i]+=end[i];
    }
    std::ostringstream out;for(auto x:h)out<<std::hex<<std::setfill('0')<<std::setw(8)<<x;return out.str();
}

inline void validated(Health* h,std::string_view accepted,unsigned questions,unsigned notes,
                      unsigned mc,unsigned typed,unsigned archiveQuestions){
    if(!h)return;
    h->questions=questions;h->notes=notes;h->multipleChoice=mc;h->typed=typed;h->archiveQuestions=archiveQuestions;
    h->sha256=sha256(std::vector<unsigned char>(accepted.begin(),accepted.end()));
    h->state=Status::BankValidated;
}
inline std::string receipt(Kind kind,const Health& h){
    const bool regular=kind==Kind::Regular;
    const bool loaded=h.state==Status::Ready;
    const bool validated=loaded||h.state==Status::BankValidated||h.state==Status::AuthorityRejected;
    const auto n=[](unsigned v){return std::to_string(v);};
    const auto b=[](bool yes){return yes?"1":"0";};
    std::string out="WHITE_HOUSE_QUIZ_PROVISION kind="+std::string(regular?"regular":"impossible");
    out+=" schema=";out+=regular?"P3D_RECOVERY_V006/1":"WHIQ6";
    out+=" state=";out+=reason(h.state);
    out+=" loaded=";out+=b(loaded);
    out+=" bank_validated=";out+=b(validated);
    out+=" questions="+n(validated?h.questions:0);
    out+=" multiple_choice="+n(validated?h.multipleChoice:0);
    out+=" typed="+n(validated?h.typed:0);
    out+=" archive_questions="+n(validated?h.archiveQuestions:0);
    if(regular){
        out+=" notes_pages="+n(validated?h.notes:0);
        out+=" archive_ready=";out+=b(loaded&&h.notes>0);
        // The latest approved archive had 148 pages, but loader intentionally
        // accepts other structurally valid private revisions. Counts are clues,
        // not a claim of exact approved content.
        out+=" notes_match_v006_count=";out+=b(validated&&h.notes==148);
    }else{
        out+=" editorial_header_pin_valid=";out+=b(validated);
    }
    out+=" sha256=";out+=validated&&hashValid(h.sha256)?h.sha256:"none";
    return out;
}
// Keep host path validation in the existing two caller paths. Read once,
// bounded to the actual file size; use these exact bytes for parser and hash.
inline std::optional<std::string> bytes(const std::filesystem::path& path,std::uintmax_t minimum,
                                        std::uintmax_t maximum,Health* h){
    std::error_code ec;const auto size=std::filesystem::file_size(path,ec);
    if(ec){set(h,Status::ReadFailed);return {};}
    if(size<minimum||size>maximum){set(h,Status::SizeRejected);return {};}
    std::ifstream file(path,std::ios::binary);if(!file){set(h,Status::ReadFailed);return {};}
    std::string data(static_cast<std::size_t>(size),'\0');
    if(!file.read(data.data(),static_cast<std::streamsize>(data.size()))||file.peek()!=std::char_traits<char>::eof()){
        set(h,Status::ReadFailed);return {};
    }
    return data;
}
}
