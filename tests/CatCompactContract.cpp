#include "CatCompactPose.h"
#include "CatWire.h"
#include <limits>
#include <stdexcept>
#include <iostream>
int main() {
    using namespace Poker3D;using namespace Poker3D::Net;
    const auto need=[](bool b,const char* msg){if(!b)throw std::runtime_error(msg);};
    unsigned slots=0,frames=0,phases=0;
    for(unsigned i=0;i<static_cast<unsigned>(CatMotion::Count);++i) {
        auto motion=static_cast<CatMotion>(i);auto clip=catClip(motion);auto range=catPhaseRanges[i];
        CatFrame packet;packet.motion=motion;CatFrame decoded;
        need(decodeCat(encodeCat(packet),decoded)==playableCatMotion(motion),"wire validity");
        if(!clip.count) {need(compactCatPoseIndex(motion,.5f)==compactCatPoseIndex(CatMotion::Idle,.5f),"dormant safe fallback");continue;}
        ++slots;frames+=clip.count;
        need(compactCatPoseIndex(motion,0)==clip.first && compactCatPoseIndex(motion,1)==clip.first+clip.count-1,"endpoint");
        unsigned last=clip.first;
        for(unsigned j=0;j<range.count;++j) {
            auto p=compactCatPoseIndex(motion,float(j)/float(range.count-1));
            need(p==clip.first+catPhaseToLocalFrame[range.first+j]&&p>=last&&p<clip.first+clip.count,"phase lookup");
            last=p;++phases;
        }
    }
    need(slots==28&&frames==760&&catClip(CatMotion::Dance).count==128,"exact compact contract");
    need(compactCatPoseIndex(CatMotion::Count,std::numeric_limits<float>::quiet_NaN())==catClip(CatMotion::Idle).first,"invalid safe fallback");
    need(static_cast<unsigned char>(magic[3])==0x2c,"latest release wire must remain unchanged");
    std::cout<<"Compact Gunther: "<<slots<<" playable slots, "<<frames<<" cache frames, "<<phases<<" exact source phase bins; protocol 0x2C, PASS\n";
}
