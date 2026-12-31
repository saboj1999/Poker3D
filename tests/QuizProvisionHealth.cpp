// Synthetic developer fixture only. No private archive is accessed.
#define POKER3D_RECOVERY_V006_RUNTIME 1
#include "RecoveryQuizV006.h"
#include "ImpossibleBankProvision.h"
#include "ImpossibleLiveRoom.h"
#include <iostream>
#include <filesystem>
#include <random>
namespace H=Poker3D::QuizProvisionHealth;
namespace R=Poker3D::RecoveryQuiz;
namespace I=Poker3D::RecoveryImpossible;
namespace F=std::filesystem;
using R::Question;using R::Domain;
constexpr std::array quiz{
#include "RecoveryV006SyntheticBank.inl"
};
constexpr std::array<R::FactMask,150> masks{{
#include "RecoveryV006SyntheticMasks.inl"
}};
constexpr std::array notes{
#include "RecoveryV006SyntheticNotes.inl"
};
static_assert(R::bankValid(quiz)&&R::factMaskValid(quiz,masks));
unsigned checks{};
#define CHECK(x) do{++checks;if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" "<<#x<<'\n';std::exit(1);}}while(false)
void env(const char* name,const std::string& val){
#ifdef _WIN32
 CHECK(_putenv_s(name,val.c_str())==0);
#else
 CHECK((val.empty()?unsetenv(name):setenv(name,val.c_str(),1))==0);
#endif
}
constexpr auto re="POKER3D_RECOVERY_BANK",ie="POKER3D_IMPOSSIBLE_BANK";
std::string regular(unsigned pages=148,bool duplicate=false){
 std::string b="P3D_RECOVERY_V006\t1\n";auto add=[&](auto v){b+='\t';b+=std::to_string(v);};
 for(unsigned i=0;i<quiz.size();++i){auto& q=quiz[i];b+='Q';add(q.level);add(q.correct);add(q.mercy?1:0);add(q.rare?1:0);add(unsigned(q.domain));add(masks[i].lo);add(masks[i].hi);
 b+='\t';b+=duplicate&&i==1?quiz[0].text:q.text;for(auto c:q.choices){b+='\t';b+=c;}b+='\n';}
 constexpr char hex[]="0123456789abcdef";for(unsigned i=0;i<pages;++i){b+="N\t";for(unsigned char c:notes[i]){b+=hex[c>>4];b+=hex[c&15];}b+='\n';}return b;
}
std::string impossible(bool duplicate=false){
 std::string b("WHIQ6\0",6);auto hex=[](char c){return c<='9'?c-'0':c-'a'+10;};for(unsigned i=0;i<64;i+=2)b+=char(hex(I::editorialPin[i])*16+hex(I::editorialPin[i+1]));
 b+=char(24);b+=char(18);auto text=[&](std::string_view s){b+=char(s.size()&255);b+=char(s.size()>>8);b+=s;};auto list=[&](std::initializer_list<std::string> v){b+=char(v.size());for(const auto& s:v)text(s);};
 for(unsigned i=0;i<42;++i){const bool mc=i<24;unsigned j=mc?i:i-24,cat=mc?(j<14?1:j<16?2:3):(j<12?1:j<14?2:3);
 text("Synthetic confidential prompt "+std::to_string(duplicate&&i==1?0:i));b+=char(cat);b+=char(1);list({"fact:"+std::to_string(i)});b+=char(0);
 if(mc)list({"first","second","third","fourth","fifth","sixth"});else{list({"synthetic placeholder answer"});list({});}}return b;
}
void save(const F::path& p,const std::string& bytes){std::ofstream out(p,std::ios::binary|std::ios::trunc);out.write(bytes.data(),bytes.size());CHECK(bool(out));}
void safe(std::string_view s){for(auto x:{"SYNTHETIC","Synthetic","synthetic","confidential","placeholder","private-test","POKER3D_RECOVERY_BANK","POKER3D_IMPOSSIBLE_BANK","/tmp","\\\\","first","second","third","fourth","fifth","sixth"})CHECK(s.find(x)==s.npos);CHECK(s.find('\n')==s.npos&&s.find('\r')==s.npos);}
void fail(H::Kind kind,H::Health h,H::Status status){CHECK(h.state==status&&h.sha256.empty()&&!h.questions&&!h.notes);auto line=H::receipt(kind,h);safe(line);CHECK(line.find("loaded=0")!=line.npos&&line.find("bank_validated=0")!=line.npos&&line.find("sha256=none")!=line.npos&&line.find(H::reason(status))!=line.npos);}
int main(int argc,char** argv){
 auto original=F::current_path(),tmp=F::temp_directory_path()/("quiz-provision-private-test-"+std::to_string(std::random_device{}()));
 F::create_directory(tmp);F::create_directory(tmp/"working");F::current_path(tmp/"working");
 auto rp=tmp/"regular.data",ip=tmp/"impossible.whiq";H::Health h;
 auto rf=[&](H::Status status){CHECK(!R::loadHostBank(&h));fail(H::Kind::Regular,h,status);};
 auto inf=[&](H::Status status){CHECK(!I::Provision::fromEnvironment(&h));fail(H::Kind::Impossible,h,status);};
 env(re,{});env(ie,{});rf(H::Status::NotConfigured);inf(H::Status::NotConfigured);
 R::Authority absent(R::loadHostBank(&h),42);CHECK(!absent.available()&&!absent.start(1,R::Tier::Five,{0,0,0,true},0));
 I::LiveRoom room;CHECK(!room.available());
 env(re,rp.string());env(ie,ip.string());rf(H::Status::Missing);inf(H::Status::Missing);
 const auto r=regular(),i=impossible();
 save(rp,r);save(ip,i);
 env(re,"relative.data");rf(H::Status::PathRejected);env(ie,"relative.whiq");inf(H::Status::PathRejected);
 env(ie,rp.string());inf(H::Status::PathRejected);
 save(tmp/"working"/"inside.data",r);save(tmp/"working"/"inside.whiq",i);
 env(re,(tmp/"working"/"inside.data").string());rf(H::Status::PathRejected);env(ie,(tmp/"working"/"inside.whiq").string());inf(H::Status::PathRejected);
 std::error_code ec;F::create_symlink(rp,tmp/"symlink.data",ec);if(!ec){env(re,(tmp/"symlink.data").string());rf(H::Status::PathRejected);}
 F::create_symlink(ip,tmp/"symlink.whiq",ec);if(!ec){env(ie,(tmp/"symlink.whiq").string());inf(H::Status::PathRejected);}
 env(re,rp.string());env(ie,ip.string());
 CHECK(H::sha256({})=="e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
 CHECK(H::sha256({'a','b','c'})=="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
 auto bank=R::loadHostBank(&h);CHECK(bank&&bank->notesCount()==148&&h.state==H::Status::BankValidated);
 CHECK(h.questions==150&&h.notes==148&&h.multipleChoice==150&&h.typed==0&&h.archiveQuestions==76);auto rd=h.sha256;CHECK(H::hashValid(rd));
 R::Authority active(bank,42);H::authority(h,active.available());CHECK(h.state==H::Status::Ready);
 auto line=H::receipt(H::Kind::Regular,h);safe(line);CHECK(line.find("loaded=1")!=line.npos&&line.find("notes_pages=148")!=line.npos&&line.find("archive_ready=1")!=line.npos&&line.find("notes_match_v006_count=1")!=line.npos);std::cout<<line<<'\n';
 save(rp,regular(147));CHECK(R::loadHostBank(&h)&&h.notes==147&&h.sha256!=rd);H::authority(h,true);CHECK(H::receipt(H::Kind::Regular,h).find("notes_match_v006_count=0")!=line.npos);
 save(rp,regular(148,true));rf(H::Status::ContentRejected);save(rp,r.substr(0,r.find('\n'))+"\n");rf(H::Status::ContentRejected);
 save(rp,"NOPE");rf(H::Status::SchemaRejected);save(rp,"");rf(H::Status::SizeRejected);save(rp,std::string(512*1024+1,'x'));rf(H::Status::SizeRejected);
 save(rp,r);CHECK(R::loadHostBank()->notesCount()==148&&R::loadHostBank(&h)&&h.sha256==rd);
 auto ib=I::Provision::fromEnvironment(&h);CHECK(ib&&h.state==H::Status::BankValidated&&h.questions==42&&h.multipleChoice==24&&h.typed==18&&h.archiveQuestions==42);auto id=h.sha256;CHECK(H::hashValid(id));
 H::authority(h,room.open(std::move(*ib),{},{},{}));CHECK(h.state==H::Status::AuthorityRejected&&!room.available());line=H::receipt(H::Kind::Impossible,h);safe(line);CHECK(line.find("loaded=0")!=line.npos&&line.find("bank_validated=1")!=line.npos);
 ib=I::Provision::fromEnvironment(&h);CHECK(ib&&h.sha256==id);unsigned credits=0;
 H::authority(h,room.open(std::move(*ib),[](unsigned){return I::Balance{0,0,0,true,true,false};},[&](unsigned,int){++credits;return true;},[](I::Identity){return false;}));
 line=H::receipt(H::Kind::Impossible,h);safe(line);CHECK(room.available()&&h.state==H::Status::Ready&&line.find("loaded=1")!=line.npos&&line.find("editorial_header_pin_valid=1")!=line.npos&&!credits);std::cout<<line<<'\n';
 auto wrong=i;wrong[11]^=1;save(ip,wrong);inf(H::Status::PinRejected);wrong=i;wrong[0]='X';save(ip,wrong);inf(H::Status::SchemaRejected);
 save(ip,impossible(true));inf(H::Status::ContentRejected);save(ip,i+"x");inf(H::Status::ContentRejected);
 save(ip,i.substr(0,i.size()-1));inf(H::Status::ContentRejected);save(ip,std::string(128*1024+1,'x'));inf(H::Status::SizeRejected);
 save(ip,i);CHECK(I::Provision::fromEnvironment()&&I::Provision::fromEnvironment(&h)&&h.sha256==id);
 wrong=i;auto at=wrong.find("Synthetic confidential prompt 3");CHECK(at!=wrong.npos);wrong[at]='s';save(ip,wrong);CHECK(I::Provision::fromEnvironment(&h)&&h.sha256!=id);
 if(argc>=2){F::current_path(original);save(F::path(argv[1]),r);if(argc==3)save(F::path(argv[2]),i);}
 env(re,{});env(ie,{});F::current_path(original);F::remove_all(tmp);
 std::cout<<"Quiz provision local-only safe receipts, real loaders and authorities PASS "<<checks<<" checks. Synthetic fixture only; no actual host bank loaded.\n";
}
