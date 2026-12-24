#include "../src/BankrollStacks.h"
#include <iostream>

int main() {
    using namespace Poker3D::bankrollGeometry;
    int maxSeen=0;
    for(int amount=0;amount<=maxBalance;++amount) {
        const auto counts=breakdown(amount);
        int total=0;
        for(unsigned d=0;d<values.size();++d) total+=counts[d]*values[d];
        if(total!=amount) return 1;
        auto n=numberOfChips(counts);
        maxSeen=std::max(n,maxSeen);
        for(int i=0;i<n;++i) {
            auto p=position(i,n,{.6f,99.f,-.3f},0);
            auto q=position(i,n,{.6f,99.f,-.3f},1.5707963f);
            if(std::abs(p.x-.6f)>.04101f || std::abs(p.z+.3f)>.02051f ||
               std::abs(q.x-.6f)>.02051f || std::abs(q.z+.3f)>.04101f ||
               p.y<baseY-.000001f || p.y>baseY+7.0001f*Poker3D::tableProps::chipT ||
               std::abs(p.y-q.y)>.000001f) return 2;
        }
    }
    if(numberOfChips(breakdown(1000))!=10 || numberOfChips(breakdown(4000))!=40 ||
       maxSeen!=47) return 3;
    std::cout<<"4001 exact bankroll values; every chip above felt, inside 3x2-by-8 layout; maximum "<<maxSeen<<" chip visuals per seat.\n";
}
