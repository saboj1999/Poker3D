#pragma once
#include "TableProps.h"
#include "TableVisualAnchor.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace Poker3D {
namespace bankrollGeometry {
inline constexpr std::array<int,6> values{100,50,25,10,5,1};
inline constexpr std::array<const char*,6> colors{"charcoal","violet","emerald","blue","red","ivory"};
inline constexpr int maxVisualBalance=4000, stackHeight=8, columnsWide=3;
inline constexpr float pitch=.041f, baseY=tableProps::feltY+.00055f;
using Breakdown=std::array<int,6>;
// The caller supplies the amount of chips to show physically.
inline constexpr Breakdown breakdown(int remaining) {
    Breakdown count{};
    for(unsigned i=0;i<values.size();++i) {
        count[i]=remaining/values[i];
        remaining%=values[i];
    }
    return count;
}
inline constexpr int numberOfChips(Breakdown count) {
    int result=0;
    for(auto n:count) result+=n;
    return result;
}
inline constexpr int maximumChipCount() {
    int maximum=0;
    for(int n=0;n<=maxVisualBalance;++n)
        maximum=std::max(maximum,numberOfChips(breakdown(n)));
    return maximum;
}
inline constexpr int perSeatCap=maximumChipCount();
static_assert(perSeatCap==47);
inline glm::vec3 position(int index,int count,glm::vec3 center,float yaw) {
    const int columns=(count+stackHeight-1)/stackHeight;
    const int rows=(columns+columnsWide-1)/columnsWide;
    const int column=index/stackHeight, level=index%stackHeight;
    const int row=column/columnsWide, col=column%columnsWide;
    const int rowWidth=std::min(columnsWide,columns-row*columnsWide);
    const float localX=(col-(rowWidth-1)*.5f)*pitch;
    const float localZ=(row-(rows-1)*.5f)*pitch;
    const float c=std::cos(yaw),s=std::sin(yaw);
    return {center.x+c*localX+s*localZ,baseY+level*tableProps::chipT,
            center.z-s*localX+c*localZ};
}
} // namespace bankrollGeometry

// The HUD keeps the exact chip value. Cap only the physical representation so
// buying chips can't exhaust scene slots or invalidate an otherwise legal stack.
// Meshes/textures are shared and object pairs are retained for later hands/seats.
class BankrollStacks {
    using Object=Caldera::Engine::CalderaObject;
    struct Display { Object face, side; unsigned color; bool visible; };
    Caldera::Engine::Engine& engine_;
    const TableVisualAnchor layout_;
    std::vector<Display> pool_;
    std::array<std::uint32_t,2> meshIds_{};
    std::array<std::array<std::uint32_t,2>,6> textures_{};
    std::array<int,4> previous_{-1,-1,-1,-1};
    std::array<glm::vec3,4> previousCenters_{};
    std::array<float,4> previousYaws_{};
    Display& get(unsigned i,unsigned color) {
        if(i==pool_.size()) pool_.push_back({
            engine_.addObject(meshIds_[0],textures_[color][0]),
            engine_.addObject(meshIds_[1],textures_[color][1]),color,true
        });
        return pool_[i];
    }
    static void move(Display& d,glm::vec3 p) {
        d.face.setPosition(p);
        d.side.setPosition(p);
    }
public:
    explicit BankrollStacks(Caldera::Engine::Engine& engine,TableVisualAnchor layout={}):engine_(engine),layout_(layout) {
        using namespace bankrollGeometry;
        pool_.reserve(4*perSeatCap);
        tableProps::Batches m;
        tableProps::chip(m,{},0.f,colors[0]);
        for(unsigned i=0;i<colors.size();++i) for(unsigned j=0;j<2;++j) {
            const std::string asset=std::string("poker3d-chip-")+colors[i]+(j?"-side.png":"-face.png");
            textures_[i][j]=engine_.addTexture(asset);
            if(textures_[i][j]==INVALID_ID) throw std::runtime_error("Missing bankroll chip texture: "+asset);
            if(i==0) {
                auto& geom=m.at(asset);
                meshIds_[j]=engine_.addMesh(geom.vertices,geom.indices);
                if(meshIds_[j]==INVALID_ID) throw std::runtime_error("Could not allocate bankroll chip mesh");
            }
        }
    }
    void refresh(const std::array<int,4>& balances,const std::array<glm::vec3,4>& stackCenters,
                 const std::array<float,4>& seatYaws) {
        using namespace bankrollGeometry;
        if(balances==previous_ && stackCenters==previousCenters_ && seatYaws==previousYaws_) return;
        for(unsigned i=0;i<balances.size();++i)
            if(balances[i]<0 || !std::isfinite(stackCenters[i].x) ||
               !std::isfinite(stackCenters[i].z) || !std::isfinite(seatYaws[i]))
                throw std::invalid_argument("Invalid play-chip bankroll layout");
        unsigned used=0;
        for(unsigned seat=0;seat<balances.size();++seat) {
            const auto count=breakdown(std::min(balances[seat],maxVisualBalance));
            const auto size=numberOfChips(count);
            int chip=0;
            for(unsigned color=0;color<count.size();++color) for(int n=0;n<count[color];++n) {
                auto& instance=get(used++,color);
                if(instance.color!=color) {
                    instance.face.setTexture(textures_[color][0]);
                    instance.side.setTexture(textures_[color][1]);
                    instance.color=color;
                }
                move(instance,layout_.world(position(chip++,size,stackCenters[seat],seatYaws[seat])));
                instance.visible=true;
            }
        }
        for(unsigned i=used;i<pool_.size();++i) if(pool_[i].visible) {
            move(pool_[i],{0,-20,0});
            pool_[i].visible=false;
        }
        previous_=balances;
        previousCenters_=stackCenters;
        previousYaws_=seatYaws;
    }
};
} // namespace Poker3D
