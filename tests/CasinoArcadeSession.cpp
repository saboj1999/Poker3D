#include "arcade/ArcadeSession.h"
#include <cassert>
#include <iostream>
#include <thread>
using workshop::ArcadeSession;
int main(int argc,char**argv){
    assert(argc==2);ArcadeSession session;const std::filesystem::path base=argv[1];
    session.start(base,base/"cartridge");
    const auto wait=[&](auto predicate){for(int i=0;i<600;++i){session.poll();if(predicate())return true;if(!session.running())break;std::this_thread::sleep_for(std::chrono::milliseconds(20));}std::cerr<<session.errorText()<<'\n';return false;};
    assert(wait([&]{return session.ready();}));const auto title=session.frame();
    assert(title.size()==1280u*960u*4u);auto seq=session.frameSeq();
    for(size_t i=3;i<title.size();i+=4)assert(title[i]==255);
    session.input(true,false,true,1);assert(wait([&]{return session.ack()==session.inputSeq()&&session.frameSeq()>seq&&(session.soundWord()&255u)==1u;}));
    assert(title!=session.frame());seq=session.frameSeq();
    session.input(true,false,false,8,false,true);assert(wait([&]{return session.ack()==session.inputSeq()&&session.frameSeq()>seq&&(session.soundWord()&255u)==4u;}));
    session.input(false,false,false,0);assert(wait([&]{return session.ack()==session.inputSeq();}));
    const auto frozen=session.frameSeq();const auto pixels=session.frame();std::this_thread::sleep_for(std::chrono::milliseconds(350));session.poll();assert(session.frameSeq()==frozen&&pixels==session.frame());
    const auto owned=session.sessionPath();session.stop();assert(!session.running()&&!std::filesystem::exists(owned));
    std::cout<<"Casino C++ arcade session PASS 1280x960 opaque title/game frames, actual Start/Jam ACKs, focus freeze and unique child cleanup\n";
}
