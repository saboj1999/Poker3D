#include "../src/LocalMusic.h"
#include <chrono>
#include <filesystem>
#include <iostream>
#include <thread>
#ifndef _WIN32
int main(){return 0;}
#else
int main(int argc,char** argv) {
    if(argc!=3) return 2;
    using namespace Poker3D::LocalMusic;
    using namespace std::chrono_literals;
    Player<> catalog(Catalog{{"Silence A",std::filesystem::absolute(argv[1]),"test-a"},
                             {"Silence B",std::filesystem::absolute(argv[2]),"test-b"}});
    Player<> west(catalog),east(catalog);
    west.setSpatial({0,0});east.setSpatial({0,0});
    const auto ws=west.request(1),es=east.request(2);
    if(!ws || !es)return 3;
    const auto waitFor=[](auto isReady) {
        for(int i=0;i<200;++i){if(isReady())return true;std::this_thread::sleep_for(5ms);}
        return false;
    };
    if(!waitFor([&]{return west.status().state==State::Playing&&east.status().state==State::Playing;}) ||
       west.status().track!=1||east.status().track!=2) return 4;
    west.stop();
    if(!waitFor([&]{return west.status().state==State::Idle;}) ||
       east.status().state!=State::Playing||east.status().track!=2) return 5;
    east.stop();
    if(!waitFor([&]{return east.status().state==State::Idle;}))return 6;
    std::cout<<"PASS: two actual Windows PCM streams played independently; stopping one left the other playing.\n";
}
#endif
