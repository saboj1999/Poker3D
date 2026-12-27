#pragma once
#include <Caldera/Engine/Caldera.h>
#include "CardDecks.h"
#include <array>
#include <cmath>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace Poker3D {
namespace tableProps {
inline constexpr float feltY=.758f;
inline constexpr float cardW=.063f, cardL=.088f, cardT=.00075f, cardR=.003f;
inline constexpr float chipR=.0195f, chipT=.0033f, bevel=.00045f;
inline constexpr float pi=3.14159265358979323846f;

struct Batch {
    std::vector<Caldera::Core::Vertex> vertices;
    std::vector<std::uint32_t> indices;
    void tri(const glm::vec3& normal,const std::array<glm::vec3,3>& p,const std::array<glm::vec2,3>& uv) {
        const auto first=static_cast<std::uint32_t>(vertices.size());
        for(unsigned i=0;i<3;++i) vertices.push_back({p[i],glm::vec3(1.f),normal,uv[i]});
        if(glm::dot(glm::cross(p[1]-p[0],p[2]-p[0]),normal)>0.f)
            indices.insert(indices.end(),{first,first+2,first+1});
        else indices.insert(indices.end(),{first,first+1,first+2});
    }
    void quad(const glm::vec3& normal,const std::array<glm::vec3,4>& p,const std::array<glm::vec2,4>& uv) {
        tri(normal,{p[0],p[1],p[2]},{uv[0],uv[1],uv[2]});
        tri(normal,{p[0],p[2],p[3]},{uv[0],uv[2],uv[3]});
    }
};
using Batches=std::map<std::string,Batch>;

inline void card(Batches& batches,glm::vec3 origin,float radians,const char* face,bool down, glm::vec4 tile={0.f,0.f,1.f,1.f},const char* back="poker3d-card-back.png") {
    constexpr unsigned arcSteps=5, n=4*(arcSteps+1);
    std::array<glm::vec2,n> outline{};
    constexpr float w=cardW/2, l=cardL/2;
    constexpr std::array<glm::vec2,4> centers{{{w-cardR,l-cardR},{-w+cardR,l-cardR},
                                              {-w+cardR,-l+cardR},{w-cardR,-l+cardR}}};
    for(unsigned c=0;c<4;++c) for(unsigned i=0;i<=arcSteps;++i) {
        const float a=(c+static_cast<float>(i)/arcSteps)*pi*.5f;
        outline[c*(arcSteps+1)+i]=centers[c]+cardR*glm::vec2(std::cos(a),std::sin(a));
    }
    const float c=std::cos(radians),s=std::sin(radians);
    const auto world=[&](glm::vec2 p,float y) {return origin+glm::vec3(c*p.x-s*p.y,y,s*p.x+c*p.y);};
    const auto uv=[](glm::vec2 p){return glm::vec2(.5f+p.x/cardW,.5f+p.y/cardL);};
    const auto faceUV=[&](glm::vec2 p){return glm::vec2(tile)+uv(p)*glm::vec2(tile.z,tile.w);};
    auto& top=batches[down ? back : face];
    auto& bottom=batches[down ? face : back];
    auto& edge=batches[back];
    for(unsigned i=0;i<n;++i) {
        const auto a=outline[i],b=outline[(i+1)%n];
        top.tri({0,1,0},{world({},cardT),world(a,cardT),world(b,cardT)},{{down ? uv({}) : faceUV({}),down ? uv(a) : faceUV(a),down ? uv(b) : faceUV(b)}});
        bottom.tri({0,-1,0},{world({},0),world(a,0),world(b,0)},{{{.5f,.5f},uv(a),uv(b)}} );
        const auto d=b-a;
        const auto normal=glm::normalize(world({d.y,-d.x},0)-origin);
        edge.quad(normal,{world(a,0),world(b,0),world(b,cardT),world(a,cardT)},
                   {{{.008f,.008f},{.008f,.008f},{.008f,.008f},{.008f,.008f}}});
    }
}

inline void chip(Batches& batches,glm::vec3 origin,float angle,const char* color,bool onEdge=false) {
    const std::string stem=std::string("poker3d-chip-")+color;
    auto& face=batches[stem+"-face.png"];
    auto& side=batches[stem+"-side.png"];
    constexpr unsigned count=48;
    constexpr float inner=chipR-bevel;
    struct Ring {float radius,height;};
    constexpr std::array<Ring,4> rings{{{inner,0.f},{chipR,bevel},{chipR,chipT-bevel},{inner,chipT}}};
    const auto radial=[&](float t){return glm::vec3(std::cos(2.f*pi*t+angle),0,std::sin(2.f*pi*t+angle));};
    const auto uv=[](float t){return glm::vec2(.5f+.5f*std::cos(2.f*pi*t),.5f+.5f*std::sin(2.f*pi*t));};
    const auto orient=[&](glm::vec3 v){return onEdge ? glm::vec3(v.x,-v.z,v.y) : v;};
    const auto at=[&](glm::vec3 d,Ring r){return origin+orient(d*r.radius+glm::vec3(0,r.height,0));};
    for(unsigned i=0;i<count;++i) {
        const float a=static_cast<float>(i)/count,b=static_cast<float>(i+1)/count;
        const auto da=radial(a),db=radial(b);
        face.tri(orient({0,1,0}),{origin+orient({0,chipT,0}),at(da,rings.back()),at(db,rings.back())},
                 {{{.5f,.5f},uv(a),uv(b)}} );
        face.tri(orient({0,-1,0}),{origin,at(da,rings.front()),at(db,rings.front())},
                 {{{.5f,.5f},uv(a),uv(b)}} );
        for(unsigned j=0;j+1<rings.size();++j) {
            const auto lo=rings[j],hi=rings[j+1];
            const auto norm=glm::normalize((da+db)*.5f*(hi.height-lo.height)+glm::vec3(0,lo.radius-hi.radius,0));
            side.quad(orient(norm),{at(da,lo),at(db,lo),at(db,hi),at(da,hi)},
                 {{{a,1.f-lo.height/chipT},{b,1.f-lo.height/chipT},
                   {b,1.f-hi.height/chipT},{a,1.f-hi.height/chipT}}});
        }
    }
}

inline void place(Caldera::Engine::Engine& engine,bool displaySample=true,glm::vec3 origin={},bool regularV007=false,CardDecks::Deck deck=CardDecks::Deck::Legacy) {
    Batches b;
    const auto family=CardDecks::resolve(engine,deck,INVALID_ID);
    const auto spades=family.names[CardDecks::Spade].c_str();
    const auto hearts=family.names[CardDecks::Heart].c_str();
    const auto back=family.names[CardDecks::Back].c_str();
    constexpr float y=feltY+.00020f;
    if(displaySample) {
    card(b,{-.095f,y,.08f},-.19f,spades,false,{0,0,1,1},back);
    card(b,{-.025f,y+.0009f,.117f},.21f,hearts,false,{0,0,1,1},back);
    for(unsigned i=0;i<7;++i)
        card(b,{-.155f+.00024f*i,y+cardT*i,-.045f-.00018f*i},-.13f,spades,true,{0,0,1,1},back);
    struct DisplayStack {const char* name; float x,z; unsigned count;};
    constexpr std::array<DisplayStack,6> onFelt{{
        {"red",.06f,.105f,5}, {"ivory",.115f,.070f,6},
        {"blue",.175f,.096f,4}, {"emerald",.070f,.013f,4},
        {"violet",.132f,-.016f,3}, {"charcoal",.191f,.012f,4}
    }};
    for(const auto& stack:onFelt) for(unsigned i=0;i<stack.count;++i)
        chip(b,{stack.x+.00032f*i,y+chipT*i,stack.z},.27f*i,stack.name);

    }

    // Dealer insert in table.sculta is modeled Z-up; exported Y-up has the
    // dealer along negative Z. Recess floors: chip .739 m, deck .740 m.
    struct Roll {const char* name; float x,z; unsigned count;};
    constexpr std::array<Roll,8> dealerRolls{{
        {"ivory",-.363f,-.455f,19}, {"ivory",-.321f,-.454f,13},
        {"red",-.264f,-.455f,18}, {"red",-.221f,-.448f,16},
        {"blue",-.167f,-.455f,19}, {"emerald",-.124f,-.452f,16},
        {"violet",-.065f,-.452f,17}, {"charcoal",-.017f,-.448f,14}
    }};
    const float chipPocketFloor=regularV007 ? .7462f : .7392f;
    for(const auto& roll:dealerRolls) for(unsigned i=0;i<roll.count;++i)
        chip(b,{roll.x,chipPocketFloor+chipR,(regularV007 ? -.442f : roll.z)+chipT*i},.08f*static_cast<float>(i%4),roll.name,true);

    constexpr std::array<float,3> deckCenters{.117f,.211f,.305f};
    constexpr std::array<unsigned,3> deckSizes{41,34,44};
    for(unsigned well=0;well<deckCenters.size();++well) for(unsigned i=0;i<deckSizes[well];++i) {
        const float shift=i%2 ? .00035f : -.00035f;
        card(b,{deckCenters[well]+shift,(regularV007 ? .7462f : .7402f)+cardT*i,-.406f},.021f*(static_cast<int>(well)-1),
             spades,true,{0,0,1,1},back);
    }
    for(auto& [texture,data]:b) {
        auto material=static_cast<unsigned>(INVALID_ID);
        for(unsigned i=0;i<family.names.size();++i) if(texture==family.names[i]) material=family.ids[i];
        if(material==INVALID_ID) material=engine.addTexture(texture);
        const auto mesh=engine.addMesh(data.vertices,data.indices);
        if(material==INVALID_ID || mesh==INVALID_ID) throw std::runtime_error("Couldn't load tabletop asset: "+texture);
        auto obj=engine.addObject(mesh,material);
        if(origin!=glm::vec3(0)) obj.setPosition(origin);
    }
}
} // namespace tableProps
} // namespace Poker3D
