#pragma once
#include "ActiveGamesHud.h"
#include <cmath>
#include <vector>
#include <sstream>
namespace Poker3D::GameTrackerLayout {
inline constexpr float right=18.f,top=350.f,bottom=930.f,column=340.f,gap=10.f;
inline constexpr float miniature=208.f,miniReserve=220.f,panelWidth=328.f,cardRowReserve=46.f;
inline int columnsAvailable(int width,float scale,float reservedLeft) {
    if(!std::isfinite(scale)||scale<=0.f)return 2;
    const float usable=(float(width)-std::max(0.f,reservedLeft))/scale;
    // Nine minimum summaries fit in two columns at the common HUD scale.
    // Reserve a walking-map strip before using the detailed columns.
    int count=2;
    while(count<4 && right+panelWidth+column*float(count)<=usable)++count;
    return count;
}
struct CardArt {unsigned rank{},suit{};};
using CardArtRow=std::vector<CardArt>;
inline std::vector<CardArtRow> artRows(std::string_view text){
    std::vector<CardArtRow> out;
    while(!text.empty()){
        auto end=text.find('\n');auto row=text.substr(0,end);
        if(row.starts_with("You ")||row.starts_with("Board ")||row.starts_with("Dealer ")||row.starts_with("Last confirmed: You ")){
            std::istringstream words{std::string(row)};std::string token;CardArtRow cards;
            constexpr std::string_view ranks="23456789TJQKA",suits="CDHS";
            while(words>>token){
                if(token=="/"&&!cards.empty()){out.push_back(std::move(cards));cards.clear();continue;}
                if(token.size()!=2)continue;
                auto r=ranks.find(token[0]),s=suits.find(token[1]);if(r==ranks.npos||s==suits.npos)continue;
                cards.push_back({unsigned(r)+2,unsigned(s)});
                if(cards.size()==8){out.push_back(std::move(cards));cards.clear();}
            }
            if(!cards.empty())out.push_back(std::move(cards));
        }
        if(end==std::string_view::npos)break;text.remove_prefix(end+1);
    }return out;
}
struct Card {ActiveGamesHud::Slot slot{};unsigned part{};std::string text;float x{},y{},boardY{};bool board{};std::vector<CardArtRow> art;};
// Conservative width: legacy glyphadvance 14px is wider than Deco glyphs.
// No text column can be clamped into its neighbour on either renderer.
inline std::string wrap(std::string_view input,unsigned chars=21) {
    std::string out,word;unsigned n=0;
    auto flush=[&]{
        if(word.empty())return;
        if(n && n+1+word.size()>chars){out+='\n';n=0;}
        if(n){out+=' ';++n;}
        for(char c:word) {
            if(n>=chars){out+='\n';n=0;}
            out+=c;++n;
        }
        word.clear();
    };
    for(size_t i=0;i<input.size();++i){
        const char c=input[i];
        if(c==' ' && input.substr(i,3)==" | "){
            flush();
            auto end=input.find(" | ",i+3);auto newline=input.find('\n',i+3);
            end=std::min(end,newline);if(end==std::string_view::npos)end=input.size();
            const auto next=input.substr(i+3,end-(i+3));
            if(n+3+next.size()<=chars){out+=" |";n+=2;}
            else {out+='\n';n=0;}
            i+=2;continue;
        }
        if(c==' '){flush();}
        else if(c=='\n'){flush();out+='\n';n=0;}
        else word+=c;
    }
    flush();return out;
}
inline float height(std::string_view s){return 36.f+24.f*float(std::count(s.begin(),s.end(),'\n'));}
inline std::string firstRow(std::string_view line){return std::string(line.substr(0,line.find('\n')));}
inline std::vector<Card> plan(const ActiveGamesHud& games,double now,bool allowBoard,int maxColumns=4,bool allowCards=false) {
    std::vector<Card> list;
    auto pack=[&](bool compact,bool useArt) {
        list.clear();float y=top;int col=0;
        for(unsigned i=0;i<ActiveGamesHud::Count;++i){
            auto slot=static_cast<ActiveGamesHud::Slot>(i);
            auto text=games.display(slot,now);if(text.empty())continue;
            bool board=i==ActiveGamesHud::Chess&&allowBoard&&bool(games.chessBoard(now));
            if(compact){
                const auto& e=games.entries[i];
                if(!e.live.empty()){
                    text=firstRow(e.live);
                    if(games.hasResult(slot,now))text+="\nLast: "+firstRow(ActiveGamesHud::resultBody(e.result));
                } else text=firstRow(e.result);
                text+="\nDetails at table";
                board=false;
            }
            std::vector<CardArtRow> art;
            if(useArt&&!compact&&i>=ActiveGamesHud::Poker1&&i!=ActiveGamesHud::Baccarat1&&i!=ActiveGamesHud::Baccarat2) {
                const auto& e=games.entries[i];art=artRows(e.live.empty()?e.result:e.live);
            }
            // Put the actual game name on a distinct centered header.
            if(auto pos=text.find(": ");pos!=std::string::npos)text.replace(pos,2,"\n");
            text=wrap(text);
            unsigned part=0;
            // Long, real roulette bets can span multiple columns rather than
            // truncating individual accepted zones. If all nine stations
            // exhaust the available region, fall back to explicit summaries.
            while(!text.empty()){
                std::string chunk=text;
                const unsigned maxRows=board?14:22;
                unsigned rows=1;size_t cut=std::string::npos;
                for(size_t k=0;k<chunk.size();++k)if(chunk[k]=='\n'&&++rows>maxRows){cut=k;break;}
                if(cut!=std::string::npos){chunk=text.substr(0,cut);text.erase(0,cut+1);if(!art.empty())return false;}
                else text.clear();
                if(part)chunk="Continued "+std::to_string(part+1)+"\n"+chunk;
                const float h=height(chunk),total=h+(board?miniReserve:0.f)+float(art.size())*cardRowReserve;
                if(y+total>bottom && y>top){++col;y=top;}
                if(col>=maxColumns || y+total>bottom || part>=4)return false;
                list.push_back({slot,part++,std::move(chunk),-right-column*float(col),y,y+h+3.f,board,std::move(art)});
                y+=total+gap;board=false;art.clear();
            }
        }
        return true;
    };
    if(!pack(false,allowCards)&&!pack(false,false)&&!pack(true,false)) {
        // Extreme simultaneous values must not silently drop any station.
        // A guaranteed bounded status-only summary remains authoritative.
        list.clear();float y=top;int col=0;
        constexpr std::array names{"Chess","Roulette 1","Roulette 2","Poker 1","Poker 2","Baccarat 1","Baccarat 2","Blackjack 1","Blackjack 2"};
        for(unsigned i=0;i<ActiveGamesHud::Count;++i){
            auto slot=static_cast<ActiveGamesHud::Slot>(i);
            const auto& e=games.entries[i];const bool live=!e.live.empty(),result=games.hasResult(slot,now);
            if(!live&&!result)continue;
            std::string summary=names[i];summary+="\n";
            summary+=live?(result?"Live + last result":"Live"):"Result";
            summary+="\nDetails at table";
            const auto h=height(summary);
            if(y+h>bottom){++col;y=top;}
            list.push_back({slot,0,std::move(summary),-right-column*float(col),y,0.f,false,{}});
            y+=h+gap;
        }
    }
    return list;
}
}
