#define main OriginalOnlineInventoryFixture
#include "OnlineInventory25.cpp"
#undef main
namespace Poker3D {
struct PlayerDeathFixture {static void down(OnlineItemRoom& h,unsigned slot){h.lives_[slot].begin(123,Death::Cause::Other);}};
}
int main(){
 Link link,wire;World world;OnlineItemRoom host,guest;
 host.begin(true,100);guest.begin(false);const glm::vec3 booth{0,1,2};auto cue=[](auto){};
 auto sync=[&]{host.tick(link,world,.05f,4.5f,4.f,7,booth,cue);for(auto& b:link.out[1])assert(guest.fromHost(b,cue));link.out[1].clear();};
 auto pump=[&]{guest.tick(wire,world,0,4.5f,4.f,7,booth,cue);for(auto& b:wire.in){assert(host.fromPeer(link,world,1,b,4.5f,4.f,7,booth,cue));assert(host.fromPeer(link,world,1,b,4.5f,4.f,7,booth,cue));}wire.in.clear();sync();};
 sync();guest.buy({1,"rubber-duck"},true);assert(guest.purchasePending());
 link.room[1].scene=Net::PoseScene::Exterior;pump();
 assert(guest.takePurchaseResult()==PrizeResult::Unavailable);assert(!guest.purchasePending()&&guest.tickets()==100&&host.hostTickets(1)==100&&!guest.owns(0,"rubber-duck"));
 link.room[1].scene=Net::PoseScene::Legacy;guest.buy({2,"rubber-duck"},true);pump();
 assert(guest.takePurchaseResult()==PrizeResult::Applied&&guest.tickets()==97&&guest.owns(0,"rubber-duck"));
 // down transition race: authenticated denial must be acknowledged, not charged.
 guest.buy({3,"bouncy-ball-large"},true);PlayerDeathFixture::down(host,1);pump();
 assert(guest.takePurchaseResult()==PrizeResult::Unavailable&&guest.tickets()==97&&!guest.owns(0,"bouncy-ball-large"));
 std::cout<<"PASS exterior/down in-flight purchase receipts, duplicate packet, no debit, return retry\n";
}
