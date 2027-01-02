#pragma once

#include "TableProps.h"
#include "ChessTextureChoice.h"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>

namespace Poker3D {

class ChessTableView {
public:
    static constexpr float squareSize=.05f;
    static constexpr float playingHeight=.7844f;
    static constexpr glm::vec3 boardOffset{0,.7604f,0};
    using Board=std::array<std::int8_t,64>;

    [[nodiscard]] bool loaded() const noexcept { return engine_!=nullptr; }
    [[nodiscard]] glm::vec3 origin() const noexcept { return origin_; }
    [[nodiscard]] glm::vec3 seatAnchor(int color) const noexcept {
        return origin_+glm::vec3(0,0,color==0?.600f:-.600f);
    }
    [[nodiscard]] glm::vec3 squareCenter(int square) const noexcept {
        return origin_+glm::vec3((static_cast<float>(square%8)-3.5f)*squareSize,
                                 playingHeight,(3.5f-static_cast<float>(square/8))*squareSize);
    }

    [[nodiscard]] bool load(Caldera::Engine::Engine& engine,glm::vec3 origin) {
        if(loaded()) return false;
        constexpr std::array<const char*,6> kinds{"pawn","knight","bishop","rook","queen","king"};
        const std::string folder="assets/models/casino-chess-set/";
        const auto makePath=[&](std::string name) {return folder+name+"-caldera.glb";};
        const auto tablePath=makePath("signature-chess-table");
        const auto boardPath=makePath("house-board");
        const auto chairPath=makePath("signature-chess-chair");
        if(!std::filesystem::exists(tablePath)||!std::filesystem::exists(boardPath)||
           !std::filesystem::exists(chairPath)) return false;

        std::array<std::string,12> paths;
        for(unsigned team=0;team<2;++team) for(unsigned p=0;p<6;++p) {
            auto& path=paths[team*6+p];
            path=makePath(std::string(team==0?"house-white-":"house-black-")+kinds[p]);
            if(!std::filesystem::exists(path)) return false;
        }
        const auto table=engine.loadModel(tablePath);
        const auto board=engine.loadModel(boardPath);
        const auto chair=engine.loadModel(chairPath);
        if(table==INVALID_ID || board==INVALID_ID || chair==INVALID_ID) return false;
        for(unsigned i=0;i<paths.size();++i) {
            models_[i]=engine.loadModel(paths[i]);
            if(models_[i]==INVALID_ID) return false;
        }

        // Legacy room shader uses bright vertex colors as self-lit markup,
        // so move affordances remain visible in the ambient-lit hall.
        meshes_[Last]=outline(engine,.0235f,.0021f,{1.45f,.64f,.13f});
        meshes_[Selected]=outline(engine,.0204f,.0025f,{.28f,.94f,1.45f});
        meshes_[LegalDot]=dot(engine,{.18f,1.35f,.61f});
        meshes_[LegalCapture]=outline(engine,.017f,.0023f,{.18f,1.35f,.61f});
        meshes_[Check]=outline(engine,.0178f,.0031f,{1.45f,.33f,.12f});
        meshes_[Mate]=outline(engine,.0178f,.0058f,{1.65f,.10f,.19f});
        for(const auto mesh:meshes_) if(mesh==INVALID_ID) return false;

        origin_=origin;
        furnishings_[0]=engine.addModel(table,origin_);
        furnishings_[1]=engine.addModel(board,origin_+boardOffset);
        furnishings_[2]=engine.addModel(chair,origin_+glm::vec3(0,0,.615f));
        furnishings_[3]=engine.addModel(chair,origin_+glm::vec3(0,0,-.615f));
        furnishings_[3]->setRotation({0,tableProps::pi,0});
        for(const auto& object:furnishings_) if(!object->hasModel()) {
            for(auto& placed:furnishings_) remove(placed);
            return false;
        }
        finishes_[0]=FinishModels{board,models_};
        engine_=&engine;
        return true;
    }

    std::string_view finishLabel()const{return ChessTexture::label(choice_.active());}
    bool cycleFinish() {
        if(!loaded())return false;
        return choice_.cycle([&](ChessTexture::Finish candidate){return applyFinish(candidate);});
    }
    void update(const Board& board,int selected=-1,std::uint64_t legalMask=0,
                int lastFrom=-1,int lastTo=-1,int checkSquare=-1,bool mate=false) {
        if(!loaded()) return;
        if(board!=previous_) {
            for(unsigned i=0;i<board.size();++i) {
                const int signedPiece=board[i];
                if(signedPiece==previous_[i]) continue;
                auto& piece=pieces_[i];
                if(!signedPiece || signedPiece < -6 || signedPiece > 6) {
                    remove(piece);
                    continue;
                }
                const auto index=ChessTexture::index(signedPiece);
                const auto at=squareCenter(static_cast<int>(i));
                if(piece) piece->setModel(models_[index]);
                else piece.emplace(engine_->addModel(models_[index],at));
                piece->setPosition(at);
                piece->setRotation({0,signedPiece<0?tableProps::pi:0.f,0});
            }
            previous_=board;
        }
        for(int i=0;i<64;++i) {
            const auto slot=static_cast<unsigned>(i);
            auto& layers=marks_[slot];
            placeMark(layers[0],i,Last,i==lastFrom||i==lastTo,.0008f);
            placeMark(layers[1],i,Selected,i==selected,.0011f);

            const bool target=(legalMask&(std::uint64_t{1}<<slot))!=0;
            placeMark(layers[2],i,LegalDot,target&&board[slot]==0,.0013f);
            placeMark(layers[3],i,LegalCapture,target&&board[slot]!=0,.0013f);
            placeMark(layers[4],i,Check,i==checkSquare&&!mate,.0015f);
            placeMark(layers[5],i,Mate,i==checkSquare&&mate,.0015f);
        }
    }

    // GLFW uses logical top-left coordinates; projection uses framebuffer aspect.
    template<class Camera>
    [[nodiscard]] int pick(GLFWwindow* window,const Camera& camera,float verticalFov) const {
        if(!window) return -1;
        int w=0,h=0,fbW=0,fbH=0;
        double x=0,y=0;
        glfwGetWindowSize(window,&w,&h);
        glfwGetFramebufferSize(window,&fbW,&fbH);
        glfwGetCursorPos(window,&x,&y);
        return pickAt(camera,verticalFov,w,h,fbW,fbH,x,y);
    }

    template<class Camera>
    [[nodiscard]] int pickAt(const Camera& camera,float verticalFov,int w,int h,double x,double y) const {
        return pickAt(camera,verticalFov,w,h,w,h,x,y);
    }

    template<class Camera>
    [[nodiscard]] int pickAt(const Camera& camera,float verticalFov,int w,int h,
                              int fbW,int fbH,double x,double y) const {
        if(w<=0||h<=0||fbW<=0||fbH<=0 || !std::isfinite(x) || !std::isfinite(y) ||
           x<0 || y<0 || x>=w || y>=h || !std::isfinite(verticalFov) ||
           verticalFov<1.f||verticalFov>179.f) return -1;
        const float tangent=std::tan(glm::radians(verticalFov)*.5f);
        const float aspect=static_cast<float>(fbW)/static_cast<float>(fbH);
        const auto ray=camera.forward+camera.right*(static_cast<float>(2.0*x/w-1.0)*tangent*aspect)+
                                      camera.up*(static_cast<float>(1.0-2.0*y/h)*tangent);
        if(!std::isfinite(ray.y) || ray.y>=-.0001f) return -1;
        const float depth=(origin_.y+playingHeight-camera.position.y)/ray.y;
        if(!std::isfinite(depth)||depth<=0.f) return -1;
        return squareAt(camera.position+ray*depth,origin_);
    }

    [[nodiscard]] static int squareAt(glm::vec3 point,glm::vec3 origin={}) noexcept {
        constexpr float half=4*squareSize;
        const auto local=point-origin;
        if(!std::isfinite(local.x)||!std::isfinite(local.z) ||
           local.x< -half || local.x>=half || local.z<= -half || local.z>half) return -1;
        const auto file=static_cast<int>(std::floor((local.x+half)/squareSize));
        const auto rank=static_cast<int>(std::floor((half-local.z)/squareSize));
        // At the far boundary float roundoff can round valid coordinates to 8.
        return 8*std::min(7,rank)+std::min(7,file);
    }

private:
    using Object=Caldera::Engine::CalderaObject;
    enum Mesh : unsigned {Last,Selected,LegalDot,LegalCapture,Check,Mate,Count};
    Caldera::Engine::Engine* engine_{};
    glm::vec3 origin_{};
    Board previous_{};
    std::array<std::uint32_t,12> models_{};
    struct FinishModels {std::uint32_t board=INVALID_ID;std::array<std::uint32_t,12> pieces{};};
    std::array<std::optional<FinishModels>,ChessTexture::count> finishes_{};
    ChessTexture::Choice choice_{};
    std::array<std::uint32_t,Count> meshes_{};
    std::array<std::optional<Object>,4> furnishings_{};
    std::array<std::optional<Object>,64> pieces_{};
    std::array<std::array<std::optional<Object>,Count>,64> marks_{};

    bool applyFinish(ChessTexture::Finish finish) {
        if(!ChessTexture::valid(finish))return false;
        const auto idx=static_cast<unsigned>(finish);
        auto& cached=finishes_[idx];
        if(!cached) {
            if(!ChessTexture::filesPresent(finish))return false;
            // All 13 exact same-geometry variants must exist before any swap.
            // Installer verifies the complete GLB/texture SHA manifest.
            const auto boardPath=ChessTexture::modelPath(finish,"board");
            std::array<std::string,12> paths;
            if(!std::filesystem::is_regular_file(boardPath))return false;
            for(unsigned kind=0;kind<paths.size();++kind){
                paths[kind]=ChessTexture::modelPath(finish,ChessTexture::pieces[kind]);
                if(!std::filesystem::is_regular_file(paths[kind]))return false;
            }
            FinishModels staged;
            staged.board=engine_->loadModel(boardPath);
            if(staged.board==INVALID_ID)return false;
            for(unsigned kind=0;kind<paths.size();++kind){
                staged.pieces[kind]=engine_->loadModel(paths[kind]);
                if(staged.pieces[kind]==INVALID_ID)return false;
            }
            cached=staged;
        }
        // Reuse every occupied scene object. No board coordinates or selected/
        // legal/check markers change. Reassert transforms after setModel.
        furnishings_[1]->setModel(cached->board);
        furnishings_[1]->setPosition(origin_+boardOffset);
        models_=cached->pieces;
        for(unsigned i=0;i<previous_.size();++i){
            const int value=previous_[i];
            if(!pieces_[i]||ChessTexture::index(value)>=models_.size())continue;
            pieces_[i]->setModel(models_[ChessTexture::index(value)]);
            pieces_[i]->setPosition(squareCenter(static_cast<int>(i)));
            pieces_[i]->setRotation({0,value<0?tableProps::pi:0.f,0});
        }
        return true;
    }

    static void remove(std::optional<Object>& object) {
        if(!object) return;
        object->destroy();
        object.reset();
    }

    void placeMark(std::optional<Object>& object,int position,Mesh mesh,bool showing,float raise) {
        if(!showing) {remove(object);return;}
        if(object) return;
        object.emplace(engine_->addObject(meshes_[mesh]));
        object->setPosition(squareCenter(position)+glm::vec3(0,raise,0));
    }

    static std::uint32_t outline(Caldera::Engine::Engine& engine,float s,float width,glm::vec3 color) {
        tableProps::Batch geometry;
        const auto bar=[&](float x0,float z0,float x1,float z1) {
            geometry.quad({0,1,0},{{{x0,0,z0},{x1,0,z0},{x1,0,z1},{x0,0,z1}}},{});
        };
        const float i=s-width;
        bar(-s,-s,s,-i); bar(-s,i,s,s); bar(-s,-i,-i,i); bar(i,-i,s,i);
        for(auto& v:geometry.vertices) v.col=color;
        return engine.addMesh(std::move(geometry.vertices),std::move(geometry.indices));
    }

    static std::uint32_t dot(Caldera::Engine::Engine& engine,glm::vec3 color) {
        tableProps::Batch geometry;
        constexpr float radius=.0065f;
        constexpr unsigned n=16;
        for(unsigned j=0;j<n;++j) {
            const float a=2.f*tableProps::pi*static_cast<float>(j)/static_cast<float>(n);
            const float b=2.f*tableProps::pi*static_cast<float>(j+1)/static_cast<float>(n);
            geometry.tri({0,1,0},{{{0,0,0},{radius*std::cos(a),0,radius*std::sin(a)},
                                                 {radius*std::cos(b),0,radius*std::sin(b)}}},{});
        }
        for(auto& v:geometry.vertices) v.col=color;
        return engine.addMesh(std::move(geometry.vertices),std::move(geometry.indices));
    }
};

} // namespace Poker3D
