#include "../src/CardDecks.h"
#include <cassert>
#include <iostream>
#include <set>
#include <vector>
using namespace Poker3D::CardDecks;
struct FakeEngine {
    std::vector<std::string> loaded;
    std::string fail;
    unsigned addTexture(const std::string& name) {
        loaded.push_back(name); return name==fail?~0u:static_cast<unsigned>(loaded.size());
    }
};
int main(){
    const auto exists=[](const std::string&){return true;};
    std::set<std::string> all;
    for(unsigned reserve=0;reserve<2;++reserve) for(unsigned game=0;game<3;++game) for(unsigned t=0;t<2;++t){
        const auto deck=forStation(static_cast<Game>(game),t,reserve);
        FakeEngine engine;
        auto r=resolve(engine,deck,~0u,exists);
        assert(r.actual==deck && engine.loaded.size()==4);
        for(unsigned i=0;i<4;++i) assert(all.insert(r.names[i]).second && r.ids[i]==i+1);
    }
    assert(all.size()==48);
    assert(forStation(Game::Poker,0)==Deck::A && forStation(Game::Poker,1)==Deck::C);
    assert(forStation(Game::Blackjack,0)==Deck::E && forStation(Game::Blackjack,1)==Deck::F);
    assert(forStation(Game::Baccarat,0)==Deck::I && forStation(Game::Baccarat,1)==Deck::J);
    assert(forStation(Game::Poker,0,true)==Deck::B && forStation(Game::Baccarat,1,true)==Deck::L);
    assert(forStation(Game::Poker,2)==Deck::Legacy && forStation(static_cast<Game>(99),0)==Deck::Legacy);
    for(unsigned absent=0;absent<4;++absent){
        FakeEngine engine;
        const auto missing=filename(Deck::J,static_cast<Asset>(absent));
        auto r=resolve(engine,Deck::J,~0u,[&](const std::string& s){return s!=missing;});
        assert(r.actual==Deck::Legacy && engine.loaded.size()==4);
        for(unsigned i=0;i<4;++i) assert(r.names[i]==filenames[i]);
    }
    for(unsigned fail=0;fail<4;++fail){
        FakeEngine engine;
        engine.fail=filename(Deck::A,static_cast<Asset>(fail));
        auto r=resolve(engine,Deck::A,~0u,exists);
        assert(r.actual==Deck::Legacy && engine.loaded.size()==fail+5);
        for(unsigned i=0;i<4;++i) assert(r.names[i]==filenames[i] && r.ids[i]==fail+2+i);
    }
    FakeEngine engine;engine.fail=filenames[Back];
    bool threw=false;
    try { (void)resolve(engine,Deck::Legacy,~0u,exists); } catch(const std::runtime_error&) {threw=true;}
    assert(threw);
    std::cout<<"CardDecks: 12 families, stable 6+6 tier assignments, 48 names, complete missing/load fallback, legacy failure PASS\n";
}
