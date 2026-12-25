#include "../src/Jukebox.h"
#include <cassert>
#include <sstream>
#include <iostream>

using namespace Poker3D::LocalMusic;
using namespace std::chrono_literals;
struct Mock {
    static inline std::atomic<unsigned> opens{},stops{},seenGain{},seenOffset{};
    static inline std::atomic<bool> eof{};
    bool active=false;
    void stop() {if(active) ++stops; active=false;}
    bool open(const std::filesystem::path& p,std::uint32_t offset) {
        seenOffset=offset; ++opens;
        active=p.filename()=="metadata-ok.wav";
        return active;
    }
    int pump(unsigned gain) {seenGain=gain; return eof?0:1;}
};
template<class F> void wait(F done) {
    const auto end=std::chrono::steady_clock::now()+3s;
    while(!done() && std::chrono::steady_clock::now()<end) std::this_thread::sleep_for(1ms);
    assert(done());
}
int main() {
    std::istringstream manifest("relative\tmetadata-ok.wav\n"
      "net\t\\\\server\\share\\bad.wav\n"
      "other\tC:\\local\\bad.mp3\n"
      "OK\tC:\\local\\metadata-ok.wav\n"
      "Missing\tC:\\local\\missing.wav\n"
      "Fails\tC:\\local\\metadata-fail.wav\n");
    auto data=readCatalog(manifest,[](const auto& p){return p.filename()!="missing.wav";});
    assert(data.size()==2 && data[0].title=="OK");
    const auto UI=Poker3D::Jukebox::panel(data);
    assert(UI.actions.size()==6 && UI.actions[0].id==Poker3D::Jukebox::firstTrack);
    {
        Player<Mock> player(data);
        wait([&]{return player.catalog()!=nullptr;});
        assert(player.status().state==State::Idle && !Mock::opens);
        player.request(1,3150);
        wait([&]{return player.status().state==State::Playing;});
        assert(Mock::seenOffset==3150);
        assert(Poker3D::Jukebox::nowPlaying(player.status(),data)=="Now Playing: OK");
        static_assert(scaledSample(32767,100)==32767 && scaledSample(-32768,100)==-32768);
        static_assert(scaledSample(-32768,25)==-8192 && scaledSample(30001,50)==15000);
        static_assert(scaledSample(-32768,0)==0 && scaledSample(30000,200)==30000);
        assert(proximityPercent(1,0,true)==100 && proximityPercent(0,0,false)==0);
        assert(proximityPercent(10,0,true)==50 && proximityPercent(0,10,true)==50);
        assert(proximityPercent(8,0,true)>50 && proximityPercent(12,0,true)<50);
        assert(proximityPercent(17,0,true)>0 && proximityPercent(18,0,true)==0 && proximityPercent(30,0,true)==0);
        assert(proximityPercent(1,0,true,25)==100);
        assert(proximityPercent(8,0,true,25)==0 && proximityPercent(8,0,true,100)>50);
        assert(proximityPercent(8,0,true,50)>0 && proximityPercent(8,0,true,50)<50);
        assert(proximityPercent(9,0,true,50)>0 && proximityPercent(10,0,true,50)==0);
        assert(proximityPercent(11,0,true,75)>0 && proximityPercent(12,0,true,75)==0);
        assert(proximityPercent(14,0,true,100,false)==0);
        assert(proximityPercent(0,0,true,0)==0 && proximityPercent(0,0,false,100)==0);
        assert(Mock::seenGain==100);
        player.setProximity(proximityPercent(10,0,true)); wait([&]{return Mock::seenGain==50;});
        player.cycleVolume(); wait([&]{return Mock::seenGain==13;});
        player.setProximity(proximityPercent(0,0,false)); wait([&]{return Mock::seenGain==0;});
        assert(player.gain().percent==25 && !player.gain().muted);
        player.setProximity(proximityPercent(0,0,true)); wait([&]{return Mock::seenGain==25;});
        player.setProximity(proximityPercent(8,0,true,player.gain().percent));
        wait([&]{return Mock::seenGain==0;});
        assert(!player.gain().muted && Mock::opens==1 && Mock::stops==0);
        player.setProximity(proximityPercent(0,0,true,player.gain().percent));
        wait([&]{return Mock::seenGain==25;});
        player.toggleMute(); wait([&]{return Mock::seenGain==0;});
        player.cycleVolume(); assert(player.gain().percent==50 && player.gain().muted);
        player.toggleMute(); wait([&]{return Mock::seenGain==50;});
        assert(Mock::opens==1 && Mock::stops==0 && player.status().state==State::Playing);
        assert(Poker3D::Jukebox::actionLabel(UI.actions[3],player.gain())=="Volume: 50%");
        assert(Poker3D::Jukebox::actionLabel(UI.actions[4],player.gain())=="Mute music");
        player.request(1);
        wait([&]{return Mock::opens==2 && player.status().state==State::Playing;});
        Mock::eof=true;
        wait([&]{return player.status().state==State::Idle;});
        Mock::eof=false;
        player.request(2);
        wait([&]{return player.status().state==State::Unavailable;});
        player.request(1);
        wait([&]{return player.status().state==State::Playing;});
        player.stop();
        wait([&]{return player.status().state==State::Idle;});
        player.request(1);
        wait([&]{return player.status().state==State::Playing;});
    }
    assert(Mock::opens==5 && Mock::stops==4);
    std::cout<<"PASS: local catalog metadata only, no autostart, mock start/replay, EOF, load failure, stop, shutdown, and local stream gain/mute without restart.\n";
}
