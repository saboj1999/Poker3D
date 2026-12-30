#pragma once
#include "Holdem.h"
#include "PokerPresentation.h"
#include "CardMotionRenderer.h"
#include "TableProps.h"
#include "BankrollStacks.h"
#include "TableVisualAnchor.h"
#include <glm/gtc/matrix_transform.hpp>

namespace Poker3D {
class HoldemTable {
    static constexpr char atlasName[]="poker3d-holdem-atlas.png";
    static constexpr char backName[]="poker3d-card-back.png";
    Caldera::Engine::Engine& engine;
    const TableVisualAnchor layout_;
    BankrollStacks bankroll;
    std::array<ChipLook,4> chipLooks_=ChipLooks::houseLooks;
    unsigned atlas{},back{},backs{},markerAtlas{};
    std::array<unsigned,52> faces{};
    std::array<unsigned,3> marker{};
    std::vector<Caldera::Engine::CalderaObject> objects;
    CardMotionRenderer<13,CardMotion::CasualTiming> cardMotion_;
    std::uint64_t visualHand_=1,visualRevision_=0;
    void drawCards(){
        cardMotion_.draw(engine,[&](CardMotion::Surface side,std::uint8_t face){
            return side==CardMotion::Surface::Face?std::pair{faces.at(face-1),atlas}:std::pair{backs,back};
        },[&](glm::vec3 p){return layout_.world(p);});
    }
    void project(const std::array<CardMotion::Target,13>& cards){
        constexpr float h=tableProps::feltY+.001f;
        const float dealerEdge=layout_.regularV007 ? -.200f : -.366f;
        cardMotion_.observe({visualHand_,++visualRevision_},cards,{-.25f,h,dealerEdge,.1f},{-.34f,h,dealerEdge,.1f});
        drawCards();
    }
    static glm::vec4 tile(unsigned x,unsigned y,unsigned w,unsigned h) {
        return {(x+1.5f)/2048.f,(y+1.5f)/1024.f,(w-3.f)/2048.f,(h-3.f)/1024.f};
    }
    unsigned store(const tableProps::Batch& b) {
        const auto id=engine.addMesh(b.vertices,b.indices);
        if(id==INVALID_ID) throw std::runtime_error("Could not create local card mesh");
        return id;
    }
    void add(unsigned mesh,unsigned texture,glm::vec3 at,float rad) {
        auto item=engine.addObject(mesh,texture);
        item.setModelMatrix(glm::rotate(glm::translate(glm::mat4(1.f),layout_.world(at)),rad,glm::vec3(0,1,0)));
        objects.emplace_back(std::move(item));
    }
public:
    explicit HoldemTable(Caldera::Engine::Engine& e,TableVisualAnchor layout={}):engine(e),layout_(layout),bankroll(e,layout) {
        const auto family=CardDecks::resolve(engine,CardDecks::forStation(CardDecks::Game::Poker,layout_.cardTable),INVALID_ID);
        atlas=family.ids[CardDecks::Atlas];back=family.ids[CardDecks::Back];
        markerAtlas=family.actual==CardDecks::Deck::Legacy?atlas:engine.addTexture(atlasName);
        if(markerAtlas==INVALID_ID) throw std::runtime_error("Original Hold’em marker atlas unavailable");
        for(unsigned suit=0;suit<4;++suit) for(unsigned i=0;i<13;++i) {
            tableProps::Batches b;
            tableProps::card(b,glm::vec3(0),0.f,atlasName,false,tile(i*152,suit*212,152,212));
            faces[suit*13+i]=store(b.at(atlasName));
            if(suit==0 && i==0) {
                tableProps::Batches backside;
                tableProps::card(backside,glm::vec3(0),0.f,atlasName,true,tile(0,0,152,212));
                backs=store(backside.at(backName));
            }
        }
        for(unsigned i=0;i<3;++i) {
            constexpr float r=.026f;
            const auto uv=tile(i*128,864,128,128);
            tableProps::Batch m;
            for(unsigned n=0;n<32;++n) {
                constexpr float tau=6.2831853f;
                const float a=tau*n/32.f,b=tau*(n+1)/32.f;
                const auto pos=[](float t){return glm::vec3(r*std::cos(t),.001f,r*std::sin(t));};
                const auto tex=[&](float t){return glm::vec2(uv)+glm::vec2(uv.z,uv.w)*
                    glm::vec2(.5f+.5f*std::cos(t),.5f+.5f*std::sin(t));};
                m.tri({0,1,0},{{{0,.001f,0},pos(a),pos(b)}},
                      {{glm::vec2(uv.x+uv.z*.5f,uv.y+uv.w*.5f),tex(a),tex(b)}});
            }
            marker[i]=store(m);
        }
    }
    static constexpr float cardY=tableProps::feltY+.00038f;
    static constexpr glm::vec3 ownCards{-.905f,cardY,.235f};
    static constexpr glm::vec3 boardPoint{-.062f,cardY,-.092f};
    static constexpr std::array<glm::vec3,4> cardAnchors{{
        ownCards, {-.420f,cardY,.342f}, {.420f,cardY,.342f}, {.905f,cardY,.235f}
    }};
    glm::vec3 boardCardsPoint() const { return layout_.world(boardPoint); }
    glm::vec3 cardAnchor(unsigned stool) const {
        return layout_.world(stool<cardAnchors.size() ? cardAnchors[stool] : ownCards);
    }
    struct CardVisibility {
        std::array<bool,4> dealt{};
        std::array<bool,4> faceUp{};
    };
    void beginVisualHand(bool solo=false){if(solo && visualRevision_==0) project({});++visualHand_;}
    void clearCardMotion(){cardMotion_.clear();}
    void tick(float dt) {cardMotion_.tick(dt);drawCards();}
    bool cardsReady() const{return cardMotion_.settled();}
    static constexpr std::array<float,4> seatYaws{.36f,.12f,-.12f,-.36f};
    void setChipLooks(const std::array<ChipLook,4>& looks) {chipLooks_=looks;}
    void refreshBankroll(const Holdem& game) {
        constexpr float felt=tableProps::feltY;
        constexpr std::array<glm::vec3,4> stackCenters{{
            {-.925f,felt,.087f}, {-.555f,felt,.194f},
            {.555f,felt,.194f}, {.925f,felt,.087f}
        }};
        std::array<int,4> amounts{};
        if(game.street!=Street::Idle)
            for(std::size_t i=0;i<amounts.size();++i) amounts[i]=game.players[i].stack;
        bankroll.refresh(amounts,stackCenters,seatYaws,chipLooks_);
    }
    // Seat anchors here are table-local (same template for each translated table).
    void refresh(const Holdem& game,int smallBlind,int bigBlind,const std::array<glm::vec3,4>& seats, const CardVisibility* visibility=nullptr) {
        for(auto& o:objects) o.destroy();
        objects.clear();
        std::array<CardMotion::Target,13> cards{};

        constexpr float y=tableProps::feltY+.00038f;
        constexpr auto hands=cardAnchors;
        constexpr auto yaw=seatYaws;
        refreshBankroll(game);
        if(game.street==Street::Idle) {project(cards);return;}
        const auto at=[&](unsigned seat,float side,float inward) {
            const float c=std::cos(yaw[seat]),s=std::sin(yaw[seat]);
            return hands[seat]+glm::vec3(c*side-s*inward,0,-s*side-c*inward);
        };
        std::array<bool,4> dealt{};
        for(unsigned i=0;i<4;++i) dealt[i]=visibility ? visibility->dealt[i] : game.players[i].hole[0].rank>=2;
        const auto order=PokerPresentation::dealPositions(game.dealer,dealt);
        const auto count=static_cast<unsigned>(std::count(dealt.begin(),dealt.end(),true));
        for(unsigned i=0;i<4;++i) {
            const auto& player=game.players[i];
            if(!dealt[i]) continue;
            const bool reveal=visibility ? visibility->faceUp[i] : i==0 || game.showdown;
            // Texture V increases toward local +Z (the bottom of the rank).
            // Point that edge at the actual stool; spread the pair across the seat's view.
            const auto delta=seats[i]-hands[i];
            const auto towardSeat=glm::normalize(glm::vec3(delta.x,0.f,delta.z));
            const auto seatRight=glm::vec3(towardSeat.z,0.f,-towardSeat.x);
            const float cardYaw=std::atan2(towardSeat.x,towardSeat.z);
            for(unsigned c=0;c<2;++c) {
                const auto from=hands[i]+seatRight*(c ? .035f : -.035f);
                const float angle=cardYaw+(c ? .035f : -.035f);
                if(player.folded) continue;
                const auto card=player.hole[c];
                const bool known=reveal && card.rank>=2 && card.rank<=14 && card.suit<4;
                cards[2*i+c]={known?CardMotion::Surface::Face:CardMotion::Surface::Back,
                    static_cast<std::uint8_t>(known ? 1+13*card.suit+card.rank-2 : 0),
                    cardMotion_.pose(from,angle),count*c+order[i]};
            }
        }
        for(unsigned i=0;i<game.boardCount && i<5;++i){
            const auto card=game.board[i];
            if(card.rank<2 || card.rank>14 || card.suit>=4) continue;
            cards[8+i]={CardMotion::Surface::Face,static_cast<std::uint8_t>(1+13*card.suit+card.rank-2),
                cardMotion_.pose({-.23f+.084f*i,y,-.092f}),i<3?i:i-3u};
        }
        project(cards);
        // Roles sit in a short row above each hand. Dealer stays left when heads-up
        // and also serving as SB; SB and BB never overlap cards or stacks.
        if(game.dealer>=0 && game.dealer<4) add(marker[0],markerAtlas,at(game.dealer,-.031f,.079f),yaw[game.dealer]);
        if(smallBlind>=0 && smallBlind<4) add(marker[1],markerAtlas,at(smallBlind,.031f,.079f),yaw[smallBlind]);
        if(bigBlind>=0 && bigBlind<4) add(marker[2],markerAtlas,at(bigBlind,.031f,.079f),yaw[bigBlind]);
    }
};
} // namespace Poker3D
