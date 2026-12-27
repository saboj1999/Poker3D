#include "CasinoInteriorStairs.h"
#include "CasinoExteriorLayout.h"
#include "CasinoDoorTravel.h"
#include "GrandStations.h"
#include "ReserveCashier.h"
#include "JukeboxStations.h"
#include "SlotCabinetLayout.h"
#include <fstream>
#include <iostream>
#include <string>
using namespace Poker3D;
namespace S=CasinoInteriorStairs;
constexpr int W=1150,H=680;
static_assert(CasinoGameplayLayout::shellOrigin.x==4 && CasinoGameplayLayout::shellOrigin.z==8 && CasinoDoorTravel::outsideOrigin.z==4000);
void pixel(std::ostream& o,unsigned char r,unsigned char g,unsigned char b){o.put(r);o.put(g);o.put(b);}
void raster(int floor, const char* path){
 std::ofstream o(path,std::ios::binary);o<<"P6\n"<<W<<" "<<H<<"\n255\n";
 for(int y=0;y<H;++y)for(int x=0;x<W;++x){
  if(floor==2){glm::vec3 p{(x+.5f-575)/1.18f,0,(y+.5f-287)/1.18f};if(std::isfinite(EntrancePreview::exteriorGround(p)))pixel(o,102,102,89);else pixel(o,40,37,32);continue;}
  if(floor==3){glm::vec3 p{(x+.5f-575)/25.f,0,(y+.5f+20)/25.f};if(std::isfinite(EntrancePreview::exteriorGround(p)))pixel(o,102,102,89);else pixel(o,40,37,32);continue;}
  const float a=(x+.5f-575)/10.4f,b=(y+.5f-490)/10.4f;
  glm::vec3 p{a,0,b};
  const float stair=S::surfaceAt(a,b,S::stairRows,S::stairRuns);
  const float deck=S::surfaceAt(a,b,S::deckRows,S::deckRuns);
  if(stair>0 && stair<5.43f){pixel(o,124,99,65);continue;}
  const bool supported=floor==0?EntrancePreview::walkable(EntrancePreview::Scene::Interior,p):deck>=5.43f;
  if(supported)pixel(o,90,81,66);else pixel(o,35,31,27);
 }
}
void mark(std::string_view name, glm::vec3 p,std::string_view kind){auto s=p-CasinoGameplayLayout::shellOrigin; std::cout<<(p.y>=5.43f?1:0)<<"\t"<<s.x<<"\t"<<s.z<<"\t"<<kind<<"\t"<<name<<"\n";}
int main(int argc,char** argv){if(argc!=5)return 1;for(int f=0;f<4;++f)raster(f,argv[f+1]);
 for(unsigned i=0;i<2;++i){
 mark("Poker "+std::to_string(i+1),CasinoGameplayLayout::pokerOrigins[i],"table");
 mark("Roulette "+std::to_string(i+1),CasinoGameplayLayout::rouletteOrigins[i],"table");
 mark("Baccarat "+std::to_string(i+1),CasinoGameplayLayout::cardTableOrigin(0,i),"table");
 mark("Blackjack "+std::to_string(i+1),CasinoGameplayLayout::cardTableOrigin(1,i),"table");
 mark("Cashier",GrandStations::prop(true,GrandStations::Cashier,i).floorOrigin,"service");
 mark("Prizes",GrandStations::prop(true,GrandStations::Prize,i).floorOrigin,"service");
 }
 mark("Chess",CasinoGameplayLayout::chessOrigin,"table");
 mark("Main Bar",CasinoGameplayLayout::shellOrigin+CasinoBars::visuals[0].local,"service");
 mark("Reserve Cashier",ReserveCashier::origin,"preview");
 for(auto& p:ReservePlan::slots)if(p.use==ReservePlan::Use::PreviewProp)mark(p.label,p.shellOrigin+CasinoGameplayLayout::shellOrigin,"preview");
 for(auto& j:JukeboxStations::casinoStations)mark(j.name,j.prop.floorOrigin,"jukebox");
 for(unsigned id=0;id<Slots::Cabinet::instances.size();++id)mark("Slot "+std::to_string(id+1),Slots::Cabinet::worldOrigin(id),"slot");
 mark("Lobby / entrance",CasinoGameplayLayout::lobbySpawn,"entry");
}
