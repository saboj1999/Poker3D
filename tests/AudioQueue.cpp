#include "GameAudio.h"
#include <atomic>
#include <chrono>
#include <iostream>
#include <thread>

int main(){
#ifdef _WIN32
    using namespace Poker3D::AudioDetail;
    using namespace std::chrono;
    CueQueue queue;
    std::atomic_bool releasing=false, ready=false, failed=false;
    std::jthread blocked([&](std::stop_token stop){
        ready.store(true,std::memory_order_release);
        while(!releasing.load(std::memory_order_acquire) && !stop.stop_requested())
            std::this_thread::sleep_for(milliseconds(1));
        for(unsigned i=0;i<63;++i){
            CueRequest r;
            if(!queue.pop(r) || r.index!=i){failed.store(true);break;}
        }
    });
    while(!ready.load(std::memory_order_acquire)) std::this_thread::yield();
    // Deliberately don't let the audio consumer drain until the producer
    // finishes. Filling and dropping requests must not wait for it.
    const auto before=steady_clock::now();
    bool ok=true;
    for(unsigned i=0;i<63;++i) ok &= queue.push({i,steady_clock::now()});
    for(unsigned i=0;i<100000;++i) ok &= !queue.push({});
    const auto elapsed=steady_clock::now()-before;
    releasing.store(true,std::memory_order_release);
    blocked.join();
    CueRequest r;
    if(!ok || failed.load() || queue.pop(r) || !queue.push({123,steady_clock::now()}) ||
       !queue.pop(r) || r.index!=123 || elapsed>milliseconds(75) || makeTurnClip().pcm.size()!=3840)
        return 1;
    std::cout << "Queue FIFO, full/drop and reuse passed; game producer spent "
              << duration_cast<microseconds>(elapsed).count()
              << " us on 100063 requests while the audio consumer was blocked.\n";
#endif
}
