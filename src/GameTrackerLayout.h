#pragma once
#include "ActiveGamesHud.h"
#include <cmath>
#include <vector>
#include <sstream>
namespace Poker3D::GameTrackerLayout {
inline constexpr float right=18.f,top=350.f,bottom=930.f,column=340.f,gap=10.f;
inline constexpr float miniature=208.f,miniReserve=220.f,panelWidth=328.f,cardLabelHeight=36.f,cardPanelHeight=88.f,cardRowReserve=126.f;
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
struct CardArtRow {
    std::string label;
    std::vector<CardArt> cards;
    bool empty()const{return cards.empty();}
    size_t size()const{return cards.size();}
    const CardArt& operator[](size_t i)const{return cards[i];}
};
struct ArtText {std::string text;std::vector<CardArtRow> rows;};
// Use only recipient-projected card lines. Remove card codes only where a
// complete understood line is represented visually. Preserve payout/hidden
// indicators and unknown text; a no-art path retains all original codes.
inline ArtText separateArt(std::string_view input) {
    ArtText result;
    auto append=[&](std::string_view row){if(!result.text.empty())result.text+='\n';result.text+=row;};
    while(!input.empty()){
        auto end=input.find('\n');auto row=input.substr(0,end);
        std::string label;
        size_t prefix=0;
        if(row.starts_with("You ")){label="Your hand";prefix=4;}
        else if(row.starts_with("Board ")){label="Board";prefix=6;}
        else if(row.starts_with("Dealer ")){label="Dealer";prefix=7;}
        else if(row.starts_with("Last confirmed: You ")){label="Last confirmed";prefix=20;}
        if(prefix){
            auto content=row.substr(prefix);
            auto suffix=content.find(" | ");
            std::string_view extras=suffix==content.npos?std::string_view{}:content.substr(suffix+3);
            if(suffix!=content.npos)content=content.substr(0,suffix);
            std::istringstream words{std::string(content)};std::string token;CardArtRow cards{label,{}};
            std::vector<CardArtRow> rows;
            bool valid=true,split=false,hidden=false,plus=false;
            constexpr std::string_view ranks="23456789TJQKA",suits="CDHS";
            while(words>>token){
                if(token=="/"&&!cards.empty()&&!split){
                    split=true;cards.label=label+" 1";rows.push_back(std::move(cards));
                    cards={label+" 2",{}};continue;
                }
                if(token=="+"&&label=="Dealer"&&!hidden){plus=true;continue;}
                if(token=="?"&&plus&&!hidden){hidden=true;plus=false;continue;}
                if(token.size()!=2||plus||hidden){valid=false;break;}
                auto r=ranks.find(token[0]),su=suits.find(token[1]);
                if(r==ranks.npos||su==suits.npos){valid=false;break;}
                cards.cards.push_back({unsigned(r)+2,unsigned(su)});
            }
            if(valid&&!plus&&!cards.empty()){
                if(hidden)cards.label+=" + hidden";
                rows.push_back(std::move(cards));
                // Long blackjack hands remain readable in sequential chunks.
                for(auto& group:rows){
                    for(size_t i=0;i<group.size();i+=8){
                        CardArtRow part{group.label+(i?" (cont.)":""),{}};
                        auto begin=group.cards.begin()+i;
                        part.cards.assign(begin,group.cards.begin()+std::min(group.size(),i+8));
                        result.rows.push_back(std::move(part));
                    }
                }
                if(!extras.empty())append(extras);
            }else append(row);
        }else append(row);
        if(end==std::string_view::npos)break;input.remove_prefix(end+1);
    }return result;
}
inline std::vector<CardArtRow> artRows(std::string_view text){return separateArt(text).rows;}
inline float cardWidth(size_t n){return n?std::min(56.f,(panelWidth-16.f-5.f*float(n-1))/float(n)):0.f;}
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
                const auto& e=games.entries[i];
                auto projected=separateArt(e.live.empty()?e.result:e.live);
                art=std::move(projected.rows);
                if(!art.empty()){
                    text=std::move(projected.text);
                    if(!e.live.empty()&&games.hasResult(slot,now))text+="\nLast: "+ActiveGamesHud::resultBody(e.result);
                }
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
