#include <Caldera/Engine/Caldera.h>
#include "WalkController.h"
#include "ChessTableView.h"
#include "ChessRoom.h"
#include "ChessPgn.h"
#include "ChessPgnFiles.h"
#include <fstream>
#include <iterator>
#ifdef POKER3D_STEAM_PLAYTEST
#include "ChessSteamRoom.h"
#endif
#include "EntrancePreview.h"
#include "CasinoDoorTravel.h"
#include "CasinoArrival.h"
#include "CasinoExteriorPresentation.h"
#include "CasinoGameplayLayout.h"
#include "SlotGame.h"
#include "SlotCabinetLayout.h"
#ifdef POKER3D_SCREEN_HUD
#include "SlotCabinetPresentation.h"
#include "SlotCabinetRuntimeStamp.h"
#endif
#include "CasinoInteriorStairs.h"
#include "RoulettePlacement.h"
#include "RouletteSeatPose.h"
#include "RouletteBettingPreview.h"
#include "RouletteRound.h"
#include "RouletteHistory.h"
#include "RoulettePresentation.h"
#include "RouletteHud.h"
#include "RouletteRefined.h"
#include "RouletteFeltOutline.h"
#include "RouletteWheel.h"
#include "RouletteCinematic.h"
#include "RouletteInventoryInput.h"
#include "CasinoInteriorLighting.h"
#include "LiveLightPreview.h"
#include <cstdlib>
#include <cstdlib>
#include "NeonSigns.h"
#include "CatNpc.h"
#include "CatWire.h"
#include "GameAudio.h"
#include "PokerAudioEvent.h"
#include "RemoteFootsteps.h"
#include "AvatarPreview.h"
#include "SeatTriggers.h"
#include "PokerTableLayout.h"
#include "CardPeek.h"
#include "HoldZoom.h"
#include "SeatCardControls.h"
#include "JumpController.h"
#include "TableProps.h"
#include "HoldemPlay.h"
#include "WalletHud.h"
#include "BlackjackTableUi.h"
#include "CardTableLook.h"
#include "BlackjackCardVisuals.h"
#include "PlayerVitalsHud.h"
#include "CashierMenu.h"
#include "GrandStations.h"
#include "JukeboxMenu.h"
#include "PaintingEasterEgg.h"
#include "OptionalPainting.h"
#include "PrizeBoothMenu.h"
#include "PartyToys.h"
#include "PartyEffects.h"
#include "PrizeModelRegistry.h"
#ifdef POKER3D_SCREEN_SPRITES
#include "BaccaratGame.h"
#endif
#include <filesystem>
#include "PartyCover.h"
#include "InventoryMenu.h"
#include "SoloWorldItems.h"
#ifdef POKER3D_STEAM_PLAYTEST
#include "OnlineItemRoom.h"
#endif
#ifdef POKER3D_SCREEN_HUD
#include "PokerMenus.h"
#endif
#ifdef POKER3D_STEAM_PLAYTEST
#include "PokerSteam.h"
#include "CasinoTableSteamRoom.h"
#include "SlotSteamBinding.h"
#include "CasinoCardLoopback.h"
#include "SteamLobby.h"
#include "PokerPhase2.h"
#include "RoomPokerTables.h"
#include "RouletteWire.h"
#include "TableSeatWire.h"
#include "OnlineTableView.h"
#endif
#include <array>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <thread>
#include <vector>

namespace {
using Caldera::Core::Vertex;

struct PreviewGeometry {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    void quad(glm::vec3 center, glm::vec3 right, glm::vec3 up, glm::vec3 normal, glm::vec2 uv = {1,1}, glm::vec3 tint = glm::vec3(1.f)) {
        if (glm::dot(glm::cross(right, up), normal) > 0.f) up = -up;
        const auto first = static_cast<uint32_t>(vertices.size());

        vertices.insert(vertices.end(), {
            {center-right-up, tint, normal, {0,0}},
            {center+right-up, tint, normal, {uv.x,0}},
            {center+right+up, tint, normal, {uv.x,uv.y}},
            {center-right+up, tint, normal, {0,uv.y}},
        });
        indices.insert(indices.end(), {first, first+1, first+2, first, first+2, first+3});
    }
    void wireBox(glm::vec3 center, glm::vec3 half) {
        constexpr float thin = .006f;
        const glm::vec3 amber(2.4f,.84f,.05f); // Self-lit via the preview material path.
        for (int axis = 0; axis < 3; ++axis) {
            const int u = (axis+1)%3, v = (axis+2)%3;
            for (float su : {-1.f,1.f}) for (float sv : {-1.f,1.f}) {
                auto edge = center;
                edge[u] += su*half[u];
                edge[v] += sv*half[v];
                for (int face : {u,v}) for (float side : {-1.f,1.f}) {
                    glm::vec3 length(0), width(0), normal(0);
                    length[axis] = half[axis]+thin;
                    width[face == u ? v : u] = thin;
                    normal[face] = side;
                    quad(edge+normal*thin,length,width,normal,{1,1},amber);
                }
            }
        }
    }
};

}

int main(int argc, char** argv) {
    unsigned frameLimit = 0;
    const bool jumpTest = argc == 2 && std::string_view(argv[1]) == "--jump-smoke-test";
    std::string_view mode = argc >= 2 ? std::string_view(argv[1]) : std::string_view{};
#ifdef POKER3D_STEAM_PLAYTEST
    const bool twoTableSmoke=mode=="--two-table-scene-smoke-test";
    const bool explicitTwoTables=mode=="--two-table-test";
    const char* tableTestEnv=std::getenv("POKER3D_TEST_TWO_TABLES");
    const bool twoTableTest=twoTableSmoke || explicitTwoTables || (tableTestEnv && std::string_view(tableTestEnv)=="1");
#else
    constexpr bool explicitTwoTables=false, twoTableTest=false, twoTableSmoke=false;
#endif
    const bool pauseUiSmoke=mode.starts_with("--pause-ui-smoke-");
    if(mode=="--entrance-preview") {
        try { return Poker3D::EntrancePreview::run(); }
        catch(const std::exception& ex) {std::cerr<<"Poker3D entrance preview: "<<ex.what()<<std::endl;return 1;}
    }
    const bool chessSmoke=mode=="--chess-hidden-test";
    const bool chessWalkSmoke=mode=="--chess-walk-hidden-test";
    const bool stationMenuSmoke=mode=="--station-pair-menu-smoke-test";
    const bool cashierEastSmoke=mode=="--cashier-east-smoke-test";
    const bool cashierSmoke=mode=="--cashier-smoke-test" || cashierEastSmoke;
    const bool blackjackSmoke=mode=="--blackjack-solo-smoke-test";
#ifdef POKER3D_SCREEN_SPRITES
    const bool baccaratSmoke=mode=="--baccarat-solo-smoke-test";
#else
    constexpr bool baccaratSmoke=false;
#endif
    const bool barPrizeSmoke=mode=="--bar-prize-integration-smoke-test";
    const bool prizePackSmoke=mode=="--prize-pack-smoke-test" || barPrizeSmoke;
    const bool partyFxSmoke=mode=="--party-fx-smoke-test" || prizePackSmoke;
    const bool rouletteSecondSmoke=mode=="--roulette-second-away-smoke-test";
    const bool rouletteAwaySmoke=mode=="--roulette-away-smoke-test" || rouletteSecondSmoke;
    const bool rouletteRoundSmoke=mode=="--roulette-round-smoke-test" || rouletteAwaySmoke;
    const bool lightSmoke=mode=="--casino-light-smoke-test";
    const bool contrastSmoke=mode=="--roulette-contrast-smoke-test";
    const bool rouletteSmoke=contrastSmoke || mode=="--roulette-ui-smoke-test" || rouletteRoundSmoke || lightSmoke;
    const bool casinoTravelSmoke=mode=="--casino-travel-smoke-test";
    const bool netMode = mode=="--host" || mode=="--join";
    const bool steamCheck = mode=="--steam-check";
#ifdef POKER3D_STEAM_PLAYTEST
    const bool cardGuestSmoke=mode=="--card-guest-hidden-test";
    const bool cardOnlineSmoke=cardGuestSmoke || mode=="--card-online-hidden-test";
#else
    constexpr bool cardOnlineSmoke=false,cardGuestSmoke=false;
#endif
#ifdef POKER3D_STEAM_PLAYTEST
    const bool coldInvite=mode=="+connect_lobby";
#else
    constexpr bool coldInvite=false;
#endif
#ifdef POKER3D_SCREEN_HUD
    // Capture deterministic UI states without creating a Steam lobby.
    const bool titleUiSmoke=mode.starts_with("--title-ui-smoke-");
    const bool offlineTitle=mode=="--casino-title-preview" || titleUiSmoke;
    const bool titleLaunch = argc == 1 || coldInvite || explicitTwoTables || offlineTitle;
#else
    constexpr bool offlineTitle=false,titleUiSmoke=false;
    const bool titleLaunch = false; // Keep legacy SDKs runnable.
#endif
#ifdef POKER3D_STEAM_PLAYTEST
    constexpr bool steamEnabled = true;
#else
    constexpr bool steamEnabled = false;
#endif
    const bool casinoTravel=cardOnlineSmoke || casinoTravelSmoke || mode=="--casino-entrance" || titleLaunch || netMode;
    const bool interiorPhoto=mode=="--casino-interior-photo";
    const bool casinoInterior=pauseUiSmoke || chessWalkSmoke || chessSmoke || stationMenuSmoke || blackjackSmoke || baccaratSmoke || barPrizeSmoke || cashierSmoke || rouletteSmoke || casinoTravel || mode=="--casino-interior" || interiorPhoto;
    using CasinoLayout=Poker3D::CasinoGameplayLayout;
    namespace Stations=Poker3D::GrandStations;
    const auto stationProps=Stations::layout(casinoInterior);
    const bool twoPokerTables=twoTableTest || rouletteSecondSmoke || interiorPhoto || (casinoInterior && (titleLaunch || netMode));
    auto tableLayouts=Poker3D::pokerTableLayouts;
    if(casinoInterior) for(unsigned t=0;t<tableLayouts.size();++t) tableLayouts[t].origin=CasinoLayout::pokerOrigins[t];
    const auto secondTableOrigin=tableLayouts[1].origin;
    const unsigned tableCount=twoPokerTables?2u:1u;
    namespace Arrival=Poker3D::CasinoArrival;
    const bool assetPreview = mode=="--table-asset-preview";
    const bool catSmoke=mode=="--cat-smoke-test";
    const bool crouchSmoke=mode=="--crouch-smoke-test";
    const bool catPreview=catSmoke || mode=="--cat-preview";
    const bool holdemCat=(casinoInterior && !titleLaunch && !netMode && !cardOnlineSmoke) || twoTableSmoke || mode=="--holdem-cat" || mode=="--holdem-cat-smoke-test";
    const bool holdemSmoke = twoTableSmoke || mode=="--holdem-smoke-test" || mode=="--holdem-cat-smoke-test";
    const bool holdemTogether = mode=="--holdem-together";
    const bool holdemMode = holdemSmoke || holdemTogether || holdemCat || mode=="--holdem";
    if(titleUiSmoke || pauseUiSmoke) frameLimit=12; else if(chessWalkSmoke) frameLimit=180; else if(chessSmoke) frameLimit=24; else if(cardGuestSmoke) frameLimit=110; else if(cardOnlineSmoke) frameLimit=60; else if(blackjackSmoke) frameLimit=18; else if(baccaratSmoke) frameLimit=30; else if(stationMenuSmoke || cashierSmoke) frameLimit=36; else if(partyFxSmoke) frameLimit=26; else if(rouletteSmoke) frameLimit=rouletteRoundSmoke?400:30; else if (casinoTravelSmoke) frameLimit=40; else if (holdemSmoke || catSmoke) frameLimit=240; else if (crouchSmoke) frameLimit=120; else if (jumpTest) frameLimit=150;
    else if (netMode || steamCheck || coldInvite || assetPreview || holdemMode || catPreview) { /* validated below */ }
    else if (argc != 1 && !explicitTwoTables && !offlineTitle) {
        if (argc != 3 || std::string_view(argv[1]) != "--frames") {
            std::cerr << "Usage: Poker3D [--host <friend SteamID64> [friend2 friend3] | --join <host SteamID64> | --frames N | --jump-smoke-test | --table-asset-preview | --holdem | --holdem-together]\n";
            return 2;
        }
        const std::string_view arg(argv[2]);
        const auto result = std::from_chars(arg.data(), arg.data()+arg.size(), frameLimit);
        if (result.ec != std::errc{} || result.ptr != arg.data()+arg.size() || !frameLimit) return 2;
    }
    try {
        unsigned localSlot=0;
        const Poker3D::Net::Room* remotePoses=nullptr;
#ifdef POKER3D_STEAM_PLAYTEST
        Poker3D::Net::SteamLobby lobby(titleLaunch && !offlineTitle);
        if(coldInvite && argc==3)
            lobby.queue(Poker3D::Net::decimalSteamId(argv[2]).value_or(0));
        if(coldInvite && (argc!=3 || !Poker3D::Net::decimalSteamId(argv[2])))
            throw std::runtime_error("Invalid Steam lobby launch arguments.");
        std::unique_ptr<Poker3D::Net::SteamRoom> fixtureCardHost,steamRoom;
        if(steamCheck) {
            if(argc!=2 || !SteamAPI_Init()) throw std::runtime_error("Steam sign-in or the private 480 app configuration is unavailable.");
            const bool ready=SteamUser() && SteamUtils() && SteamUtils()->GetAppID()==480 && SteamNetworkingSockets();
            const bool loopback=ready && Poker3D::Net::SteamRoom::loopbackTest(Poker3D::CasinoRoom::checkCardTableLoopback);
            SteamAPI_Shutdown();
            if(!ready) throw std::runtime_error("Could not initialize Spacewar networking.");
            if(!loopback) throw std::runtime_error("Three-guest local Steam pose or seat test failed.");
            std::cout << "Steam App ID 480 initialized; three local Steam guests received four player poses, contested seating, an authoritative multiplayer cat, and two complete poker hands.\n";
            return 0;
        }
        struct CardGuest {
            HSteamNetConnection handle{};
            void close() { if(handle && SteamNetworkingSockets()) SteamNetworkingSockets()->CloseConnection(handle,0,nullptr,false); handle=0; }
            ~CardGuest(){close();}
        } cardGuest;
        // Host declared before guest transport so it shuts down last.
        if(cardOnlineSmoke) {
            if(argc!=2) throw std::runtime_error("Hidden card fixture takes no network arguments.");
            steamRoom=Poker3D::Net::SteamRoom::hiddenCardHost(cardGuest.handle);
            if(!steamRoom || !cardGuest.handle) throw std::runtime_error("Local Steam socket pair unavailable.");
            if(cardGuestSmoke) {
                fixtureCardHost=std::move(steamRoom);
                steamRoom=Poker3D::Net::SteamRoom::hiddenCardClient(cardGuest.handle);
                if(!steamRoom) throw std::runtime_error("Could not attach local card guest.");
                for(unsigned i=0;i<60 && steamRoom->slot()>=Poker3D::Net::capacity;++i) {
                    fixtureCardHost->tick(.05f,{});
                    steamRoom->tick(.05f,{});
                    std::this_thread::sleep_for(std::chrono::milliseconds(5));
                }
                localSlot=steamRoom->slot();
                if(localSlot!=1 || !fixtureCardHost->peerReady(localSlot)) throw std::runtime_error("Guest welcome not authenticated through local socket.");
            }
            remotePoses=&steamRoom->poses();
        }
        if(netMode) {
            const bool host=mode=="--host";
            if((host && (argc<3 || argc>5)) || (!host && argc!=3))
                throw std::runtime_error("Host needs one to three invited SteamID64s. Join needs the host SteamID64.");
            const auto readSteamId=[](std::string_view arg) {
                std::uint64_t id=0;
                const auto r=std::from_chars(arg.data(),arg.data()+arg.size(),id);
                if(arg.size()!=17 || r.ec!=std::errc{} || r.ptr!=arg.data()+arg.size() || !Poker3D::Net::SteamRoom::validId(id))
                    throw std::runtime_error("Enter a valid 17-digit SteamID64, not a friend code.");
                return id;
            };
            Poker3D::Net::Slots invites;
            if(host) for(int i=2;i<argc;++i) {
                const auto id=readSteamId(argv[i]);
                if(invites.forPeer(id)<Poker3D::Net::capacity) throw std::runtime_error("Each guest SteamID64 must be unique.");
                invites.allowed[i-2]=id;
            }
            steamRoom=std::make_unique<Poker3D::Net::SteamRoom>(host,invites,host ? 0 : readSteamId(argv[2]));
            localSlot=steamRoom->slot();
            remotePoses=&steamRoom->poses();
        }
#else
        if(netMode || steamCheck) throw std::runtime_error("Use a build made with POKER3D_STEAM_PLAYTEST=ON for Steam multiplayer.");
#endif
        Caldera::Core::Window window;
        Caldera::Core::Camera camera;
        auto engine = std::make_unique<Caldera::Engine::Engine>();
        const std::string title=casinoInterior ? "Poker3D | White House Grand Palace" : titleLaunch ? "Poker3D" : netMode ? "Poker3D | Steam 480 | Player "+std::to_string(localSlot+1) :
                                        assetPreview ? "Poker3D | Cards and chips close-up" : "Poker3D | Momentum jump: Space, E sit, V camera";
        if(titleUiSmoke || pauseUiSmoke || chessWalkSmoke || chessSmoke || cardOnlineSmoke || blackjackSmoke || baccaratSmoke || cashierSmoke || stationMenuSmoke || partyFxSmoke || holdemSmoke || catSmoke || crouchSmoke || casinoTravelSmoke || rouletteSmoke) {
            if(glfwInit()!=GLFW_TRUE) throw std::runtime_error("Could not initialize hidden smoke window");
            glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
        }
        window.init(title.c_str(), (titleUiSmoke || pauseUiSmoke) ? 1920 : holdemMode ? 1320 : assetPreview ? 1100 : 1000, (titleUiSmoke || pauseUiSmoke) ? 1080 : holdemMode ? 850 : assetPreview ? 780 : 700);
        if(!offlineTitle && !holdemSmoke && !frameLimit && !jumpTest) Poker3D::warmGameAudio();
        engine->init(&window);
        engine->setCamera(&camera);
        engine->setPhysicsDebugDraw(false); // F1 opts in after entering the room.
        const auto native = window.getWindow();
        if ((titleUiSmoke || pauseUiSmoke || chessWalkSmoke || chessSmoke || cardOnlineSmoke || blackjackSmoke || baccaratSmoke || cashierSmoke || stationMenuSmoke || partyFxSmoke || holdemSmoke || catSmoke || crouchSmoke || casinoTravelSmoke || rouletteSmoke) && glfwGetWindowAttrib(native,GLFW_VISIBLE))
            throw std::runtime_error("Smoke window must be invisible");
        Poker3D::HoldZoomInput zoomInput(native);
        const auto setGameplayCursor = [&](bool capture) {
            if(!capture) zoomInput.cancel();
            const int mode = capture ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL;
            glfwSetInputMode(native, GLFW_CURSOR, mode);
            if (glfwGetInputMode(native, GLFW_CURSOR) != mode)
                throw std::runtime_error("Could not change game cursor mode");
        };
        setGameplayCursor(!titleLaunch);


        // Build architecture with real static floor/wall boxes. Render panels are local to
        // the box center; the visible surfaces and the interior faces of the boxes coincide.
        constexpr float originalWidth=4.5f, originalDepth=4.f, ceilingY=3.1f;
        const float halfWidth=casinoInterior?CasinoLayout::floorHalf.x:originalWidth;
        const float halfDepth=casinoInterior?CasinoLayout::floorHalf.z:originalDepth;
        auto surface = [&](const PreviewGeometry& mesh, const char* texture, glm::vec3 origin = glm::vec3(0)) {
            auto obj = engine->addObject(engine->addMesh(mesh.vertices,mesh.indices),engine->addTexture(texture));
            obj.setPosition(origin);
            return obj;
        };
        auto addStaticBox = [&](Caldera::Engine::CalderaObject& obj, glm::vec3 origin, glm::vec3 extents) {
            const auto id = engine->addBody(origin);
            if (id == INVALID_ID) throw std::runtime_error("Could not allocate static room collider");
            obj.setPhysicsBody(id);
            obj.setStatic(true);
            obj.setColliderHalfExtents(extents);
        };

        PreviewGeometry propProxy;
        propProxy.quad({0,-20.f,0},{.01f,0,0},{0,0,.01f},{0,1,0});
        const auto propProxyMesh=engine->addMesh(propProxy.vertices,propProxy.indices);
        if(propProxyMesh==INVALID_ID) throw std::runtime_error("Room prop collider proxy mesh failed");
        static constexpr auto chessOrigin=CasinoLayout::shellOrigin+glm::vec3(1.5f,0.f,-13.f);
        static constexpr glm::vec3 chessTableHalf{.43f,.381f,.38f};
        constexpr glm::vec3 chessTriggerHalf{.88f,.42f,.88f};
        const auto chessSeatAt=[&](int side) { return chessOrigin+glm::vec3(0.f,0.f,side==0?.60f:-.60f); };
        const auto nearChessSeat=[&](glm::vec3 feet,int side) {
            const auto d=feet-chessSeatAt(side);
            return std::abs(d.y)<=chessTriggerHalf.y && glm::length(glm::vec2(d.x,d.z))<=chessTriggerHalf.x;
        };
        Poker3D::ChessTableView chessVisual;
        const bool hasChess=casinoInterior && chessVisual.load(*engine,chessOrigin);
        if((chessWalkSmoke || chessSmoke) && !hasChess) throw std::runtime_error("Chess fixture could not load v005 assets");
        constexpr float shell = .05f; // box is 10cm thick and lies outside the visible room
        if(casinoInterior) {
            for(const auto* asset:CasinoLayout::shellModules) {
                const auto model=engine->loadModel(asset);
                if(model==INVALID_ID || !engine->addModel(model,CasinoLayout::shellOrigin).hasModel())
                    throw std::runtime_error(std::string("Could not load v031 module: ")+asset);
            }
            std::cout<<"Casino interior v031 visuals: 28 modules; legacy navigation retained.\n";
            for(const auto& tablePreview:CasinoLayout::newGamePreviews) {
                const auto id=engine->loadModel(tablePreview.model);
                if(id==INVALID_ID || !engine->addModel(id,tablePreview.origin).hasModel())
                    throw std::runtime_error(std::string("Could not load preview table: ")+tablePreview.model);
                const auto center=tablePreview.origin+tablePreview.bodyOffset;
                auto collider=engine->addObject(propProxyMesh);
                collider.setPosition(center);
                addStaticBox(collider,center,tablePreview.bodyHalf);
            }
            std::vector<std::pair<std::string_view,uint32_t>> barModels;
            for(const auto& part:Poker3D::CasinoBars::visuals) {
                auto known=std::find_if(barModels.begin(),barModels.end(),[&](const auto& kv){return kv.first==part.model;});
                uint32_t id=INVALID_ID;
                if(known==barModels.end()) {
                    id=engine->loadModel(part.model);
                    if(id==INVALID_ID) throw std::runtime_error(std::string("Could not load casino bar asset: ")+part.model);
                    barModels.emplace_back(part.model,id);
                } else id=known->second;
                auto bar=engine->addModel(id,part.local+CasinoLayout::shellOrigin);
                if(!bar.hasModel()) throw std::runtime_error("Could not instantiate casino bar.");
                bar.setRotation({0,part.yaw,0});
            }
            for(const auto& box:Poker3D::CasinoBars::bodies) {
                const auto p=box.center+CasinoLayout::shellOrigin;
                auto bar=engine->addObject(propProxyMesh);
                bar.setPosition(p);
                addStaticBox(bar,p,box.half);
            }
            constexpr const char* glassPath="assets/models/pint-glass/pint-shaker-wh.glb";
            const auto pint=engine->loadModel(glassPath);
            if(pint==INVALID_ID) throw std::runtime_error("Could not import transparent bar glass");
            constexpr std::array<Poker3D::CasinoBars::Visual,3> glassPlacements{{
                {glassPath,{.50f,1.204f,-34.50f},0.f},
                {glassPath,{-34.58f,1.201f,-11.63f},Poker3D::CasinoBars::quarterTurn},
                {glassPath,{34.58f,1.201f,-10.07f},-Poker3D::CasinoBars::quarterTurn},
            }};
            for(const auto& placement:glassPlacements) {
                auto glass=engine->addModel(pint,placement.local+CasinoLayout::shellOrigin);
                if(!glass.hasModel()) throw std::runtime_error("Could not instantiate transparent bar glass");
                glass.setRotation({0,placement.yaw,0});
            }
            std::cout<<"Casino bars v010/v007: rear centerpiece, west and east satellites; three transparent glass props placed.\n";
            if(Poker3D::Net::slotFeatureEnabled()) {
#ifdef POKER3D_SCREEN_HUD
                Poker3D::Slots::Cabinet::verifyRuntimeInstallation();
                Poker3D::Slots::Cabinet::load(*engine,[&](glm::vec3 center,glm::vec3 half) {
                    auto collider=engine->addObject(propProxyMesh);
                    collider.setPosition(center);
                    addStaticBox(collider,center,half);
                });
#else
                throw std::runtime_error("Slot preview requires the matching screen HUD SDK.");
#endif
            }
            std::cout << "Imported casino shell; original floor/wall/ceiling visuals omitted." << std::endl;
        } else {
        PreviewGeometry ground, ceiling;
        const glm::vec3 floorOrigin(0,-shell,0);
        ground.quad({0,shell,0}, {halfWidth,0,0}, {0,0,halfDepth}, {0,1,0}, {2,2});
        auto floor = surface(ground,"poker3d-floor.png",floorOrigin);
        addStaticBox(floor,floorOrigin,{halfWidth,shell,halfDepth});
        ceiling.quad({0,ceilingY,0}, {halfWidth,0,0}, {0,0,halfDepth}, {0,-1,0}, {8,7});
        const auto top = surface(ceiling,"poker3d-room-ceiling.png");

        constexpr float dado = 1.04f;
        auto wall = [&](glm::vec3 center, glm::vec3 side, glm::vec3 normal, float repeats) {
            const glm::vec3 origin = center - normal*shell + glm::vec3(0,ceilingY/2,0);
            PreviewGeometry paper, panels;
            panels.quad(center-origin+glm::vec3(0,dado/2,0),side,{0,dado/2,0},normal,{repeats,1});
            paper.quad(center-origin+glm::vec3(0,(ceilingY+dado)/2,0),side,{0,(ceilingY-dado)/2,0},normal,{repeats,2});
            auto lower = surface(panels,"poker3d-room-panel.png",origin);
            const auto upper = surface(paper,"poker3d-room-wall.png",origin);
            addStaticBox(lower,origin,{std::abs(side.x)+std::abs(normal.x)*shell,
                                       ceilingY/2,std::abs(side.z)+std::abs(normal.z)*shell});
        };
        wall({0,0,-halfDepth}, {halfWidth,0,0}, {0,0,1}, 8);
        wall({0,0, halfDepth}, {halfWidth,0,0}, {0,0,-1}, 8);
        wall({-halfWidth,0,0}, {0,0,halfDepth}, {1,0,0}, 7);
        wall({ halfWidth,0,0}, {0,0,halfDepth}, {-1,0,0}, 7);
        }
        // Keep the visible glTF at its floor pivot and the physics body at the
        // fitted box center. The existing SDK requires a renderable to attach
        // a body; a tiny proxy mesh well below the room keeps these independent.
        std::array<std::uint32_t,3> stationModels{INVALID_ID,INVALID_ID,INVALID_ID};
        for(unsigned i=0;i<stationProps.size();++i) {
            const auto& prop=stationProps[i];
            auto& model=stationModels[i%3];
            if(model==INVALID_ID) model=engine->loadModel(prop.model);
            if(model==INVALID_ID) throw std::runtime_error("Room prop asset failed to load");
            auto visual=engine->addModel(model,prop.floorOrigin);
            if(!visual.hasModel()) throw std::runtime_error("Room prop instance failed to load");
            if(casinoInterior && i==Stations::Prize) visual.setRotation({0.f,glm::pi<float>(),0.f});
            auto collider=engine->addObject(propProxyMesh);
            collider.setPosition(prop.center());
            addStaticBox(collider,prop.center(),prop.halfSize);
        }
        // The imported shell supplies the visible floor; existing game bodies
        // share a level floor proxy and the controller uses the GLB walk mask.
        if(casinoInterior) {
            auto proxy=engine->addObject(propProxyMesh);
            proxy.setPosition(CasinoLayout::floorCenter);
            addStaticBox(proxy,CasinoLayout::floorCenter,CasinoLayout::floorHalf);
        }
        // The model pivot stays independent of these collision shapes.
        for(const auto& box : std::array{
            std::pair{glm::vec3(0,.398f,0),glm::vec3(1.25f,.360f,.60f)},
            std::pair{glm::vec3(0,ceilingY+shell,0),glm::vec3(halfWidth,shell,halfDepth)}}) {
            if(casinoInterior && box.first.y>ceilingY) continue;
            auto collider=engine->addObject(propProxyMesh);
            collider.setPosition(box.first);
            addStaticBox(collider,box.first,box.second);
        }
        if(twoPokerTables) {
            const glm::vec3 center=secondTableOrigin+glm::vec3(0,.398f,0);
            auto collider=engine->addObject(propProxyMesh);
            collider.setPosition(center);
            addStaticBox(collider,center,{1.25f,.360f,.60f});
        }
        std::cout << "Room props and static hitboxes loaded: cashier, jukebox and prize booth.\n" << std::flush;
        std::cout << "Static floor and wall colliders loaded.\n" << std::flush;
#ifdef POKER3D_FELT_NORMAL
        // The v007 Caldera shell omits felt. Draw the same authored felt once per instance.
        const bool regularV007=casinoInterior;
        const char* feltAlbedo=regularV007 ? "poker-table-v007-regular-velvet.png" : "poker-table-bottle-green-velvet.png";
        const auto tableModel = engine->loadModel(regularV007 ?
            "assets/models/poker-redesign/regular-poker-table-shell-caldera.glb" :
            "assets/models/poker-table/table-shell.glb");
        const PreviewGeometry feltMesh{
#include "../assets/models/poker-table/FeltMesh.inl"
        };
        const auto felt = surface(feltMesh, feltAlbedo);
        const auto normal = engine->addNormalTexture("poker-table-felt-normal.png");
        if (felt.getSceneId()==INVALID_ID || felt.getTextureId()==INVALID_ID || normal==INVALID_ID)
            throw std::runtime_error("Could not create the felt normal material");
        engine->setObjectNormalTextureId(felt.getSceneId(), normal);
#else
        constexpr bool regularV007=false;
        const auto tableModel = engine->loadModel("assets/models/poker-table/poker-table-caldera.glb");
#endif
        if(tableModel==INVALID_ID || !engine->addModel(tableModel).hasModel())
            throw std::runtime_error("Could not import primary poker table");
        namespace Roulette=Poker3D::RoulettePlacement;
        namespace Round=Poker3D::RouletteRound;
        namespace Wheel=Poker3D::RouletteWheel;
        using Caldera::Engine::CalderaObject;
        struct RouletteModels {
            std::optional<CalderaObject> ball,rotor;
        };
        std::array<RouletteModels,Roulette::tableCount> rouletteModels;
        namespace Presentation=Poker3D::RoulettePresentation;
        std::array<Presentation::Chips,Roulette::tableCount> rouletteChipViews;
        std::array<Poker3D::RouletteWinner::FeltOutline,Roulette::tableCount> rouletteWinnerViews;
        Presentation::Cues rouletteCues;
        constexpr std::array<glm::vec3,3> rouletteSeats{{{-.82f,0,1.14f},{.08f,0,1.14f},{.98f,0,1.14f}}};
        if(casinoInterior) for(unsigned t=0;t<Roulette::tableCount;++t) {
            auto placeRoulette=[&](const char* name,glm::vec3 p){
                const auto path=std::string("assets/models/roulette/")+name+"-caldera.glb";
                const auto id=engine->loadModel(path);
                if(id==INVALID_ID) throw std::runtime_error("Could not load roulette game asset: "+path);
                auto obj=engine->addModel(id,Roulette::localToWorld(p,t));
                if(!obj.hasModel()) throw std::runtime_error("Could not instantiate roulette asset: "+path);
                return obj;
            };
            placeRoulette("roulette-table-body",{});
            placeRoulette("roulette-bowl",Roulette::wheelMount);
            rouletteModels[t].rotor=placeRoulette("roulette-rotor",Roulette::wheelMount);
            rouletteModels[t].ball=placeRoulette("roulette-ball",Roulette::wheelMount+Roulette::ballPreview);
            // The authored pocket solver supplies contacts the SDK does not expose
            // against moving triangle geometry. Register the moving sphere as a
            // driven body for interactions, not as a competing dynamic simulation.
            const auto ballId=engine->addBody(Roulette::localToWorld(Roulette::wheelMount+Roulette::ballPreview,t));
            if(ballId==INVALID_ID) throw std::runtime_error("Roulette sphere body allocation failed");
            rouletteModels[t].ball->setPhysicsBody(ballId);
            rouletteModels[t].ball->setStatic(true);
            if(!engine->setBodySphereCollider(ballId,Wheel::ballRadius))
                throw std::runtime_error("Roulette sphere collider could not be set");
            placeRoulette("roulette-payout-placard",Roulette::placardMount);
            const auto center=Roulette::localToWorld(Roulette::obstacleCenter,t);
            auto collider=engine->addObject(propProxyMesh);
            collider.setPosition(center);
            addStaticBox(collider,center,Roulette::obstacleHalf);
            std::cout<<"Main hall roulette table and independent wheel parts loaded.\n";
        }
        if(twoPokerTables) {
            if(!engine->addModel(tableModel,secondTableOrigin).hasModel())
                throw std::runtime_error("Could not place second table");
#ifdef POKER3D_FELT_NORMAL
            auto secondFelt=surface(feltMesh,feltAlbedo);
            secondFelt.setPosition(secondTableOrigin);
            engine->setObjectNormalTextureId(secondFelt.getSceneId(),normal);
#endif
            Poker3D::tableProps::place(*engine,false,secondTableOrigin,regularV007);
        }
        std::cout << "Poker table model loaded.\n" << std::flush;
        Poker3D::tableProps::place(*engine,!holdemMode && !titleLaunch && !netMode,{},regularV007);
        std::cout << "Cards and chips: six denominations, eight chip rolls, and three stocked dealer deck slots.\n" << std::flush;
        // Keep the dealer side clear; these four floor anchors are player seats.
        const auto stoolModel = engine->loadModel("assets/models/bar-stool/bar-stool-caldera.glb");
        constexpr const auto& seats=Poker3D::PokerTableLayout::localSeats;
        const auto liveLayouts=std::span(tableLayouts).first(tableCount);
        std::vector<Caldera::Engine::CalderaObject> stools, chairBodies;
        std::vector<Poker3D::ChairCollisions::Box> chairColliders;
        constexpr std::array<glm::vec3,4> blackjackChairFeet{{
            {1.46863f,0.f,.38925f},{.58073f,0.f,1.14069f},
            {-.58073f,0.f,1.14069f},{-1.46863f,0.f,.38925f}}};
        const bool blackjackPhysical=casinoInterior && !blackjackSmoke;
        constexpr unsigned cardTableCopies=2;
        constexpr glm::vec3 cardSeatWireHalf{1.25f,.42f,1.25f};
        const auto cardSeatNear=[=](glm::vec3 feet,glm::vec3 anchor) {
            return std::abs(feet.y-anchor.y)<=cardSeatWireHalf.y &&
                glm::distance(glm::vec2(feet.x,feet.z),glm::vec2(anchor.x,anchor.z))<=cardSeatWireHalf.x;
        };
        std::size_t extraChairCount=blackjackPhysical?cardTableCopies*blackjackChairFeet.size():0;
#ifdef POKER3D_SCREEN_SPRITES
        const bool baccaratChairsEnabled=casinoInterior;
        if(baccaratChairsEnabled) extraChairCount+=cardTableCopies*Poker3D::BaccaratGame::seats.size();
#endif
        const auto chairCount=(hasChess?3u:0u)+tableCount*seats.size()+(casinoInterior?Roulette::tableCount*rouletteSeats.size():0u)+extraChairCount;
        stools.reserve(chairCount); chairBodies.reserve(chairCount); chairColliders.reserve(chairCount);
        const auto addChairCollider=[&](Poker3D::ChairCollisions::Box box) {
            auto proxy=engine->addObject(propProxyMesh);
            proxy.setPosition(box.center);
            addStaticBox(proxy,box.center,box.half);
            chairColliders.push_back(box);
            chairBodies.push_back(std::move(proxy));
        };
        if(hasChess) addChairCollider({chessOrigin+glm::vec3(0,chessTableHalf.y,0),chessTableHalf});
        if(hasChess) for(int side=0;side<2;++side) {
            auto center=chessSeatAt(side)+glm::vec3(0,.478f,side==0?.0245f:-.0245f);
            addChairCollider({center,{.24f,.478f,.237f}});
        }
        for(const auto& layout:liveLayouts) for(unsigned stool=0;stool<seats.size();++stool) {
            const auto anchor=layout.seat(stool).anchor;
            stools.push_back(engine->addModel(stoolModel,anchor));
            if(!stools.back().hasModel()) throw std::runtime_error("Could not place poker stool");
            addChairCollider(Poker3D::ChairCollisions::poker(anchor));
        }
#ifdef POKER3D_SCREEN_SPRITES
        // Keep the authored v005 seat positions. Reuse existing 0.508-m stools.
        if(baccaratChairsEnabled) for(unsigned t=0;t<cardTableCopies;++t) for(const auto offset:Poker3D::BaccaratGame::seats) {
            const auto anchor=CasinoLayout::cardTableOrigin(0,t)+offset;
            stools.push_back(engine->addModel(stoolModel,anchor));
            if(!stools.back().hasModel()) throw std::runtime_error("Could not place baccarat stool");
            addChairCollider(Poker3D::ChairCollisions::poker(anchor));
        }
#endif
        // Roulette chairs belong to the casino, not the optional two-poker-table mode.
        if(casinoInterior) {
            const auto rouletteStoolModel=engine->loadModel("assets/models/high-roller-stool/high-roller-swivel-stool-v006-caldera.glb");
            if(rouletteStoolModel==INVALID_ID) throw std::runtime_error("Could not load the v006 roulette stool");
            for(unsigned t=0;t<Roulette::tableCount;++t) for(const auto& seat:rouletteSeats) {
                const auto anchor=Roulette::localToWorld(seat,t);
                auto chair=engine->addModel(rouletteStoolModel,anchor);
                if(!chair.hasModel()) throw std::runtime_error("Could not place roulette chair");
                chair.setScale({1.f,Poker3D::RouletteSeatPose::stoolVerticalScale,1.f});
                chair.setRotation({0.f,Poker3D::RouletteSeatPose::facing,0.f}); // Backrest toward the aisle.
                stools.push_back(std::move(chair));
                addChairCollider(Poker3D::ChairCollisions::roulette(anchor));
            }
            std::cout<<"Roulette chairs: "<<rouletteSeats.size()*Roulette::tableCount<<" v006 stools at interaction anchors.\n";
        }
        if(blackjackPhysical) for(unsigned t=0;t<cardTableCopies;++t) for(const auto offset:blackjackChairFeet) {
            const auto anchor=CasinoLayout::cardTableOrigin(1,t)+offset;
            stools.push_back(engine->addModel(stoolModel,anchor));
            if(!stools.back().hasModel()) throw std::runtime_error("Could not place blackjack stool");
            addChairCollider(Poker3D::ChairCollisions::poker(anchor));
        }
        if(chairColliders.size()!=chairCount) throw std::runtime_error("Missing chair colliders");
        std::cout<<chairColliders.size()<<" static chair boxes loaded for F1 and floor navigation.\n";
        const auto tableOrigin=[&](unsigned table) {return tableLayouts.at(table).origin;};
        bool showInteractionBounds=false;
        using Wire=std::optional<Caldera::Engine::CalderaObject>;
        const auto wireMesh=[&](glm::vec3 half) {
            PreviewGeometry geometry; geometry.wireBox(glm::vec3(0.f),half);
            return engine->addMesh(geometry.vertices,geometry.indices);
        };
        const auto setWire=[&](Wire& wire,uint32_t mesh,std::optional<glm::vec3> center) {
            if(center && mesh!=INVALID_ID) {
                if(!wire) wire.emplace(engine->addObject(mesh));
                wire->setPosition(*center);
            } else if(wire) { wire->destroy(); wire.reset(); }
        };
        const auto seatWireMesh=wireMesh(Poker3D::SeatTrigger::extents);
        // Square outline of the 90cm sit radius around each roulette chair.
        constexpr glm::vec3 rouletteSeatWireHalf{.90f,.40f,.90f};
        const auto rouletteSeatWireMesh=casinoInterior ? wireMesh(rouletteSeatWireHalf) : INVALID_ID;
        std::array<std::array<Wire,rouletteSeats.size()>,Roulette::tableCount> rouletteSeatWires;
        std::array<std::array<Wire,4>,cardTableCopies*2> newCardSeatWires;
        const auto chessSeatWire=hasChess?wireMesh(chessTriggerHalf):INVALID_ID;
        std::array<std::optional<Caldera::Engine::CalderaObject>,2> chessWires;
        const auto cardSeatWireMesh=casinoInterior ? wireMesh(cardSeatWireHalf) : INVALID_ID;
        unsigned rouletteWireSmokeSteps=0;
        bool rouletteReseatSmokeVerified=false;
        Poker3D::HoldZoom rouletteSmokeZoom;
        unsigned rouletteZoomSmokeSteps=0;
        const auto catWireMesh=wireMesh(Poker3D::catPetHalf);
        const auto itemWireMesh=wireMesh(Poker3D::looseItemHalf);
        const auto cashierWireMesh=wireMesh(Poker3D::CashierMenu::bounds().half);
        const auto prizeWireMesh=wireMesh(Poker3D::PrizeBoothMenu::bounds().half);
        const auto jukeboxWireMesh=wireMesh(Poker3D::Jukebox::bounds.half);
        std::array<std::array<Wire,4>,tableLayouts.size()> seatWires;
        std::array<Wire,Poker3D::SoloWorldItems::capacity> itemWires;
        Wire catWire;
        std::array<Wire,Stations::copies> cashierWires,prizeWires,jukeboxWires;
        const auto clearWires=[&] {
            for(auto& wire:chessWires) if(wire) { wire->destroy(); wire.reset(); }
            for(auto& group:seatWires) for(auto& wire:group) setWire(wire,INVALID_ID,{});
            for(auto& group:rouletteSeatWires) for(auto& wire:group) setWire(wire,INVALID_ID,{});
            for(auto& group:newCardSeatWires) for(auto& wire:group) setWire(wire,INVALID_ID,{});
            for(auto& wire:itemWires) setWire(wire,INVALID_ID,{});
            setWire(catWire,INVALID_ID,{});
            for(auto* wires:{&cashierWires,&prizeWires,&jukeboxWires})
                for(auto& wire:*wires) setWire(wire,INVALID_ID,{});
        };
        std::cout << "F1 physics, F2 interaction bounds, F3 reserved.\n" << std::flush;
        const auto eyeModel = engine->loadModel("assets/models/avatar/avatar-eye-caldera.glb");
        Poker3D::AvatarPreview avatars(*engine,eyeModel,stoolModel,titleLaunch || netMode || holdemMode);
        std::array<Wire,4> playerColliderWires;
        std::array<uint32_t,2> playerColliderMeshes{INVALID_ID,INVALID_ID};
        const auto makePlayerCollider=[&](glm::vec3 tint) {
            PreviewGeometry g;
            constexpr int segments=16;
            constexpr float r=Poker3D::PlayerColliderDebug::controllerRadius;
            constexpr float halfWidth=.004f;
            for(int i=0;i<segments;++i) {
                constexpr float turn=6.28318530718f;
                const float a=turn*float(i)/segments,b=turn*float(i+1)/segments;
                const glm::vec3 p{r*std::cos(a),0,r*std::sin(a)},q{r*std::cos(b),0,r*std::sin(b)};
                const auto edge=(q-p)*.5f, middle=(p+q)*.5f, radial=glm::normalize(middle);
                for(float y:{.015f,1.f}) for(float sign:{-1.f,1.f}) {
                    const auto center=middle+glm::vec3(0,y,0);
                    g.quad(center,edge,radial*halfWidth,{0,sign,0},{1,1},tint);
                    g.quad(center,edge,{0,halfWidth,0},radial*sign,{1,1},tint);
                }
                if(i%4==0) for(float sign:{-1.f,1.f}) {
                    const glm::vec3 outward={std::cos(a),0,std::sin(a)};
                    const glm::vec3 cross={-std::sin(a),0,std::cos(a)};
                    g.quad(p+glm::vec3(0,.5f,0),{0,.5f,0},cross*halfWidth,outward*sign,{1,1},tint);
                    g.quad(p+glm::vec3(0,.5f,0),{0,.5f,0},outward*halfWidth,cross*sign,{1,1},tint);
                }
            }
            return engine->addMesh(g.vertices,g.indices);
        };
        const auto drawPlayerColliders=[&](bool enabled) {
            const auto& guides=avatars.colliderGuides();
            for(size_t i=0;i<guides.size();++i) {
                if(!enabled || !guides[i]) {setWire(playerColliderWires[i],INVALID_ID,{});continue;}
                const auto& b=*guides[i];
                const unsigned tone=b.local?0u:1u;
                if(playerColliderMeshes[tone]==INVALID_ID)
                    playerColliderMeshes[tone]=makePlayerCollider(tone?glm::vec3(2.4f,.2f,1.3f):glm::vec3(.1f,2.2f,2.4f));
                setWire(playerColliderWires[i],playerColliderMeshes[tone],b.feet);
                if(playerColliderWires[i])
                    playerColliderWires[i]->setModelMatrix(glm::scale(glm::translate(glm::mat4(1.f),b.feet),glm::vec3(1,b.height,1)));
            }
        };
        std::cout << "Red host animation states active; blue walk, yellow run, purple sit reference loops.\n" << std::flush;
        std::unique_ptr<Poker3D::CatNpc> cat;
        if(catPreview || holdemCat) cat=std::make_unique<Poker3D::CatNpc>(*engine,true,catSmoke || holdemSmoke);
        unsigned catChecks=0;
        bool localPetVerified=false;
        Poker3D::CasinoInteriorLighting interiorLighting(*engine);
        const auto* interiorAB=std::getenv("POKER3D_INTERIOR_BASELINE_FLAG");
        const auto* interiorViewFile=std::getenv("POKER3D_INTERIOR_VIEW_FILE");
        if(interiorPhoto) {
            glfwSetWindowSize(native,1280,720);
            if(interiorAB && *interiorAB) interiorLighting.setBaseline(std::filesystem::exists(interiorAB));
        }
        std::optional<Poker3D::LiveLightPreview> liveLight;
        const char* lightPath=std::getenv("POKER3D_LIVE_LIGHT_FILE");
        if(lightSmoke || (mode=="--casino-interior" && lightPath && *lightPath))
            liveLight.emplace(*engine,lightPath?lightPath:"");
        constexpr glm::vec3 fixtureMount(0,ceilingY,0);
        if(casinoInterior) {
            engine->setAmbientLightStrength(.42f);
            if(casinoTravel) {
                engine->addDirectionalLight(false,{0,9,0},{-.12f,-1.f,-.1f},{.12f,.12f,.12f});
                engine->addSpotLight(false,{0,14.f,0},{0,-1,0},{1.15f,1.03f,.90f},36.f,55.f,67.f);
            } else {
                engine->addDirectionalLight(false,{0,9,0},{-.12f,-1.f,-.1f},{.65f,.59f,.51f});
                interiorLighting.setEnabled(true);
            }
        } else {
        const auto pendantModel = engine->loadModel("assets/models/pendant/pendant-caldera.glb");
        const auto pendant = engine->addModel(pendantModel,fixtureMount);
        // Lens underside: intentionally HDR vertex color; the preview shader
        // renders this surface unlit. This is not a general SDK material API.
        PreviewGeometry diffuser;
        constexpr unsigned segments = 48;
        const glm::vec3 lensPlane = fixtureMount + glm::vec3(0,-.832f,0);
        const glm::vec3 glowColor(2.20f,1.10f,.51f);
        diffuser.vertices.push_back({lensPlane,glowColor,{0,-1,0},{.5f,.5f}});
        for (unsigned i=0;i<segments;++i) {
            const float a = (6.283185307f * static_cast<float>(i)) / segments;
            const auto edge = lensPlane + .317f * glm::vec3(std::cos(a),0,std::sin(a));
            diffuser.vertices.push_back({edge,glowColor,{0,-1,0},{0,0}});
            diffuser.indices.insert(diffuser.indices.end(),{0,1+(i+1)%segments,1+i});
        }
        const auto glowingLens = engine->addObject(engine->addMesh(diffuser.vertices,diffuser.indices));
        const glm::vec3 lensOrigin = fixtureMount + glm::vec3(0,-.852f,0);
        engine->setAmbientLightStrength(.47f);
#ifdef POKER3D_NATIVE_SPOTLIGHT
        const auto spot = engine->addSpotLight(true,lensOrigin,{0,-1,0},assetPreview ? glm::vec3(2.05f,1.72f,1.38f) : glm::vec3(2.7f,2.23f,1.74f),6.f,32.f,46.f);
        if (spot == INVALID_ID) throw std::runtime_error("Native spotlight setup failed");
        std::cout << "Native pendant spotlight with shadow map requested.\n" << std::flush;
#else
        // Legacy SDK fallback: supply the pendant pose, but do not cast directional shadows.
        engine->addDirectionalLight(false,lensOrigin,{0,-1,0},{1.32f,1.10f,.86f});
#endif
        }
        // The previous wall art and neon have no authored v017 mounts yet.
        const glm::vec3 paintingMount{1.42f,1.94f,-3.994f};
        Poker3D::PaintingEasterEgg paintingReveal;
        std::optional<Caldera::Engine::CalderaObject> canvasObject;
        uint32_t canvasMesh=INVALID_ID, alternateCanvasMesh=INVALID_ID, canvasTexture=INVALID_ID;
        // Match the installed SDK's texture search root, including portable builds.
        if(!casinoInterior && Poker3D::paintingAtlasPresent(CORE_TEXTURE_DIR)) {
            const PreviewGeometry paintingFrame =
#include "../assets/models/wall-art/Frame.inl"
            ;
            const PreviewGeometry paintingCanvas =
#include "../assets/models/wall-art/Canvas.inl"
            ;
            const auto frameMesh=engine->addMesh(paintingFrame.vertices,paintingFrame.indices);
            canvasMesh=engine->addMesh(paintingCanvas.vertices,paintingCanvas.indices);
            auto alternateCanvas=paintingCanvas;
            for(auto& vertex:alternateCanvas.vertices)
                vertex.tex.x=Poker3D::paintingU(vertex.tex.x,true);
            alternateCanvasMesh=engine->addMesh(alternateCanvas.vertices,alternateCanvas.indices);
            canvasTexture=engine->addTexture(Poker3D::paintingAtlasName);
            if(frameMesh==INVALID_ID || canvasMesh==INVALID_ID || canvasTexture==INVALID_ID)
                throw std::runtime_error("Wall painting asset failed to load");
            auto frameObject=engine->addObject(frameMesh);
            canvasObject.emplace(engine->addObject(canvasMesh,canvasTexture));
            frameObject.setPosition(paintingMount);
            canvasObject->setPosition(paintingMount);
            if(frameObject.getSceneId()==INVALID_ID || canvasObject->getSceneId()==INVALID_ID)
                throw std::runtime_error("Wall painting failed to mount");
            std::cout << "Wall painting mounted.\n" << std::flush;
        } else {
            std::cout << "Optional wall painting not supplied; skipping it.\n" << std::flush;
        }
        bool paintingAlternate=false;
        const auto showPainting=[&](bool alternate) {
            if(!canvasObject || alternate==paintingAlternate) return;
            canvasObject->setMesh(alternate?alternateCanvasMesh:canvasMesh,canvasTexture);
            canvasObject->setPosition(paintingMount);
            paintingAlternate=alternate;
        };
        const auto tickPainting=[&](bool controls,double dt) {
            if(!canvasObject) return;
            paintingReveal.update(true,alternateCanvasMesh!=INVALID_ID,controls?dt:0.0,
                camera.position,camera.forward,Poker3D::paintingOccluder,[]{});
            showPainting(paintingReveal.revealed());
        };

        // The station models are independently positioned scenery; the host
        // decides when the cat visits. All clients share these exact anchors.
        const auto catProp=[&](const char* path,glm::vec3 pos,float yaw=0.f) {
            const auto model=engine->loadModel(path);
            if(model==INVALID_ID) throw std::runtime_error("Cat room prop failed to load");
            auto obj=engine->addModel(model,pos);
            if(!obj.hasModel()) throw std::runtime_error("Cat room prop failed to appear");
            obj.setRotation({0.f,yaw,0.f});
        };
        catProp("assets/models/room-cat/food-bowl.glb",Poker3D::CatBehavior::foodProp);
        catProp("assets/models/room-cat/water-bowl.glb",Poker3D::CatBehavior::waterProp);
        catProp("assets/models/room-cat/mouse-toy.glb",Poker3D::CatBehavior::mouseProp,1.5707963f);
        std::cout << "Cat v21 food, water, and mouse stations loaded.\n";
        if(!casinoInterior) {
            Poker3D::placeNeonSigns(*engine);
            std::cout << "Three emissive neon signs and matching wall lights loaded.\n" << std::flush;
            std::cout << "Static room and pendant loaded.\n" << std::flush;
        }
        constexpr std::array<float,4> spawnX{0.f,-1.1f,1.1f,2.2f};
        camera.position = casinoInterior ? CasinoLayout::lobbySpawn+glm::vec3(0,1.464f,0) :
            glm::vec3(spawnX[localSlot],1.464f,2.12f);
        camera.fov = 55.f;
        const auto d = glm::vec3(0,1.03f,-1.0f)-camera.position;
        camera.yaw = glm::degrees(std::atan2(d.z,d.x));
        camera.pitch = glm::degrees(std::atan2(d.y,std::hypot(d.x,d.z)));
        camera.updateVectors();

        Poker3D::WalkController walk{camera.position,halfWidth,halfDepth};
        walk.chairs=chairColliders;
        if(casinoInterior) walk.roomNavigation=CasinoLayout::permitsFeet;
        walk.grandStations=casinoInterior;
        namespace InteriorStairs=Poker3D::CasinoInteriorStairs;
        const bool interiorStairs=casinoInterior;
        if(interiorStairs) walk.roomSupport=InteriorStairs::support;
        if(twoPokerTables) walk.secondTable=secondTableOrigin;
        namespace Door=Poker3D::CasinoDoorTravel;
        namespace Entrance=Poker3D::EntrancePreview;
        Entrance::Transition doorTravel;
        unsigned doorCrossings=0;
        bool doorSuppressUntilRelease=false;
        Entrance::CasinoExteriorPresentation exteriorLook(*engine,Entrance::authoredExterior,Door::outsideOrigin);
        const auto setOutdoorView=[&](glm::vec3 feet,glm::vec3 front) {
            walk.eye=Door::outsideEye(feet);
            walk.velocity={};
            walk.roomTravel=Door::moveOutsideEye;
            camera.position=walk.eye;
            camera.yaw=glm::degrees(std::atan2(front.z,front.x));
            camera.pitch=0.f;
            camera.updateVectors();
            exteriorLook.show();
            interiorLighting.setEnabled(false);
            engine->setAmbientLightStrength(Entrance::outdoorAmbient);
            window.setTitle(Entrance::authoredExterior.title);
        };
        if(casinoTravel) {
            const auto model=engine->loadModel(Entrance::authoredExterior.shell);
            if(model==INVALID_ID || !engine->addModel(model,Door::outsideOrigin).hasModel())
                throw std::runtime_error("Playable exterior asset could not be loaded or placed.");
            const auto start=casinoTravelSmoke ? Door::outsideReturn : Arrival::spawnFeet(localSlot);
            if(cardOnlineSmoke) {
                doorTravel.update(0.f,true,false,true);
                doorTravel.update(0.f,true,true,true);
                doorTravel.update(.24f,true,false,true);
                if(doorTravel.scene()!=Entrance::Scene::Interior)
                    throw std::runtime_error("Hidden test could not initialize the interior.");
            } else setOutdoorView(start,Entrance::authoredExterior.initialForward);
        }
        Poker3D::NeutralHud roomHud(*engine);
        std::optional<Poker3D::HoldemPlay> holdem;
        if(holdemMode) holdem.emplace(*engine,window,roomHud,seats,holdemTogether,holdemSmoke,Poker3D::TableVisualAnchor{tableLayouts[0].origin,regularV007},mode=="--casino-interior"||cashierSmoke);
        Poker3D::LocalWallet wallet;
        Poker3D::BlackjackTableUi blackjack;
        Poker3D::BlackjackCardVisuals blackjackCards;
        bool blackjackShowCards=false;
        bool blackjackEWas=false, blackjackSmokePassed=false;
        int blackjackSmokeStart=0;
        std::uint64_t blackjackSmokeDraw=0;
        const auto blackjackSmokeDeck=[](std::initializer_list<Poker3D::Card> cards) {
            auto deck=Poker3D::BlackjackRound::shuffled(31);
            auto out=deck.begin();
            for(const auto c:cards) {
                const auto it=std::find(out,deck.end(),c);
                if(it==deck.end()) throw std::runtime_error("Invalid blackjack test shoe");
                std::iter_swap(out++,it);
            }
            return deck;
        };
        const auto blackjackDoubleDeck=blackjackSmokeDeck({{5,0},{10,0},{6,0},{7,0},{10,1}});
        const auto blackjackSplitDeck=blackjackSmokeDeck({{8,0},{10,0},{8,1},{7,0},{13,0},{9,0}});
        decltype(camera) blackjackSavedCamera=camera;
        decltype(camera) baccaratSavedCamera=camera,cardRoomSavedCamera=camera;
        bool baccaratMenu=false,baccaratBWas=false;
        bool blackjackEngaged=false,blackjackBWas=false;
        Poker3D::CardTableLook blackjackRelaxLook,onlineCardRelaxLook;
        const auto aimCardSeat=[&](glm::vec3 eye,glm::vec3 aim) {
            camera.position=eye;
            const auto direction=glm::normalize(aim-eye);
            camera.yaw=glm::degrees(std::atan2(direction.z,direction.x));
            camera.pitch=glm::degrees(std::asin(direction.y));camera.updateVectors();
        };
        Poker3D::WalletHud walletHud(roomHud,wallet);
#ifdef POKER3D_SCREEN_HUD
        Poker3D::RouletteHud::View rouletteHud(*engine);
#endif
#ifdef POKER3D_SCREEN_SPRITES
        std::optional<Poker3D::BaccaratGame> baccaratGame;
        if(casinoInterior && holdem && !netMode && !titleLaunch && (!frameLimit || baccaratSmoke))
            baccaratGame.emplace(*engine,roomHud,CasinoLayout::newGamePreviews[0].origin,baccaratSmoke);
#ifdef POKER3D_STEAM_PLAYTEST
        std::array<std::optional<Poker3D::BaccaratGame>,cardTableCopies> baccaratOnlineVisuals;
#endif
        bool baccaratWasE=false;
        unsigned baccaratChecks=0;
        int baccaratInitial=0;
#endif
        Poker3D::PlayerVitals vitals;
        Poker3D::PartyEffects partyFx(*engine);
        std::size_t fxSceneBefore=0;
        std::uint64_t fxSerial=0;
        bool fxPass=false;
        if(casinoTravelSmoke) { vitals.damage(23.f); for(int i=0;i<40;++i) vitals.step(.1f,true,true,true,true); }
        Poker3D::PlayerVitalsHud vitalsHud(*engine);
        Poker3D::CashierMenu cashier(*engine);
        unsigned cashierFixtureCalls=0;
        int cashierFixtureLots=0;
        Poker3D::PrizeBoothMenu prizeBooth(*engine);
        Poker3D::JukeboxMenu jukebox(*engine);
        if(stationMenuSmoke) {
            if(glfwGetWindowAttrib(native,GLFW_VISIBLE)==GLFW_TRUE)
                throw std::runtime_error("Station pair fixture requires a hidden window");
            using Input=Caldera::Engine::InteractionMenu::Input;
            Poker3D::SoloPrizes inventory;
            inventory.applyRouletteTickets(20);
            constexpr auto player=Poker3D::SoloPrizes::localPlayer;
            const auto cost=inventory.inventory().catalog()[static_cast<unsigned>(Poker3D::PrizeCatalog::sales[0])].ticketCost;
            const auto initialSku=inventory.inventory().catalog()[static_cast<unsigned>(Poker3D::PrizeCatalog::sales[0])].sku;
            const auto pointCamera=[&](Stations::Kind kind,unsigned side) {
                const auto& p=Stations::prop(true,kind,side);
                const auto offset=kind==Stations::Prize?glm::vec3(side?-1.6f:1.6f,1.464f,0):glm::vec3(0,1.464f,1.6f);
                camera.position=p.floorOrigin+offset;
                const auto d=glm::normalize(p.center()-camera.position);
                camera.yaw=glm::degrees(std::atan2(d.z,d.x));camera.pitch=glm::degrees(std::asin(d.y));
                camera.updateVectors();
                const auto actor=glm::vec3(camera.position.x,1.4f,camera.position.z);
                const auto selected=Stations::aim(true,kind,camera.position,camera.forward,actor);
                if(selected!=side) throw std::runtime_error("Station pair fixture picked wrong approach");
                return *selected;
            };
            unsigned draws=0;
            const auto draw=[&] {glfwPollEvents();engine->update(false);engine->draw();++draws;};
            for(unsigned side=0;side<2;++side) {
                pointCamera(Stations::Prize,side);
                const auto prize=[&](Input in,bool interact=false) {
                    const auto actor=glm::vec3(camera.position.x,1.4f,camera.position.z);
                    const auto aim=Stations::aim(true,Stations::Prize,camera.position,camera.forward,actor);
                    const bool active=prizeBooth.tick(native,&inventory,true,aim==side,interact,&in);
                    draw();return active;
                };
                if(!prize({},true) || !prizeBooth.active()) throw std::runtime_error("Prize booth did not open");
                for(unsigned i=0;i<6;++i) {prize(Input{.next=true});prize({});}
                prize(Input{.confirm=true});
                // Keep confirm held through another update: should not double purchase.
                prize(Input{.confirm=true});
                const auto* item=inventory.inventory().slotted(player,side+1);
                if(!item || item->sku!=initialSku || inventory.tickets()!=20-int(side+1)*cost)
                    throw std::runtime_error("Prize booth failed shared ticket debit and hotbar delivery");
                prize(Input{.back=true});prize({});prize({});
                if(prizeBooth.active()) throw std::runtime_error("Prize booth did not close");
            }
            jukebox.setMode(Poker3D::Jukebox::Mode::Host);
            const std::array<Poker3D::LocalMusic::Track,2> demo{{{"Silent west",{},"silent-west"},{"Silent east",{},"silent-east"}}};
            const auto westBefore=jukebox.roomState(0).revision;
            const auto eastBefore=jukebox.roomState(1).revision;
            for(unsigned side=0;side<2;++side) {
                pointCamera(Stations::Jukebox,side);
                const auto music=[&](Input in,bool interact=false) {
                    const auto actor=glm::vec3(camera.position.x,1.4f,camera.position.z);
                    const auto aim=Stations::aim(true,Stations::Jukebox,camera.position,camera.forward,actor);
                    const Poker3D::JukeboxMenu::HiddenInput test{in,demo};
                    const bool active=jukebox.tick(native,true,aim==side,interact,aim.value_or(0),&test);
                    draw();return active;
                };
                if(!music({},true)||!jukebox.active()) throw std::runtime_error("Jukebox did not open");
                if(side) {music(Input{.next=true});music({});}
                music(Input{.confirm=true});
                const auto state=jukebox.roomState(side);
                const auto wire=Poker3D::JukeboxRoom::decode(Poker3D::JukeboxRoom::encode(state));
                if(!wire || wire->source!=side || wire->id!=demo[side].id ||
                    wire->revision<=(side?eastBefore:westBefore))
                    throw std::runtime_error("Jukebox selected wrong source or did not publish action");
                music(Input{.back=true});music({});music({});
                if(jukebox.active()) throw std::runtime_error("Jukebox did not close");
            }
            if(jukebox.roomState(0).id!=demo[0].id || jukebox.roomState(1).id!=demo[1].id)
                throw std::runtime_error("Jukebox second selection replaced the first source");
            std::cout<<"Station pair menu PASS: both prize buys with one live wallet/hotbar; both jukebox panels kept distinct simultaneous host tracks on wire with silent fixture; "<<draws<<" Vulkan draws.\n";
            engine->destroy();
            window.destroy();
            return 0;
        }
#ifdef POKER3D_STEAM_PLAYTEST
        std::array<std::array<std::uint32_t,Poker3D::JukeboxRoom::sources>,Poker3D::Net::capacity> sentJukeboxRevisions{};
#endif
        Poker3D::InventoryMenu inventory(*engine);
        Poker3D::SoloWorldItems worldItems(*engine);
        struct ItemVisual {
            Poker3D::PrizeKind kind=Poker3D::PrizeKind::Count;
            std::optional<Caldera::Engine::CalderaObject> object,trim;
        };
        auto gagUntil=std::chrono::steady_clock::time_point{};
        const auto showPrizeGag=[&] {
            gagUntil=std::chrono::steady_clock::now()+std::chrono::milliseconds(650);
            roomHud.set("prize.gag","Pffft!",Caldera::Engine::HudAnchor::Center,0.f,95.f);
        };
        ItemVisual heldItem;
        const auto audioPoint=[](glm::vec3 p){return Poker3D::ItemAudio::Point{p.x,p.y,p.z};};
        const auto playPistolPop=[&](glm::vec3 source) {
            constexpr float level=.62f;
            Poker3D::playItemEffect("pistol-pop",Poker3D::ItemAudio::gains(
                audioPoint(walk.eye),audioPoint(source),glm::radians(camera.yaw),level));
        };
        const auto playHeldDuck=[&](glm::vec3 grip,glm::vec3 fallback) {
            if(casinoTravel && doorTravel.scene()!=Entrance::Scene::Interior) return;
            const auto source=Poker3D::ItemAudio::anchor(audioPoint(grip),audioPoint(fallback));
            Poker3D::playItemEffect("duck-squeak",Poker3D::ItemAudio::gains(
                audioPoint(walk.eye),source,glm::radians(camera.yaw),Poker3D::ItemAudio::duckGain));
        };
#ifdef POKER3D_STEAM_PLAYTEST
        Poker3D::OnlineItemRoom onlineItems;
        glm::vec2 pendingDuckShove{};
        std::array<ItemVisual,Poker3D::SoloWorldItems::capacity> replicatedItems;
        std::array<ItemVisual,Poker3D::Net::capacity> remoteHeldItems;
        const auto onlineItemCue=[&](const Poker3D::RoomItemWire::Event& event) {
            using Effect=Poker3D::RoomItemWire::Effect;
            if(event.effect==Effect::PistolFx || event.effect==Effect::GrenadeFx || event.effect==Effect::NoveltyFx) {
                const auto scene=casinoTravel ?
                    (doorTravel.scene()==Entrance::Scene::Interior?Poker3D::Net::PoseScene::Interior:Poker3D::Net::PoseScene::Exterior):
                    Poker3D::Net::PoseScene::Legacy;
                if(scene!=event.scene) return;
                const glm::vec3 at(event.point[0],event.point[1],event.point[2]);
                if(event.effect==Effect::PistolFx) {
                    partyFx.muzzle(at);
                    playPistolPop(at); // Host-confirmed once; never also predict on the shooter.
                }
                else if(event.effect==Effect::GrenadeFx) partyFx.explosion(at);
                else if(event.item.kind==Poker3D::PrizeKind::Confetti) partyFx.confetti(at);
                else if(event.item.kind==Poker3D::PrizeKind::SprayCan) partyFx.puff(at);
                else if(event.item.kind==Poker3D::PrizeKind::Hammer || event.item.kind==Poker3D::PrizeKind::Chicken)
                    playHeldDuck(at,walk.eye-glm::vec3(0,.35f,0));
                else showPrizeGag();
            } else if(event.effect==Effect::Throw) {
                const bool sat=steamRoom && (steamRoom->seatTagFor(event.actor)<Poker3D::TableSeatWire::noSeat ||
                    (event.actor<steamRoom->poses().size() && steamRoom->poses()[event.actor].motion==
                        static_cast<uint8_t>(Poker3D::Motion::Sit)));
                avatars.playItemThrow(event.actor,sat);
            }
            else if(event.effect==Effect::PartyHit && steamRoom && event.actor<Poker3D::Net::capacity) {
                const auto& target=steamRoom->poses()[event.actor];
                if(target.scene!=Poker3D::Net::PoseScene::Exterior) {
                    avatars.playItemHit(event.actor,target.motion==static_cast<unsigned>(Poker3D::Motion::Sit));
                    if(event.actor==localSlot) vitals.syncHealth(event.hp);
                    roomHud.set("party.toys","Player "+std::to_string(event.actor+1)+" HP: "+std::to_string(event.hp),
                                Caldera::Engine::HudAnchor::BottomLeft,24.f,-150.f);
                }
            }
            else if(event.effect==Effect::DuckSqueak && steamRoom && event.actor<Poker3D::Net::capacity) {
                // Accepted online actions play only through this host-authoritative
                // event; the initiating client does not preview them locally.
                if(event.actor==localSlot)
                    playHeldDuck(glm::vec3(avatars.hostHeldItemSocket()[3]),walk.eye-glm::vec3(0,.35f,0));
                else {
                    const auto& pose=steamRoom->poses()[event.actor];
                    const auto scene=casinoTravel?Poker3D::Net::PoseScene::Interior:Poker3D::Net::PoseScene::Legacy;
                    if(Poker3D::ItemAudio::sameScene(pose.active,pose.scene==scene))
                        playHeldDuck(glm::vec3(avatars.heldItemSocket(event.actor)[3]),{pose.x,pose.y+1.12f,pose.z});
                }
            }
            else if(event.effect==Effect::DuckHitSeated || event.effect==Effect::DuckHitStanding) {
                avatars.playItemHit(event.actor,event.effect==Effect::DuckHitSeated);
                if(event.effect==Effect::DuckHitStanding && event.actor==localSlot)
                    pendingDuckShove=glm::vec2(event.shoveX,event.shoveZ)*.01f;
            }
        };
#endif
        uint32_t itemMesh=INVALID_ID;
        const auto ensureItemMesh=[&] {
            if(itemMesh==INVALID_ID) {
                PreviewGeometry cube;
                constexpr float half=Poker3D::SoloWorldItems::half;
                for(int axis=0;axis<3;++axis) {
                    glm::vec3 right{},up{},normal{};
                    right[(axis+1)%3]=half;
                    up[(axis+2)%3]=half;
                    normal[axis]=1.f;
                    cube.quad(normal*half,right,up,normal);
                    cube.quad(-normal*half,right,up,-normal);
                }
                itemMesh=engine->addMesh(cube.vertices,cube.indices);
                if(itemMesh==INVALID_ID) throw std::runtime_error("Inventory fallback cube mesh failed");
            }
        };
        using PrizeKind=Poker3D::PrizeKind;
        struct CachedPrizeModel {bool tried=false;uint32_t model=INVALID_ID;};
        std::array<CachedPrizeModel,Poker3D::PrizeModels::entries.size()> prizeModels;
        const auto prizeModel=[&](std::string_view sku) {
            for(std::size_t i=0;i<prizeModels.size();++i) {
                const auto& authored=Poker3D::PrizeModels::entries[i];
                if(authored.sku!=sku) continue;
                auto& cached=prizeModels[i];
                if(!cached.tried) {
                    cached.tried=true;
                    std::error_code ec;
                    if(std::filesystem::is_regular_file(authored.path,ec)) {
                        try {cached.model=engine->loadModel(authored.path);}
                        catch(const std::exception&) {cached.model=INVALID_ID;}
                    }
                }
                return cached.model;
            }
            return static_cast<uint32_t>(INVALID_ID);
        };
        worldItems.setModelLookup(prizeModel);
        if(prizePackSmoke) {
            for(const auto& authored:Poker3D::PrizeModels::entries)
                if(prizeModel(authored.sku)==INVALID_ID) throw std::runtime_error("Prize pack missing model: "+std::string(authored.sku));
            for(const auto kind:Poker3D::PrizeCatalog::sales) {
                const auto sku=Poker3D::PrizeCatalog::sku(kind);
                if(prizeModel(sku)==INVALID_ID) throw std::runtime_error("Sellable prize missing model: "+std::string(sku));
            }
            if(prizeModel("test-cube")!=INVALID_ID) throw std::runtime_error("Starter cube fallback unexpectedly replaced");
            Poker3D::PrizeSession smoke(3);
            int tickets=5;
            if(smoke.purchase(1,{1,"bouncy-ball-large"},tickets,true)!=Poker3D::PrizeResult::Applied ||
               !smoke.equip(1,"bouncy-ball-large")) throw std::runtime_error("Prize pack purchase failed");
            ensureItemMesh();
            if(!worldItems.throwHeld(smoke,1,{0.f,1.4f,2.f},{0.f,0.f,-1.f},halfWidth,halfDepth,itemMesh) ||
               !worldItems.items()[0] || !worldItems.items()[0]->visual.hasModel())
                throw std::runtime_error("Prize pack body did not use imported Caldera model");
            worldItems.clear();
            std::cout<<"Prize pack PASS: every sellable prize and every registry model loaded; only Test Cube intentionally uses its fallback; modeled throw body created.\n";
        }
        const auto presentItem=[&](ItemVisual& visual,PrizeKind kind,const glm::mat4& socket,bool held) {
            const auto hidden=glm::translate(glm::mat4(1.f),{0.f,-20.f,0.f});
            if(kind==PrizeKind::Count) {
                if(visual.object) visual.object->setModelMatrix(hidden);
                if(visual.trim) visual.trim->setModelMatrix(hidden);
                return;
            }
            const auto sku=Poker3D::PrizeCatalog::sku(kind);
            const auto* spec=Poker3D::PrizeModels::find(sku);
            const auto model=prizeModel(sku);
            if(!visual.object || visual.kind!=kind) {
                if(visual.object) visual.object->destroy();
                if(visual.trim) visual.trim->destroy();
                visual.trim.reset();
                if(model!=INVALID_ID) visual.object.emplace(engine->addModel(model,glm::vec3(0.f)));
                else {ensureItemMesh();visual.object.emplace(engine->addObject(itemMesh));}
                if(!visual.object->isRenderable()) {
                    visual.object->destroy();ensureItemMesh();visual.object.emplace(engine->addObject(itemMesh));
                }
                if(kind==PrizeKind::Cigar && visual.object->hasModel()) {
                    const auto trim=prizeModel(Poker3D::PrizeCatalog::trim(kind));
                    if(trim!=INVALID_ID) visual.trim.emplace(engine->addModel(trim,glm::vec3(0.f)));
                }
                visual.kind=kind;
            }
            const auto placement=spec && held && visual.object->hasModel() ? glm::translate(socket,-spec->grip) : socket;
            visual.object->setModelMatrix(placement);
            if(visual.trim) visual.trim->setModelMatrix(glm::translate(placement,{.033f,0.f,0.f}));
        };
#ifdef POKER3D_STEAM_PLAYTEST
        const auto drawRemoteHeldItems=[&](const Poker3D::Net::Room* poses) {
            for(unsigned slot=0;slot<remoteHeldItems.size();++slot) {
                const auto visual=Poker3D::Net::remoteEquipped(poses,slot,localSlot);
                presentItem(remoteHeldItems[slot],Poker3D::Net::kindFor(visual),avatars.heldItemSocket(slot),true);
            }
        };
        const auto drawReplicatedItems=[&](bool show) {
            std::size_t used=0;
            if(show) onlineItems.visitWorld([&](const auto& item) {
                if(used>=replicatedItems.size()) return;
                presentItem(replicatedItems[used++],item.item.kind,
                    glm::translate(glm::mat4(1.f),{item.x,item.y,item.z}),false);
            });
            for(;used<replicatedItems.size();++used)
                presentItem(replicatedItems[used],PrizeKind::Count,glm::mat4(1.f),false);
        };
#endif
        const auto drawHeldInventory=[&](bool show) {
            const auto* item=show && holdem ? holdem->soloPrizes().inventory().held(Poker3D::SoloPrizes::localPlayer):nullptr;
#ifdef POKER3D_STEAM_PLAYTEST
            if(show && !holdem) item=onlineItems.held(0);
#endif
            presentItem(heldItem,item?Poker3D::PrizeCatalog::kind(item->sku):PrizeKind::Count,
                        avatars.hostHeldItemSocket(),true);
        };
        bool cashierEWas=false, throwWasDown=false, pickupEConsumed=false;
        // Initialize the two views once; mouse input then owns yaw and pitch.
        const auto towardTable = -seats[0].anchor;
        const float seatedYaw=glm::degrees(std::atan2(towardTable.z,towardTable.x));
        std::array<float,2> handYaw{{seatedYaw,seatedYaw}}, handPitch{{-43.f,-32.f}};
        const bool presentationThirdPerson=assetPreview || catPreview || jumpTest || crouchSmoke || (frameLimit!=0 && !pauseUiSmoke);
        bool handOrbit=presentationThirdPerson, wasHandView=false;
        // Keep player view orientation separate while a temporary card view is drawn.
        float savedYaw=0.f,savedPitch=0.f,peekTime=1.f;
        unsigned peekChecks=0;
        glm::vec2 peekMix(0.f),peekFrom(0.f),peekTo(0.f);
        if(holdemMode && !casinoInterior) {
            camera.yaw=handYaw[handOrbit?0:1]; camera.pitch=handPitch[handOrbit?0:1];
            camera.updateVectors();
        }
        if(casinoInterior) {camera.yaw=-90.f; camera.pitch=0.f; camera.updateVectors();}
        Poker3D::JumpController jump;
        using JumpPhase = Poker3D::JumpController::Phase;
        unsigned jumpPhases = 0;
        float maxJumpHeight = 0.f, launchSpeed = 0.f, landingSpeed = 0.f;
        bool sawLanding = false;
        glm::vec3 cameraOffset(0,1.464f,0);
        auto lastFrame = std::chrono::steady_clock::now();
        constexpr auto gameFramePeriod=std::chrono::duration<double>(1.0/240.0);
        const auto paceGameplay = [&](std::chrono::steady_clock::time_point frameStart) {
            if(!frameLimit) std::this_thread::sleep_until(frameStart+gameFramePeriod);
        };
        unsigned frames = 0;
        bool thirdPerson = presentationThirdPerson || casinoTravel, seated = holdemMode && !casinoInterior, wasView = false, wasSeat = false;
        Poker3D::SeatCardControls seatCardControls;
        if(holdemMode && !casinoInterior) { walk.eye.x=seats[0].anchor.x; walk.eye.z=seats[0].anchor.z; }
        Poker3D::Crouch crouch{};
        unsigned crouchChecks=0;
        Poker3D::StepSound footsteps;
#ifdef POKER3D_STEAM_PLAYTEST
        Poker3D::RemoteFootsteps remoteFootsteps;
        const auto playRemoteFootsteps=[&](const Poker3D::Net::Room& poses,glm::vec3 listener,
                                          std::chrono::steady_clock::time_point now,bool enabled) {
            if(!enabled) { remoteFootsteps.reset(); return; }
            for(unsigned peer=0;peer<poses.size();++peer) {
                if(peer==localSlot) continue;
                const auto& p=poses[peer];
                const auto motion=static_cast<Poker3D::Motion>(p.motion);
                const auto distance=glm::length(glm::vec3(p.x,p.y,p.z)-listener);
                const auto cue=remoteFootsteps.observe(peer,p,distance,now,
                    motion==Poker3D::Motion::Walk || motion==Poker3D::Motion::Run,
                    motion==Poker3D::Motion::Run);
                Poker3D::playEffect(cue.clip,true,cue.gain);
            }
        };
#endif
        bool physicsDebug = false, wasF1 = false, wasF2 = false;
#ifdef POKER3D_FELT_NORMAL
        bool normalDebug = false, wasF4 = false;
#endif
        float seatYaw = holdem ? holdem->hostYaw() : 0.f;
        float hostYaw = std::atan2(camera.forward.x,camera.forward.z);
        bool inRoom = !titleLaunch, wasEsc = false, showHostId = false;
        chess::Room localChess;
        decltype(camera) chessSavedCamera=camera;
        std::optional<int> chessOwn;
        bool chessPending=false,chessEWas=false,chessMouseWas=false,chessViewKeysWas=false;
        bool chessBoardView=false;
        glm::vec2 chessRelaxLook{};
        int chessSelected=-1,chessPromotionTarget=-1;
        bool chessExportWasDown=false;
        std::string chessExportNotice;
        std::chrono::steady_clock::time_point chessExportNoticeUntil{};
        std::uint32_t chessRecentMatch=0,chessRecentRevision=0;
        auto chessPendingUntil=std::chrono::steady_clock::time_point{};
        auto chessBotAfter=std::chrono::steady_clock::time_point{};
        std::uint64_t chessSmokeFirstDraw=0;
        unsigned chessSmokeChecks=0;
        std::uint64_t chessWalkFirstCount=0;
        constexpr float chessBoardFov=44.f;
        std::optional<unsigned> pendingSeat;
        float seatWait = 0.f, seatNoticeTime = 0.f;
        std::string seatNotice;
        namespace Slot=Poker3D::Slots;
        Slot::Host soloSlots;
        Slot::Replica soloSlotView;
        std::mt19937 soloSlotRandom{std::random_device{}()};
        std::optional<unsigned> slotClaimPending,slotLeavePending,slotAbandonedClaim;
        Slot::Time slotClaimUntil{},slotLeaveUntil{},slotSpinUntil{};
        std::optional<Slot::Serial> slotSpinRound,slotRevealRound;
        std::optional<int> slotHeldBalance;
        unsigned slotDenomination=0;
        bool slotEWas=false,slotSpaceWas=false,slotUpWas=false,slotDownWas=false,slotMouseWas=false,slotMaxWas=false,slotPayWas=false,slotCancelClaim=false;
        std::optional<unsigned> slotPaytableMachine,slotControlsMachine;
        std::string slotNotice;
        std::optional<decltype(camera)> slotSavedCamera;
        std::array<Slot::Serial,Slot::machineCount> slotPresentRevision{};
        std::array<Slot::Time,Slot::machineCount> slotPresentSince{};
        std::array<Slot::Reels,Slot::machineCount> slotLastReels{};
        constexpr Slot::Reels slotNeutralReels{Slot::Symbol::Cherry,Slot::Symbol::Lemon,Slot::Symbol::Plum};
        slotLastReels.fill(slotNeutralReels);
        const auto slotClock=[] {return static_cast<Slot::Time>(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());};
        const auto closeSlotPaytable=[&] {
            if(slotPaytableMachine) Slot::Cabinet::presentPaytable(*slotPaytableMachine,false);
            slotPaytableMachine.reset();
        };
        const auto clearSlotControls=[&] {
            if(slotControlsMachine) Slot::Cabinet::presentControls(*slotControlsMachine,0,0,false);
            slotControlsMachine.reset();
        };
        const auto resetSlotApp=[&] {
            closeSlotPaytable();clearSlotControls();
            soloSlots=Slot::Host{};soloSlotView=Slot::Replica{};
            slotClaimPending.reset();slotLeavePending.reset();slotAbandonedClaim.reset();slotSpinRound.reset();slotRevealRound.reset();slotHeldBalance.reset();
            slotCancelClaim=false;slotNotice.clear();slotDenomination=0;slotSavedCamera.reset();
            slotPresentRevision={};slotPresentSince={};slotLastReels.fill(slotNeutralReels);
        };
#ifdef POKER3D_STEAM_PLAYTEST
        Poker3D::Phase2::RoomPokerTables hostTable(tableCount);
        namespace CR=Poker3D::CasinoRoom;
        namespace CW=Poker3D::CasinoTableWire;
        std::unique_ptr<CR::SteamBinding> cardTableRoom;
        std::unique_ptr<chess::SteamBinding> chessRoom;
        std::unique_ptr<Slot::SteamBinding> slotRoom;
        const auto slotHeld=[&](unsigned peer) {return slotRoom && slotRoom->seat(peer).has_value();};
        // No production claims until dedicated input and native acceptance land.
        constexpr bool cardTableAppAccepted=true;
        unsigned cardFixtureStep=0;
        std::array<bool,4> cardFixtureIncoming{}, cardFixtureLeft{},cardFixtureRendered{};
        float cardFollowError=0.f;
        using CardSeat=std::pair<CW::Key,unsigned>;
        std::optional<CardSeat> localCardPending;
        Round::ClockMs cardPendingUntil{};
        struct PendingCardBet {
            CW::Key key;
            CW::Serial round;
            unsigned choice;
            unsigned amount;
            unsigned previous;
            Round::ClockMs until;
        };
        std::optional<PendingCardBet> pendingCardBet;
        bool cardEWas{},cardWasSeated{},cardOnlineEngaged{},cardBWas{};
        Poker3D::Phase2::RoomPokerTables fixtureCardLedger(tableCount);
        std::unique_ptr<CR::SteamBinding> fixtureCardBinding;
        std::array<bool,4> cardFixturePending{},cardFixtureRemote{};
        std::array<unsigned,4> cardInventoryMask{},cardWalletChecks{},cardModeChecks{};
        std::uint64_t cardBeforeFrame{};
        CR::Time fixtureCardClock=1;
        std::array<bool,4> cardDebitSeen{},cardRoundDone{};
        bool cardBlackjackStand{};
        std::array<int,4> initialCardStack{Poker3D::Phase2::initialStack};
        const unsigned cardFixtureCount=cardGuestSmoke?4u:2u;
        std::array<bool,3> wireCardChecks{};
        std::array<bool,4> independentSeen{};
        std::array<bool,8> cardKeysWas{};
        const auto cardSeatFor=[&](unsigned slot)->std::optional<CardSeat> {
            if(!cardTableRoom) return {};
            for(const auto key:CR::allKeys) if(const auto& state=cardTableRoom->view(key))
                if(const auto chair=CW::chairFor(*state,slot)) return CardSeat{key,*chair};
            return {};
        };
        const auto& onlineBlackjackFeet=blackjackChairFeet;
        const auto cardTableAnchor=[&](CW::Key key,unsigned chair)->std::optional<glm::vec3> {
            if(key.table>=cardTableCopies) return {};
            if(key.game==CW::Game::Blackjack && chair<onlineBlackjackFeet.size())
                return CasinoLayout::cardTableOrigin(1,key.table)+onlineBlackjackFeet[chair];
#ifdef POKER3D_SCREEN_SPRITES
            if(key.game==CW::Game::Baccarat && chair<Poker3D::BaccaratGame::seats.size())
                return CasinoLayout::cardTableOrigin(0,key.table)+Poker3D::BaccaratGame::seats[chair];
#endif
            return {};
        };
        namespace RW=Poker3D::RouletteWire;
        struct OnlineRouletteTable {
            Round::Table round{};
            Poker3D::RouletteHistory::History history;
            Wheel::Simulation wheel;
            RW::HostGate gate;
            RW::Replica replica;
            RW::State state;
            std::chrono::steady_clock::time_point received{};
            Round::ClockMs resultUntil{},sendAt{};
            uint64_t serial{};
            uint32_t sequence{};
        };
        static_assert(Roulette::tableCount==RW::tableCount);
        std::array<OnlineRouletteTable,Roulette::tableCount> rouletteNet;
        const auto rouletteSeatFor=[&](unsigned peer) -> std::optional<std::pair<unsigned,unsigned>> {
            for(unsigned t=0;t<rouletteNet.size();++t)
                if(rouletteNet[t].state.seat[peer]<RW::seats) return std::pair{t,unsigned(rouletteNet[t].state.seat[peer])};
            return {};
        };
        const auto netClock=[] {
            return static_cast<Round::ClockMs>(std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count());
        };
        std::array<std::optional<Poker3D::Phase2::Snapshot>,2> onlineSnapshots;
        auto& onlineSnapshot=onlineSnapshots[0]; // The cat still belongs to table 1.
        const auto localPokerHand=[&]() -> std::optional<unsigned> {
            if(!steamRoom || localSlot>=Poker3D::Net::capacity) return {};
            if(steamRoom->isHost()) return hostTable.activeTable(localSlot);
            for(unsigned table=0;table<tableCount;++table) {
                const auto& state=onlineSnapshots[table];
                if(state && state->street>=Poker3D::Street::Preflop && state->street<=Poker3D::Street::River &&
                   state->players[localSlot].inHand) return table;
            }
            return {};
        };
        std::optional<Poker3D::CashierWire::State> onlineWallet;
        std::array<std::optional<Poker3D::CashierWire::State>,Poker3D::Net::capacity> sentWallet{};
        std::array<std::unique_ptr<Poker3D::OnlineTableView>,2> onlineViews;
        Poker3D::OnlineTableView* onlineView=nullptr;
        unsigned focusedTable=0, occupiedTable=0;
        std::array<std::array<std::optional<std::uint32_t>,Poker3D::Net::capacity>,2> sentRevisions{};
        std::array<std::optional<std::uint32_t>,2> renderedRevision;
        std::array<std::array<unsigned,Poker3D::Net::capacity>,2> sentCountdown{};
        std::array<std::uint32_t,2> rewardedHand{};
        uint64_t roomReward=0;
        Poker3D::Net::CatReplica catReplica;
        bool onlineCatStarted=false;
        float catBroadcast=0.f;
        unsigned lastCatHand=0, catPetEvent=0, catPetter=Poker3D::Net::capacity;
        float onlinePeek=0.f;
        glm::vec3 onlinePeekPoint{}, onlinePeekOffset{};
        const auto syncOnlineSeats = [&] {
            if(!steamRoom || !steamRoom->isHost()) return;
            std::array<bool,4> connected{};
            Poker3D::Phase2::RoomPokerTables::SeatMap seatsForRouter{};
            for(unsigned i=0;i<4;++i) {
                connected[i]=steamRoom->peerReady(i);
                const auto key=steamRoom->seatTagFor(i);
                if(key<Poker3D::TableSeatWire::noSeat)
                    seatsForRouter[i]=Poker3D::Phase2::RoomPokerTables::Seat{
                        Poker3D::TableSeatWire::table(key),static_cast<int>(Poker3D::TableSeatWire::stool(key))};
            }
            hostTable.sync(connected,seatsForRouter);
        };
        const auto netWallet=[&](unsigned peer) {
            const auto w=hostTable.cashierState(static_cast<int>(peer));
            return Round::Wallet{w?static_cast<unsigned>(std::max(0,w->chips)):0,onlineItems.hostTickets(peer)};
        };
        const auto setNetChips=[&](unsigned p,const Round::Wallet& w) {
            return hostTable.setRouletteChips(p,static_cast<int>(std::min(w.chips,
                static_cast<unsigned>((std::numeric_limits<int>::max)()))));
        };
        const auto rouletteFree=[&](unsigned peer,Round::ClockMs time,unsigned skip=Roulette::tableCount) {
            return RW::availableForOtherGame(rouletteNet,peer,time,skip);
        };
        const auto handleRoulette=[&](unsigned peer,RW::Command cmd) {
            if(!steamRoom || !steamRoom->isHost() || !casinoInterior || peer>=Poker3D::Net::capacity || cmd.table>=rouletteNet.size()) return;
            if(cmd.action==RW::Action::Sit && ((cardTableRoom && cardTableRoom->seat(peer)) || (chessRoom && chessRoom->seat(peer)))) return;
            auto& station=rouletteNet[cmd.table];
            auto& rouletteGate=station.gate;
            auto& netRound=station.round;
            syncOnlineSeats();
            const auto& pose=steamRoom->poses()[peer];
            const auto p=peer==0?walk.eye-glm::vec3(0,1.464f,0):glm::vec3(pose.x,pose.y,pose.z);
            const auto stool=cmd.action==RW::Action::Sit?cmd.seat:rouletteGate.occupied()[peer];
            const bool near=stool<RW::seats && std::abs(p.y)<.4f;
            const auto sp=near?Roulette::localToWorld(rouletteSeats[stool],cmd.table):glm::vec3{};
            auto w=netWallet(peer); const auto prior=w.chips;
            const auto time=netClock();
            const auto oldRound=netRound;
            if(rouletteGate.apply(peer,cmd,{steamRoom->peerReady(peer),pose.active &&
                pose.scene==Poker3D::Net::PoseScene::Interior, near && glm::length(glm::vec2(p.x-sp.x,p.z-sp.z))<.90f,
                steamRoom->seatTagFor(peer)<Poker3D::TableSeatWire::noSeat || slotHeld(peer) ||
                !RW::canSitAtRoulette(rouletteNet,peer,cmd.table)},
                time,netRound,w)==RW::Result::Accepted) {
                if(w.chips!=prior) {
                    if(!setNetChips(peer,w)) netRound=oldRound;
                    else station.sendAt=0; // Publish the confirmed debit/refund on the next host update.
                }
                if(cmd.action==RW::Action::Sit && netRound.snapshot(time).phase==Round::Phase::Idle) netRound.open(time);
            }
        };
        const auto sendRoulette=[&](unsigned table,RW::Action action,unsigned seat=RW::noSeat,unsigned zone=RW::noSeat,unsigned chip=0) {
            if(!steamRoom || table>=rouletteNet.size()) return;
            auto& station=rouletteNet[table];
            const auto round=steamRoom->isHost()?station.round.snapshot(netClock()).roundId:
                (station.replica.current()?station.replica.current()->round:0);
            const auto cmd=RW::command(station.sequence+1,round,action,seat,zone,chip,table);
            const auto packet=RW::encode(cmd);
            if(packet.empty()) return; // Invalid controls never consume a sequence.
            if(steamRoom->isHost()) {
                handleRoulette(0,cmd);
                station.sequence=station.gate.acknowledged(0);
            } else if(steamRoom->sendTableIntent(packet)) ++station.sequence;
        };
        const auto publishTable = [&] {
            if(!steamRoom || !steamRoom->isHost()) return;
            syncOnlineSeats();
            onlineWallet=hostTable.cashierState(0);
            for(unsigned table=0;table<tableCount;++table) {
                auto& local=onlineSnapshots[table];
                local=hostTable.snapshot(0,table);
                if(local->street==Poker3D::Street::Complete && rewardedHand[table]!=local->handId) {
                    rewardedHand[table]=local->handId;
                    const auto rewardId=++roomReward;
                    for(unsigned i=0;i<Poker3D::Net::capacity;++i)
                        if(const auto reward=hostTable.prizeWin(static_cast<int>(i),table);reward)
                            onlineItems.award(*steamRoom,i,rewardId,*reward);
                }
            }
            for(unsigned i=1;i<Poker3D::Net::capacity;++i) {
                if(!steamRoom->peerReady(i)) {
                    for(auto& sent:sentRevisions) sent[i].reset();
                    sentWallet[i].reset(); continue;
                }
                if(const auto balance=hostTable.cashierState(static_cast<int>(i));balance && sentWallet[i]!=balance &&
                   steamRoom->sendTableState(i,Poker3D::CashierWire::encodeState(*balance))) sentWallet[i]=balance;
                for(unsigned table=0;table<tableCount;++table) {
                    const auto state=hostTable.snapshot(static_cast<int>(i),table);
                    if(sentRevisions[table][i]==state.revision && sentCountdown[table][i]==state.countdownSeconds) continue;
                    if(steamRoom->sendTableState(i,Poker3D::TableSeatWire::encodeSnapshot(table,state))) {
                        sentRevisions[table][i]=state.revision; sentCountdown[table][i]=state.countdownSeconds;
                    }
                }
            }
        };
        const auto onlineHandActive = [&] {
            if(!steamRoom) return false;
            if(steamRoom->isHost()) return hostTable.active();
            if(!onlineSnapshot) return true; // Wait for host state before changing seats.
            return onlineSnapshot->street>=Poker3D::Street::Preflop && onlineSnapshot->street<=Poker3D::Street::River;
        };
#endif
        const auto slotOwnSeat=[&]() -> std::optional<unsigned> {
#ifdef POKER3D_STEAM_PLAYTEST
            if(slotRoom) return slotRoom->ownSeat();
            if(steamRoom) return {};
#endif
            return soloSlots.seat(0);
        };
        const auto slotView=[&](unsigned id) -> const std::optional<Slot::State>& {
#ifdef POKER3D_STEAM_PLAYTEST
            if(slotRoom) return slotRoom->view(id);
#endif
            return soloSlotView.view(id);
        };
        Poker3D::RoulettePreview::Bets rouletteBets;
        Caldera::Core::Camera rouletteSavedCamera;
        glm::vec3 rouletteStand{}, pokerStand{};
        float rouletteBlend=0.f;
        Poker3D::RouletteCinematic::View rouletteCinematic;
        int rouletteSeat=-1;
        unsigned rouletteTable=0;
        bool rouletteMenu=false,rouletteJustSat=false,rouletteWasE=false,rouletteWasB=false,rouletteWasMouse=false;
        bool rouletteWasPlus=false,rouletteWasMinus=false,rouletteWasUndo=false;
        const auto resetRoomPosition = [&](unsigned slot) {
            rouletteSeat=-1;rouletteTable=0;rouletteMenu=false;rouletteJustSat=false;
            rouletteWasE=rouletteWasB=rouletteWasMouse=rouletteWasPlus=rouletteWasMinus=rouletteWasUndo=false;
            rouletteBlend=0.f;rouletteCinematic={};rouletteBets={};
            walk.eye = casinoInterior ? CasinoLayout::lobbySpawn+glm::vec3(0,1.464f,0) :
                glm::vec3(spawnX[slot],1.464f,2.12f);
            walk.velocity = glm::vec3(0.f);
            jump = Poker3D::JumpController{};
            pendingSeat.reset(); seatWait=0.f; seatNoticeTime=0.f;
            seated = false; wasSeat = false; thirdPerson=false; handOrbit=false; crouch={}; seatCardControls={};
            wasView=wasHandView=glfwGetKey(native,GLFW_KEY_V)==GLFW_PRESS;
            camera.fov=55.f;
            footsteps.reset();
            if(casinoTravel) {
                doorTravel={};
                setOutdoorView(Arrival::spawnFeet(slot),Entrance::authoredExterior.initialForward);
                hostYaw=std::atan2(camera.forward.x,camera.forward.z);
                cameraOffset={0,Door::eyeHeight,0};
                return;
            }
            camera.position = walk.eye;
            const auto aim=glm::vec3(0,1.03f,-1.f)-camera.position;
            camera.yaw=glm::degrees(std::atan2(aim.z,aim.x));
            camera.pitch=glm::degrees(std::atan2(aim.y,std::hypot(aim.x,aim.z)));
            camera.updateVectors();
            hostYaw=std::atan2(camera.forward.x,camera.forward.z);
            cameraOffset={0,1.464f,0};
        };
#ifdef POKER3D_SCREEN_HUD
        Poker3D::PokerMenus menus(*engine);
        if (titleLaunch) { avatars.hideAll(); menus.openTitle(); }
        int turnNoticeHeight=0;
        std::string turnNoticeText;
        auto awayNoticeStart=std::chrono::steady_clock::now();
        bool wasAwayPulse=false;
        const auto drawTurnNotice = [&](bool show,int height,bool away=false) {
            if(!show || height<=0) {
                if(turnNoticeHeight) roomHud.remove("table.turn-notice");
                turnNoticeHeight=0;
                turnNoticeText.clear();
            } else {
                const std::string text=away ? "YOUR TURN. RETURN TO YOUR SEAT." : "YOUR TURN";
                const auto now=std::chrono::steady_clock::now();
                if(away && turnNoticeText!=text) awayNoticeStart=now;
                const bool pulse=away && now-awayNoticeStart<std::chrono::milliseconds(200);
                if(turnNoticeHeight==height && turnNoticeText==text && wasAwayPulse==pulse) return;
                turnNoticeText=text;
                wasAwayPulse=pulse;
                roomHud.set("table.turn-notice",turnNoticeText,Caldera::Engine::HudAnchor::Center,
                    0.f,-400.f-(pulse ? 10.f : 0.f),
                    away ? Poker3D::NeutralHud::Tone::Warning : Poker3D::NeutralHud::Tone::Emphasis);
                turnNoticeHeight=height;
            }
        };
        const auto clearRoomHud = [&] {
            partyFx.clear();
            inventory.hide(native);
            walletHud.suppress(false);
            jukebox.hide(native);
            jukebox.setMode(Poker3D::Jukebox::Mode::Solo);
            paintingReveal.reset(); showPainting(false);
            worldItems.clear(); drawHeldInventory(false);
#ifdef POKER3D_STEAM_PLAYTEST
            pendingDuckShove={};
            drawReplicatedItems(false);
            drawRemoteHeldItems(nullptr);
#endif
            for(const char* k:{"chess.turn","chess.status","chess.help","chess.prompt","chess.export","chess.export-notice"}) roomHud.remove(k);
            roomHud.remove("inventory.pickup");
            for(const char* k:{"slots.prompt","slots.title","slots.reels","slots.stake","slots.controls","slots.notice"}) roomHud.remove(k);
            roomHud.remove("room.jukebox");
            drawTurnNotice(false,0);
            for (const char* k : {"wallet.cash","wallet.chips","holdem.pot","holdem.turn",
                                  "holdem.actions","holdem.views","room.host-id","room.seat-notice","room.poker-countdown","room.cat-pet",
                                  "roulette.status","roulette.bet","roulette.enter","roulette.winner","roulette.prompt"})
                roomHud.remove(k);
            Poker3D::RouletteHud::clear(roomHud);
            rouletteHud.clear();
            walletHud.clear();
            vitalsHud.clear();
            vitals={};
        };
        const auto toTitle = [&](const std::string& notice = {}) {
#ifdef POKER3D_STEAM_PLAYTEST
            localCardPending.reset(); pendingCardBet.reset(); cardWasSeated=false; cardOnlineEngaged=false; cardBWas=false; cardKeysWas={};
            slotRoom.reset(); chessRoom.reset(); cardTableRoom.reset(); steamRoom.reset(); lobby.leave();
            remoteFootsteps.reset();
            for(auto& view:onlineViews) if(view) view->clear();
            onlineView=nullptr; onlineSnapshots={}; renderedRevision={}; sentRevisions={}; sentCountdown={};
            focusedTable=occupiedTable=0; rewardedHand={}; roomReward=0; onlineWallet.reset(); sentWallet={};
            hostTable.reset();
            onlineItems.begin(false);
            catReplica={}; onlineCatStarted=false; catBroadcast=0.f;
            lastCatHand=0; catPetEvent=0; catPetter=Poker3D::Net::capacity;
            if(cat) cat->hide();
#endif
            resetSlotApp();
            localChess=chess::Room{}; chessOwn.reset(); chessPending=false; chessSelected=chessPromotionTarget=-1;
            remotePoses=nullptr; localSlot=0; showHostId=false; inRoom=false;
            holdem.reset(); resetRoomPosition(0); avatars.hideAll(); clearRoomHud();
            physicsDebug=false; engine->setPhysicsDebugDraw(false); drawPlayerColliders(false);
            showInteractionBounds=false; clearWires();
            setGameplayCursor(false); glfwSetWindowTitle(native,"Poker3D");
            menus.openTitle(notice);
        };
        if (titleLaunch) clearRoomHud();
#endif
#ifdef POKER3D_STEAM_PLAYTEST
        const auto setRoomPolicy = [&](Poker3D::Net::SteamRoom& room) {
            if((cardTableAppAccepted || cardOnlineSmoke) && casinoTravel) {
                const auto insideRoom=[authority=&room](unsigned slot) {
                    if(slot>=Poker3D::Net::capacity || !authority->peerReady(slot)) return false;
                    const auto& p=authority->poses()[slot];
                    return p.active && p.scene==Poker3D::Net::PoseScene::Interior;
                };
                cardTableRoom=std::make_unique<CR::SteamBinding>(room,hostTable,
                    [&,authority=&room,insideRoom](unsigned slot,CW::Key key,unsigned chair) {
                        if(!insideRoom(slot) || slotHeld(slot) || (chessRoom && chessRoom->seat(slot))) return false;
                        const auto tag=authority->seatTagFor(slot);
                        if(Poker3D::TableSeatWire::table(tag)<tableCount) return false;
                        if(std::any_of(rouletteNet.begin(),rouletteNet.end(),
                            [&](const auto& station){return station.gate.seated(slot);})) return false;
                        const auto anchor=cardTableAnchor(key,chair);
                        if(!anchor) return false;
                        const auto& p=authority->poses()[slot];
                        return cardSeatNear({p.x,p.y,p.z},*anchor);
                    },insideRoom,syncOnlineSeats,netClock);
            }
            if(hasChess && casinoTravel) {
                const auto insideChess=[authority=&room](unsigned p) {
                    if(p>=Poker3D::Net::capacity || !authority->peerReady(p)) return false;
                    const auto& pose=authority->poses()[p];
                    return pose.active && pose.scene==Poker3D::Net::PoseScene::Interior;
                };
                chessRoom=std::make_unique<chess::SteamBinding>(room,
                    [&,authority=&room,insideChess](unsigned peer,int side) {
                        if(!insideChess(peer) || slotHeld(peer) ||
                           Poker3D::TableSeatWire::table(authority->seatTagFor(peer))<tableCount ||
                           (cardTableRoom && cardTableRoom->seat(peer)) ||
                           std::any_of(rouletteNet.begin(),rouletteNet.end(),
                               [&](const auto& station){return station.gate.seated(peer);})) return false;
                        const auto& pose=authority->poses()[peer];
                        return nearChessSeat({pose.x,pose.y,pose.z},side);
                    },insideChess);
            }
            if(casinoTravel) room.setPoseAdmission([&, authority=&room](unsigned slot,Poker3D::Net::Pose prior,Poker3D::Net::Pose next) {
                if(!Arrival::admitPose(slot,prior,next)) return false;
                if(next.scene!=Poker3D::Net::PoseScene::Interior || next.y>.8f) return true;
                const auto tag=authority->seatTagFor(slot);
                const auto table=Poker3D::TableSeatWire::table(tag), stool=Poker3D::TableSeatWire::stool(tag);
                std::optional<glm::vec3> authorizedSeat;
                if(table<tableCount && stool<seats.size()) authorizedSeat=tableLayouts[table].seat(stool).anchor;
                else if(const auto seat=rouletteSeatFor(slot))
                    authorizedSeat=Roulette::localToWorld(rouletteSeats[seat->second],seat->first);
                else if(chessRoom && chessRoom->seat(slot)) authorizedSeat=chessSeatAt(*chessRoom->seat(slot));
                else if(cardTableRoom) {
                    if(const auto chosen=cardTableRoom->seat(slot))
                        authorizedSeat=cardTableAnchor(chosen->key,chosen->chair);
                }
                return Poker3D::ChairCollisions::admitsPose(chairColliders,Arrival::coordinates(next),
                    authorizedSeat,next.motion==static_cast<std::uint8_t>(Poker3D::Motion::Sit));
            });
            rouletteNet={};
            #ifdef POKER3D_SCREEN_HUD
            if(Slot::Cabinet::enabled && casinoTravel) {
                slotRoom=std::make_unique<Slot::SteamBinding>(room,hostTable,
                    [&,authority=&room](unsigned peer,unsigned machine) {
                        if(peer>=Poker3D::Net::capacity || !authority->peerReady(peer)) return false;
                        const auto& pose=authority->poses()[peer];
                        return pose.active && pose.scene==Poker3D::Net::PoseScene::Interior &&
                            pose.motion!=static_cast<std::uint8_t>(Poker3D::Motion::Sit) &&
                            authority->seatTagFor(peer)>=Poker3D::TableSeatWire::noSeat &&
                            !hostTable.activeTable(static_cast<int>(peer)) &&
                            rouletteFree(peer,netClock()) &&
                            !(cardTableRoom && (cardTableRoom->seat(peer) || cardTableRoom->walletBusy(peer))) &&
                            !(chessRoom && chessRoom->seat(peer)) &&
                            Slot::Cabinet::approachNear(machine,{pose.x,pose.y,pose.z});
                    },syncOnlineSeats,slotClock);
            }
            #endif
            // Private Steam playtests fund fresh participants without touching solo balances.
            onlineItems.begin(room.isHost(),100);
            jukebox.setMode(room.isHost()?Poker3D::Jukebox::Mode::Host:Poker3D::Jukebox::Mode::Guest);
            sentJukeboxRevisions={};
            room.setTableSeatClaimCheck(tableCount,[&](unsigned peer,unsigned table,unsigned stool,const Poker3D::Net::Pose& pose) {
                const bool rouletteSeated=std::any_of(rouletteNet.begin(),rouletteNet.end(),
                    [&](const auto& station){return station.gate.seated(peer);});
                if(slotHeld(peer) || rouletteSeated || (cardTableRoom && cardTableRoom->seat(peer)) || (chessRoom && chessRoom->seat(peer)) || table>=tableCount ||
                   (!rouletteFree(peer,netClock()) && hostTable.activeTable(peer)!=table) ||
                   (casinoTravel && pose.scene!=Poker3D::Net::PoseScene::Interior)) return false;
                return hostTable.permitsSeatClaim(static_cast<int>(peer),{table,static_cast<int>(stool)}) &&
                       pose.active && tableLayouts[table].acceptsClaim(stool,{pose.x,pose.y,pose.z});
            });
            // Observe every authority-side seat transition, not only the
            // final seat map after all incoming packets have been processed.
            room.setSeatsChanged(syncOnlineSeats);
            room.setPeerDeparture([&](unsigned peer) {
                if(slotRoom) slotRoom->depart(peer);
                if(cardTableRoom) cardTableRoom->depart(peer);
                if(chessRoom) chessRoom->depart(peer);
                for(auto& station:rouletteNet) station.gate.disconnect(peer,station.round.snapshot(netClock()));
                hostTable.peerDisconnected(static_cast<int>(peer));
                onlineItems.departed(peer);
                sentJukeboxRevisions.at(peer)={};
                for(auto& sent:sentRevisions) sent.at(peer).reset();
                sentWallet.at(peer).reset();
            });
            room.setTableHandlers(
                [&](unsigned peer,std::string_view packet) {
                    if(auto cmd=RW::decodeCommand(packet)) {handleRoulette(peer,*cmd);return;}
                    if(steamRoom && peer<Poker3D::Net::capacity) {
                        const auto& p=steamRoom->poses()[peer];
                        if(onlineItems.fromPeer(*steamRoom,worldItems,peer,packet,halfWidth,halfDepth,
                            itemMesh,Stations::nearest(casinoInterior,Stations::Prize,{p.x,p.y,p.z}),onlineItemCue)) return;
                    }
                    if(casinoTravel && steamRoom && peer<Poker3D::Net::capacity &&
                       steamRoom->poses()[peer].scene!=Poker3D::Net::PoseScene::Interior) return;
                    if(Poker3D::Net::isCatPet(packet)) {
                        if(cat && onlineCatStarted && steamRoom && peer<Poker3D::Net::capacity) {
                            const auto target=cat->behavior.petPoint();
                            if(Poker3D::Net::tryPet(cat->behavior,steamRoom->poses()[peer])) {
                                catPetter=peer; catPetEvent=(catPetEvent+1)&255u;
                                avatars.pet(peer,target);
                            }
                        }
                        return;
                    }
                    if(const auto request=Poker3D::CashierWire::decodeRequest(packet);request && steamRoom &&
                       peer<Poker3D::Net::capacity) {
                        syncOnlineSeats();
                        const auto& pose=steamRoom->poses()[peer];
                        const bool reachable=pose.active && pose.y<=.35f &&
                            Stations::reachable(casinoInterior,Stations::Cashier,{pose.x,1.4f,pose.z},.30f);
                        hostTable.submitCashier(static_cast<int>(peer),*request,reachable && !slotHeld(peer) && rouletteFree(peer,netClock()));
                        return;
                    }
                    Poker3D::Phase2::ActionRequest action;
                    unsigned table;
                    if(!Poker3D::TableSeatWire::decodeAction(packet,table,action)) return;
                    syncOnlineSeats();
                    hostTable.submit(static_cast<int>(peer),action,table);
                },
                [&](std::string_view packet) {
                    if(steamRoom) if(const auto snapshot=RW::decodeState(packet)) {
                        auto& station=rouletteNet[snapshot->table];
                        if(station.replica.accept(*snapshot,steamRoom->slot())) station.received=std::chrono::steady_clock::now();
                        return;
                    }
                    Poker3D::Net::CatFrame f;
                    if(Poker3D::Net::decodeCat(packet,f)) { catReplica.receive(f); return; }
                    if(onlineItems.fromHost(packet,onlineItemCue) || jukebox.acceptRoomState(packet)) return;
                    if(const auto state=Poker3D::CashierWire::decodeState(packet);state) {
                        if(steamRoom && state->recipient==steamRoom->slot()) onlineWallet=state;
                        return;
                    }
                    Poker3D::Phase2::Snapshot next;
                    unsigned table;
                    if(Poker3D::TableSeatWire::decodeSnapshot(packet,table,next) && table<tableCount && steamRoom &&
                       next.recipient==static_cast<int>(steamRoom->slot())) {
                        auto& state=onlineSnapshots[table];
                        if(!state || next.revision>state->revision || (next.revision==state->revision &&
                            next.countdownSeconds!=state->countdownSeconds)) state=std::move(next);
                    }
                });
        };
        if (steamRoom) {
            setRoomPolicy(*steamRoom);
            if(cardGuestSmoke && fixtureCardHost) {
                // Actual transport normally rejects Interior without a pose
                // admission policy. Allow only the injected local approach,
                // otherwise require the authored, already-authorized seat.
                fixtureCardHost->setPoseAdmission([&](unsigned slot,Poker3D::Net::Pose,Poker3D::Net::Pose next) {
                    if(slot!=1 || next.scene!=Poker3D::Net::PoseScene::Interior ||
                       !next.active || cardFixtureStep>=cardFixtureCount) return false;
                    const auto anchor=cardTableAnchor(CR::allKeys[cardFixtureStep],0);
                    if(!anchor) return false;
                    const auto difference=glm::distance(glm::vec3(next.x,next.y,next.z),*anchor);
                    if(next.motion==static_cast<std::uint8_t>(Poker3D::Motion::Sit)) {
                        const auto seat=fixtureCardBinding->seat(slot);
                        return seat && seat->key==CR::allKeys[cardFixtureStep] && seat->chair==0 && difference<.005f;
                    }
                    return cardSeatNear({next.x,next.y,next.z},*anchor);
                });
                const auto syncFixture=[&] {
                    Poker3D::Phase2::RoomPokerTables::SeatMap clear{};
                    fixtureCardLedger.sync({true,fixtureCardHost->peerReady(1),false,false},clear);
                };
                fixtureCardBinding=std::make_unique<CR::SteamBinding>(*fixtureCardHost,fixtureCardLedger,
                    [&](unsigned p,CW::Key key,unsigned chair) {
                        const auto at=cardTableAnchor(key,chair);
                        if(!at || p>1) return false;
                        const auto& pose=fixtureCardHost->poses()[p];
                        return pose.active && pose.scene==Poker3D::Net::PoseScene::Interior &&
                               cardSeatNear({pose.x,pose.y,pose.z},*at);
                    },[&](unsigned p) {
                        return p<2 && fixtureCardHost->poses()[p].active &&
                               fixtureCardHost->poses()[p].scene==Poker3D::Net::PoseScene::Interior;
                    },syncFixture,[&]{return fixtureCardClock;},[] {
                        // The hidden guest must make a real Stand decision. Do
                        // not let a shuffled player/dealer natural skip it.
                        auto deck=Poker3D::BlackjackRound::shuffled(31);
                        constexpr std::array<Poker3D::Card,5> nonNatural{{
                            {10,0},{9,0},{8,0},{8,1},{2,0}
                        }}; // guest 18; dealer 17, no additional dealt card
                        auto head=deck.begin();
                        for(const auto card:nonNatural) {
                            const auto match=std::find(head,deck.end(),card);
                            if(match==deck.end()) throw std::runtime_error("Could not seed hidden Blackjack decision.");
                            std::iter_swap(head++,match);
                        }
                        return deck;
                    });
            }
            if(netMode) resetRoomPosition(localSlot);
        }
#endif
#ifdef POKER3D_STEAM_PLAYTEST
        if(twoTableSmoke || rouletteSecondSmoke) {
            if(steamRoom || lobby.available() || walk.usable(secondTableOrigin))
                throw std::runtime_error("Two-table scene smoke must be offline with second-table collision");
            using Seat=Poker3D::Phase2::RoomPokerTables::Seat;
            Poker3D::Phase2::RoomPokerTables::SeatMap seatsForSmoke{
                Seat{0,0},Seat{0,1},Seat{1,0},Seat{1,1}};
            hostTable.sync({true,true,true,true},seatsForSmoke);
            const auto zero=Poker3D::Phase2::HostTable::Clock::time_point{};
            hostTable.updateAutoStart(zero,55);
            if(!hostTable.updateAutoStart(zero+std::chrono::seconds(15),55))
                throw std::runtime_error("Could not prepare offline secondary table presentation");
            unsigned tableTag{};
            Poker3D::Phase2::Snapshot publicView;
            const auto packet=Poker3D::TableSeatWire::encodeSnapshot(1,hostTable.snapshot(0,1));
            if(!Poker3D::TableSeatWire::decodeSnapshot(packet,tableTag,publicView) || tableTag!=1 ||
               publicView.ownHole[0].rank || !publicView.players[2].inHand || !publicView.players[3].inHand)
                throw std::runtime_error("Secondary offline table observer did not get distinct public state");
            onlineViews[1]=std::make_unique<Poker3D::OnlineTableView>(
                *engine,seats,roomHud,Poker3D::TableVisualAnchor{secondTableOrigin,regularV007},false);
            onlineViews[1]->apply(publicView);
            if(glm::distance(onlineViews[1]->boardCardsPoint(),
                             Poker3D::HoldemTable::boardPoint+secondTableOrigin)>.001f ||
               onlineViews[1]->hasOwnCards())
                throw std::runtime_error("Secondary offline view anchors or card privacy mismatch");
            std::cout<<"Two-table scene smoke: second mesh, four stools, collision, translated public view; no Steam connection."<<std::endl;
        }
#endif
        bool rouletteUiVerified=false, rouletteRoundVerified=false, rouletteWasNext=false;
        struct SoloRouletteTable {
            Round::Table round{};
            Poker3D::RouletteHistory::History history;
            Wheel::Simulation wheel;
            Round::ClockMs resultUntil{};
        };
        std::array<SoloRouletteTable,Roulette::tableCount> rouletteSolo;
        std::mt19937 rouletteRandom(std::random_device{}());
        const auto rouletteStartTime=std::chrono::steady_clock::now();
        if(rouletteSmoke) {
            walk.eye=Roulette::localToWorld(rouletteSeats[1],rouletteSecondSmoke?1u:0u)+glm::vec3(0,1.464f,.54f);
            camera.position=walk.eye;camera.yaw=-90.f;camera.pitch=-18.f;camera.updateVectors();
        }
        if(cashierSmoke) {
            glfwSetWindowSize(native,1280,720);
            walk.eye=Stations::prop(casinoInterior,Stations::Cashier,cashierEastSmoke?1u:0u).floorOrigin+glm::vec3(0.f,1.464f,1.8f);
            camera.position=walk.eye;camera.yaw=-90.f;camera.pitch=0.f;camera.updateVectors();
        }
        while (!glfwWindowShouldClose(native)) {
            const auto now = std::chrono::steady_clock::now();
            if(contrastSmoke) {
                if(frames==0 || frames==12) glfwSetWindowSize(native,1280,720);
                if(frames==9) glfwSetWindowSize(native,720,960);
                // Opt-in native typography witness through the real retained adapter.
                // Representative labels only; never impersonates a payout or changes state.
                using T=Poker3D::NeutralHud::Tone;
                using HudAnchor=Caldera::Engine::HudAnchor;
                roomHud.set("contrast.inventory","Backpack",HudAnchor::TopRight,-22,400,T::Emphasis);
                roomHud.set("contrast.turn","Your turn",HudAnchor::TopRight,-22,446,T::Emphasis);
                roomHud.set("contrast.countdown","10 seconds",HudAnchor::TopRight,-22,492,T::Warning);
                roomHud.set("contrast.warning","Not enough chips",HudAnchor::TopRight,-22,538,T::Warning);
            }
            if(liveLight) {
                if(!lightSmoke) liveLight->poll(now);
                else if(frames==1 && !liveLight->accept("spot 4 6 8 4 0 8 2 1.5 1 14 24 40"))
                    throw std::runtime_error("Live light add failed");
                else if(frames==3 && !liveLight->accept("spot 5 5 8 4 0 7 1.8 1.1 0.7 12 22 40"))
                    throw std::runtime_error("Live light edit failed");
                else if(frames==5 && liveLight->accept("spot 3 3 3 3 3 3 1 1 1 12 22 40"))
                    throw std::runtime_error("Invalid light edit was accepted");
                else if(frames==20 && !liveLight->accept("off"))
                    throw std::runtime_error("Live light clear failed");
            }
            if(interiorPhoto) {
                glfwPollEvents();
                if(glfwGetKey(native,GLFW_KEY_ESCAPE)==GLFW_PRESS) break;
                const bool baselineInterior=interiorAB && *interiorAB && std::filesystem::exists(interiorAB);
                interiorLighting.setBaseline(baselineInterior);
                engine->setAmbientLightStrength(baselineInterior?.72f:.42f);
                char view='H';
                if(interiorViewFile && *interiorViewFile) {std::ifstream f(interiorViewFile);f>>view;}
                const auto localPos=view=='B'?glm::vec3(3,2.55f,-28.2f):
                                    view=='D'?glm::vec3(-6,7.4f,0.f):glm::vec3(0,4.6f,-24.8f);
                const auto localAim=view=='B'?glm::vec3(0,1.9f,-35.f):
                                    view=='D'?glm::vec3(0,25,-8):glm::vec3(.4f,5,-7);
                const auto direction=localAim-localPos;
                camera.position=CasinoLayout::shellOrigin+localPos;
                camera.yaw=glm::degrees(std::atan2(direction.z,direction.x));
                camera.pitch=glm::degrees(std::atan2(direction.y,std::hypot(direction.x,direction.z)));
                camera.updateVectors();
                engine->drawWithViewFieldOfView(view=='B'?56.f:62.f);
                if(++frames==1) std::cout<<"Interior photo first draw completed."<<std::endl;
                std::this_thread::sleep_for(std::chrono::milliseconds(16));
                continue;
            }
            const float dt = std::chrono::duration<float>(now-lastFrame).count();
            if(partyFxSmoke && frames==1) {
                fxSceneBefore=engine->getSceneObjectCount();
                const auto surface=engine->getLastValidDrawnFrameForCurrentSurface();
                fxSerial=surface?surface->serial:0;
                partyFx.muzzle(camera.position+camera.forward*1.6f);
                partyFx.explosion(camera.position+camera.forward*3.f);
                if(partyFx.active()!=54) throw std::runtime_error("Particle smoke missed expected bursts");
            }
            partyFx.frame(camera,partyFxSmoke?.05f:dt);
            if(now>=gagUntil) roomHud.remove("prize.gag");
            if(partyFxSmoke && frames==2) {
                const auto surface=engine->getLastValidDrawnFrameForCurrentSurface();
                if(!surface || surface->serial<=fxSerial || engine->getSceneObjectCount()<=fxSceneBefore)
                    throw std::runtime_error("Particle smoke did not submit billboard draw");
            }
            if(partyFxSmoke && frames==22) {
                if(partyFx.active()!=0) throw std::runtime_error("Particle smoke left active particles");
                partyFx.release();
                fxPass=engine->getSceneObjectCount()==fxSceneBefore;
            }
            lastFrame = now;
            window.poll();
            const bool escape=cardGuestSmoke ? frames%24==16 : glfwGetKey(native,GLFW_KEY_ESCAPE)==GLFW_PRESS;
            const bool escapeEdge=escape && !wasEsc;
            wasEsc=escape;
            bool menuBlocks=false;
            const bool boothWasOpen=
#ifdef POKER3D_STEAM_PLAYTEST
                (cardTableRoom && (cardWasSeated || localCardPending || cardSeatFor(localSlot))) ||
#endif
                slotOwnSeat().has_value() || slotClaimPending.has_value() || slotLeavePending.has_value() ||
                chessOwn.has_value() || chessPending || cashier.active() || prizeBooth.active() || jukebox.active() || inventory.active() || rouletteMenu || (rouletteSeat>=0 && rouletteBlend>.001f) || blackjack.seated
#ifdef POKER3D_SCREEN_SPRITES
                || (baccaratGame && baccaratGame->active())
#endif
                ;
#ifdef POKER3D_SCREEN_HUD
#ifdef POKER3D_STEAM_PLAYTEST
            if(titleLaunch && !offlineTitle) {
                if(!steamRoom) lobby.pump(); // SteamRoom already pumps callbacks while connected.
                if(lobby.hasRoom() && !lobby.stillOwned()) toTitle("The Steam host left the lobby.");
                if(lobby.busy() && !inRoom && escapeEdge) {
                    lobby.leave(); menus.openTitle("Steam lobby request cancelled."); continue;
                }
                lobby.takeRequest(!inRoom && !steamRoom && !lobby.busy());
                if(lobby.tookReady()) {
                    try {
                        const bool hosting=lobby.hosting();
                        std::function<Poker3D::Net::LobbyAdmission(std::uint64_t)> admit;
                        if(hosting) admit=[&](std::uint64_t id){return lobby.admission(id);};
                        steamRoom=std::make_unique<Poker3D::Net::SteamRoom>(
                            hosting,Poker3D::Net::Slots{},hosting ? 0 : lobby.owner(),true,true,std::move(admit));
                        setRoomPolicy(*steamRoom);
                        showHostId=false;
                        if(!hosting) menus.openTitle("Connecting... Esc cancels");
                    } catch(const std::exception& e) { toTitle(e.what()); }
                }
                if(auto issue=lobby.takeIssue(); !issue.empty()) menus.status(std::move(issue));
            }
#endif
            const bool allowPause=!(holdemSmoke || jumpTest || assetPreview || frameLimit);
            if(pauseUiSmoke && frames==0) {
                menus.openPause(mode!="--pause-ui-smoke-guest");
                if(mode=="--pause-ui-smoke-error")
                    menus.status("Steam Overlay is unavailable. Enable it to invite friends.");
            }
            if(allowPause && inRoom && !menus.active() && !boothWasOpen && escapeEdge) {
                menus.openPause(
#ifdef POKER3D_STEAM_PLAYTEST
                    lobby.hosting()
#else
                    false
#endif
                );
            } else if(menus.active()) {
                if(titleUiSmoke && frames==0) {
                    if(mode=="--title-ui-smoke-host") menus.status("Creating friends lobby... Esc cancels");
                    else if(mode=="--title-ui-smoke-join") menus.status("Joining friends lobby... Esc cancels");
                    else if(mode=="--title-ui-smoke-connect") menus.status("Connecting... Esc cancels");
                    else if(mode=="--title-ui-smoke-error") menus.status("No Poker3D friends room found. Ask the host for a Steam invite.");
                }
                const auto action=menus.tick(native,(titleUiSmoke && mode=="--title-ui-smoke-ready") || (steamEnabled && !offlineTitle
#ifdef POKER3D_STEAM_PLAYTEST
                    && lobby.available() && !lobby.busy() && !steamRoom
                    ) , (titleUiSmoke && (mode=="--title-ui-smoke-host" || mode=="--title-ui-smoke-join" || mode=="--title-ui-smoke-connect")) || (!offlineTitle && !inRoom && (lobby.busy() || (steamRoom && steamRoom->connecting())))
#else
                    )
#endif
                );
                using Poker3D::MenuAction;
                if(action.action==MenuAction::Exit) {
#ifdef POKER3D_STEAM_PLAYTEST
                    if(!inRoom && steamRoom && steamRoom->connecting() && escapeEdge) {
                        toTitle("Join cancelled.");
                    } else
#endif
                    break;
                }
                if(action.action==MenuAction::Resume) {
                    menus.close();
                    setGameplayCursor(true);
                } else if(action.action==MenuAction::LeaveToTitle) {
                    toTitle();
                }
#ifdef POKER3D_STEAM_PLAYTEST
                else if(action.action==MenuAction::Invite) {
                    if(!lobby.inviteFriends()) menus.status("Steam Overlay is unavailable. Enable it to invite friends.");
                } else if(!offlineTitle && !inRoom && !steamRoom && !lobby.busy()) {
                    if(action.action==MenuAction::Host) {
                        lobby.create();
                        if(lobby.busy()) menus.status("Creating friends lobby... Esc cancels");
                    } else if(action.action==MenuAction::Join) {
                        lobby.joinFriend();
                        if(lobby.busy()) menus.status("Joining friends lobby... Esc cancels");
                    }
                }
#endif
            }
#ifdef POKER3D_STEAM_PLAYTEST
            if(!inRoom && steamRoom) {
                if(steamRoom->connecting() && escapeEdge) {
                    toTitle("Join cancelled.");
                } else {
                    steamRoom->tick(glm::clamp(dt,0.f,.1f),{});
                    if(steamRoom->lostHost()) toTitle(steamRoom->joinIssue());
                    else if(steamRoom->slot()<Poker3D::Net::capacity) {
                        localSlot=steamRoom->slot();
                        remotePoses=&steamRoom->poses();
                        resetRoomPosition(localSlot);
                        inRoom=true;
                        menus.close();
                        setGameplayCursor(true);
                        glfwSetWindowTitle(native,"Poker3D | Private Room");
                        if(lobby.hosting()) lobby.inviteFriends();
                    }
                }
            }
#endif
            if(!inRoom) {
                zoomInput.cancel();
                if(casinoTravel) {
                    camera.position=Arrival::titleEye;
                    const auto direction=Arrival::titleDirection;
                    camera.yaw=glm::degrees(std::atan2(direction.z,direction.x));
                    camera.pitch=glm::degrees(std::atan2(direction.y,std::hypot(direction.x,direction.z)));
                    camera.updateVectors();
                    engine->setAmbientLightStrength(Entrance::outdoorAmbient);
                }
                Poker3D::CasinoExteriorBounds::applyViewRange(*engine,casinoTravel);
                engine->draw();
                ++frames;
                if(titleUiSmoke && frames>=frameLimit) break;
                std::this_thread::sleep_for(std::chrono::milliseconds(12));
                continue;
            }
            menuBlocks=menus.active();
            if(!allowPause && !boothWasOpen && escapeEdge) {
                if(cardGuestSmoke) throw std::runtime_error("Hidden guest did not reach confirmed card modal before Escape.");
                break;
            }
#else
            if(!boothWasOpen && escapeEdge) break;
#endif
            const bool lookAtDoor=casinoTravel && !chessOwn && !chessPending && !seated && rouletteSeat<0 && jump.canSit() &&
                Door::eligible(doorTravel.scene(),walk.eye,camera.forward);
            bool outdoor=casinoTravel && doorTravel.scene()==Entrance::Scene::Exterior;
            const bool playerF1=glfwGetKey(native,GLFW_KEY_F1)==GLFW_PRESS;
            if(playerF1 && !wasF1 && !menuBlocks && (!boothWasOpen || rouletteMenu)) {
                physicsDebug=!physicsDebug;
                engine->setPhysicsDebugDraw(physicsDebug);
                if(!physicsDebug) drawPlayerColliders(false);
            }
            wasF1=playerF1;
            const bool doorInputAllowed=!menuBlocks && !boothWasOpen &&
                (casinoTravelSmoke || glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE);
            const bool doorWasBusy=doorTravel.busy();
            const bool useDoor=casinoTravelSmoke ?
                ((frames>=1 && frames<=5) || (frames>=19 && frames<=29)) :
                glfwGetKey(native,GLFW_KEY_E)==GLFW_PRESS;
            bool crossedDoor=false;
            if(casinoTravel) if(const auto next=doorTravel.update(casinoTravelSmoke?1.f/60.f:dt,
                                                                 doorInputAllowed,useDoor,lookAtDoor)) {
                const auto healthBeforeDoor=vitals.health(), staminaBeforeDoor=vitals.stamina();
                crossedDoor=true;
                ++doorCrossings;partyFx.clear();
                outdoor=*next==Entrance::Scene::Exterior;
                if(outdoor) {
                    setOutdoorView(Door::outsideReturn,casinoTravelSmoke ? glm::vec3(0,0,-1):glm::vec3(0,0,1));
                } else {
                    walk.eye=CasinoLayout::lobbySpawn+glm::vec3(0,Door::eyeHeight,0);
                    walk.velocity={};
                    walk.roomTravel=nullptr;
                    camera.position=walk.eye;
                    camera.yaw=casinoTravelSmoke ? 90.f : -90.f;
                    camera.pitch=0.f;
                    camera.updateVectors();
                    exteriorLook.hide();
                    interiorLighting.setEnabled(true);
                    engine->setAmbientLightStrength(.42f);
                    window.setTitle("Poker3D | White House Grand Palace");
                }
                cameraOffset={0,Door::eyeHeight,0};
                footsteps.reset();
                zoomInput.cancel();
                engine->update(false); // drain old-frame mouse deltas before the new avatar viewpoint
                if(window.getWindow()!=native || seated)
                    throw std::runtime_error("Door handoff replaced the window or seated the local avatar.");
                if(casinoTravelSmoke && (vitals.health()!=healthBeforeDoor || vitals.stamina()!=staminaBeforeDoor ||
                   vitals.health()!=77.f || vitals.stamina()>=Poker3D::PlayerVitals::maximum))
                    throw std::runtime_error("Door handoff unexpectedly reset player vitals.");
            }
            if(!useDoor) doorSuppressUntilRelease=false;
            else if(doorInputAllowed && (lookAtDoor || doorTravel.busy())) doorSuppressUntilRelease=true;
            const bool doorOwnsE=casinoTravel && (doorSuppressUntilRelease || doorWasBusy || doorTravel.busy());
            const bool doorLocksMovement=casinoTravel && (doorWasBusy || doorTravel.busy());
            const bool inside= !outdoor;
            Poker3D::CasinoExteriorBounds::applyViewRange(*engine,outdoor);
            const bool f2 = cardGuestSmoke ? (frames==1 || frames==3) : rouletteSecondSmoke ? (frames==4 || frames==6)
                                                : !menuBlocks && glfwGetWindowAttrib(native,GLFW_FOCUSED) && glfwGetKey(native,GLFW_KEY_F2)==GLFW_PRESS;
            if(f2 && !wasF2) {
                showInteractionBounds=!showInteractionBounds;
                if(!showInteractionBounds) clearWires();
            }
            if(chessWalkSmoke) {
                if(chairColliders.size()!=chairCount || chairBodies.size()!=chairCount ||
                   walk.chairs.data()!=chairColliders.data()) throw std::runtime_error("Static collider list changed during a frame");
                const auto scenes=engine->getSceneObjectCount();
                if(frames==5) chessWalkFirstCount=scenes;
                if(chessWalkFirstCount && scenes>chessWalkFirstCount+24)
                    throw std::runtime_error("Scene object count drifted while walking");
            }
            if(hasChess) for(int side=0;side<2;++side)
                setWire(chessWires[side],chessSeatWire,showInteractionBounds && inside ?
                    std::optional{chessSeatAt(side)+glm::vec3(0,chessTriggerHalf.y,0)} : std::nullopt);
            for(unsigned table=0;table<Roulette::tableCount;++table)
                for(unsigned chair=0;chair<rouletteSeats.size();++chair)
                    setWire(rouletteSeatWires[table][chair],rouletteSeatWireMesh,
                            showInteractionBounds && casinoInterior && inside ?
                            std::optional{Roulette::localToWorld(rouletteSeats[chair],table)+glm::vec3(0,rouletteSeatWireHalf.y,0)} :
                            std::nullopt);
            for(unsigned t=0;t<cardTableCopies;++t) {
                for(unsigned seat=0;seat<blackjackChairFeet.size();++seat)
                    setWire(newCardSeatWires[t*2u+1u][seat],cardSeatWireMesh,
                        blackjackPhysical && showInteractionBounds && inside ? std::optional{
                            CasinoLayout::cardTableOrigin(1,t)+blackjackChairFeet[seat]+glm::vec3(0,cardSeatWireHalf.y,0)}
                            : std::nullopt);
#ifdef POKER3D_SCREEN_SPRITES
                for(unsigned seat=0;seat<Poker3D::BaccaratGame::seats.size();++seat)
                    setWire(newCardSeatWires[t*2u][seat],cardSeatWireMesh,
                        baccaratChairsEnabled && showInteractionBounds && inside ? std::optional{
                            CasinoLayout::cardTableOrigin(0,t)+Poker3D::BaccaratGame::seats[seat]+glm::vec3(0,cardSeatWireHalf.y,0)}
                            : std::nullopt);
#endif
            }
#ifdef POKER3D_STEAM_PLAYTEST
            if(cardGuestSmoke && frames<=3 && frames!=2) {
                const bool expected=frames==1;
                for(const auto& cluster:newCardSeatWires) for(const auto& wire:cluster)
                    if(bool(wire)!=expected) throw std::runtime_error("Four-card F2 toggle diverged from the registered chairs.");
                wireCardChecks[frames==0?0:frames==1?1:2]=true;
            }
#endif
            if(rouletteSecondSmoke && frames>=3 && frames<=6 && frames!=5) {
                const auto expected=frames==4;
                for(unsigned table=0;table<Roulette::tableCount;++table)
                    for(unsigned chair=0;chair<rouletteSeats.size();++chair) {
                        const auto& wire=rouletteSeatWires[table][chair];
                        const auto center=Roulette::localToWorld(rouletteSeats[chair],table)+glm::vec3(0,rouletteSeatWireHalf.y,0);
                        if(wire.has_value()!=expected || (wire && glm::length(wire->getPosition()-center)>.001f))
                            throw std::runtime_error("F2 roulette chair bounds did not toggle at both table origins");
                    }
                ++rouletteWireSmokeSteps;
            }
            wasF2 = f2;
            // Preserve player-ear distance in third person; pan against the listening direction.
            jukebox.setListener(walk.eye,camera.forward,inside,casinoInterior);
#ifdef POKER3D_STEAM_PLAYTEST
            if(inRoom && steamRoom && steamRoom->isHost()) {
                for(unsigned peer=1;peer<sentJukeboxRevisions.size();++peer) {
                    auto& sent=sentJukeboxRevisions[peer];
                    if(!steamRoom->peerReady(peer)){sent={};continue;}
                    for(unsigned side=0;side<Poker3D::JukeboxRoom::sources;++side) {
                        const auto state=jukebox.roomState(side);
                        if(sent[side]!=state.revision && steamRoom->sendTableState(peer,Poker3D::JukeboxRoom::encode(state)))
                            sent[side]=state.revision;
                    }
                }
            }
#endif
#ifdef POKER3D_SCREEN_HUD
            if(casinoTravel)
                roomHud.set("casino.door", doorTravel.busy() ? "Changing areas..." :
                    lookAtDoor && doorInputAllowed ? (outdoor?"E: Enter casino":"E: Outside") :
                    outdoor && doorInputAllowed ?
                        Entrance::doorWaypoint(Entrance::authoredExterior,walk.eye-Door::outsideOrigin,camera.forward) : "",
                    Caldera::Engine::HudAnchor::Center,0.f,100.f);
#endif

#ifdef POKER3D_STEAM_PLAYTEST
            if(cardTableRoom && steamRoom && inRoom) cardTableRoom->update();
            if(chessRoom && steamRoom && inRoom) chessRoom->update();
            if(slotRoom && steamRoom && inRoom) slotRoom->update();
#endif
#ifdef POKER3D_STEAM_PLAYTEST
            // Common network cat simulation. Local pet input stays in the
            // walking branch; seated slot UI still advances and broadcasts the
            // room-owned cat and every remote disturbance exactly once.
            const auto prepareNetworkCat=[&] {
                if(!steamRoom)return false;
                const bool host=steamRoom->isHost();
                if(!onlineCatStarted && (host || catReplica.ready)) {
                    if(!cat) cat=std::make_unique<Poker3D::CatNpc>(*engine,false);
                    else cat->behavior=Poker3D::CatBehavior(false,std::random_device{}());
                    onlineCatStarted=true;
                }
                if(onlineCatStarted && !host)catReplica.tick(glm::clamp(dt,0.f,.05f));
                return onlineCatStarted;
            };
            const auto tickNetworkCat=[&](bool localDisturbed) {
                if(!steamRoom || !onlineCatStarted)return;
                using namespace Poker3D::Net;
                const bool host=steamRoom->isHost();
                auto& npc=cat->behavior;
                const float step=glm::clamp(dt,0.f,.05f);
                if(host) {
                    bool disturbed=localDisturbed;
                    for(unsigned i=1;i<capacity;++i) {
                        const auto& p=steamRoom->poses()[i];
                        if(steamRoom->peerReady(i) && p.active && p.motion!=static_cast<unsigned>(Poker3D::Motion::Idle) &&
                           p.motion!=static_cast<unsigned>(Poker3D::Motion::Sit) &&
                           glm::distance(glm::vec2(p.x,p.z),glm::vec2(npc.position.x,npc.position.z))<.28f)
                            disturbed=true;
                    }
                    if(npc.table() && onlineViews[0] && onlineViews[0]->chipNear(npc.position+glm::vec3(-.15f,0.f,.04f)))
                        disturbed=true;
                    if(onlineSnapshot && onlineSnapshot->street==Poker3D::Street::Complete && onlineSnapshot->handId!=lastCatHand) {
                        lastCatHand=onlineSnapshot->handId;
                        if(Poker3D::catBadBeat(hostTable.completedGame())) npc.laugh();
                    }
                    npc.tick(step,hostTable.active(),disturbed);
                    if((catBroadcast-=step)<=0.f) {
                        const auto packet=encodeCat(catFrame(npc,catPetter,catPetEvent));
                        for(unsigned i=1;i<capacity;++i)
                            if(steamRoom->peerReady(i)) steamRoom->sendTableState(i,packet);
                        catBroadcast=.05f;
                    }
                    cat->drawPose();
                } else {
                    const auto f=catReplica.sample();
                    if(auto pet=catReplica.takePet(); pet &&
                       (pet->petter==localSlot || steamRoom->poses()[pet->petter].active))
                        avatars.pet(pet->petter,pet->petPoint());
                    cat->drawPose(f.pos,f.yaw,f.motion,f.phase);
                }
            };
#endif
            bool rouletteWalletBusy=false;
#ifdef POKER3D_SCREEN_HUD
            bool onlineRoulette=false;
            std::array<Presentation::Stakes,Roulette::tableCount> rouletteAllStakes{};
            std::array<Round::Snapshot,Roulette::tableCount> rouletteAllViews{};
            std::array<bool,Roulette::tableCount> rouletteBusyByTable{};
#ifdef POKER3D_STEAM_PLAYTEST
            onlineRoulette=casinoInterior && steamRoom && !holdem && localSlot<Poker3D::Net::capacity;
            if(onlineRoulette && steamRoom->isHost()) syncOnlineSeats();
            if(onlineRoulette) for(unsigned t=0;t<rouletteNet.size();++t) {
                auto& station=rouletteNet[t];
                auto& localRoulette=station.state;
                auto& rouletteStakes=rouletteAllStakes[t];
                auto& rouletteBall=rouletteModels[t].ball;
                auto& rouletteRotor=rouletteModels[t].rotor;
                if(steamRoom->isHost()) {
                auto& netRound=station.round;
                auto& netWheel=station.wheel;
                auto& rouletteGate=station.gate;
                const auto time=netClock();
                auto state=netRound.snapshot(time);
                const bool occupied=std::any_of(rouletteGate.occupied().begin(),rouletteGate.occupied().end(),
                    [](auto seat){return seat!=RW::noSeat;});
                if(state.phase==Round::Phase::Idle && occupied) netRound.open(time);
                if(state.phase==Round::Phase::Result && time>=station.resultUntil) {
                    netRound.resetResult();
                    if(occupied) netRound.open(time);
                }
                if(netRound.tick(time)) netWheel.start(std::generate_canonical<double,32>(rouletteRandom)*Wheel::tau);
                state=netRound.snapshot(time);
                if(state.phase==Round::Phase::Spinning) {
                    netWheel.advance(double(dt));
                    if(const auto pocket=netWheel.frame().pocket) {
                        std::array<Round::Wallet,Round::SeatCount> wallets{};
                        for(unsigned peer=0;peer<wallets.size();++peer) wallets[peer]=netWallet(peer);
                        if(netRound.settle(*pocket,wallets)) {
                            station.resultUntil=time+5000;
                            state=netRound.snapshot(time);
                            station.history.append(state);
                            const auto reward=++roomReward;
                            for(unsigned peer=0;peer<wallets.size();++peer)
                                if(state.staked[peer] && rouletteGate.creditAllowed(peer) && steamRoom->peerReady(peer)) {
                                    setNetChips(peer,wallets[peer]);
                                    onlineItems.award(*steamRoom,peer,reward,state.awards[peer].chips>0);
                                }
                        }
                    }
                }
                rouletteGate.advance(state);
                const auto w=netWheel.frame();
                const auto make=[&](unsigned peer) {
                    return RW::makeState(++station.serial,peer,state,netRound,rouletteGate,netWallet(peer),
                        {w.ballLocal.x,w.ballLocal.y,w.ballLocal.z,w.rotorYaw},station.history.pockets(),t);
                };
                localRoulette=make(0);
                if(time>=station.sendAt) {
                    station.sendAt=time+70;
                    for(unsigned peer=1;peer<Poker3D::Net::capacity;++peer)
                        if(steamRoom->peerReady(peer)) steamRoom->sendTableState(peer,RW::encode(make(peer)));
                }
                } else if(station.replica.current()) localRoulette=*station.replica.current();
                rouletteAllViews[t].phase=localRoulette.phase;
                rouletteAllViews[t].pocket=localRoulette.pocket;
                if(!outdoor && localRoulette.phase!=Round::Phase::Idle) {
                for(unsigned zone=0;zone<localRoulette.own.size();++zone)
                    for(unsigned peer=0;peer<Round::SeatCount;++peer)
                        rouletteStakes[peer][zone]=localRoulette.shownStack(zone,peer);
                }
                if(rouletteBall && rouletteRotor && localRoulette.phase!=Round::Phase::Idle) {
                    const auto elapsed=std::chrono::duration<float>(now-station.received).count();
                    const auto w=steamRoom->isHost()?localRoulette.wheel:station.replica.sample(elapsed/.070f);
                    rouletteBall->setPosition(Roulette::localToWorld(Roulette::wheelMount+glm::vec3(w.x,w.y,w.z),t));
                    rouletteRotor->setRotation({0,w.yaw,0});
                }
                const bool hasStake=std::any_of(localRoulette.own.begin(),localRoulette.own.end(),[](auto n){return n!=0;});
                rouletteBusyByTable[t]=localRoulette.seat[localSlot]<RW::seats ||
                   (hasStake && (localRoulette.phase==Round::Phase::Betting || localRoulette.phase==Round::Phase::Spinning));
                rouletteWalletBusy=rouletteWalletBusy || rouletteBusyByTable[t];
            }
#endif
            const bool soloInventory=holdem && !holdemTogether && !holdemSmoke;
#ifdef POKER3D_STEAM_PLAYTEST
            const bool onlineInventory=!holdem && steamRoom && steamRoom->slot()<Poker3D::Net::capacity;
#else
            constexpr bool onlineInventory=false;
#endif
            static Poker3D::PartyToys::ArmInput popArm;
            static Poker3D::PartyToys::AimPresentation pistolAim;
            bool pistolEquipped=false;
            pistolAim.step(dt);
            const auto aimingFov=[&](bool allowed,float ordinary) {
                const bool gameCursor=glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE &&
                    glfwGetInputMode(native,GLFW_CURSOR)==GLFW_CURSOR_DISABLED;
                const bool sight=pistolAim.update(allowed && pistolEquipped && gameCursor,
                    glfwGetMouseButton(native,GLFW_MOUSE_BUTTON_RIGHT)==GLFW_PRESS);
                if(sight) roomHud.set("party.sights","+",
                    Caldera::Engine::HudAnchor::Center,0.f,0.f);
                else roomHud.remove("party.sights");
                return pistolEquipped ? pistolAim.fov(ordinary,sight) : zoomInput.update(allowed,ordinary);
            };
            constexpr float ordinaryCardFov=Caldera::Engine::Engine::defaultViewFieldOfView;
            const auto drawCardRoom=[&](float fov) {
                if(fov==ordinaryCardFov) engine->draw();
                else engine->drawWithViewFieldOfView(fov);
            };
            static Poker3D::PartyToys partyToys;
            static Poker3D::PrizeSession::InstanceId soloHeldPop{};
            static Poker3D::PartyToys::Tick soloStarted{};
            const auto tickInventory=[&](bool inventoryAllowed,bool allowClosedGameplay=true,
                std::optional<Poker3D::InventoryMenu::FixtureInput> fixture={},bool compactPoker=false) {
                Poker3D::InventoryBalances inventoryBalances;
#ifdef POKER3D_STEAM_PLAYTEST
                if(onlineInventory) {
                    const auto cash=steamRoom->isHost()?hostTable.cashierState(0):onlineWallet;
                    if(cash) { inventoryBalances.money=cash->money; inventoryBalances.chips=cash->chips; }
                    inventoryBalances.tickets=onlineItems.syncedTickets();
                } else
#endif
                if(soloInventory)
                    inventoryBalances={wallet.cash(0),holdem->localStack(),holdem->soloPrizes().tickets()};
                inventory.setStats({static_cast<int>(std::lround(vitals.health())),
                                    static_cast<int>(std::lround(vitals.stamina()))},inventoryBalances);
#ifdef POKER3D_SCREEN_HUD
                if(menus.active()) {
                    inventory.hide(native);
                    return Poker3D::InventoryMenu::Result{};
                }
#endif
                auto inventoryFrame=
    #ifdef POKER3D_STEAM_PLAYTEST
                    onlineInventory ? inventory.tick(native,&onlineItems,inventoryAllowed,now,allowClosedGameplay,fixture) :
    #endif
                    inventory.tick(native,soloInventory ? &holdem->soloPrizes():nullptr,inventoryAllowed,now,allowClosedGameplay,fixture);
                walletHud.suppress(inventory.drawCompactStats(Poker3D::HudViewport(native),compactPoker) || inventory.statsVisible());
                if(inventory.statsVisible()) vitalsHud.clear();
                if(inside && inventoryFrame.primaryAction==Poker3D::ItemAction::Squeak) {
    #ifdef POKER3D_STEAM_PLAYTEST
                    if(onlineInventory) onlineItems.useHeld();
                    else
    #endif
                        playHeldDuck(glm::vec3(avatars.hostHeldItemSocket()[3]),walk.eye-glm::vec3(0,.35f,0));
                }
                const auto tick=static_cast<Poker3D::PartyToys::Tick>(std::chrono::duration_cast<std::chrono::milliseconds>(
                    now.time_since_epoch()).count());
                const bool started=inventoryFrame.primaryAction==Poker3D::ItemAction::Grenade;
                if(started) {
                    inventoryFrame.primaryAction=Poker3D::ItemAction::None;
                    if(inside && soloInventory && !soloHeldPop) {
                        const auto& items=holdem->soloPrizes().inventory();
                        constexpr auto player=Poker3D::SoloPrizes::localPlayer;
                        if(const auto slot=items.selectedSlot(player))
                            if(const auto id=items.hotbarId(player,*slot)) {soloHeldPop=*id;soloStarted=tick;}
                    }
#ifdef POKER3D_STEAM_PLAYTEST
                    if(inside && onlineInventory) onlineItems.armToy();
#endif
                }
                if(soloInventory && soloHeldPop && tick>=soloStarted+Poker3D::PartyToys::cookTime) {
                    if(holdem->soloPrizes().itemAuthority().consumeOwned(Poker3D::SoloPrizes::localPlayer,soloHeldPop))
                    {
                        partyFx.explosion(walk.eye-glm::vec3(0.f,.25f,0.f));
                        partyToys.popHeld(0,[&](unsigned,unsigned hp){vitals.syncHealth(hp);avatars.playItemHit(0,seated);});
                    }
                    soloHeldPop=0;
                }
                Poker3D::ItemAction heldToy=Poker3D::ItemAction::None;
                if(soloInventory) heldToy=holdem->soloPrizes().inventory().heldAction(Poker3D::SoloPrizes::localPlayer);
#ifdef POKER3D_STEAM_PLAYTEST
                if(onlineInventory) heldToy=onlineItems.heldAction(0);
#endif
                pistolEquipped=heldToy==Poker3D::ItemAction::Pistol;
                const bool eligible=inside && inventoryAllowed && allowClosedGameplay && !inventory.active() &&
                    heldToy==Poker3D::ItemAction::Grenade && glfwGetWindowAttrib(native,GLFW_FOCUSED);
                if(popArm.update(tick,eligible,started,glfwGetMouseButton(native,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS))
                    inventoryFrame.primaryAction=Poker3D::ItemAction::Grenade;
                if(popArm.arming())
                    roomHud.set("party.arm","Hold then release: Grenade",Caldera::Engine::HudAnchor::Center,0.f,112.f);
                else roomHud.remove("party.arm");
#ifdef POKER3D_STEAM_PLAYTEST
                if(inside && onlineInventory && (inventoryFrame.primaryAction==Poker3D::ItemAction::Pistol ||
                    inventoryFrame.primaryAction==Poker3D::ItemAction::Grenade))
                    onlineItems.useToy(inventoryFrame.primaryAction,camera.forward);
#endif
                if(inside && inventoryFrame.primaryAction==Poker3D::ItemAction::Pistol)
                    pistolAim.kick();
                using IA=Poker3D::ItemAction;
                const auto action=inventoryFrame.primaryAction;
                if(inside && (action==IA::Unpack || action==IA::Novelty || action==IA::Confetti || action==IA::Spray)) {
#ifdef POKER3D_STEAM_PLAYTEST
                    if(onlineInventory) onlineItems.useHeld();
                    else
#endif
                    if(soloInventory) {
                        auto& items=holdem->soloPrizes().itemAuthority();
                        constexpr auto actor=Poker3D::SoloPrizes::localPlayer;
                        const auto at=glm::vec3(avatars.hostHeldItemSocket()[3]);
                        if(action==IA::Unpack) items.unpackHeld(actor);
                        else if(action==IA::Confetti) {if(items.releaseHeld(actor)) partyFx.confetti(at);}
                        else if(action==IA::Spray) partyFx.puff(at+camera.forward*.30f);
                        else if(const auto* prop=items.held(actor);prop &&
                                Poker3D::PrizeCatalog::isCushion(Poker3D::PrizeCatalog::kind(prop->sku)))
                            showPrizeGag();
                        else playHeldDuck(at,walk.eye-glm::vec3(0,.35f,0));
                    }
                }
                return inventoryFrame;
            };
            const bool throwDown=glfwGetKey(native,GLFW_KEY_G)==GLFW_PRESS;
            const bool throwEdge=throwDown && !throwWasDown;
            throwWasDown=throwDown;
            const auto throwItem=[&](glm::vec3 hands,bool sitting) {
#ifdef POKER3D_STEAM_PLAYTEST
                if(onlineInventory) {onlineItems.throwHeld(camera.forward);return;}
#endif
                if(!soloInventory) return;
                constexpr auto player=Poker3D::SoloPrizes::localPlayer;
                auto& items=holdem->soloPrizes().itemAuthority();
                if(!items.held(player) || items.heldAction(player)==Poker3D::ItemAction::Grenade) return;
                ensureItemMesh();
                if(worldItems.throwHeld(items,player,hands,camera.forward,halfWidth,halfDepth,itemMesh))
                    avatars.playItemThrow(0,sitting);
            };
            // Render-path independent simulation: timers and launched items continue
            // while seated or while a game/inventory overlay owns the controls.
            const auto advanceSoloSeatItems=[&](const Poker3D::InventoryMenu::Result& inventoryFrame,
                                               bool allowActions,glm::vec3 itemEye,bool sitting) {
            static Poker3D::PrizeSession::InstanceId soloPop{};
            if(soloPop) {
                if(const auto at=worldItems.grenadePosition(soloPop)) partyToys.moveGrenade(0,*at);
                else {soloPop=0;partyToys.cancel(0);}
            }
            if(!inside) roomHud.remove("party.toys");
            if(!soloInventory || !inside) {
                if(!soloInventory) {partyToys={};soloHeldPop=0;}
                if(soloPop) {worldItems.removeGrenade(soloPop);soloPop=0;}
            }
            if(soloInventory) {
                std::array<Poker3D::SoloDuckImpact::AvatarTarget,4> targets{};
                const auto& people=holdem->roster();
                for(unsigned slot=1;slot<targets.size();++slot) {
                    const auto& pose=people[slot];
                    targets[slot]={{pose.x,pose.y,pose.z},pose.active,
                                   pose.motion==static_cast<unsigned>(Poker3D::Motion::Sit)};
                }
                Poker3D::PartyToys::Targets partyTargets{};
                for(unsigned i=1;i<partyTargets.size();++i)
                    partyTargets[i]={targets[i].feet+glm::vec3(0.f,targets[i].seated?.93f:1.f,0.f),targets[i].active};
                const auto ms=static_cast<Poker3D::PartyToys::Tick>(std::chrono::duration_cast<std::chrono::milliseconds>(
                    now.time_since_epoch()).count());
                const auto toyHit=[&](unsigned slot,unsigned hp) {
                    avatars.playItemHit(slot,targets[slot].seated);
                    roomHud.set("party.toys","Player "+std::to_string(slot+1)+" HP: "+std::to_string(hp),
                                Caldera::Engine::HudAnchor::BottomLeft,24.f,-150.f);
                };
                if(inside && allowActions) {
                    if(inventoryFrame.primaryAction==Poker3D::ItemAction::Pistol) {
                        if(partyToys.fire(0,ms,camera.position,camera.forward,partyTargets,toyHit,
                            [&](glm::vec3 from,glm::vec3 dir,float reach) {
                                return Poker3D::PartyCover::blocked(from,dir,reach,casinoInterior);
                            })) {
                            const auto pop=camera.position+camera.forward*.55f+camera.right*.14f-glm::vec3(0.f,.19f,0.f);
                            partyFx.muzzle(pop);
                            playPistolPop(pop);
                        }
                    } else if(inventoryFrame.primaryAction==Poker3D::ItemAction::Grenade) {
                        auto& items=holdem->soloPrizes().itemAuthority();
                        constexpr auto player=Poker3D::SoloPrizes::localPlayer;
                        const auto selected=items.selectedSlot(player);
                        if(selected && soloHeldPop && ms<soloStarted+Poker3D::PartyToys::cookTime &&
                           items.hotbarId(player,*selected)==soloHeldPop && partyToys.tossGrenade(0,soloStarted,itemEye)) {
                            const auto id=items.hotbarId(player,*selected);
                            ensureItemMesh();
                            if(id && worldItems.throwHeld(items,player,itemEye-glm::vec3(0.f,.22f,0.f),
                                                          camera.forward,halfWidth,halfDepth,itemMesh)) {
                                soloPop=*id;soloHeldPop=0;avatars.playItemThrow(0,sitting);
                            } else partyToys.cancel(0);
                        }
                    }
                }
                if(inside) {
                    partyToys.step(ms,partyTargets,[&](unsigned,unsigned target,unsigned hp){toyHit(target,hp);},
                        [&](unsigned){
                            if(const auto at=worldItems.grenadePosition(soloPop)) partyFx.explosion(*at);
                            worldItems.removeGrenade(soloPop);soloPop=0;
                        });
                }
                worldItems.stepSoloDuckImpacts(targets,[&](unsigned slot,bool sitting) {
                    avatars.playItemHit(slot,sitting);
                });
            }
            };
            const auto serviceSeatedItems=[&](const Poker3D::InventoryMenu::Result& input,
                                             bool allowActions, glm::vec3 feet) {
                const auto hands=feet+glm::vec3(0.f,1.10f,0.f);
                if(inside && allowActions && throwEdge) throwItem(hands,true);
                advanceSoloSeatItems(input,allowActions,feet+glm::vec3(0.f,1.23f,0.f),true);
#ifdef POKER3D_STEAM_PLAYTEST
                if(onlineInventory) {
                    if(steamRoom->isHost()) ensureItemMesh();
                    onlineItems.tick(*steamRoom,worldItems,dt,halfWidth,halfDepth,itemMesh,
                        Stations::nearest(casinoInterior,Stations::Prize,feet),onlineItemCue);
                    if(steamRoom->isHost()) {
                        std::array<Poker3D::SoloDuckImpact::AvatarTarget,Poker3D::Net::capacity> targets{};
                        for(unsigned slot=0;slot<targets.size();++slot) {
                            const auto& p=steamRoom->poses()[slot];
                            const auto tag=steamRoom->seatTagFor(slot);
                            const auto table=Poker3D::TableSeatWire::table(tag), stool=Poker3D::TableSeatWire::stool(tag);
                            const bool poker=table<tableCount && stool<seats.size();
                            targets[slot]={poker?tableLayouts[table].seat(stool).anchor:glm::vec3(p.x,p.y,p.z),
                                p.active && p.scene!=Poker3D::Net::PoseScene::Exterior,
                                poker || p.motion==static_cast<std::uint8_t>(Poker3D::Motion::Sit)};
                        }
                        onlineItems.stepDuckImpacts(*steamRoom,worldItems,targets,
                            Poker3D::SoloWorldItems::half,onlineItemCue,halfWidth,halfDepth,walk.secondTable);
                    }
                    drawReplicatedItems(inside && !steamRoom->isHost());
                }
#endif
            };
            const bool actualRound=!rouletteSmoke || rouletteRoundSmoke;
            const auto elapsedRoulette=std::chrono::duration_cast<std::chrono::milliseconds>(now-rouletteStartTime).count();
            const auto roundClock=rouletteRoundSmoke?Round::ClockMs(frames)*100:
                static_cast<Round::ClockMs>(std::max<int64_t>(0,elapsedRoulette));
            const auto getWallet=[&] {return Round::Wallet{
                static_cast<uint32_t>(std::max(0,holdem->localStack())),
                static_cast<uint32_t>(std::max(0,holdem->soloPrizes().tickets()))};};
            const auto applyWallet=[&](const Round::Wallet& w) {
                const auto limit=static_cast<uint32_t>(std::numeric_limits<int>::max());
                if(w.chips>limit || w.tickets>limit) throw std::runtime_error("Roulette wallet overflow");
                holdem->applyRouletteBalance(static_cast<int>(w.chips),static_cast<int>(w.tickets));
            };
            if(casinoInterior && holdem && !holdemSmoke && !casinoTravelSmoke && actualRound) for(unsigned t=0;t<rouletteSolo.size();++t) {
                auto& station=rouletteSolo[t];
                auto& rouletteRound=station.round;
                auto& rouletteSim=station.wheel;
                auto& rouletteStakes=rouletteAllStakes[t];
                auto& rouletteBall=rouletteModels[t].ball;
                auto& rouletteRotor=rouletteModels[t].rotor;
                const bool occupied=rouletteSeat>=0 && rouletteTable==t;
                if(rouletteRound.snapshot(roundClock).phase==Round::Phase::Result && roundClock>=station.resultUntil) {
                    rouletteRound.resetResult();
                    if(occupied) rouletteRound.open(roundClock);
                }
                if(rouletteRound.tick(roundClock))
                    rouletteSim.start(std::generate_canonical<double,32>(rouletteRandom)*Wheel::tau);
                const auto phase=rouletteRound.snapshot(roundClock).phase;
                if(phase==Round::Phase::Spinning) {
                    rouletteSim.advance(rouletteRoundSmoke?.10:double(dt));
                    if(const auto pocket=rouletteSim.frame().pocket) {
                        std::array<Round::Wallet,Round::SeatCount> wallets{};
                        wallets[0]=getWallet();
                        if(!rouletteRound.settle(*pocket,wallets))
                            throw std::runtime_error("Verified wheel result could not settle");
                        station.resultUntil=roundClock+5000;
                        applyWallet(wallets[0]);
                        const auto result=rouletteRound.snapshot(roundClock);
                        station.history.append(result);
                        rouletteRoundVerified=result.staked[0]==1 && result.awards[0].tickets>=1 && result.pocket!=Round::noPocket &&
                            (!rouletteAwaySmoke || rouletteSeat<0) && getWallet().chips==wallets[0].chips &&
                            getWallet().tickets==wallets[0].tickets;
                        std::cout<<"Roulette "<<(t+1)<<" landed "<<*pocket<<"; settlement applied once"
                                 <<(rouletteSeat<0?" while bettor was away.":".")<<"\n";
                    }
                }
                rouletteAllViews[t]=rouletteRound.snapshot(roundClock);
                rouletteBusyByTable[t]=rouletteAllViews[t].staked[0] &&
                    (rouletteAllViews[t].phase==Round::Phase::Betting || rouletteAllViews[t].phase==Round::Phase::Spinning);
                rouletteWalletBusy=rouletteWalletBusy || rouletteBusyByTable[t];
                if(!outdoor) {
                    for(unsigned z=0;z<rouletteStakes[0].size();++z)
                        rouletteStakes[0][z]=rouletteRound.zoneChipStack(0,z);
                    if((phase==Round::Phase::Spinning || phase==Round::Phase::Result) && rouletteBall && rouletteRotor) {
                        const auto w=rouletteSim.frame();
                        rouletteBall->setPosition(Roulette::localToWorld(Roulette::wheelMount+w.ballLocal,t));
                        rouletteRotor->setRotation({0,w.rotorYaw,0});
                    }
                }
            }
            if(casinoInterior) for(unsigned t=0;t<Roulette::tableCount;++t) {
                rouletteChipViews[t].update(*engine,rouletteAllStakes[t],t);
                const auto& v=rouletteAllViews[t];
                rouletteWinnerViews[t].update(*engine,outdoor?Round::Phase::Idle:v.phase,v.pocket,t);
            }
#ifdef POKER3D_SCREEN_HUD
            // Local cabinet controls own all interaction edges while the
            // admitted player stands at the machine. Visual camera never moves
            // their accepted physical root or claims a poker/card chair.
            const bool rawSlotE=glfwGetKey(native,GLFW_KEY_E)==GLFW_PRESS;
            const bool rawSlotSpace=glfwGetKey(native,GLFW_KEY_SPACE)==GLFW_PRESS;
            const bool rawSlotUp=glfwGetKey(native,GLFW_KEY_UP)==GLFW_PRESS;
            const bool rawSlotDown=glfwGetKey(native,GLFW_KEY_DOWN)==GLFW_PRESS;
            const bool rawSlotMouse=glfwGetMouseButton(native,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS;
            const bool rawSlotMax=glfwGetKey(native,GLFW_KEY_M)==GLFW_PRESS;
            const bool rawSlotPay=glfwGetKey(native,GLFW_KEY_P)==GLFW_PRESS;
            const bool slotE=rawSlotE&&!slotEWas,slotSpace=rawSlotSpace&&!slotSpaceWas;
            const bool slotUp=rawSlotUp&&!slotUpWas,slotDown=rawSlotDown&&!slotDownWas,slotClick=rawSlotMouse&&!slotMouseWas;
            const bool slotMax=rawSlotMax&&!slotMaxWas,slotPay=rawSlotPay&&!slotPayWas;
            slotEWas=rawSlotE;slotSpaceWas=rawSlotSpace;slotUpWas=rawSlotUp;slotDownWas=rawSlotDown;slotMouseWas=rawSlotMouse;
            slotMaxWas=rawSlotMax;slotPayWas=rawSlotPay;
            const auto slotTime=slotClock();
            const auto slotFeet=walk.eye-glm::vec3(0.f,1.464f,0.f);
            const bool localCardEscrow=(blackjack.round.phase()==Poker3D::BlackjackRound::Phase::Playing)
#ifdef POKER3D_SCREEN_SPRITES
                || (baccaratGame && !baccaratGame->table().paid() &&
                    std::any_of(baccaratGame->table().stakes().begin(),baccaratGame->table().stakes().end(),[](int n){return n>0;}))
#endif
                ;
            const bool slotSoloAvailable=Slot::Cabinet::enabled && casinoInterior && soloInventory && holdem &&
                !holdem->handActive() && !rouletteWalletBusy && rouletteSeat<0 &&
                !blackjack.seated && !localCardEscrow && !chessOwn && !chessPending
#ifdef POKER3D_SCREEN_SPRITES
                && !(baccaratGame && baccaratGame->active())
#endif
                ;
            const auto localPermit=[&](unsigned p,unsigned id) {
                return p==0 && slotSoloAvailable && inside && !doorOwnsE && !seated &&
                    jump.canSit() && Slot::Cabinet::approachNear(id,slotFeet);
            };
            const auto refreshSoloSlots=[&] {
                if(!Slot::Cabinet::enabled || !soloInventory || !holdem) return;
                if(!soloSlots.generation(0)) soloSlots.connect(0);
                if(const auto own=soloSlots.seat(0);own && !localPermit(0,*own)) soloSlots.stand(0);
                soloSlots.update(slotTime);
                for(unsigned id=0;id<Slot::machineCount;++id) if(const auto state=soloSlots.snapshot(0,id,slotTime)) {
                    if(!soloSlotView.view(id) || soloSlotView.view(id)->revision!=state->revision)
                        soloSlotView.accept(0,*state);
                }
            };
            refreshSoloSlots();
            if(Slot::Cabinet::enabled) for(unsigned id=0;id<Slot::machineCount;++id) {
                const auto& state=slotView(id);
                if(!state) continue;
                if(slotPresentRevision[id]!=state->revision) {
                    slotPresentRevision[id]=state->revision;
                    slotPresentSince[id]=slotTime;
                }
                if(state->phase==Slot::Phase::Result && state->hasResult)slotLastReels[id]=state->reels;
                const float progress=state->phase==Slot::Phase::Spinning ?
                    std::clamp(float(Slot::spinMs-state->ms+slotTime-slotPresentSince[id])/float(Slot::spinMs),0.f,1.f):1.f;
                Slot::Cabinet::present(id,state->phase,slotLastReels[id],progress);
            }
            const auto slotRequest=[&](unsigned id,Slot::Action action,unsigned stake=0) {
#ifdef POKER3D_STEAM_PLAYTEST
                if(slotRoom) {
                    const bool sent=slotRoom->request(id,action,stake);
                    if(steamRoom && steamRoom->isHost()) slotRoom->update();
                    return sent;
                }
                if(steamRoom) return false;
#endif
                if(!slotSoloAvailable && action!=Slot::Action::Leave)return false;
                const auto intent=soloSlotView.intent(id,action,stake);
                if(!intent || !holdem)return false;
                const auto result=soloSlots.consume(0,*intent,slotTime,localPermit,
                    [&](unsigned p,Slot::Serial g)->std::optional<int> {
                        if(p!=0 || g!=soloSlots.generation(0) || !slotSoloAvailable) return {};
                        return holdem->localStack();
                    },[&](unsigned p,Slot::Serial g,int before,int next) {
                        if(p!=0 || g!=soloSlots.generation(0) || !slotSoloAvailable ||
                           holdem->localStack()!=before || next<0 || next>Slot::cap) return false;
                        holdem->applyRouletteBalance(next,holdem->soloPrizes().tickets());
                        return holdem->localStack()==next;
                    },[&]{return Slot::draw(soloSlotRandom);});
                refreshSoloSlots();
                return result==Slot::Result::Applied;
            };
            auto slotOwn=slotOwnSeat();
            const bool slotModalFree=!menuBlocks && !inventory.active() && !cashier.active() &&
                !prizeBooth.active() && !jukebox.active();
            if(!slotModalFree && slotClaimPending) {
                slotAbandonedClaim=slotClaimPending;slotClaimPending.reset();slotCancelClaim=false;
            }
            if(!slotModalFree && slotOwn && !slotLeavePending) {
                slotAbandonedClaim=slotOwn;
                if(slotRequest(*slotOwn,Slot::Action::Leave)) {
                    slotLeavePending=slotOwn;slotLeaveUntil=slotTime+3000;
                }
            }
            if(!inside) {
                closeSlotPaytable();clearSlotControls();
                slotClaimPending.reset();slotLeavePending.reset();slotHeldBalance.reset();slotSpinRound.reset();slotRevealRound.reset();
                if(slotSavedCamera) {slotSavedCamera.reset();setGameplayCursor(true);}
            }
            const bool slotFocus=glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE && !menuBlocks && slotModalFree;
            bool onlineSlotEligible=false;
#ifdef POKER3D_STEAM_PLAYTEST
            onlineSlotEligible=slotRoom && steamRoom && onlineInventory && !localPokerHand() &&
                !rouletteWalletBusy && rouletteSeat<0 && !pendingSeat && !localCardPending &&
                !(cardTableRoom && cardTableRoom->seated(localSlot)) && !chessOwn && !chessPending;
#endif
            std::optional<unsigned> slotCandidate;
            if(!slotOwn && !slotClaimPending && !slotLeavePending && inside && !doorOwnsE &&
                Slot::Cabinet::enabled && (slotSoloAvailable || onlineSlotEligible) && slotFocus &&
                !boothWasOpen && !seated && jump.canSit()) {
                if(const auto id=Slot::Cabinet::aim(slotFeet,camera.position,camera.forward)) {
                    const auto& state=slotView(*id);
                    if(state && state->occupant==Slot::noPeer && state->phase==Slot::Phase::Idle)slotCandidate=id;
                }
            }
            if(slotCandidate && slotE) {
                closeSlotPaytable();slotDenomination=0;slotNotice.clear();slotCancelClaim=false;
                if(slotAbandonedClaim==slotCandidate)slotAbandonedClaim.reset();
                if(slotRequest(*slotCandidate,Slot::Action::Claim)) {
                    slotClaimPending=slotCandidate;slotClaimUntil=slotTime+3000;
                } else slotNotice="Cabinet unavailable";
                slotOwn=slotOwnSeat();
            }
            if(slotClaimPending && (escapeEdge || (slotE && !slotCandidate)))slotCancelClaim=true;
            if(slotClaimPending && slotOwn) {
                slotClaimPending.reset();
                if(slotCancelClaim && slotRequest(*slotOwn,Slot::Action::Leave)) {
                    slotLeavePending=slotOwn;slotLeaveUntil=slotTime+3000;
                }
                slotCancelClaim=false;
            } else if(slotClaimPending && slotTime>=slotClaimUntil) {
                // If a reliable claim arrives after the display timeout, return
                // that abandoned cabinet automatically rather than surprising
                // the player with a late modal or an ownerless role lock.
                slotAbandonedClaim=slotClaimPending;
                slotClaimPending.reset();slotCancelClaim=false;slotNotice="Cabinet did not confirm";
            }
            if(slotOwn && slotAbandonedClaim==slotOwn && !slotLeavePending) {
                if(slotRequest(*slotOwn,Slot::Action::Leave)) {
                    slotLeavePending=slotOwn;slotLeaveUntil=slotTime+3000;
                }
            }
            if(slotLeavePending && !slotOwn) {
                if(slotAbandonedClaim==slotLeavePending)slotAbandonedClaim.reset();
                slotLeavePending.reset();
            }
            if(slotLeavePending && slotTime>=slotLeaveUntil) {
                slotLeavePending.reset();slotNotice="Leave not confirmed; try again";
            }
            if(slotPaytableMachine && (slotOwn!=slotPaytableMachine || !slotModalFree)) closeSlotPaytable();
            if(slotControlsMachine && (slotOwn!=slotControlsMachine || !slotModalFree))clearSlotControls();
            if((!slotOwn || !slotModalFree) && slotSavedCamera) {
                camera=*slotSavedCamera;slotSavedCamera.reset();if(slotModalFree)setGameplayCursor(true);
                slotSpinRound.reset();slotRevealRound.reset();slotHeldBalance.reset();
            }
            const bool slotOwnInput=inside && slotModalFree && (bool(slotOwn)||bool(slotClaimPending)||bool(slotLeavePending)||(slotCandidate&&slotE));
            if(slotOwnInput) {
                using Mount=Caldera::Engine::HudAnchor;
                constexpr float slotFov=55.f;
                const auto viewport=Poker3D::HudViewport(native);
                const bool slotJustOpened=slotOwn && !slotSavedCamera;
                if(slotJustOpened && !slotLeavePending) {
                    slotSavedCamera=camera;setGameplayCursor(false);
                    aimCardSeat(Slot::Cabinet::closeupEye(*slotOwn),Slot::Cabinet::closeupTarget(*slotOwn));
                }
                std::optional<unsigned> hoveredControl;
                if(slotOwn && slotSavedCamera && slotFocus && viewport.hasPointer()) {
                    double x=0,y=0;glfwGetCursorPos(native,&x,&y);
                    if(x>=0 && y>=0 && x<viewport.logicalWidth && y<viewport.logicalHeight) {
                        const float t=std::tan(glm::radians(slotFov)*.5f);
                        const auto ray=camera.forward+camera.right*(float(2*x/viewport.logicalWidth-1)*t*float(viewport.width)/viewport.height)+
                            camera.up*(float(1-2*y/viewport.logicalHeight)*t);
                        hoveredControl=Slot::Cabinet::pickControl(*slotOwn,camera.position,ray);
                    }
                }
                const auto control=slotClick?hoveredControl:std::nullopt;
                std::optional<int> chips=holdem?std::optional<int>(holdem->localStack()):std::nullopt;
                std::optional<int> money=holdem?std::optional<int>(wallet.cash(0)):std::nullopt;
                std::optional<unsigned> tickets=holdem?std::optional<unsigned>(holdem->soloPrizes().tickets()):std::nullopt;
#ifdef POKER3D_STEAM_PLAYTEST
                if(slotRoom && steamRoom) {
                    const auto current=steamRoom->isHost()?hostTable.cashierState(0):onlineWallet;
                    if(current){chips=current->chips;money=current->money;}
                    tickets=onlineItems.syncedTickets();
                }
#endif
                const auto active=slotOwn?slotOwn:slotClaimPending?slotClaimPending:slotLeavePending;
                auto view=active?slotView(*active):std::nullopt;
                constexpr std::array<int,6> houseStakes{{1,5,10,25,50,100}};
                constexpr std::array<int,4> reserveStakes{{100,500,1000,5000}};
                const bool reserve=active && *active>=Slot::houseMachines;
                const auto count=reserve?reserveStakes.size():houseStakes.size();
                slotDenomination=static_cast<unsigned>(std::min<std::size_t>(slotDenomination,count-1));
                const auto selectedStake=[&](unsigned i){return reserve?reserveStakes[i]:houseStakes[i];};
                // The max selector applies the same conservative worst-case
                // ledger boundary as Host::consume. It does not issue a wager.
                const auto canAfford=[&](int stake) {
                    const auto shown=slotHeldBalance?slotHeldBalance:chips;
                    return active && shown && *shown>=0 && *shown<=Slot::cap && stake<=*shown &&
                           Slot::allowedStake(*active,stake) &&
                           std::int64_t(*shown)-stake+std::int64_t(stake)*Slot::sampleRules.maxReturn()<=Slot::cap;
                };
                if(slotRevealRound && view && view->round!=*slotRevealRound && view->phase!=Slot::Phase::Spinning) {
                    // An authoritative Result (or a later Idle snapshot after
                    // a missed Result) reveals the already-committed balance.
                    slotSpinRound.reset();slotRevealRound.reset();slotHeldBalance.reset();slotNotice.clear();
                } else if(slotSpinRound && slotTime>=slotSpinUntil && (!view || view->phase!=Slot::Phase::Spinning)) {
                    // No receipt packet in v1. Never infer a loss or retry
                    // automatically. Keep the pre-spin display until a
                    // changed round reveals; same-round manual actions remain
                    // host-checked and cannot double-settle.
                    slotSpinRound.reset();slotNotice="Spin not confirmed; may still settle";
                }
                // Exactly one action per edge: physical click wins over
                // concurrent denomination/spin keyboard input; exit is first.
                std::optional<unsigned> action;
                if(escapeEdge || (slotE && !slotCandidate))action=5;
                else if(slotJustOpened) {} // Never spend/select on the same edge as entering.
                else if(slotClick) {if(control && *control<=5)action=*control;}
                else if(slotPay)action=4;
                else if(slotMax)action=3;
                else if(slotUp)action=1;
                else if(slotDown)action=0;
                else if(slotSpace)action=2;
                const bool idleReady=slotOwn && !slotLeavePending && view && view->phase==Slot::Phase::Idle && !slotSpinRound;
                if(slotOwn && !slotLeavePending && slotFocus && action==5u) {
                    // CASH OUT is session exit, never a second wallet credit:
                    // Spin already atomically committed its final net change.
                    if(slotRequest(*slotOwn,Slot::Action::Leave)) {
                        closeSlotPaytable();clearSlotControls();slotLeavePending=slotOwn;slotLeaveUntil=slotTime+3000;
                        slotHeldBalance.reset();slotSpinRound.reset();slotRevealRound.reset();
                    } else slotNotice="Leave not accepted";
                } else if(slotOwn && !slotLeavePending && slotFocus && action==4u && view && !slotSpinRound &&
                          view->phase!=Slot::Phase::Spinning) {
                    if(slotPaytableMachine) closeSlotPaytable();
                    else {
                        slotPaytableMachine=slotOwn;
                        Slot::Cabinet::presentPaytable(*slotOwn,true);
                    }
                    slotNotice.clear();
                } else if(idleReady && slotFocus && !slotPaytableMachine) {
                    if(action==1u) {slotDenomination=static_cast<unsigned>((slotDenomination+1)%count);slotNotice.clear();}
                    else if(action==0u) {slotDenomination=static_cast<unsigned>((slotDenomination+count-1)%count);slotNotice.clear();}
                    else if(action==3u) {
                        std::optional<unsigned> maximum;
                        for(unsigned i=0;i<count;++i)if(canAfford(selectedStake(i)))maximum=i;
                        if(maximum){slotDenomination=*maximum;slotNotice.clear();}
                        else slotNotice="No affordable stake within balance limit";
                    } else if(action==2u) {
                        const int stake=selectedStake(slotDenomination);
                        if(!chips)slotNotice="Wallet syncing";
                        else if(slotHeldBalance.value_or(*chips)<stake)slotNotice="Not enough chips";
                        else if(!canAfford(stake))slotNotice="Balance limit";
                        else {
                            const auto round=view->round;
                            if(slotRequest(*slotOwn,Slot::Action::Spin,static_cast<unsigned>(stake))) {
                                slotSpinRound=round;slotRevealRound=round;slotSpinUntil=slotTime+3000;
                            if(!slotHeldBalance)slotHeldBalance=chips;
                            slotNotice.clear();
                            } else slotNotice="Spin not accepted";
                        }
                    }
                }
                const int stake=selectedStake(slotDenomination);
                if(slotOwn && !slotLeavePending && chips && *chips>=0 && *chips<=Slot::cap) {
                    slotControlsMachine=slotOwn;
                    const bool canPlay=idleReady && !slotPaytableMachine && !slotSpinRound && !slotLeavePending && canAfford(stake);
                    const int shownChips=slotHeldBalance.value_or(*chips);
                    Slot::Cabinet::presentControls(*slotOwn,static_cast<unsigned>(stake),
                        static_cast<unsigned>(shownChips),canPlay);
                }
                // DRINK REQUEST has no input mapping and no service/wallet action.
                if(active)view=slotView(*active);
                std::string resultStatus;
                if(view && view->phase==Slot::Phase::Spinning) resultStatus="Spinning...";
                else if(view && view->phase==Slot::Phase::Result && view->hasResult) {
                    const auto net=static_cast<std::int64_t>(view->gross)-view->stake;
                    resultStatus="Returned "+std::to_string(view->gross)+" | Net "+(net>0?"+":"")+std::to_string(net);
                } else if(slotClaimPending) resultStatus="Waiting for cabinet...";
                else if(slotSpinRound) resultStatus="Waiting for host...";
                roomHud.remove("slots.prompt");
                // Actual cabinet display receives authoritative phase/reels via present().
                // The small status is a chip receipt, not a detached reel panel.
                roomHud.set("slots.reels",resultStatus,Mount::BottomLeft,24.f,-90.f);
                roomHud.set("slots.stake","Stake: "+std::to_string(stake)+" chips",Mount::BottomLeft,24.f,-45.f);
                constexpr std::array<const char*,6> slotControlNames{{"BET -","BET +","SPIN","MAX BET","PAYTABLE","CASH OUT / LEAVE"}};
                std::string slotHint="UP/DOWN stake | SPACE spin | M max | P paytable | E/ESC leave";
                if(hoveredControl && *hoveredControl<slotControlNames.size())
                    slotHint=std::string("Click: ")+slotControlNames[*hoveredControl]+" | E/ESC leave";
                roomHud.set("slots.controls",slotHint,Mount::BottomRight,-24.f,-45.f);
                roomHud.set("slots.notice",slotNotice,Mount::BottomRight,-24.f,-90.f);
                for(const char* k:{"room.cashier","room.prize","room.jukebox","room.cat-pet","inventory.pickup","casino.cards.prompt","chess.prompt","roulette.prompt"})roomHud.remove(k);
                walletHud.suppress(false);
                walletHud.refreshBalances(money,slotHeldBalance?slotHeldBalance:chips,tickets,true);
                wasSeat=rouletteWasE=cashierEWas=chessEWas=blackjackEWas=baccaratWasE=rawSlotE;
#ifdef POKER3D_STEAM_PLAYTEST
                cardEWas=rawSlotE;
                if(slotRoom && steamRoom) {
                    steamRoom->tick(std::clamp(dt,0.f,.1f),{slotFeet.x,slotFeet.y,slotFeet.z,hostYaw,0.f,
                        static_cast<std::uint8_t>(Poker3D::Motion::Idle),true,{},{},{},Poker3D::Net::PoseScene::Interior},
                        [&](unsigned peer){return onlineItems.publicEquipped(*steamRoom,peer);});
                    if(steamRoom->lostHost()) {toTitle("The host left or the connection was lost.");continue;}
                    slotRoom->update();
                    if(steamRoom->isHost()) {
                        syncOnlineSeats();hostTable.updateAutoStart(Poker3D::Phase2::HostTable::Clock::now());
                    }
                    publishTable();
                }
#endif
                // Modal owns local interaction only, not host simulation or
                // already-launched inventory objects. This render branch
                // continues below, so the ordinary walking ticks do not repeat.
                serviceSeatedItems(Poker3D::InventoryMenu::Result{},false,slotFeet);
                if(holdem) {
                    const float step=glm::clamp(dt,0.f,.05f);
                    holdem->tick(step,[](int){return 0.f;},false,false);
                    if(cat) {
                        auto& npc=cat->behavior;
                        const bool hit=npc.table() && holdem->chipNear(npc.position+glm::vec3(-.15f,0.f,.04f));
                        if(holdem->takeCatLaugh())npc.laugh();
                        npc.tick(step,holdem->handActive(),hit);
                        cat->drawPose();
                    }
                }
#ifdef POKER3D_STEAM_PLAYTEST
                if(prepareNetworkCat())tickNetworkCat(false);
#endif
                walk.velocity={};zoomInput.cancel();engine->update(false);
                const Poker3D::Net::Room* visualPoses=holdem?&holdem->roster():nullptr;
#ifdef POKER3D_STEAM_PLAYTEST
                Poker3D::Net::Room slotPoses{};
                if(slotRoom && steamRoom) {
                    slotPoses=steamRoom->poses();
                    for(auto& p:slotPoses)if(p.scene!=Poker3D::Net::PoseScene::Interior)p.active=false;
                    visualPoses=&slotPoses;
                    drawRemoteHeldItems(visualPoses);
                }
#endif
                avatars.advance(std::clamp(dt,0.f,.05f),false,slotFeet,hostYaw,
                    Poker3D::Motion::Idle,0.f,0.f,localSlot,visualPoses);
                roomHud.draw(viewport.width,viewport.height,true);
                avatars.maskLocalBodyInFirstPerson();
                if(slotOwn)engine->drawWithViewFieldOfView(slotFov);else engine->draw();
                ++frames;if(frameLimit && frames>=frameLimit)break;
                paceGameplay(now);continue;
            }
            for(const char* k:{"slots.title","slots.reels","slots.stake","slots.controls","slots.notice"})roomHud.remove(k);
            slotHeldBalance.reset();slotSpinRound.reset();slotRevealRound.reset();
            roomHud.set("slots.prompt",slotCandidate?"E: Play slots":"",Caldera::Engine::HudAnchor::Center,0.f,130.f);
#endif
#ifdef POKER3D_STEAM_PLAYTEST
            if(cardOnlineSmoke && cardTableRoom && cardFixtureStep<cardFixtureCount) {
                const auto key=CR::allKeys[cardFixtureStep];
                const auto at=cardTableAnchor(key,0);
                if(!at || !steamRoom) throw std::runtime_error("Hidden card fixture has no station.");
                if(!cardWasSeated && !localCardPending) {
                    walk.eye=*at+glm::vec3(0.f,1.464f,cardGuestSmoke?1.19f:.68f);
                    camera.position=walk.eye;
                    const auto d=glm::normalize(*at+glm::vec3(0,.8f,0)-camera.position);
                    camera.yaw=glm::degrees(std::atan2(d.z,d.x));camera.pitch=glm::degrees(std::asin(d.y));
                    camera.updateVectors();
                }
                if(cardGuestSmoke) {
                    const auto observer=cardTableAnchor(key,1);
                    if(!fixtureCardHost || !fixtureCardBinding || !observer)
                        throw std::runtime_error("Hidden guest fixture missing authority chair.");
                    const auto makePose=[](glm::vec3 p,Poker3D::Motion m) {
                        return Poker3D::Net::Pose{p.x,p.y,p.z,0.f,0.f,static_cast<std::uint8_t>(m),true,{}, {}, {},
                            Poker3D::Net::PoseScene::Interior};
                    };
                    fixtureCardClock+=frames%24==12?15001:16;
                    fixtureCardHost->tick(.05f,makePose(*observer,Poker3D::Motion::Idle));
                    fixtureCardBinding->update();
                    if(const auto funds=fixtureCardLedger.cashierState(static_cast<int>(localSlot)); funds &&
                       !fixtureCardHost->sendTableState(localSlot,Poker3D::CashierWire::encodeState(*funds)))
                        throw std::runtime_error("Hidden guest could not receive the real wallet packet.");
                    if(frames%24==2 && !fixtureCardBinding->request(key,CW::Action::Claim,1))
                        throw std::runtime_error("Hidden guest could not seat remote fixture player.");
                    if(frames%24==21 && !fixtureCardBinding->request(key,CW::Action::Leave))
                        throw std::runtime_error("Hidden guest could not release remote fixture player.");
                    steamRoom->tick(.05f,cardWasSeated?Poker3D::Net::Pose{}:makePose(walk.eye-glm::vec3(0.f,1.464f,0.f),Poker3D::Motion::Idle));
                    if(const auto& view=cardTableRoom->view(key)) {
                        const auto mapped=CW::chairFor(*view,localSlot);
                        if(mapped && *mapped==0) cardFixtureIncoming[cardFixtureStep]=true;
                        if(key.game==CW::Game::Blackjack && (frames%24)==14 &&
                           (view->phase!=CW::Phase::Playing || view->turnSlot!=localSlot ||
                            !view->turn || !(view->legalMask&2u) || view->revealedDealerTail.size))
                            throw std::runtime_error("Guest did not receive a masked, actionable Blackjack Stand turn.");
                        if(mapped && *mapped==0) {
                            const auto other=cardTableRoom->view({key.game,static_cast<std::uint16_t>(1u-key.table)});
                            independentSeen[cardFixtureStep]|=other && !CW::chairFor(*other,localSlot) &&
                                other->key.table!=key.table && other->phase!=CW::Phase::Playing;
                        }
                        if(!mapped && cardFixtureIncoming[cardFixtureStep]) cardFixtureLeft[cardFixtureStep]=true;
                        const auto balance=fixtureCardLedger.cashierState(static_cast<int>(localSlot));
                        const auto initial=initialCardStack[cardFixtureStep];
                        const auto amount=key.game==CW::Game::Baccarat ? Poker3D::Baccarat::Rules{}.chipStep : 10;
                        if(balance && view->ownStakes[0]==static_cast<unsigned>(amount) && balance->chips==initial-amount &&
                           view->phase!=CW::Phase::Resolved) cardDebitSeen[cardFixtureStep]=true;
                        if(balance && cardDebitSeen[cardFixtureStep] && view->ownStakes[0]==static_cast<unsigned>(amount) &&
                           view->phase==CW::Phase::Resolved &&
                           balance->chips==initial-amount+static_cast<int>(view->ownReturns[0]) &&
                           (key.game==CW::Game::Baccarat ? view->baccarat[0].size>=2 :
                              view->dealerUp && view->revealedDealerTail.size)) {
                            cardRoundDone[cardFixtureStep]=true;
                            if(cardFixtureStep+1<initialCardStack.size()) initialCardStack[cardFixtureStep+1]=balance->chips;
                        }
                    }
                } else {
                SteamNetworkingMessage_t* receipt[16]{};
                const int n=SteamNetworkingSockets()->ReceiveMessagesOnConnection(cardGuest.handle,receipt,16);
                for(int i=0;i<n;++i) {
                    auto* msg=receipt[i];
                    const auto t=CW::decodeState({static_cast<const char*>(msg->m_pData),static_cast<std::size_t>(msg->m_cbSize)});
                    if(t && t->key==key && t->recipient==1) {
                        if(const auto mapped=CW::chairFor(*t,0); mapped && *mapped==0) cardFixtureIncoming[cardFixtureStep]=true;
                        if(!CW::chairFor(*t,0) && cardFixtureIncoming[cardFixtureStep]) cardFixtureLeft[cardFixtureStep]=true;
                    }
                    msg->Release();
                }
                }
            }
#endif
            const bool tableE=
#ifdef POKER3D_STEAM_PLAYTEST
                cardOnlineSmoke ? (cardFixtureStep<cardFixtureCount && ((frames%24)==6 || (!cardGuestSmoke && (frames%24)==16))) :
#endif
                glfwGetKey(native,GLFW_KEY_E)==GLFW_PRESS;

#ifdef POKER3D_SCREEN_HUD
            if(hasChess) {
                using Mount=Caldera::Engine::HudAnchor;
                using Tone=Poker3D::NeutralHud::Tone;
                const auto netChess=
#ifdef POKER3D_STEAM_PLAYTEST
                    chessRoom.get();
#else
                    nullptr;
#endif
                (void)netChess;
                const bool soloChess=bool(holdem) && !netChess;
                if(chessSmoke && (frames==2 || frames==10)) {
                    walk.eye=chessSeatAt(0)+glm::vec3(.76f,1.464f,.14f);
                    aimCardSeat(walk.eye,chessSeatAt(0)+glm::vec3(0,.65f,0));
                }
                if(soloChess && localChess.state().phase==chess::Phase::Playing &&
                   !localChess.state().whiteToMove) {
                    const auto& l=localChess.state();
                    chess::Move reply;
                    if(chessSmoke) {
                        if(frames==7) reply={52,36};       // ...e5
                        if(frames==15) reply={57,42};      // ...Nc6
                        if(frames==18) reply={62,45};      // ...Nf6
                    } else if(now>=chessBotAfter) {
                        const auto possible=localChess.position().legalMoves();
                        if(!possible.empty()) {
                            const auto value=[&](chess::Move m) {
                                auto next=localChess.position();
                                int score=10*std::abs(int(next.board[m.to]));
                                score+=7-std::abs(2*(m.to%8)-7);
                                score+=7-std::abs(2*(m.to/8)-7);
                                if(next.play(m)) {
                                    if(next.outcome()==chess::Outcome::BlackWins) score+=1000;
                                    else if(next.inCheck(true)) score+=12;
                                }
                                return score;
                            };
                            reply=*std::max_element(possible.begin(),possible.end(),
                                [&](chess::Move a,chess::Move b){return value(a)<value(b);});
                        }
                    }
                    if(reply.from>=0 && !localChess.move(2,l.match,l.revision,reply) && chessSmoke)
                        throw std::runtime_error("Chess fixture reply was rejected");
                }
                const chess::RoomState* snapshot=soloChess?&localChess.state():nullptr;
                unsigned me=1;
#ifdef POKER3D_STEAM_PLAYTEST
                if(netChess) {snapshot=&netChess->state();me=localSlot+1;}
#endif
                const auto& state=snapshot && snapshot->match ? *snapshot : localChess.state();
                const auto remembered=chessOwn;
                std::optional<int> current,participant;
                for(int side=0;side<2;++side) {
                    if(snapshot && state.seats[side]==me) current=side;
                    if(snapshot && state.participants[side]==me) participant=side;
                }
                if(current || now>=chessPendingUntil) chessPending=false;
                const bool mouse=glfwGetMouseButton(native,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS;
                const bool mouseEdge=mouse && !chessMouseWas;
                chessMouseWas=mouse;
                const bool viewKey=chessSmoke ? (frames==4 || frames==12) : glfwGetKey(native,GLFW_KEY_B)==GLFW_PRESS;
                const bool toggleView=viewKey && !chessViewKeysWas;
                chessViewKeysWas=viewKey;
                const bool chessE=chessSmoke ? (frames==2 || frames==8 || frames==10 || frames==22) : tableE;
                const bool chessEEdge=chessE && !chessEWas;
                chessEWas=chessE;
                if(chessRecentMatch!=state.match || chessRecentRevision!=state.revision) {
                    chessRecentMatch=state.match;chessRecentRevision=state.revision;
                    chessSelected=chessPromotionTarget=-1;
                }
                const bool myTurn=participant && state.phase==chess::Phase::Playing && ((*participant==0)==state.whiteToMove);
                std::string alert;
                if(myTurn) alert=current?"Chess: Your move":"Chess: Your move when you return";
                if(participant && state.phase==chess::Phase::Finished) {
                    const int winner=state.finish==chess::Finish::WhiteDisconnected?1:
                        state.finish==chess::Finish::BlackDisconnected?0:
                        state.outcome==chess::Outcome::WhiteWins?0:
                        state.outcome==chess::Outcome::BlackWins?1:-1;
                    if(winner<0) alert="Chess: Draw";
                    else alert=std::string("Chess: ")+(winner==0?"White wins":"Black wins")+
                        (state.finish==chess::Finish::Rules?" by checkmate":" by disconnect");
                }
                roomHud.set("chess.turn",alert,Mount::TopRight,-18.f,210.f,
                    state.phase==chess::Phase::Finished?Tone::Emphasis:Tone::Normal);
                if(inside) chessVisual.update(state.board,current?chessSelected:-1,
                    current && chessSelected>=0 && myTurn?state.legal[chessSelected]:0,
                    state.lastMove.from,state.lastMove.to,state.checkSquare,
                    state.phase==chess::Phase::Finished &&
                        (state.outcome==chess::Outcome::WhiteWins || state.outcome==chess::Outcome::BlackWins));
                const bool exportKey=chessSmoke?frames==23:glfwGetKey(native,GLFW_KEY_F8)==GLFW_PRESS;
                const bool exportEdge=exportKey && !chessExportWasDown;
                chessExportWasDown=exportKey;
                const bool canExport=bool(participant) && state.plyCount>0;
                if(exportEdge && participant && !menuBlocks && !inventory.active() &&
                   !cashier.active() && !prizeBooth.active() && !jukebox.active() &&
                   (chessSmoke || glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE)) {
                    chessExportNoticeUntil=now+std::chrono::seconds(6);
                    chessExportNotice="No Chess moves to export yet";
                    if(canExport) {
                        std::optional<std::span<const chess::Move>> history;
#ifdef POKER3D_STEAM_PLAYTEST
                        if(netChess) history=netChess->history(); else
#endif
                        history=localChess.history();
                        chessExportNotice="Chess moves still syncing. Press F8 again shortly";
                        if(history && history->size()==state.plyCount) {
                            chess::PgnTags tags;
                            tags.date=chess::pgnfiles::dateTag();
                            tags.round=std::to_string(state.match);
                            if(soloChess) {tags.white="Player";tags.black="Computer";}
                            std::optional<chess::Outcome> result;
                            if(state.finish==chess::Finish::WhiteDisconnected)result=chess::Outcome::BlackWins;
                            else if(state.finish==chess::Finish::BlackDisconnected)result=chess::Outcome::WhiteWins;
                            const auto pgn=chess::makePgn(*history,tags,result);
                            chessExportNotice="Could not export Chess PGN";
                            if(pgn) try {
                                const auto folder=chessSmoke ? std::filesystem::current_path()/"chess-export-fixture"
                                                            : chess::pgnfiles::defaultFolder();
                                if(const auto file=chess::pgnfiles::save(folder,state.match,*pgn)) {
                                    chessExportNotice="Chess PGN saved";
                                    std::cout<<"Chess PGN saved: "<<*file<<std::endl;
                                    if(chessSmoke) {
                                        std::ifstream saved(*file,std::ios::binary);
                                        const std::string contents(std::istreambuf_iterator<char>{saved},std::istreambuf_iterator<char>{});
                                        if(contents==*pgn && contents.find("1-0")!=std::string::npos &&
                                           contents.find("1. e4")!=std::string::npos && contents.find("# 1-0")!=std::string::npos)
                                            chessSmokeChecks|=256u;
                                    }
                                }
                            } catch(const std::filesystem::filesystem_error&) {}
                        }
                    }
                }
                roomHud.set("chess.export",canExport?"F8: Save Chess PGN":"",Mount::TopRight,-18.f,251.f);
                roomHud.set("chess.export-notice",now<chessExportNoticeUntil?chessExportNotice:"",Mount::TopRight,-18.f,293.f,Tone::Emphasis);
                const auto chessAllowed=inside && snapshot && !doorOwnsE && !doorLocksMovement &&
                    !menuBlocks && (chessSmoke || glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE);
                std::optional<int> candidate;
                if(chessAllowed && !boothWasOpen && !current && !seated && rouletteSeat<0 && jump.canSit()) {
                    float best=10.f;
                    const auto feet=walk.eye-glm::vec3(0,1.464f,0);
                    for(int side=0;side<2;++side) {
                        if((soloChess && side!=0) || (participant && *participant!=side) || !nearChessSeat(feet,side) ||
                           (state.participants[side] && state.participants[side]!=me) ||
                           (state.seats[side] && state.seats[side]!=me)) continue;
                        const auto delta=chessSeatAt(side)+glm::vec3(0,.65f,0)-camera.position;
                        const float distance=glm::length(delta);
                        if(distance>=best || distance<=.001f || glm::dot(delta/distance,camera.forward)<.35f) continue;
                        best=distance;candidate=side;
                    }
                }
                roomHud.set("chess.prompt",candidate?(*candidate==0?"E: Chess (White)":"E: Chess (Black)"):"",
                    Mount::Center,0.f,142.f,Tone::Emphasis);
                if(chessSmoke) std::cout<<"Chess fixture frame "<<frames<<" phase="<<int(state.phase)
                    <<" revision="<<state.revision<<" seat="<<current.value_or(-1)<<" claim="<<candidate.value_or(-1)
                    <<" blocks="<<boothWasOpen<<" allowed="<<chessAllowed<<" selected="<<chessSelected<<" check="<<state.checkSquare
                    <<" flags="<<chessSmokeChecks<<" alert="<<alert<<std::endl;
                bool claimConsumed=false;
                if(candidate && chessEEdge) {
                    claimConsumed=true;
                    bool sent=false;
#ifdef POKER3D_STEAM_PLAYTEST
                    if(netChess) sent=netChess->sit(*candidate);
                    else
#endif
                    if(soloChess) {
                        sent=localChess.sit(1,*candidate);
                        if(sent && localChess.state().phase==chess::Phase::Waiting) localChess.sit(2,1);
                    }
                    if(sent) {
                        chessPending=true;chessPendingUntil=now+std::chrono::milliseconds(1700);
                        pendingSeat.reset();seatWait=0;seatNoticeTime=0;
                        roomHud.remove("room.seat-notice");
                    }
                }
                if(remembered && !current) {
                    camera=chessSavedCamera;
                    chessOwn.reset();chessSelected=chessPromotionTarget=-1;
                    setGameplayCursor(!menuBlocks && !inventory.active());
                    footsteps.reset();
                    if(!chessSmoke) Poker3D::playEffect("stand",true);
                }
                if(current && !remembered) {
                    chessSavedCamera=camera;
                    chessBoardView=false;
                    chessSelected=chessPromotionTarget=-1;
                    setGameplayCursor(!chessBoardView);
                    camera.position=chessSeatAt(*current)+glm::vec3(0,1.23f,0);
                    footsteps.reset();
                    if(!chessSmoke) Poker3D::playEffect("sit",true);
                }
                if(current || chessPending || claimConsumed) {
                    wasSeat=rouletteWasE=cashierEWas=tableE;
#ifdef POKER3D_STEAM_PLAYTEST
                    cardEWas=tableE;
#endif
#ifdef POKER3D_SCREEN_SPRITES
                    baccaratWasE=tableE;
#endif
                    chessOwn=current;
                    const bool wasInventory=inventory.active();
                    const auto inv=current?tickInventory(chessAllowed,!chessBoardView && !toggleView && !chessEEdge && !escapeEdge):Poker3D::InventoryMenu::Result{};
                    const bool controls=chessAllowed && !wasInventory && !inventory.active() && !inv.consumeGameplay;
                    const auto root=current?chessSeatAt(*current):walk.eye-glm::vec3(0,1.464f,0);
                    const float heading=current?(*current==0?glm::pi<float>():0.f):hostYaw;
                    const bool release=current && ((remembered && controls && (chessEEdge || escapeEdge)) || !inside);
                    if(release) {
#ifdef POKER3D_STEAM_PLAYTEST
                        if(netChess) netChess->stand(); else
#endif
                        localChess.stand(me);
                        chessSelected=chessPromotionTarget=-1;
                    } else if(current && controls && remembered && toggleView && chessPromotionTarget<0) {
                        if(!chessBoardView) chessRelaxLook={camera.yaw,camera.pitch};
                        chessBoardView=!chessBoardView;
                        chessSelected=chessPromotionTarget=-1;
                        if(!chessBoardView) {
                            camera.yaw=chessRelaxLook.x;camera.pitch=chessRelaxLook.y;camera.updateVectors();
                        }
                    }
                    if(current && controls && !release && state.phase==chess::Phase::Finished &&
                       glfwGetKey(native,GLFW_KEY_R)==GLFW_PRESS && !(state.rematchMask&(1u<<*current))) {
#ifdef POKER3D_STEAM_PLAYTEST
                        if(netChess) netChess->rematch(); else
#endif
                        if(soloChess) {
                            localChess.rematch(1,state.match);
                            localChess.rematch(2,state.match);
                        }
                    }
                    const bool chessPovKey=chessSmoke ? (frames==3 || frames==5 || frames==11) :
                        glfwGetKey(native,GLFW_KEY_V)==GLFW_PRESS;
                    const bool previousChessPov=thirdPerson;
                    const bool chessPovEdge=chessPovKey && !wasView;
                    wasView=chessPovKey;
                    if(current && controls && !chessBoardView && !release && !toggleView && chessPovEdge)
                        thirdPerson=!thirdPerson;
                    if(chessSmoke && current && (frames==3 || frames==5 || frames==11)) {
                        if((thirdPerson!=previousChessPov)!=(frames!=5))
                            throw std::runtime_error("Chess POV toggle leaked into Play or failed in Relax");
                        chessSmokeChecks|=128u;
                    }
                    if(current && controls) setGameplayCursor(!chessBoardView);
                    engine->update(current && controls && !chessBoardView && !release);
                    if(current && chessBoardView) {
                        const float side=*current==0?1.f:-1.f;
                        aimCardSeat(chessOrigin+glm::vec3(0,1.52f,.30f*side),
                            chessOrigin+glm::vec3(0,.7844f,0));
                    } else if(current) camera.position=root+glm::vec3(0,1.23f,0);
                    // Relax uses the same lens as walking; Camera::fov may still
                    // contain a previous seat or scripted view's narrower value.
                    constexpr float chessRelaxFov=Caldera::Engine::Engine::defaultViewFieldOfView;
                    const bool chessCanZoom=current && remembered && controls && !chessBoardView &&
                        !release && !toggleView;
                    float chessFov=aimingFov(chessCanZoom && !frameLimit,chessRelaxFov);
                    if(current && chessBoardView) chessFov=chessBoardFov;
                    if(chessSmoke && current && (frames==3 || frames==11)) {
                        Poker3D::HoldZoom fixtureZoom;
                        if(chessFov!=chessRelaxFov || fixtureZoom.update(true,false,chessRelaxFov)!=chessRelaxFov ||
                           std::abs(fixtureZoom.update(true,true,chessRelaxFov)-chessRelaxFov*.65f)>.02f ||
                           !fixtureZoom.scroll(true,2.0) ||
                           std::abs(fixtureZoom.update(true,true,chessRelaxFov)-chessRelaxFov*.55f)>.02f ||
                           fixtureZoom.update(false,true,chessRelaxFov)!=chessRelaxFov ||
                           fixtureZoom.update(true,true,chessRelaxFov)!=chessRelaxFov ||
                           fixtureZoom.update(true,false,chessRelaxFov)!=chessRelaxFov)
                            throw std::runtime_error("Chess Relax FOV or hold/scroll zoom regression");
                        if(frames==3) chessFov=fixtureZoom.update(true,true,chessRelaxFov);
                        chessSmokeChecks|=64u;
                    }
                    const float chessEyeZoom=chessCanZoom?Poker3D::HoldZoom::intensity(chessFov,chessRelaxFov):0.f;
                    if(current && controls && remembered && !release && (!toggleView || chessPromotionTarget>=0) && chessBoardView && myTurn) {
                        int picked=-1;
                        if(mouseEdge) picked=chessVisual.pick(native,camera,chessBoardFov);
                        if(chessSmoke) {
                            constexpr std::array<std::pair<unsigned,int>,8> clicks{{
                                {5,12},{6,28},{13,3},{14,39},{16,5},{17,26},{19,39},{20,53}}};
                            for(const auto [f,s]:clicks) if(f==frames) {
                                auto aiming=camera;
                                aimCardSeat(camera.position,chessVisual.squareCenter(s));
                                picked=chessVisual.pickAt(camera,chessBoardFov,1280,720,640,360);
                                camera=aiming;
                                if(picked!=s) throw std::runtime_error("Chess fixture projection missed authored square");
                                chessSmokeChecks|=2u;
                            }
                        }
                        const auto submit=[&](chess::Move move) {
                            bool accepted=false;
#ifdef POKER3D_STEAM_PLAYTEST
                            if(netChess) accepted=netChess->move(move); else
#endif
                            if(soloChess) accepted=localChess.move(me,state.match,state.revision,move);
                            if(accepted) {
                                chessSelected=chessPromotionTarget=-1;
                                chessBotAfter=now+std::chrono::milliseconds(500);
                            }
                            return accepted;
                        };
                        if(chessPromotionTarget>=0) {
                            constexpr std::array<int,4> keys{GLFW_KEY_Q,GLFW_KEY_R,GLFW_KEY_B,GLFW_KEY_N};
                            constexpr std::array<chess::Piece,4> roles{chess::Piece::Queen,chess::Piece::Rook,
                                chess::Piece::Bishop,chess::Piece::Knight};
                            for(unsigned i=0;i<keys.size();++i)
                                if(glfwGetKey(native,keys[i])==GLFW_PRESS) {
                                    // B is also view toggle: promotion owns it first.
                                    submit({chessSelected,chessPromotionTarget,roles[i]});break;
                                }
                        } else if(picked>=0) {
                            if(chessSelected>=0 && (state.legal[chessSelected]&(std::uint64_t{1}<<picked))) {
                                if(std::abs(int(state.board[chessSelected]))==int(chess::Piece::Pawn) &&
                                   (picked/8==0 || picked/8==7)) chessPromotionTarget=picked;
                                else if(submit({chessSelected,picked,chess::Piece::Queen}) && chessSmoke && frames==6)
                                    chessSmokeChecks|=4u;
                            } else if((state.board[picked]>0 && *current==0) || (state.board[picked]<0 && *current==1)) {
                                chessSelected=picked==chessSelected?-1:picked;
                            } else chessSelected=-1;
                        }
                    }
                    const Poker3D::Net::Room* visualPoses=nullptr;
#ifdef POKER3D_STEAM_PLAYTEST
                    Poker3D::Net::Room poses{};
                    if(netChess && steamRoom) {
                        steamRoom->tick(std::clamp(dt,0.f,.1f),{
                            root.x,root.y,root.z,heading,0.f,
                            static_cast<std::uint8_t>(current?Poker3D::Motion::Sit:Poker3D::Motion::Idle),true,{}, {}, Poker3D::Net::packEyeZoom(chessEyeZoom),
                            inside?Poker3D::Net::PoseScene::Interior:Poker3D::Net::PoseScene::Exterior},
                            [&](unsigned slot){return onlineItems.publicEquipped(*steamRoom,slot);});
                        if(steamRoom->lostHost()) {toTitle("The host left or the connection was lost.");continue;}
                        if(steamRoom->isHost()) {
                            syncOnlineSeats();hostTable.updateAutoStart(Poker3D::Phase2::HostTable::Clock::now());
                        }
                        publishTable();
                        poses=steamRoom->poses();
                        for(unsigned p=0;p<poses.size();++p) {
                            auto& a=poses[p];
                            if(a.scene!=Poker3D::Net::PoseScene::Interior){a.active=false;continue;}
                            if(const auto s=netChess->seat(p)) {
                                const auto at=chessSeatAt(*s);
                                a.x=at.x;a.y=at.y;a.z=at.z;a.yaw=*s==0?glm::pi<float>():0.f;
                                a.gaze={};a.motion=static_cast<std::uint8_t>(Poker3D::Motion::Sit);
                            }
                        }
                        visualPoses=&poses;
                    }
#endif
                    if(current) serviceSeatedItems(inv,controls && !chessBoardView && !release && !toggleView,root);
                    bool carrying=soloInventory && holdem->soloPrizes().inventory().held(Poker3D::SoloPrizes::localPlayer)!=nullptr;
#ifdef POKER3D_STEAM_PLAYTEST
                    carrying=carrying || (onlineInventory && onlineItems.held(0)!=nullptr);
#endif
                    avatars.setItemHeld(localSlot,carrying);
                    avatars.advance(std::clamp(dt,0.f,.05f),false,root,heading,
                        current?Poker3D::Motion::Sit:Poker3D::Motion::Idle,0.f,0.f,localSlot,visualPoses,0.f,{},chessEyeZoom);
                    if(current && !chessBoardView && thirdPerson) {
                        const auto pivot=avatars.hostEyePivot()-glm::vec3(0,.18f,0);
                        camera.position=pivot;
                        for(float distance=.10f;distance<=1.60f;distance+=.10f) {
                            const auto candidate=pivot-camera.forward*distance;
                            if(!CasinoLayout::permitsFeet(candidate) || candidate.y<.18f ||
                               candidate.y>CasinoLayout::maxCeiling-.14f ||
                               std::any_of(stationProps.begin(),stationProps.end(),
                                   [&](const auto& prop){return prop.blocksCamera(candidate,.14f);})) break;
                            camera.position=candidate;
                        }
                    } else avatars.maskLocalBodyInFirstPerson();
                    drawHeldInventory(!chessBoardView && (soloInventory || onlineInventory));
#ifdef POKER3D_STEAM_PLAYTEST
                    drawRemoteHeldItems(visualPoses);
#endif
                    const auto& after=snapshot?*snapshot:state;
                    chessVisual.update(after.board,current?chessSelected:-1,
                        current && chessSelected>=0 && myTurn?after.legal[chessSelected]:0,
                        after.lastMove.from,after.lastMove.to,after.checkSquare,
                        after.outcome==chess::Outcome::WhiteWins || after.outcome==chess::Outcome::BlackWins);
                    std::string caption=chessPending?"Joining chess...":
                        state.phase==chess::Phase::Waiting?"Chess: Waiting for opponent":
                        state.phase==chess::Phase::Finished?"Chess: Match complete":
                        state.whiteToMove?"Chess: White to move":"Chess: Black to move";
                    if(state.phase==chess::Phase::Playing && state.checkSquare>=0) caption+=" | Check";
                    const char* help=chessPromotionTarget>=0?"Promote: Q / R / B / N":
                        state.phase==chess::Phase::Finished?"R: Rematch   E: Stand   I: Inventory":
                        chessBoardView?"Play | Click: Move   B: Relax   I: Inventory":"Relax | B: Play   V: POV   I: Inventory   E: Stand";
                    roomHud.set("chess.status",caption,Mount::TopLeft,18.f,145.f);
                    roomHud.set("chess.help",current?help:"",Mount::Center,0.f,375.f);
                    roomHud.remove("casino.cards.prompt");
                    const Poker3D::HudViewport viewport(native);
                    roomHud.draw(viewport.width,viewport.height,!menuBlocks && !inventory.statsVisible());
                    engine->drawWithViewFieldOfView(chessFov);
                    if(chessSmoke) {
                        if(current && (frames==3 || frames==11) && chessBoardView)
                            throw std::runtime_error("Chess should seat in Relax mode");
                        if(current && (frames==4 || frames==12) && !chessBoardView)
                            throw std::runtime_error("Chess did not enter Play on B");
                        if(current && frames==3) chessSmokeChecks|=1u;
                        if(const auto drawFrame=engine->getLastValidDrawnFrameForCurrentSurface()) {
                            if(!chessSmokeFirstDraw) chessSmokeFirstDraw=drawFrame->serial;
                            else if(drawFrame->serial>chessSmokeFirstDraw) chessSmokeChecks|=32u;
                        }
                    }
                    ++frames;
                    if(frameLimit && frames>=frameLimit) break;
                    paceGameplay(now);
                    continue;
                }
                if(chessSmoke && frames==9 && participant && !current && myTurn &&
                   alert=="Chess: Your move when you return") chessSmokeChecks|=8u;
                if(chessSmoke && frames==23 && !current && alert=="Chess: White wins by checkmate" &&
                   state.checkSquare==60) chessSmokeChecks|=16u;
                roomHud.remove("chess.status");
                roomHud.remove("chess.help");
            }
#endif

#ifdef POKER3D_STEAM_PLAYTEST
#ifdef POKER3D_SCREEN_SPRITES
            for(unsigned t=0;t<cardTableCopies;++t) {
                auto& visual=baccaratOnlineVisuals[t];
                if(cardTableRoom && steamRoom && inRoom && inside) {
                    if(!visual) visual.emplace(*engine,roomHud,CasinoLayout::cardTableOrigin(0,t),true);
                    if(const auto& s=cardTableRoom->view({CW::Game::Baccarat,static_cast<std::uint16_t>(t)}))
                        visual->observeOnlineCards(*s,s->phase==CW::Phase::Resolved);
                    visual->tickCards(dt);
                } else if(visual) visual->clearCards();
            }
#endif
            if(cardTableRoom && steamRoom && inRoom) {
                const bool edge=tableE && !cardEWas;
                cardEWas=tableE;
                auto own=cardSeatFor(localSlot);
                const bool cardB=cardGuestSmoke ? (frames%24==8 || frames%24==15) :
                    glfwGetKey(native,GLFW_KEY_B)==GLFW_PRESS;
                const bool cardBEdge=cardB && !cardBWas;
                cardBWas=cardB;
                if(!own || !cardWasSeated) cardOnlineEngaged=false;
                if(own || (localCardPending && netClock()>=cardPendingUntil)) localCardPending.reset();
                if(!own) pendingCardBet.reset();
                constexpr std::array<int,8> keys{
                    GLFW_KEY_7,GLFW_KEY_8,GLFW_KEY_9,GLFW_KEY_0,
                    GLFW_KEY_H,GLFW_KEY_S,GLFW_KEY_D,GLFW_KEY_P};
                std::array<bool,8> edges{};
                for(unsigned i=0;i<keys.size();++i) {
                    const bool down=cardGuestSmoke ?
                        ((i==0 && frames%24==9) || (i==5 && frames%24==14)) :
                        glfwGetKey(native,keys[i])==GLFW_PRESS;
                    edges[i]=down && !cardKeysWas[i]; cardKeysWas[i]=down;
                }
                std::optional<CardSeat> candidate;
                if(!own && !localCardPending && inside && !boothWasOpen && !doorOwnsE &&
                   !menuBlocks && !seated && rouletteSeat<0 && jump.canSit() &&
                   (cardOnlineSmoke || glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE)) {
                    float nearest=cardSeatWireHalf.x+.001f;
                    for(const auto key:CR::allKeys) {
                        const auto& state=cardTableRoom->view(key);
                        if(!state || !state->ownSeat.peerGeneration) continue;
                        for(unsigned chair=0;chair<CW::maxChairs;++chair) {
                            const auto anchor=cardTableAnchor(key,chair);
                            if(!anchor || state->occupant[chair]!=CW::noTurn) continue;
                            const auto target=*anchor+glm::vec3(0.f,.8f,0.f)-camera.position;
                            const auto dist=glm::distance(glm::vec2(walk.eye.x,walk.eye.z),glm::vec2(anchor->x,anchor->z));
                            if(dist>=nearest || !cardSeatNear(walk.eye-glm::vec3(0.f,1.464f,0.f),*anchor) ||
                               (dist>.80f && (glm::length(target)<.01f ||
                                glm::dot(glm::normalize(target),camera.forward)<.35f))) continue;
                            nearest=dist; candidate=CardSeat{key,chair};
                        }
                    }
                }
                roomHud.set("casino.cards.prompt",candidate ?
                    (candidate->first.game==CW::Game::Blackjack?"E: Blackjack":"E: Baccarat") : "",
                    Caldera::Engine::HudAnchor::Center,0.f,125.f);
                if(cardGuestSmoke && frames%24==6 && !candidate)
                    throw std::runtime_error("Hidden guest found no eligible authored card seat at its E edge.");
                bool ownsInput=bool(localCardPending) || bool(own) || cardWasSeated;
                if(candidate && edge) {
                    ownsInput=true; // consume shared edge on both rejection and acceptance
                    if(cardTableRoom->request(candidate->first,CW::Action::Claim,candidate->second)) {
                        localCardPending=candidate; cardPendingUntil=netClock()+1800;
                        pendingSeat.reset(); seatWait=0.f; seatNoticeTime=0.f;
                        roomHud.remove("room.seat-notice");
                        if(cardGuestSmoke && cardFixtureStep<cardFixtureCount) {
                            if(own || cardWasSeated || cardSeatFor(localSlot))
                                throw std::runtime_error("Guest seated before authoritative arrival.");
                            cardFixturePending[cardFixtureStep]=true;
                        }
                    }
                }
                if(ownsInput) {
                    wasSeat=rouletteWasE=cashierEWas=tableE;
#ifdef POKER3D_SCREEN_SPRITES
                    baccaratWasE=tableE;
#endif
                    const bool inventoryWasOpen=inventory.active();
                    const auto inventoryFixture=cardGuestSmoke ?
                        std::optional{Poker3D::InventoryMenu::FixtureInput{frames%24==10,frames%24==11,frames%24==10}} : std::nullopt;
                    const bool cardFocused=cardOnlineSmoke || glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE;
                    const auto cardInventory=own ? tickInventory(cardFocused && !menuBlocks,
                        cardWasSeated && !cardOnlineEngaged && !cardBEdge,inventoryFixture) : Poker3D::InventoryMenu::Result{};
                    const bool tableInput=Poker3D::RouletteInventoryInput::ownsTableInput(
                        inventoryWasOpen,inventory.active(),cardInventory.consumeGameplay);
                    const bool cardModeChanged=own && cardWasSeated && tableInput && cardFocused && !menuBlocks && cardBEdge;
                    if(cardModeChanged) {
                        cardOnlineEngaged=!cardOnlineEngaged;
                        if(cardOnlineEngaged) onlineCardRelaxLook.capture(camera);
                        else onlineCardRelaxLook.restore(camera);
                    }
                    const bool cardGameInput=tableInput && cardOnlineEngaged && cardFocused && !menuBlocks && !cardModeChanged;
                    const bool cardSeatItems=tableInput && cardWasSeated && cardFocused && !menuBlocks &&
                        !cardOnlineEngaged && !cardBEdge;
                    if(cardGuestSmoke && own && frames%24<16) {
                        auto& mask=cardModeChecks[cardFixtureStep];
                        if(!cardWasSeated && !cardOnlineEngaged) mask|=1u;
                        if(frames%24==9 && cardGameInput && !cardSeatItems) mask|=2u;
                        if(frames%24==15 && !cardGameInput && !cardOnlineEngaged) mask|=4u;
                    }
                    if(cardGuestSmoke && own && (frames%24==10 || frames%24==11)) {
                        if(inventory.active()!=(frames%24==10) || tableInput ||
                           cardInventory.primaryAction!=Poker3D::ItemAction::None ||
                           glfwGetInputMode(native,GLFW_CURSOR)!=(frames%24==10?GLFW_CURSOR_NORMAL:GLFW_CURSOR_DISABLED))
                            throw std::runtime_error("Seated guest inventory did not fence table/pointer input or restore cursor.");
                        cardInventoryMask[cardFixtureStep]|=frames%24==10?1u:2u;
                    }
                    const auto centerFor=[&](CW::Key key) {
                        return CasinoLayout::cardTableOrigin(key.game==CW::Game::Blackjack?1:0,key.table);
                    };
                    const auto seatAt=own?cardTableAnchor(own->first,own->second):std::nullopt;
                    const auto root=seatAt.value_or(walk.eye-glm::vec3(0.f,1.464f,0.f));
                    float heading=hostYaw;
                    std::string title=localCardPending?"Joining table...":"";
                    std::string details,betStatus;
                    if(own && seatAt) {
                        const auto towards=centerFor(own->first)-root;
                        heading=std::atan2(towards.x,towards.z);
                        if(!cardWasSeated) {
                            pendingSeat.reset(); seatWait=0.f; seatNoticeTime=0.f;
                            roomHud.remove("room.seat-notice");
                            cardRoomSavedCamera=camera;
                            footsteps.reset(); Poker3D::playEffect("sit",true);
                        }
                        if(cardModeChanged && cardOnlineEngaged)
                            aimCardSeat(root+glm::vec3(0.f,1.23f,0.f),centerFor(own->first)+glm::vec3(0.f,.8f,0.f));
                        if(cardWasSeated && ((tableInput && cardFocused && !menuBlocks && (edge || escapeEdge)) || !inside))
                            cardTableRoom->request(own->first,CW::Action::Leave);
                        else if(const auto& state=cardTableRoom->view(own->first)) {
                            const auto label=[](CW::CardCode code) {
                                if(!code) return std::string{};
                                constexpr std::string_view ranks="23456789TJQKA", suits="CDHS";
                                return std::string{ranks[(code-1)%13],suits[(code-1)/13]};
                            };
                            const auto cards=[&](const CW::Cards& row) {
                                std::string out;
                                for(unsigned i=0;i<row.size;++i) out+=" "+label(row.value[i]);
                                return out;
                            };
                            const bool bj=own->first.game==CW::Game::Blackjack;
                            constexpr std::array bacLabels{"Player","Banker","Tie"};
                            if(pendingCardBet && (pendingCardBet->key!=own->first ||
                               pendingCardBet->round!=state->round ||
                               state->ownStakes[pendingCardBet->choice]>=pendingCardBet->previous+pendingCardBet->amount ||
                               netClock()>=pendingCardBet->until)) pendingCardBet.reset();
                            const auto placeCardBet=[&](unsigned choice,unsigned amount) {
                                if(pendingCardBet || !cardTableRoom->request(own->first,CW::Action::Bet,choice,amount)) return;
                                pendingCardBet=PendingCardBet{own->first,state->round,choice,amount,
                                    state->ownStakes[choice],netClock()+1500};
                            };
                            for(unsigned n=0;n<state->ownStakes.size();++n) if(state->ownStakes[n]) {
                                betStatus+=betStatus.empty()?"Bet: ":" | ";
                                betStatus+=bj?(n==0?"Hand 1 ":"Hand 2 "):std::string(bacLabels[n])+" ";
                                betStatus+=std::to_string(state->ownStakes[n]);
                            }
                            title=bj?"Blackjack":"Baccarat";
                            const auto seconds=std::to_string((state->ms+999)/1000)+"s";
                            if(state->phase==CW::Phase::Waiting) title+=" | Ready to bet";
                            else if(state->phase==CW::Phase::Betting) title+=" | Bets close in "+seconds;
                            else if(state->phase==CW::Phase::Playing) {
                                title+=state->turnSlot==localSlot && state->turn ? " | Your turn: " :
                                    state->turnSlot==CW::noTurn ? " | Waiting for away player: " : " | Waiting for player: ";
                                title+=seconds;
                            }
                            title+=cardOnlineEngaged?" | B: Relax":" | B: Play";
                            title+=" | I: Inventory | E: Stand";
                            if(bj) {
                                if(state->dealerUp) details="Dealer "+label(state->dealerUp)+cards(state->revealedDealerTail);
                                const auto& playerCards=state->blackjack[own->second];
                                if(playerCards[0].size) details+=" | You"+cards(playerCards[0]);
                                if(playerCards[1].size) details+=" /"+cards(playerCards[1]);
                                if(details.empty() && state->ownStakes[0]) details="Bet accepted. Waiting for the deal.";
                                else if(state->phase==CW::Phase::Playing && !playerCards[0].size)
                                    details+=" | Joining next hand";
                                if((state->phase==CW::Phase::Waiting || state->phase==CW::Phase::Betting) &&
                                   !state->ownStakes[0]) {
                                    if(cardOnlineEngaged) details+=" | 7: Bet 10";
                                    if(cardGameInput && cardWasSeated && edges[0]) placeCardBet(0,10);
                                }
                                if(state->turnSlot==localSlot && state->turn) {
                                    details+=" | Hand "+std::to_string(unsigned(state->activeHand)+1);
                                    constexpr std::array<CW::Action,4> moves{CW::Action::Hit,CW::Action::StandHand,CW::Action::Double,CW::Action::Split};
                                    constexpr std::array labels{" H:Hit"," S:Stand"," D:Double"," P:Split"};
                                    for(unsigned i=0;i<moves.size();++i) if(state->legalMask&(1u<<i)) {
                                        if(cardOnlineEngaged) details+=labels[i];
                                        if(cardGameInput && cardWasSeated && edges[4+i]) {
                                            const bool sent=cardTableRoom->request(own->first,moves[i]);
                                            if(cardGuestSmoke && i==1 && sent) cardBlackjackStand=true;
                                            break;
                                        }
                                    }
                                }
                            } else {
                                if(state->baccarat[0].size || state->baccarat[1].size)
                                    details="Player"+cards(state->baccarat[0])+" | Banker"+cards(state->baccarat[1]);
                                if(state->phase==CW::Phase::Waiting || state->phase==CW::Phase::Betting) {
                                    const auto chipStep=static_cast<unsigned>(Poker3D::Baccarat::Rules{}.chipStep);
                                    if(cardOnlineEngaged) details+=" | 7:Player  8:Banker  9:Tie  0:Clear ("+std::to_string(chipStep)+" chips)";
                                    for(unsigned i=0;i<3;++i) if(cardGameInput && cardWasSeated && edges[i]) {placeCardBet(i,chipStep);break;}
                                    if(cardGameInput && cardWasSeated && edges[3] && !pendingCardBet)
                                        cardTableRoom->request(own->first,CW::Action::Clear);
                                }
                            }
                            if(pendingCardBet) {
                                if(!betStatus.empty()) betStatus+=" | ";
                                betStatus+="Pending "+std::to_string(pendingCardBet->amount);
                                if(!bj) betStatus+=" "+std::string(bacLabels[pendingCardBet->choice]);
                            }
                            if(state->phase==CW::Phase::Resolved) {
                                unsigned returned=0;
                                for(auto chips:state->ownReturns) returned+=chips;
                                title+=" | Returned "+std::to_string(returned);
                            }
                        }
                    }
                    if(!own && cardWasSeated) {
                        camera=cardRoomSavedCamera;
                        footsteps.reset(); Poker3D::playEffect("stand",true);
                    }
                    cardWasSeated=bool(seatAt);
                    steamRoom->tick(cardGuestSmoke?.05f:std::clamp(dt,0.f,.1f),{
                        root.x,root.y,root.z,heading,0.f,
                        static_cast<std::uint8_t>(seatAt?Poker3D::Motion::Sit:Poker3D::Motion::Idle),true,{}, {}, {},
                        Poker3D::Net::PoseScene::Interior},
                        [&](unsigned slot){return onlineItems.publicEquipped(*steamRoom,slot);});
                    if(steamRoom->lostHost()) {toTitle("The host left or the connection was lost.");continue;}
                    if(steamRoom->isHost()) {
                        syncOnlineSeats();
                        hostTable.updateAutoStart(Poker3D::Phase2::HostTable::Clock::now());
                    }
                    publishTable();
                    engine->update(bool(seatAt) && tableInput && !cardModeChanged && cardFocused && !menuBlocks);
                    if(seatAt) {
                        camera.position=root+glm::vec3(0.f,1.23f,0.f);
                        serviceSeatedItems(cardInventory,cardSeatItems && inside && !edge && !escapeEdge,root);
                    }
                    auto poses=steamRoom->poses();
                    for(unsigned slot=0;slot<poses.size();++slot) {
                        auto& p=poses[slot];
                        if(p.scene!=Poker3D::Net::PoseScene::Interior) {p.active=false;continue;}
                        if(const auto at=cardSeatFor(slot)) if(const auto point=cardTableAnchor(at->first,at->second)) {
                            const auto towards=centerFor(at->first)-*point;
                            p.x=point->x;p.y=point->y;p.z=point->z;p.yaw=std::atan2(towards.x,towards.z);
                            p.motion=static_cast<std::uint8_t>(Poker3D::Motion::Sit);
                        }
                    }
                    if(cardGuestSmoke && cardFixtureStep<cardFixtureCount && own) {
                        const auto remote=cardTableAnchor(own->first,1);
                        const auto& seen=poses[0];
                        if(remote && seen.active && seen.motion==static_cast<std::uint8_t>(Poker3D::Motion::Sit) &&
                           glm::distance(glm::vec3(seen.x,seen.y,seen.z),*remote)<.001f) {
                            const auto& accepted=fixtureCardHost->poses()[localSlot];
                            cardFixtureRemote[cardFixtureStep]|=
                                accepted.motion==static_cast<std::uint8_t>(Poker3D::Motion::Sit) &&
                                glm::distance(glm::vec3(accepted.x,accepted.y,accepted.z),*seatAt)<.001f;
                        }
                        const auto prior=engine->getLastValidDrawnFrameForCurrentSurface();
                        cardBeforeFrame=prior?prior->serial:0;
                    }
                    avatars.setItemHeld(localSlot,onlineInventory && onlineItems.held(0)!=nullptr);
                    for(unsigned peer=0;peer<poses.size();++peer) if(peer!=localSlot)
                        avatars.setItemHeld(peer,Poker3D::Net::remoteEquipped(&poses,peer,localSlot)!=Poker3D::Net::EquippedVisual::Empty);
                    avatars.advance(std::clamp(dt,0.f,.05f),false,root,heading,
                        seatAt?Poker3D::Motion::Sit:Poker3D::Motion::Idle,0.f,0.f,localSlot,&poses);
                    drawRemoteHeldItems(&poses);
                    drawHeldInventory(onlineInventory);
                    if(cardOnlineSmoke && own && seatAt && cardFixtureStep<cardFixtureCount) {
                        cardFollowError=glm::distance(camera.position,*seatAt+glm::vec3(0.f,1.23f,0.f));
                        const auto& pose=cardGuestSmoke?fixtureCardHost->poses()[localSlot]:steamRoom->poses()[0];
                        if(cardFollowError>.001f || (!cardGuestSmoke &&
                           (pose.motion!=static_cast<std::uint8_t>(Poker3D::Motion::Sit) ||
                            glm::distance(glm::vec3(pose.x,pose.y,pose.z),*seatAt)>.001f)))
                            throw std::runtime_error("Online card fixture camera or seated pose differs from authored anchor.");
                    }
                    const Poker3D::HudViewport viewport(native);
                    roomHud.set("casino.cards.status",title,Caldera::Engine::HudAnchor::TopLeft,18.f,100.f);
                    roomHud.set("casino.cards.details",details,Caldera::Engine::HudAnchor::Center,0.f,-110.f);
                    roomHud.set("casino.cards.stakes",betStatus,Caldera::Engine::HudAnchor::TopLeft,18.f,145.f);
                    // This branch renders and continues before the walking HUD.
                    // Read only the authoritative host ledger or private wallet packet.
                    const auto cardCash=steamRoom->isHost()?hostTable.cashierState(0):onlineWallet;
                    walletHud.refreshBalances(cardCash?std::optional{cardCash->money}:std::nullopt,
                        cardCash?std::optional{cardCash->chips}:std::nullopt,onlineItems.syncedTickets(),true);
                    if(cardGuestSmoke && own && cardFixtureStep<cardFixtureCount) {
                        auto& checks=cardWalletChecks[cardFixtureStep];
                        if(betStatus.find("Pending")!=std::string::npos) checks|=1u;
                        if(const auto& snapshot=cardTableRoom->view(own->first); snapshot && cardCash) {
                            const auto amount=static_cast<int>(snapshot->ownStakes[0]);
                            const auto initial=initialCardStack[cardFixtureStep];
                            if(amount && snapshot->phase!=CW::Phase::Resolved && cardCash->chips==initial-amount &&
                               betStatus.find("Bet:")!=std::string::npos) checks|=2u;
                            if(amount && snapshot->phase==CW::Phase::Resolved &&
                               cardCash->chips==initial-amount+static_cast<int>(snapshot->ownReturns[0]) &&
                               title.find("Returned")!=std::string::npos) checks|=4u;
                        }
                    }
                    if(inventory.statsVisible()) {
                        roomHud.remove("casino.cards.status");
                        roomHud.remove("casino.cards.details");
                        roomHud.remove("casino.cards.stakes");
                    }
                    const auto relaxFov=aimingFov(bool(seatAt) && cardSeatItems &&
                                                 !inventory.active() && !edge && !escapeEdge && !frameLimit,ordinaryCardFov);
                    const auto renderedCardFov=Poker3D::CardTableLook::lens(
                        bool(seatAt) && cardOnlineEngaged,relaxFov,55.f);
                    if(cardOnlineSmoke && seatAt && !cardOnlineEngaged && renderedCardFov!=ordinaryCardFov)
                        throw std::runtime_error("Online relaxed card seat overrode walking FOV");
                    roomHud.draw(viewport.width,viewport.height,!menuBlocks && !inventory.statsVisible());
                    avatars.maskLocalBodyInFirstPerson();
                    drawCardRoom(renderedCardFov);
                    if(cardOnlineSmoke && own && seatAt && cardFixtureStep<cardFixtureCount) {
                        const auto rendered=engine->getLastValidDrawnFrameForCurrentSurface();
                        cardFixtureRendered[cardFixtureStep]|=rendered && (!cardGuestSmoke || rendered->serial>cardBeforeFrame);
                    }
                    ++frames;
                    if(frameLimit && frames>=frameLimit) break;
                    paceGameplay(now);
                    continue;
                }
                roomHud.remove("casino.cards.status"); roomHud.remove("casino.cards.details"); roomHud.remove("casino.cards.stakes");
                if(cardOnlineSmoke && cardFixtureStep<cardFixtureCount && frames%24==23) {
                    if(!cardFixtureIncoming[cardFixtureStep] || !cardFixtureLeft[cardFixtureStep] ||
                       !cardFixtureRendered[cardFixtureStep] || own || localCardPending ||
                       (cardGuestSmoke && (!cardFixturePending[cardFixtureStep] || !cardFixtureRemote[cardFixtureStep] ||
                           !cardRoundDone[cardFixtureStep] || (cardFixtureStep%2==1 && !cardBlackjackStand) || !independentSeen[cardFixtureStep] || cardInventoryMask[cardFixtureStep]!=3u || cardModeChecks[cardFixtureStep]!=7u || cardWalletChecks[cardFixtureStep]!=7u)))
                        throw std::runtime_error("Online card fixture failed table="+std::to_string(cardFixtureStep)+
                            " claim="+std::to_string(cardFixtureIncoming[cardFixtureStep])+
                            " release="+std::to_string(cardFixtureLeft[cardFixtureStep])+
                            " draw="+std::to_string(cardFixtureRendered[cardFixtureStep])+
                            " pending="+std::to_string(cardFixturePending[cardFixtureStep])+
                            " remote="+std::to_string(cardFixtureRemote[cardFixtureStep])+
                            " debit="+std::to_string(cardDebitSeen[cardFixtureStep])+
                            " settled="+std::to_string(cardRoundDone[cardFixtureStep])+
                            " stand="+std::to_string(cardBlackjackStand)+
                            " walletFeedback="+std::to_string(cardWalletChecks[cardFixtureStep])+
                            " modes="+std::to_string(cardModeChecks[cardFixtureStep]));
                    ++cardFixtureStep; cardBlackjackStand=false;
                    if(cardFixtureStep==cardFixtureCount) {
                        if(cardGuestSmoke && !(wireCardChecks[0] && wireCardChecks[1] && wireCardChecks[2]))
                            throw std::runtime_error("Four-card F2 fixture missed a toggle.");
                        if(cardGuestSmoke) std::cout<<"Online guest four-card application PASS: E pending, acknowledged camera/Sit, fresh native draw with remote seated projection, typed wager/debit/settlement, Blackjack Stand, seated inventory open/close and pointer fence, private wallet debit/settlement and accepted stake/pending HUD while seated, Escape/leave for Baccarat and Blackjack.\n";
                        else std::cout<<"Online card application PASS: E claim/leave and authored host pose/camera from two chairs; real local peer received both occupant transitions.\n";
                        break;
                    }
                }
            }
#endif

#ifdef POKER3D_SCREEN_SPRITES
            const bool baccaratEEdge=tableE&&!baccaratWasE;
            baccaratWasE=tableE;
                const std::int64_t baccaratNow=baccaratSmoke?std::int64_t(frames)*1000:std::max<std::int64_t>(0,elapsedRoulette);
                const auto baccaratWallet=[&](std::int64_t delta) {
                    const auto have=std::int64_t(holdem->localStack());
                    if(delta < -have || delta > std::numeric_limits<int>::max()-have) return false;
                    const auto current=getWallet();
                    applyWallet({static_cast<std::uint32_t>(have+delta),current.tickets});
                    return true;
                };
                if(baccaratGame && holdem) {
                    baccaratGame->advance(baccaratNow,baccaratWallet);
                    baccaratGame->tickCards(dt);
                }
#endif
            {
            // Solo-only blackjack. The four player positions are authored v005 local
            // anchors; the existing table instance owns their world transform.
            constexpr std::array<glm::vec3,4> blackjackFeet{{
                {1.46863f,0.f,.38925f},{.58073f,0.f,1.14069f},
                {-.58073f,0.f,1.14069f},{-1.46863f,0.f,.38925f}}};
            constexpr std::array<glm::vec3,4> blackjackFelt{{
                {.74259f,.796f,-.02617f},{.28699f,.796f,.34088f},
                {-.28699f,.796f,.34088f},{-.74259f,.796f,-.02617f}}};
            const Poker3D::HudViewport blackjackViewport(native);
            const int hudWidth=blackjackViewport.width,hudHeight=blackjackViewport.height;
            const auto blackjackOrigin=CasinoLayout::newGamePreviews[1].origin;
            if(blackjackSmoke && frames==0) {
                if(!holdem || glfwGetWindowAttrib(native,GLFW_VISIBLE))
                    throw std::runtime_error("Blackjack hidden fixture unavailable");
                blackjackSmokeStart=holdem->localStack();
                walk.eye=blackjackOrigin+blackjackFeet[1]+glm::vec3(0.f,1.464f,.34f);
                camera.position=walk.eye;
                const auto dir=glm::normalize(blackjackOrigin+blackjackFelt[1]-camera.position);
                camera.yaw=glm::degrees(std::atan2(dir.z,dir.x));
                camera.pitch=glm::degrees(std::asin(dir.y));camera.updateVectors();
                const auto prior=engine->getLastValidDrawnFrameForCurrentSurface();
                if(prior) blackjackSmokeDraw=prior->serial;
            }
            const bool blackjackFocus=blackjackSmoke || glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE;
            const bool blackjackE=blackjackSmoke?(frames==0 || frames==14):
                glfwGetKey(native,GLFW_KEY_E)==GLFW_PRESS;
            const bool blackjackPress=blackjackE && !blackjackEWas && blackjackFocus;
            blackjackEWas=blackjackE;
            blackjack.poll([&](int key){
                if(!blackjackSmoke) return glfwGetKey(native,key)==GLFW_PRESS;
                return (key==GLFW_KEY_N && (frames==2 || frames==6)) ||
                       (key==GLFW_KEY_D && frames==4) || (key==GLFW_KEY_P && frames==8) ||
                       (key==GLFW_KEY_S && (frames==10 || frames==12));
            });
            const bool blackjackEligible=casinoInterior && inside && soloInventory && !menuBlocks &&
                !seated && rouletteSeat<0 && !doorOwnsE && (!frameLimit||blackjackSmoke) && !assetPreview && blackjackFocus;
            int blackjackNearest=-1;
            if(blackjackEligible && !boothWasOpen && jump.canSit() && holdem && !holdem->isLocalTurn()) {
                float distance=1.15f;
                for(unsigned i=0;i<blackjackFeet.size();++i) {
                    const auto p=blackjackOrigin+blackjackFeet[i];
                    const auto target=blackjackOrigin+blackjackFelt[i]-camera.position;
                    const float d=glm::distance(glm::vec2(p.x,p.z),glm::vec2(walk.eye.x,walk.eye.z));
                    if(std::abs(walk.eye.y-1.464f)<.42f && d<distance &&
                        glm::length(target)>.001f && glm::dot(glm::normalize(target),camera.forward)>.55f) {
                        distance=d;blackjackNearest=static_cast<int>(i);
                    }
                }
            }
            const bool blackjackB=blackjackSmoke ? frames==1 : glfwGetKey(native,GLFW_KEY_B)==GLFW_PRESS;
            const bool blackjackBEdge=blackjackB && !blackjackBWas;
            blackjackBWas=blackjackB;
            const bool joinBlackjack=blackjackNearest>=0 && blackjackPress;
            if(blackjackSmoke && frames==0 && !joinBlackjack)
                throw std::runtime_error("Blackjack fixture could not activate real seat target");
            if(joinBlackjack) {
                blackjack.seated=true;blackjack.seat=blackjackNearest;blackjackSavedCamera=camera;blackjackEngaged=false;
                footsteps.reset();
                Poker3D::playEffect("sit",true);
            }
            if(blackjack.seated && holdem) {
                wasSeat=rouletteWasE=cashierEWas=tableE;
                const bool inventoryWasOpen=inventory.active();
                const auto cardInventory=tickInventory(blackjackFocus && !menuBlocks,
                    !joinBlackjack && !blackjackEngaged && !blackjackBEdge);
                const bool tableInput=Poker3D::RouletteInventoryInput::ownsTableInput(
                    inventoryWasOpen,inventory.active(),cardInventory.consumeGameplay);
                const bool blackjackModeChanged=!joinBlackjack && tableInput && blackjackFocus && !menuBlocks && blackjackBEdge;
                if(blackjackModeChanged) {
                    blackjackEngaged=!blackjackEngaged;
                    if(blackjackEngaged) blackjackRelaxLook.capture(camera);
                    else blackjackRelaxLook.restore(camera);
                }
                const bool blackjackSeatItems=tableInput && blackjackFocus && !menuBlocks &&
                    !joinBlackjack && !blackjackEngaged && !blackjackBEdge;
                engine->update(tableInput && !blackjackModeChanged && blackjackFocus && !menuBlocks);
                // Start from the live wallet after this frame's roulette tick; apply
                // only a confirmed local action's change back to that same stack.
                bool blackjackAction=false;
                const bool blackjackStarting=blackjack.round.phase()!=Poker3D::BlackjackRound::Phase::Playing;
                const int oldChips=holdem->localStack();
                int chips=oldChips;
                const int tickets=holdem->soloPrizes().tickets();
                const bool leave=(!joinBlackjack && tableInput && (blackjackPress||escapeEdge) && blackjackFocus) ||
                                 !inside || !soloInventory;
                if(leave) {
                    blackjack.round.standAndFinish(chips);
                    blackjack.seated=false;blackjackEngaged=false;camera=blackjackSavedCamera;footsteps.reset();
                    roomHud.remove("casino.blackjack.mode");
                    blackjackShowCards=false;blackjackCards.clear();
                    Poker3D::playEffect("stand",true);
                } else if(!joinBlackjack && blackjackEligible && tableInput && blackjackEngaged && !blackjackModeChanged) {
                    blackjackAction=blackjack.act(chips,blackjackSmoke?(frames<6?&blackjackDoubleDeck:&blackjackSplitDeck):nullptr);
                    blackjackShowCards=blackjackShowCards||blackjackAction;
                }
                if(chips!=oldChips) holdem->applyRouletteBalance(chips,tickets);
                if(blackjackSmoke) {
                    if((frames==0 && blackjackEngaged) || (frames==1 && !blackjackEngaged))
                        throw std::runtime_error("Blackjack did not seat relaxed and engage with B");
                    using BJ=Poker3D::BlackjackRound;
                    const bool debitAndMask=holdem->localStack()==blackjackSmokeStart-10 &&
                        blackjack.round.phase()==BJ::Phase::Playing && blackjack.round.dealerCardCount()==1 &&
                        blackjack.round.dealerCard(1).rank==0;
                    if(frames==2 && !debitAndMask)
                        throw std::runtime_error("Blackjack fixture initial wager or dealer mask failed");
                    if(frames==4 && (blackjack.round.phase()!=BJ::Phase::Result ||
                        blackjack.round.hand(0).stake!=20 || holdem->localStack()!=blackjackSmokeStart+20))
                        throw std::runtime_error("Blackjack fixture double settlement failed");
                    if(frames==8 && (blackjack.round.handCount()!=2 || holdem->localStack()!=blackjackSmokeStart))
                        throw std::runtime_error("Blackjack fixture split debit failed");
                    if(frames==12 && (blackjack.round.hand(0).outcome!=BJ::Outcome::Won ||
                        blackjack.round.hand(1).outcome!=BJ::Outcome::Push ||
                        holdem->localStack()!=blackjackSmokeStart+30 || blackjack.round.dealerCardCount()!=2))
                        throw std::runtime_error("Blackjack fixture split settlement failed");
                }
                if(blackjack.seated) {
                    if(blackjackShowCards) blackjackCards.sync(*engine,blackjackOrigin,unsigned(blackjack.seat),blackjack.round,
                        blackjackAction,blackjackStarting,std::clamp(dt,0.f,.25f));
                    camera.position=blackjackOrigin+blackjackFeet[blackjack.seat]+glm::vec3(0.f,1.23f,0.f);
                    if(blackjackModeChanged && blackjackEngaged)
                        aimCardSeat(camera.position,blackjackOrigin+blackjackFelt[blackjack.seat]);
                    const auto feet=blackjackOrigin+blackjackFeet[blackjack.seat];
                    serviceSeatedItems(cardInventory,blackjackSeatItems && inside,feet);
                    const auto towards=blackjackOrigin-feet;
                    avatars.setItemHeld(0,holdem->soloPrizes().inventory().held(Poker3D::SoloPrizes::localPlayer)!=nullptr);
                    avatars.advance(std::clamp(dt,0.f,.05f),false,feet,std::atan2(towards.x,towards.z),
                        Poker3D::Motion::Sit,0.f,0.f);
                    drawHeldInventory(soloInventory);
                }
                // Wallet writes may refresh the poker renderer independently.
                // This seated branch owns the frame and skips poker's usual cleanup.
                Poker3D::clearPokerTableHud(roomHud,"holdem");
                Poker3D::clearPokerTableHud(roomHud,"online");
                blackjack.hud(roomHud,false,chips,blackjackEngaged);
                if(blackjack.seated) roomHud.set("casino.blackjack.mode",
                    blackjackEngaged?"B: Relax | I: Inventory | E: Stand":"B: Play | I: Inventory | E: Stand",
                    Caldera::Engine::HudAnchor::Center,0.f,145.f);
                walletHud.refresh(0,chips,static_cast<unsigned>(tickets),true);
                vitalsHud.draw(hudWidth,hudHeight,vitals,!menuBlocks && !inventory.statsVisible());
                const auto relaxFov=aimingFov(blackjack.seated && blackjackSeatItems &&
                                             !inventory.active() && !escapeEdge && !frameLimit,ordinaryCardFov);
                const auto renderedCardFov=Poker3D::CardTableLook::lens(
                    blackjack.seated && blackjackEngaged,relaxFov,55.f);
                if(blackjackSmoke && !blackjackEngaged && renderedCardFov!=ordinaryCardFov)
                    throw std::runtime_error("Blackjack relaxed seat overrode walking FOV");
                roomHud.draw(hudWidth,hudHeight,!menuBlocks && !inventory.statsVisible());
                if(blackjack.seated) avatars.maskLocalBodyInFirstPerson();
                drawCardRoom(renderedCardFov);
                if(blackjackSmoke && frames==14) {
                    const auto rendered=engine->getLastValidDrawnFrameForCurrentSurface();
                    if(!rendered || rendered->serial<=blackjackSmokeDraw || blackjack.seated ||
                        holdem->localStack()!=blackjackSmokeStart+30)
                        throw std::runtime_error("Blackjack fixture close or real draw failed");
                    blackjackSmokePassed=true;
                }
                if(++frames==1) std::cout<<"Poker3D first draw completed.\n"<<std::flush;
                if(frameLimit && frames>=frameLimit) break;
                paceGameplay(now);
                continue;
            }
            blackjack.hud(roomHud,blackjackNearest>=0,holdem?holdem->localStack():0);
            }
#ifdef POKER3D_SCREEN_SPRITES
            if(baccaratGame && holdem) {
                const bool focused=baccaratSmoke||glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE;
                const bool eligible=inside && focused && !menuBlocks && !doorOwnsE && !boothWasOpen && !seated &&
                    rouletteSeat<0 && !blackjack.seated && jump.canSit() && !holdem->isLocalTurn();
                auto candidate=eligible?baccaratGame->eligibleSeat(camera.position,camera.forward,
                    walk.eye-glm::vec3(0,1.464f,0)):-1;
                const bool fixtureEnter=baccaratSmoke&&(frames==2 || frames==21);
                if(fixtureEnter) candidate=1;
                baccaratGame->prompt(candidate);
                const bool enteredBaccarat=!baccaratGame->active() && candidate>=0 && (baccaratEEdge||fixtureEnter);
                if(enteredBaccarat) {
                    if(baccaratSmoke&&frames==2) baccaratInitial=holdem->localStack();
                    baccaratSavedCamera=camera;
                    baccaratGame->enter(candidate,native);
                    baccaratMenu=false;
                    baccaratBWas=glfwGetKey(native,GLFW_KEY_B)==GLFW_PRESS;
                    setGameplayCursor(true);
                    footsteps.reset();
                }
                if(baccaratSmoke&&frames==5&&holdem->localStack()==baccaratInitial-20 &&
                    baccaratGame->table().stage()==Poker3D::Baccarat::Stage::Betting) baccaratChecks|=1u;
                if(baccaratSmoke&&frames==20&&!baccaratGame->active()&&baccaratGame->table().paid() &&
                    std::int64_t(holdem->localStack())==baccaratInitial-20+baccaratGame->table().returned()) baccaratChecks|=2u;
                if(baccaratGame->active()) {
                    wasSeat=rouletteWasE=cashierEWas=tableE;
                    const bool inventoryWasOpen=inventory.active();
                    const bool b=baccaratSmoke ? frames==3 : glfwGetKey(native,GLFW_KEY_B)==GLFW_PRESS;
                    const bool bEdge=b&&!baccaratBWas;
                    baccaratBWas=b;
                    const auto cardInventory=tickInventory(focused && !menuBlocks,
                        !enteredBaccarat && !baccaratMenu && !bEdge);
                    const bool tableInput=Poker3D::RouletteInventoryInput::ownsTableInput(
                        inventoryWasOpen,inventory.active(),cardInventory.consumeGameplay);
                    bool closedPanel=false;
                    if(tableInput && focused && !menuBlocks && !enteredBaccarat && (bEdge || (baccaratMenu && escapeEdge))) {
                        baccaratMenu=!baccaratMenu;
                        setGameplayCursor(!baccaratMenu);
                        baccaratGame->suspendPanel(native);
                        closedPanel=true;
                    }
                    if(baccaratSmoke && ((frames==2 && baccaratMenu) || (frames==3 && !baccaratMenu)))
                        throw std::runtime_error("Baccarat did not seat relaxed and engage with B");
                    if(inventoryWasOpen || inventory.active() || cardInventory.consumeGameplay)
                        baccaratGame->suspendPanel(native);
                    const bool baccaratSeatItems=tableInput && focused && !menuBlocks &&
                        !enteredBaccarat && !baccaratMenu && !bEdge && !closedPanel;
                    engine->update(baccaratSeatItems);
                    const auto lookCamera=camera;
                    camera.position=baccaratGame->position()+glm::vec3(0.f,1.23f,0.f);
                    const auto relaxFov=aimingFov(baccaratSeatItems && !inventory.active() &&
                                                 !escapeEdge && !frameLimit,ordinaryCardFov);
                    const auto renderedCardFov=Poker3D::CardTableLook::lens(baccaratMenu,relaxFov,51.f);
                    if(baccaratMenu) {
                        aimCardSeat(baccaratGame->viewEye(),baccaratGame->viewAim());
                        camera.fov=renderedCardFov; // Same projection for picking and draw.
                    }
                    if(baccaratSmoke && !baccaratMenu && renderedCardFov!=ordinaryCardFov)
                        throw std::runtime_error("Baccarat relaxed seat overrode walking FOV");
                    const bool stand=!inside || (tableInput && !closedPanel &&
                        (escapeEdge || baccaratEEdge) && !enteredBaccarat) || (baccaratSmoke&&frames==7);
                    const auto selected=baccaratSmoke&&frames==4 ? std::optional<unsigned>(2) : std::nullopt;
                    const bool clickedStand=!stand&&tableInput&&baccaratMenu&&!closedPanel&&
                        baccaratGame->panel(native,camera,baccaratNow,holdem->localStack(),baccaratWallet,selected);
                    roomHud.set("baccarat.look-controls",baccaratMenu?"B: Relax | I: Inventory | E: Stand":"B: Play | I: Inventory | E: Stand",
                        Caldera::Engine::HudAnchor::Center,0.f,145.f);
                    if(stand || clickedStand) {
                        baccaratGame->leave(native);
                        setGameplayCursor(true);
                        footsteps.reset();
                        camera=baccaratSavedCamera;
                        baccaratMenu=false;
                        roomHud.remove("baccarat.look-controls");
                    } else {
                        serviceSeatedItems(cardInventory,baccaratSeatItems && inside,baccaratGame->position());
                        avatars.setItemHeld(0,holdem->soloPrizes().inventory().held(Poker3D::SoloPrizes::localPlayer)!=nullptr);
                        avatars.advance(std::clamp(dt,0.f,.05f),false,baccaratGame->position(),
                            baccaratGame->heading(),Poker3D::Motion::Sit,0.f,0.f);
                        drawHeldInventory(soloInventory);
                        const Poker3D::HudViewport bacViewport(native);
                        Poker3D::clearPokerTableHud(roomHud,"holdem");
                        Poker3D::clearPokerTableHud(roomHud,"online");
                        roomHud.draw(bacViewport.width,bacViewport.height,!menuBlocks && !inventory.active());
                        if(!baccaratMenu) avatars.maskLocalBodyInFirstPerson();
                        drawCardRoom(renderedCardFov);
                        if(baccaratMenu) camera=lookCamera;
                        if(++frames==1) std::cout<<"Poker3D first draw completed.\n"<<std::flush;
                        if(baccaratSmoke&&frames>=22&&baccaratGame->table().stage()==Poker3D::Baccarat::Stage::Result)
                            baccaratChecks|=4u;
                        if(frameLimit && frames>=frameLimit) break;
                        paceGameplay(now);
                        continue;
                    }
                    engine->draw();
                    if(++frames==1) std::cout<<"Poker3D first draw completed.\n"<<std::flush;
                    if(frameLimit && frames>=frameLimit) break;
                    paceGameplay(now);
                    continue;
                }
            }
#endif
            if(casinoInterior && (holdem || onlineRoulette) && !holdemSmoke && !casinoTravelSmoke && !outdoor && !doorOwnsE) {
                namespace R=Poker3D::RoulettePlacement;
                unsigned t=rouletteTable;
                if(rouletteSeat<0) {
                    float nearestTable=std::numeric_limits<float>::max();
                    for(unsigned i=0;i<R::tableCount;++i) for(const auto& seat:rouletteSeats) {
                        const auto offset=R::localToWorld(seat,i)-walk.eye;
                        const auto distance=offset.x*offset.x+offset.z*offset.z;
                        if(distance<nearestTable) {nearestTable=distance;t=i;}
                    }
#ifdef POKER3D_STEAM_PLAYTEST
                    if(onlineRoulette) if(auto occupied=rouletteSeatFor(localSlot)) t=occupied->first;
#endif
                }
                auto& rouletteRound=rouletteSolo[t].round;
                auto& rouletteStakes=rouletteAllStakes[t];
                auto& rouletteChips=rouletteChipViews[t];
                auto& rouletteWinner=rouletteWinnerViews[t];
#ifdef POKER3D_STEAM_PLAYTEST
                auto& onlineStation=rouletteNet[t];
                auto& localRoulette=onlineStation.state;
                auto& netRound=onlineStation.round;
                auto& rouletteGate=onlineStation.gate;
                auto& rouletteReplica=onlineStation.replica;
                auto rouletteReceived=onlineStation.received;
#endif
                const bool e=rouletteSmoke?(frames==0||frames==(rouletteAwaySmoke?133u:rouletteRoundSmoke?396u:19u)||
                    (rouletteSecondSmoke && (frames==180 || frames==190))):
                    glfwGetKey(native,GLFW_KEY_E)==GLFW_PRESS;
                const bool b=rouletteSmoke?(frames==2||(!rouletteSecondSmoke && frames==(rouletteAwaySmoke?100u:rouletteRoundSmoke?388u:14u))):
                    glfwGetKey(native,GLFW_KEY_B)==GLFW_PRESS;
                const bool next=glfwGetKey(native,GLFW_KEY_N)==GLFW_PRESS;
                const bool restartRound=next && !rouletteWasNext;
                rouletteWasNext=next;
                const bool left=rouletteSmoke?(frames==8||frames==10||(rouletteRoundSmoke && frames==15)):glfwGetMouseButton(native,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS;
                const bool plus=rouletteSmoke?frames==9:glfwGetKey(native,GLFW_KEY_UP)==GLFW_PRESS;
                const bool minus=rouletteRoundSmoke?frames==14:glfwGetKey(native,GLFW_KEY_DOWN)==GLFW_PRESS;
                const bool undo=rouletteSmoke?(frames==11||(rouletteRoundSmoke && frames==13)):glfwGetKey(native,GLFW_KEY_BACKSPACE)==GLFW_PRESS;
                const bool eEdge=e&&!rouletteWasE,bEdge=b&&!rouletteWasB;
                const bool mouseEdge=left&&!rouletteWasMouse;
                const bool plusEdge=plus&&!rouletteWasPlus,minusEdge=minus&&!rouletteWasMinus,undoEdge=undo&&!rouletteWasUndo;
                rouletteWasE=e;rouletteWasB=b;rouletteWasMouse=left;
                rouletteWasPlus=plus;rouletteWasMinus=minus;rouletteWasUndo=undo;
                using Caldera::Engine::HudAnchor;
                const Poker3D::HudViewport hudViewport(native);
                const int hudWidth=hudViewport.width,hudHeight=hudViewport.height;
                const bool focused=rouletteSmoke || glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE;
                const auto local=R::worldToLocal(walk.eye,t);
                int nearest=local.x<-.39f?0:local.x<.55f?1:2;
                const auto seatPoint=R::localToWorld(rouletteSeats[nearest],t);
                bool near=glm::length(glm::vec2(walk.eye.x-seatPoint.x,walk.eye.z-seatPoint.z))<.90f;
#ifdef POKER3D_STEAM_PLAYTEST
                if(onlineRoulette) {
                    std::array<float,RW::seats> distances{};
                    for(unsigned i=0;i<RW::seats;++i) {
                        const auto a=R::localToWorld(rouletteSeats[i],t)-walk.eye;
                        distances[i]=a.x*a.x+a.z*a.z;
                    }
                    const auto available=RW::nearestAvailable(distances,localRoulette.seat);
                    near=available!=RW::noSeat && std::abs(walk.eye.y-1.464f)<.40f;
                    if(near) nearest=available;
                }
#endif
                const auto toTable=R::originAt(t)+glm::vec3(.2f,.8f,0.f)-walk.eye;
                const bool aimed=glm::dot(camera.forward,toTable)>0.f;
                auto enter=[&](int seat) {
                    rouletteTable=t;rouletteSeat=seat;rouletteStand=walk.eye;rouletteSavedCamera=camera;
                    walk.eye=R::localToWorld(rouletteSeats[seat],t)+glm::vec3(0,1.464f,0);walk.velocity={};
                    rouletteBets={};rouletteMenu=false;rouletteBlend=0.f;rouletteCinematic={};rouletteJustSat=true;
                    rouletteCues.reset();
                    camera.yaw=-90.f;camera.pitch=-18.f;camera.updateVectors();
                    wasView=glfwGetKey(native,GLFW_KEY_V)==GLFW_PRESS;
                };
                auto leave=[&] {
                    const auto exit=walk.chairEgress(walk.eye,rouletteStand);
                    walk.eye=exit.value_or(CasinoLayout::lobbySpawn+glm::vec3(0,1.464f,0));
                    walk.velocity={};
                    rouletteSeat=-1;camera=rouletteSavedCamera;
                    rouletteMenu=false;setGameplayCursor(true);
                    roomHud.remove("roulette.status");roomHud.remove("roulette.bet");roomHud.remove("roulette.enter");
                    roomHud.remove("roulette.winner");roomHud.remove("roulette.prompt");
                    Poker3D::RouletteHud::clear(roomHud);
                    rouletteHud.clear();
                    rouletteCues.reset();
                    wasSeat=true;
                };
#ifdef POKER3D_STEAM_PLAYTEST
                if(onlineRoulette) {
                    const auto s=localRoulette.seat[localSlot];
                    if(s<RW::seats && rouletteSeat<0) enter(s);
                    else if(s==RW::noSeat && rouletteSeat>=0) leave();
                }
#endif
                if(rouletteSeat<0) {
                    // Wagers stay at the wheel even when their owner walks to a
                    // different table. Only the currently occupied chair is exclusive.
                    const bool canSit=focused && !menuBlocks && !boothWasOpen && !seated && jump.canSit() && near && aimed;
                    std::string seatPrompt=canSit?"E: Sit at roulette "+std::to_string(t+1):"";
#ifdef POKER3D_STEAM_PLAYTEST
                    if(canSit && onlineRoulette && localRoulette.phase!=Round::Phase::Idle)
                        seatPrompt+=" / "+Presentation::phaseText(localRoulette.phase,localRoulette.ms,true);
#endif
                    roomHud.set("roulette.enter",seatPrompt,HudAnchor::Center,0,112);
                    if(canSit && eEdge) {
#ifdef POKER3D_STEAM_PLAYTEST
                        if(onlineRoulette) {sendRoulette(t,RW::Action::Sit,nearest);wasSeat=true;}
                        else
#endif
                        enter(nearest);
                        if(rouletteSecondSmoke && frames==180) {
                            const auto state=rouletteRound.snapshot(roundClock);
                            rouletteReseatSmokeVerified=t==1 && rouletteSeat>=0 &&
                                state.phase==Round::Phase::Spinning && state.staked[0]==1;
                        }
                    }
                }
                if(rouletteSeat>=0) {
                    // The roulette early-render path skips the normal poker tick.
                    // Drop only its stale presentation; independent away-turn
                    // warnings, wallets, health and inventory remain untouched.
                    Poker3D::clearPokerTableHud(roomHud,"holdem");
                    Poker3D::clearPokerTableHud(roomHud,"online");
                    // Tick the overlay first. It restores the underlying cursor
                    // mode on close (Normal for betting, captured at the seat).
                    const bool inventoryWasOpen=inventory.active();
                    using Poker3D::RouletteInventoryInput::acceptsSeatActions;
                    using Poker3D::RouletteInventoryInput::acceptsWagers;
                    const bool changingMode=eEdge || bEdge || escapeEdge || rouletteJustSat;
                    const bool inputReady=focused && !menuBlocks;
                    const auto rouletteInventory=tickInventory(inputReady,
                        acceptsSeatActions(inputReady,true,rouletteMenu,rouletteBlend,changingMode));
                    const bool rouletteOwnsInput=Poker3D::RouletteInventoryInput::ownsTableInput(
                        inventoryWasOpen,inventory.active(),rouletteInventory.consumeGameplay);
                    if(onlineRoulette && focused && !menuBlocks && rouletteOwnsInput && eEdge && !rouletteJustSat) {
#ifdef POKER3D_STEAM_PLAYTEST
                        sendRoulette(t,RW::Action::Stand);
                        rouletteMenu=false;setGameplayCursor(true);
#endif
                    } else if(rouletteMenu && (!focused || (rouletteOwnsInput && (escapeEdge || bEdge)))) {
                        rouletteMenu=false;setGameplayCursor(true);
                    } else if(!rouletteMenu && rouletteOwnsInput && focused && !menuBlocks && bEdge) {
                        rouletteMenu=true;setGameplayCursor(false);
                        if(!onlineRoulette && actualRound && rouletteRound.snapshot(roundClock).phase==Round::Phase::Idle)
                            rouletteRound.open(roundClock);
                    } else if(!onlineRoulette && rouletteOwnsInput && !menuBlocks && focused && eEdge &&
                              !rouletteJustSat) {
                        if(rouletteSecondSmoke && frames==133 && !rouletteMenu)
                            throw std::runtime_error("Roulette stand smoke did not start from the betting camera");
                        leave();
                    }
                    rouletteJustSat=false;
                    if(rouletteSeat>=0) {
                        const bool playerControls=acceptsSeatActions(inputReady,rouletteOwnsInput,
                            rouletteMenu,rouletteBlend,changingMode);
                        constexpr float ordinaryFov=Caldera::Engine::Engine::defaultViewFieldOfView;
                        const bool zoomAllowed=playerControls && !rouletteInventory.consumeGameplay;
                        float rouletteFov=aimingFov(zoomAllowed && !frameLimit,ordinaryFov);
                        if(rouletteSecondSmoke && frames>=180 && frames<=183) {
                            if(frames==182) rouletteSmokeZoom.scroll(true,2.0);
                            rouletteFov=rouletteSmokeZoom.update(zoomAllowed,frames==181 || frames==182,ordinaryFov);
                        }
                        const float rouletteEyeZoom=Poker3D::HoldZoom::intensity(rouletteFov,ordinaryFov);
                        const bool viewKey=glfwGetKey(native,GLFW_KEY_V)==GLFW_PRESS;
                        if(playerControls && !rouletteInventory.consumeGameplay && viewKey && !wasView)
                            thirdPerson=!thirdPerson;
                        wasView=viewKey;

                        engine->update(playerControls && !rouletteInventory.consumeGameplay);
                        auto rouletteBaseCamera=camera;
                        constexpr float seatHeading=Poker3D::RouletteSeatPose::facing;
                        const auto rouletteGaze=Poker3D::SeatedGaze::fromView(
                            rouletteBaseCamera.yaw,rouletteBaseCamera.pitch,seatHeading);
                        if(!onlineRoulette && actualRound && rouletteMenu && inputReady && rouletteOwnsInput && !changingMode && restartRound) {
                            rouletteRound.resetResult();
                            if(rouletteRound.snapshot(roundClock).phase==Round::Phase::Idle)
                                rouletteRound.open(roundClock);
                        }
                        auto view=rouletteRound.snapshot(roundClock);
                        unsigned viewPeer=0;
                        const auto spot=R::localToWorld(rouletteSeats[rouletteSeat],t);
                        const Poker3D::Net::Room* roulettePoses=nullptr;
#ifdef POKER3D_STEAM_PLAYTEST
                        Poker3D::Net::Room drawRoulettePoses{};
                        if(onlineRoulette) {
                            viewPeer=localSlot;
                            const auto since=std::chrono::duration_cast<std::chrono::milliseconds>(
                                now-rouletteReceived).count();
                            view.phase=localRoulette.phase;
                            view.remainingMs=steamRoom->isHost()?localRoulette.ms:
                                rouletteReplica.remainingMs(static_cast<unsigned>(std::clamp<int64_t>(since,0,15000)));
                            view.pocket=localRoulette.pocket;
                            view.roundId=localRoulette.round;
                            view.awards[viewPeer]=localRoulette.award;
                            for(auto value:localRoulette.own) view.staked[viewPeer]+=value;
                            steamRoom->tick(std::clamp(dt,0.f,.1f),{spot.x,spot.y,spot.z,seatHeading,0.f,
                                static_cast<uint8_t>(Poker3D::Motion::Sit),true,rouletteGaze.encode(),{},Poker3D::Net::packEyeZoom(rouletteEyeZoom),Poker3D::Net::PoseScene::Interior},
                                [&](unsigned slot){return onlineItems.publicEquipped(*steamRoom,slot);});
                            if(steamRoom->lostHost()) {toTitle("The host left or the connection was lost.");continue;}
                            if(steamRoom->isHost()) {
                                syncOnlineSeats();
                                hostTable.updateAutoStart(Poker3D::Phase2::HostTable::Clock::now());
                            }
                            publishTable();
                            if(const auto hand=localPokerHand()) {
                                const auto& state=onlineSnapshots[*hand];
                                drawTurnNotice(!menuBlocks && state && state->actor==static_cast<int>(localSlot),hudHeight,true);
                            } else drawTurnNotice(false,hudHeight);
                            drawRoulettePoses=steamRoom->poses();
                            for(unsigned peer=0;peer<Poker3D::Net::capacity;++peer) {
                                auto& pose=drawRoulettePoses[peer];
                                if(pose.scene!=Poker3D::Net::PoseScene::Interior) {pose.active=false;continue;}
                                const auto seat=rouletteSeatFor(peer);
                                const auto key=steamRoom->seatTagFor(peer);
                                const auto table=Poker3D::TableSeatWire::table(key);
                                if(seat) {
                                    Poker3D::RouletteSeatPose::useVisualSeat(pose,
                                        R::localToWorld(rouletteSeats[seat->second],seat->first));
                                } else if(table<tableCount) {
                                    const auto point=tableLayouts[table].seat(Poker3D::TableSeatWire::stool(key)).anchor;
                                    pose.x=point.x;pose.y=point.y;pose.z=point.z;
                                    pose.motion=static_cast<uint8_t>(Poker3D::Motion::Sit);
                                }
                            }
                            roulettePoses=&drawRoulettePoses;
                            playRemoteFootsteps(drawRoulettePoses,spot,now,!frameLimit && focused && !menuBlocks);
                        }
#endif
                        // Seating and the B camera are independent of round authority.
                        // Always advance room items; only relaxed seating may create actions.
                        serviceSeatedItems(rouletteInventory,playerControls,spot);
                        bool rouletteItemHeld=soloInventory &&
                            holdem->soloPrizes().inventory().held(Poker3D::SoloPrizes::localPlayer)!=nullptr;
#ifdef POKER3D_STEAM_PLAYTEST
                        rouletteItemHeld=rouletteItemHeld || (onlineInventory && onlineItems.held(0)!=nullptr);
                        for(unsigned slot=0;slot<Poker3D::Net::capacity;++slot)
                            if(slot!=localSlot) avatars.setItemHeld(slot,
                                Poker3D::Net::remoteEquipped(roulettePoses,slot,localSlot)!=Poker3D::Net::EquippedVisual::Empty);
#endif
                        avatars.setItemHeld(localSlot,rouletteItemHeld);
                        avatars.advance(std::clamp(dt,0.f,.05f),false,Poker3D::RouletteSeatPose::visualRoot(spot),
                                       seatHeading,Poker3D::Motion::Sit,
                                       0.f,0.f,localSlot,roulettePoses,0.f,rouletteGaze,rouletteEyeZoom);
                        drawPlayerColliders(physicsDebug);
                        rouletteBaseCamera.fov=rouletteFov;
                        rouletteBaseCamera.position=avatars.hostEyePivot()+glm::vec3(0,0,-.07f);
                        if(thirdPerson) {
                            const auto pivot=avatars.hostEyePivot()-glm::vec3(0,.18f,0);
                            rouletteBaseCamera.position=pivot;
                            for(float d=.10f;d<=1.60f;d+=.10f) {
                                const auto candidate=pivot-rouletteBaseCamera.forward*d;
                                if(!CasinoLayout::permitsFeet(candidate) || candidate.y<.18f ||
                                   candidate.y>CasinoLayout::maxCeiling-.14f ||
                                   std::any_of(stationProps.begin(),stationProps.end(),
                                       [&](const auto& prop){return prop.blocksCamera(candidate,.14f);})) break;
                                rouletteBaseCamera.position=candidate;
                            }
                        }
                        const auto visEye=rouletteBaseCamera.position;
                        namespace Cine=Poker3D::RouletteCinematic;
                        const bool wheelView=view.phase==Round::Phase::Spinning;
                        rouletteCinematic.update(rouletteSmoke?.05f:dt, rouletteMenu, wheelView);
                        rouletteBlend=rouletteCinematic.modalBlend();
                        const Cine::Pose seatView{visEye,rouletteBaseCamera.yaw,rouletteBaseCamera.pitch,rouletteBaseCamera.fov};
                        const auto casinoView=rouletteCinematic.compose(seatView,
                            R::localToWorld({.41f,3.05f,0.f},t),R::localToWorld(R::wheelMount,t),
                            float(hudWidth)/std::max(1,hudHeight));
                        camera.position=casinoView.position;
                        camera.yaw=casinoView.yaw;camera.pitch=casinoView.pitch;
                        camera.fov=casinoView.fov;camera.updateVectors();
                        if(rouletteSecondSmoke && frames>=180 && frames<=183) {
                            const float expected=frames==181?.65f:frames==182?.55f:1.f;
                            if(std::abs(camera.fov-ordinaryFov*expected)>.02f ||
                               ((rouletteEyeZoom>0.f)!=(expected<1.f)))
                                throw std::runtime_error("Roulette seated zoom failed hold, scroll or release");
                            ++rouletteZoomSmokeSteps;
                        }
                        if(rouletteRoundSmoke && !rouletteAwaySmoke && frames==185 &&
                           (!wheelView || rouletteCinematic.canPick(wheelView) ||
                            glm::distance(camera.position,R::localToWorld(R::wheelMount+glm::vec3(0,1.05f,0),t))>1.f))
                            throw std::runtime_error("Roulette B camera failed to transition to the spinning wheel");
                        std::string detail;
                        if(acceptsWagers(inputReady,rouletteOwnsInput,rouletteCinematic.canPick(wheelView),changingMode) && hudViewport.hasPointer()) {
                            double mx=0,my=0;glfwGetCursorPos(native,&mx,&my);
                            const glm::ivec2 logical(hudViewport.logicalWidth,hudViewport.logicalHeight);
                            const glm::ivec2 framebuffer(hudWidth,hudHeight);
                            const auto projectFelt=[&](glm::vec2 cell,glm::ivec2 viewport,glm::ivec2 fb) {
                                const auto p=R::localToWorld({cell.x,Poker3D::RoulettePreview::feltHeight,cell.y},t);
                                auto projection=glm::perspective(glm::radians(camera.fov),float(fb.x)/fb.y,.1f,500.f);
                                projection[1][1]*=-1.f;
                                const auto clip=projection*camera.view()*glm::vec4(p,1.f);
                                return (glm::vec2(clip)/clip.w+1.f)*glm::vec2(viewport)*.5f;
                            };
                            const auto pickFelt=[&](glm::vec2 point,glm::ivec2 viewport,glm::ivec2 fb) {
                                return Poker3D::RoulettePreview::pick(point,viewport,fb,camera.position,
                                    camera.forward,camera.right,camera.up,camera.fov,t);
                            };
                            glm::vec2 pointer{static_cast<float>(mx),static_cast<float>(my)};
                            if(rouletteSmoke) {
                                const auto& zones=Poker3D::RoulettePreview::zones;
                                pointer=projectFelt(zones[0].center,logical,framebuffer);
                                if(contrastSmoke && (frames==8 || frames==10 || frames==12)) {
                                    for(unsigned z=0;z<zones.size();++z) {
                                        for(unsigned v=0;v<zones[z].count;++v) {
                                            const auto p=projectFelt(zones[z].polygon[v],logical,framebuffer);
                                            if(p.x<logical.x*.05f || p.x>logical.x*.95f ||
                                               p.y<logical.y*.05f || p.y>logical.y*.95f)
                                                throw std::runtime_error("Betting polygon clipped in actual native viewport");
                                            const auto nearEdge=glm::mix(zones[z].center,zones[z].polygon[v],.95f);
                                            if(pickFelt(projectFelt(nearEdge,logical,framebuffer),logical,framebuffer)!=int(z))
                                                throw std::runtime_error("Native betting edge click projection mismatch");
                                        }
                                        if(pickFelt(projectFelt(zones[z].center,logical,framebuffer),logical,framebuffer)!=int(z))
                                            throw std::runtime_error("Native betting click projection mismatch");
                                    }
                                    std::cout<<"Contrast native coverage PASS: framebuffer "<<hudWidth<<"x"<<hudHeight
                                        <<", fov="<<camera.fov<<", 50 centers/all corners; frame "<<frames<<"\n";
                                }
                                if(frames==8) {
                                    for(const auto dims:std::array{glm::ivec4(1280,720,1280,720),
                                                                    glm::ivec4(1280,960,1280,960),
                                                                    glm::ivec4(960,540,1920,1080)}) {
                                        const glm::ivec2 window{dims.x,dims.y},fb{dims.z,dims.w};
                                        for(unsigned z=0;z<zones.size();++z)
                                            if(pickFelt(projectFelt(zones[z].center,window,fb),window,fb)!=static_cast<int>(z))
                                                throw std::runtime_error("Roulette projected felt missed the authored betting cell");
                                    }
                                }
                            }
                            const int index=pickFelt(pointer,logical,framebuffer);
                            if(plusEdge) rouletteBets.cycle(1);
                            if(minusEdge) rouletteBets.cycle(-1);
#ifdef POKER3D_STEAM_PLAYTEST
                            if(onlineRoulette) {
                                if(undoEdge) sendRoulette(t,RW::Action::Undo);
                                if(mouseEdge && index>=0) {
                                    const auto amount=Poker3D::RoulettePreview::Bets::denominations[rouletteBets.pick];
                                    const auto it=std::find(RW::denominations.begin(),RW::denominations.end(),amount);
                                    if(it!=RW::denominations.end()) sendRoulette(t,RW::Action::Place,RW::noSeat,index,
                                        static_cast<unsigned>(it-RW::denominations.begin()));
                                }
                            } else
#endif
                            if(actualRound) {
                                auto w=getWallet();
                                if(undoEdge && rouletteRound.undo(roundClock,0,w)) applyWallet(w);
                                if(mouseEdge && index>=0 && rouletteRound.place(roundClock,0,static_cast<size_t>(index),
                                    Poker3D::RoulettePreview::Bets::denominations[rouletteBets.pick],w)) applyWallet(w);
                            } else {
                                if(undoEdge) rouletteBets.undo();
                                if(mouseEdge) rouletteBets.place(index,static_cast<unsigned>(std::max(0,holdem->localStack())));
                                if(rouletteSmoke && frames==12)
                                    rouletteUiVerified=rouletteBets.total==1 && rouletteBets.totals[0]==1 && rouletteBets.totals[1]==0;
                            }
                            if(index>=0) {
                                auto total=actualRound?rouletteRound.zoneStaked(0,static_cast<size_t>(index)):rouletteBets.totals[index];
#ifdef POKER3D_STEAM_PLAYTEST
                                if(onlineRoulette) total=localRoulette.own[index];
#endif
                                detail=std::string(Poker3D::RoulettePreview::zones[index].label)+": "+std::to_string(total)+" chips";
                            }
                        }
                        roomHud.remove("roulette.enter");
                        Round::Wallet balance{};
                        bool confirmedBalance=true;
                        if(!onlineRoulette) {
                            balance=getWallet();
                            view=rouletteRound.snapshot(roundClock);
                            if(rouletteRoundSmoke) {
                                if((frames==7 || frames==13) &&
                                   (view.phase!=Round::Phase::Waiting || view.remainingMs!=0 || view.staked[0]!=0))
                                    throw std::runtime_error("Roulette countdown advanced without an accepted wager");
                                if((frames==8 || frames==15) &&
                                   (view.phase!=Round::Phase::Betting || view.remainingMs!=Round::BettingMs || view.staked[0]!=1))
                                    throw std::runtime_error("Roulette first wager failed to start a fresh 15-second window");
                            }
                            for(unsigned z=0;z<rouletteStakes[0].size();++z)
                                rouletteStakes[0][z]=actualRound?rouletteRound.zoneChipStack(0,z):rouletteBets.zoneChipStack(z);
                        }
#ifdef POKER3D_STEAM_PLAYTEST
                        else if(steamRoom->isHost()) {
                            balance=netWallet(0);
                            view=netRound.snapshot(netClock());
                            for(unsigned peer=0;peer<Round::SeatCount;++peer)
                                for(unsigned z=0;z<rouletteStakes[peer].size();++z)
                                    rouletteStakes[peer][z]=rouletteGate.creditAllowed(peer)?netRound.zoneChipStack(peer,z):0;
                        } else {
                            // Only the room wallet feed owns displayed balances. Roulette station
                            // snapshots can interleave and never overwrite the newer room ledger.
                            confirmedBalance=onlineWallet.has_value();
                            if(onlineWallet) balance.chips=static_cast<unsigned>(std::max(0,onlineWallet->chips));
                            balance.tickets=onlineItems.syncedTickets().value_or(0);
                        }
#endif
                        rouletteChips.update(*engine,rouletteStakes,t);
                        rouletteWinner.update(*engine,view.phase,view.pocket,t);
                        if(rouletteRoundSmoke && view.phase==Round::Phase::Result &&
                           rouletteWinner.shownZone()!=Poker3D::RouletteWinner::zoneFor(view.phase,view.pocket))
                            throw std::runtime_error("Roulette winner not outlined on the felt.");
                        const auto stake=actualRound?view.staked[viewPeer]:rouletteBets.total;
                        if(actualRound)
                            rouletteCues.update(view.phase,view.roundId,stake,view.awards[viewPeer].chips,
                                [](const char* clip){Poker3D::playEffect(clip);});
                        auto phase=Presentation::phaseText(view.phase,view.remainingMs,onlineRoulette);
                        const auto winnerLabel=view.phase==Round::Phase::Result?
                            Poker3D::RouletteWinner::label(view.pocket):std::string_view{};
                        const auto hudEvent=std::to_string(t)+"/"+std::to_string(view.roundId)+"/"+
                            std::to_string(static_cast<unsigned>(view.phase))+"/"+std::to_string(stake)+"/"+
                            std::to_string(view.pocket)+"/"+std::to_string(view.awards[viewPeer].chips)+"/"+
                            std::to_string(view.awards[viewPeer].tickets)+"/"+
                            std::to_string(rouletteMenu)+"/"+std::to_string(wheelView);
                        roomHud.setPassive("roulette.winner",winnerLabel.empty()?"":"Winner "+std::string(winnerLabel),
                            HudAnchor::Center,0,-190,hudEvent,false,Poker3D::NeutralHud::Tone::Normal);
                        if(!winnerLabel.empty())
                            phase="Returned "+std::to_string(view.awards[viewPeer].chips)+" chips / +"+
                                std::to_string(view.awards[viewPeer].tickets)+" tickets"+(onlineRoulette?"":" / N: Next");
                        Poker3D::RouletteHud::State refined{
                            actualRound?phase:"Preview only",detail,stake,
                            Poker3D::RoulettePreview::Bets::denominations[rouletteBets.pick],
                            rouletteMenu,wheelView,inventory.active(),view.phase==Round::Phase::Result,onlineRoulette,{}};
                        refined.balances={wallet.cash(0),balance.chips,balance.tickets};
#ifdef POKER3D_STEAM_PLAYTEST
                        if(onlineRoulette) {
                            const auto cash=steamRoom->isHost()?hostTable.cashierState(0):onlineWallet;
                            const auto tickets=steamRoom->isHost()?std::optional{balance.tickets}:onlineItems.syncedTickets();
                            refined.balances={cash?std::optional<long long>{cash->money}:std::nullopt,
                                cash?std::optional<long long>{cash->chips}:std::nullopt,tickets};
                        }
#endif
                        const bool refinedRoulette=rouletteHud.draw(hudViewport,refined);
                        if(refinedRoulette) Poker3D::RouletteHud::clear(roomHud);
                        else Poker3D::RouletteHud::update(roomHud,actualRound?phase:"ROULETTE / PREVIEW ONLY",
                            confirmedBalance?std::to_string(balance.chips):"...",stake,hudEvent,
                            view.phase==Round::Phase::Betting || view.phase==Round::Phase::Waiting || !actualRound,
                            rouletteMenu,wheelView,inventory.active(),view.phase==Round::Phase::Result,
                            onlineRoulette,Poker3D::RoulettePreview::Bets::denominations[rouletteBets.pick],detail);
                        if(rouletteSmoke && (frames==8 || frames==10 || frames==12) &&
                           (rouletteChips.count()!=(frames==10?2u:1u) || rouletteChips.height(0,0)!=(frames==10?2u:1u) || stake!=(frames==10?6u:1u)))
                            throw std::runtime_error("Roulette confirmed stake or visible chip missing");
                        if(rouletteSmoke && frames==10 &&
                           (rouletteChips.denomination(0,0,0)!=1u || rouletteChips.denomination(0,0,1)!=5u))
                            throw std::runtime_error("Roulette displayed incorrect mixed-stack denominations");
                        // This seated path draws and continues before the generic wallet HUD.
                        if(refinedRoulette) walletHud.clear();
                        else {
#ifdef POKER3D_STEAM_PLAYTEST
                        if(onlineRoulette) {
                            const auto cash=steamRoom->isHost()?hostTable.cashierState(0):onlineWallet;
                            walletHud.refreshBalances(cash?std::optional{cash->money}:std::nullopt,
                                cash?std::optional{cash->chips}:std::nullopt,
                                steamRoom->isHost()?std::optional{balance.tickets}:onlineItems.syncedTickets(),true);
                        } else
#endif
                        walletHud.refresh(0,static_cast<int>(balance.chips),balance.tickets,true);
                        }
                        vitalsHud.draw(hudViewport.width,hudViewport.height,vitals,!rouletteMenu && !inventory.statsVisible());
                        // The shared wallet can refresh Poker's HUD while applying a
                        // Roulette debit. Show only the seated game's presentation.
                        Poker3D::clearPokerTableHud(roomHud,"holdem");
                        Poker3D::clearPokerTableHud(roomHud,"online");
                        Poker3D::setPokerCountdown(roomHud,{});
                        roomHud.draw(hudViewport.width,hudViewport.height,!inventory.statsVisible());
                        if(!thirdPerson && rouletteBlend<.01f) avatars.maskLocalBodyInFirstPerson();
                        drawHeldInventory(soloInventory || onlineInventory);
#ifdef POKER3D_STEAM_PLAYTEST
                        drawRemoteHeldItems(roulettePoses);
#endif
                        engine->drawWithViewFieldOfView(camera.fov);
                        camera=rouletteBaseCamera;
                        if(++frames==1) std::cout<<"Poker3D first draw completed.\n"<<std::flush;
                        if(frameLimit && frames>=frameLimit) break;
                        paceGameplay(now);
                        continue;
                    }
                }
            }
            if(casinoInterior) roomHud.remove("roulette.winner");
#endif

            const auto viewOrigin = camera.position;
            const Poker3D::HudViewport hudViewport(native);
            const int hudWidth=hudViewport.width,hudHeight=hudViewport.height;
            const bool cashierE=!doorOwnsE && glfwGetKey(native,GLFW_KEY_E)==GLFW_PRESS;
            Poker3D::CashierMenu::TestInput cashierInput;
            if(cashierSmoke) {
                if(frames==6) {glfwSetWindowSize(native,960,640);glfwPollEvents();}
                cashierInput.plus=frames==3;
                cashierInput.digits[1]=frames==17;
                cashierInput.digits[3]=frames==18;
                cashierInput.digits[7]=frames==19;
                cashierInput.escape=frames==12 || (frames>=31 && frames<=33);
                const Poker3D::HudViewport fixtureViewport(native);
                const auto target=frames<16 ? Poker3D::CashierMenu::sliderRect() :
                    Poker3D::CashierMenu::actionRect(Poker3D::CashierMenu::Confirm);
                const auto point=Poker3D::InventoryControlsLayout::fit(fixtureViewport,target);
                cashierInput.x=point.x+point.w*.5f;cashierInput.y=point.y+point.h*.5f;
                cashierInput.pointerDown=frames==8 || frames==9 || frames==21;
            }
            bool onlineCashier=false;
            int cashierMoney=wallet.cash(0),cashierChips=holdem?holdem->localStack():0;
#ifdef POKER3D_STEAM_PLAYTEST
            onlineCashier=onlineInventory && onlineWallet.has_value();
            if(onlineCashier) {
                cashierMoney=onlineWallet->money; cashierChips=onlineWallet->chips;
                cashier.acceptReceipt(onlineWallet->receipt.sequence,onlineWallet->receipt.result);
            }
#endif
            const bool cashierEligible=cashierSmoke || (inside && !doorOwnsE && (soloInventory || onlineCashier) && !seated && !menuBlocks &&
                                       !prizeBooth.active() && !jukebox.active() && !inventory.active());
            const auto cashierEye=glm::vec3(walk.eye.x,1.4f,walk.eye.z);
            const bool stationFloor=std::abs(walk.eye.y-1.464f)<.40f;
            const bool cashierPhysicalAim=cashierEligible && stationFloor &&
                Stations::aim(casinoInterior,Stations::Cashier,viewOrigin,camera.forward,cashierEye).has_value();
            if(cashierSmoke && frames==0 && (!cashierPhysicalAim || !holdem || holdem->handActive()))
                throw std::runtime_error("Fresh cashier fixture has no real aim or has a phantom poker hand");
            const bool cashierAimed=cashierSmoke || cashierPhysicalAim;
            const auto cashierBeforeCamera=camera.position;
            const float cashierBeforeYaw=camera.yaw,cashierBeforePitch=camera.pitch;
            const bool cashierHeld=cashier.tick(native,cashierEligible,cashierAimed,
                cashierSmoke ? (frames==0 || frames==16) : cashierE&&!cashierEWas,
                cashierMoney,cashierChips,wallet.cashierRules(),
                [&](Poker3D::CashierRequest request) -> Poker3D::CashierBalances {
                    if(cashierSmoke) {
                        ++cashierFixtureCalls;cashierFixtureLots=request.lots;
                        const auto result=holdem->exchangeAtCashier(wallet,request);
                        if(result!=Poker3D::ExchangeResult::Applied)
                            throw std::runtime_error("Cashier fixture confirmation rejected");
                        return {result,wallet.cash(0),holdem->localStack()};
                    }
#ifdef POKER3D_STEAM_PLAYTEST
                    if(onlineCashier) {
                        if(steamRoom->isHost()) {
                            syncOnlineSeats();
                            const auto result=hostTable.submitCashier(0,request,
                                !slotHeld(0) && !seated && jump.canSit() && stationFloor && Stations::reachable(casinoInterior,Stations::Cashier,cashierEye));
                            publishTable();
                            return {result,onlineWallet->money,onlineWallet->chips};
                        }
                        if(steamRoom->sendTableIntent(Poker3D::CashierWire::encodeRequest(request)))
                            return {std::nullopt,cashierMoney,cashierChips};
                        return {Poker3D::ExchangeResult::InvalidRequest,cashierMoney,cashierChips};
                    }
#endif
                    const auto result=holdem->exchangeAtCashier(wallet,request);
                    return {result,wallet.cash(0),holdem->localStack()};
                },cashierSmoke?&cashierInput:nullptr,holdem && holdem->handActive());
            if(cashierSmoke) {
                if(camera.position!=cashierBeforeCamera || camera.yaw!=cashierBeforeYaw || camera.pitch!=cashierBeforePitch)
                    throw std::runtime_error("Cashier changed camera");
                if(frames<22 && (cashierFixtureCalls || wallet.cash(0)!=5000 || holdem->localStack()!=1000))
                    throw std::runtime_error("Cashier preview/cancel charged before confirmation");
                if(frames==4 && cashier.selectedLots()<=Poker3D::cashierLotCount)
                    throw std::runtime_error("Cashier keyboard increment did not change preview");
                if(frames==10 && (cashier.selectedLots()<=0 || cashier.selectedLots()>5000 ||
                   Poker3D::HudViewport(native).width!=960))
                    throw std::runtime_error("Cashier amount cap or actual resize failed");
                if((frames==12 || frames==13) && cashier.active())
                    throw std::runtime_error("Cashier Esc/cancel did not close");
                if((frames==0 || frames==8 || frames==12 || frames==32 || frames==33 || frames==34) && !cashierHeld)
                    throw std::runtime_error("Cashier modal/release fence leaked gameplay input");
                if(frames==35 && cashierHeld)
                    throw std::runtime_error("Cashier release fence did not drain");
                if(frames==10) std::cout<<"Cashier preview PASS: resized 960x640, lots="<<cashier.selectedLots()<<", Money=5000, Chips=1000; zero requests.\n";
                if(frames==14) std::cout<<"Cashier cancel PASS: Esc, no charge, release fenced.\n";
            }
            if(cashierAimed && !cashierHeld)
                roomHud.set("room.cashier","E: Cashier",Caldera::Engine::HudAnchor::BottomLeft,24.f,-105.f);
            else roomHud.remove("room.cashier");
            const bool prizeEligible=inside && !doorOwnsE && (soloInventory || onlineInventory) && !seated && !menuBlocks && !cashierHeld && !jukebox.active() && !inventory.active();
            const bool prizeAimed=prizeEligible && stationFloor && !cashierAimed &&
                Stations::aim(casinoInterior,Stations::Prize,viewOrigin,camera.forward,cashierEye).has_value();
            const bool prizeHeld=
#ifdef POKER3D_STEAM_PLAYTEST
                onlineInventory ? prizeBooth.tick(native,&onlineItems,prizeEligible,prizeAimed,cashierE&&!cashierEWas) :
#endif
                prizeBooth.tick(native,holdem ? &holdem->soloPrizes() : nullptr,
                    prizeEligible,prizeAimed,cashierE&&!cashierEWas);
            if(prizeAimed && !prizeHeld)
                roomHud.set("room.prize","E: Prize booth",Caldera::Engine::HudAnchor::BottomLeft,24.f,-105.f);
            else roomHud.remove("room.prize");
            const bool jukeboxEligible=inside && !doorOwnsE && (soloInventory || onlineInventory) && !seated && jump.canSit() && !menuBlocks &&
                !cashierHeld && !prizeHeld && !inventory.active() && stationFloor &&
                Stations::reachable(casinoInterior,Stations::Jukebox,cashierEye);
            const auto jukeboxTarget=jukeboxEligible && !cashierAimed && !prizeAimed ?
                Stations::aim(casinoInterior,Stations::Jukebox,viewOrigin,camera.forward,cashierEye) : std::nullopt;
            const bool jukeboxAimed=jukeboxTarget.has_value();
            const bool jukeboxHeld=jukebox.tick(native,jukeboxEligible,jukeboxAimed,cashierE&&!cashierEWas,jukeboxTarget.value_or(0));
            if(jukeboxAimed && !jukeboxHeld)
                roomHud.set("room.jukebox","E: Jukebox",Caldera::Engine::HudAnchor::BottomLeft,24.f,-105.f);
            else roomHud.remove("room.jukebox");
            const bool interactEdge=cashierE&&!cashierEWas;
            cashierEWas=cashierE;
            const bool inventoryAllowed=!menuBlocks && !cashierHeld && !prizeHeld && !jukeboxHeld;
            const auto inventoryFrame=tickInventory(inventoryAllowed,true,{},inventoryAllowed && casinoInterior && inside && seated);
            menuBlocks |= cashierHeld || prizeHeld || jukeboxHeld || inventoryFrame.consumeGameplay;
            constexpr float baseFov=Caldera::Engine::Engine::defaultViewFieldOfView;
            const auto gameplayZoomFov=[&](bool cardView) {
                return aimingFov(!menuBlocks && !cardView && !frameLimit && !assetPreview,baseFov);
            };
            const auto drawWithGameplayZoom=[&](float renderedFov) {
                if(renderedFov==baseFov) engine->draw();
                else engine->drawWithViewFieldOfView(renderedFov);
            };
            if(!cashierE) pickupEConsumed=false;
            // Pickup owns E when both the item and cat aim tests succeed.
            // Publish only the winning hint; both center panels would overlap.
            bool pickupPrompt=false;
            if(soloInventory) {

                if(inside && !doorOwnsE && !menuBlocks && glfwGetWindowAttrib(native,GLFW_FOCUSED)) {
                    constexpr auto player=Poker3D::SoloPrizes::localPlayer;
                    auto& items=holdem->soloPrizes().itemAuthority();
                    const auto anchor=holdem->hostPosition();
                    const glm::vec3 hands=seated ? glm::vec3(anchor.x,1.10f,anchor.z) :
                        walk.eye+glm::vec3(0.f,-.22f,0.f);
                    if(throwEdge) throwItem(hands,seated);
                    if(const auto target=worldItems.aim(camera.position,camera.forward,hands)) {
                        pickupPrompt=true;
                        auto text="E: Pick up "+std::string(worldItems.items()[*target]->transfer.sku);
                        if(interactEdge) {
                            pickupEConsumed=true;
                            const auto result=worldItems.pickup(*target,items,player);
                            text=result==Poker3D::SoloWorldItems::Pickup::Applied?"Picked up":"Backpack full";
                        }
                        roomHud.set("inventory.pickup",std::move(text),Caldera::Engine::HudAnchor::Center,0.f,75.f);
                    } else roomHud.remove("inventory.pickup");
                } else roomHud.remove("inventory.pickup");

            }
#ifdef POKER3D_STEAM_PLAYTEST
            if(onlineInventory) {
                if(steamRoom->isHost()) ensureItemMesh();
                if(inside && !menuBlocks && glfwGetWindowAttrib(native,GLFW_FOCUSED)) {
                    const glm::vec3 hands=walk.eye+glm::vec3(0.f,-.22f,0.f);
                    if(throwEdge) throwItem(hands,seated);
                    if(const auto hit=onlineItems.aim(camera.position,camera.forward,hands)) {
                        pickupPrompt=true;
                        if(interactEdge) { pickupEConsumed=true; onlineItems.pickup(*hit); }
                        roomHud.set("inventory.pickup","E: Pick up "+std::string(Poker3D::RoomItemWire::sku(hit->kind)),
                            Caldera::Engine::HudAnchor::Center,0.f,75.f);
                    } else roomHud.remove("inventory.pickup");
                } else roomHud.remove("inventory.pickup");
                onlineItems.tick(*steamRoom,worldItems,dt,halfWidth,halfDepth,itemMesh,
                                 Stations::nearest(casinoInterior,Stations::Prize,walk.eye),onlineItemCue);
                drawReplicatedItems(inside && !steamRoom->isHost());
            }
#endif
            if(crossedDoor) {} // already drained inputs and advanced the engine this frame
            else if(doorLocksMovement || cashierHeld || prizeHeld || jukeboxHeld || inventoryFrame.consumeGameplay) engine->update(false);
            else if (!menuBlocks) engine->update(); // Menus own gameplay input, not the remote simulation.
            else { walk.velocity=glm::vec3(0.f); if(soloInventory || onlineInventory) engine->update(false); }
#ifdef POKER3D_STEAM_PLAYTEST
            if(onlineInventory && steamRoom->isHost()) {
                std::array<Poker3D::SoloDuckImpact::AvatarTarget,4> targets{};
                for(unsigned slot=0;slot<targets.size();++slot) {
                    const auto& p=steamRoom->poses()[slot];
                    const auto key=steamRoom->seatTagFor(slot);
                    const auto table=Poker3D::TableSeatWire::table(key), stool=Poker3D::TableSeatWire::stool(key);
                    const bool sitting=table<tableCount;
                    targets[slot]={sitting ? tableLayouts[table].seat(stool).anchor : glm::vec3(p.x,p.y,p.z),
                                   p.active && p.scene!=Poker3D::Net::PoseScene::Exterior,sitting};
                }
                onlineItems.stepDuckImpacts(*steamRoom,worldItems,targets,Poker3D::SoloWorldItems::half,onlineItemCue,halfWidth,halfDepth,walk.secondTable);
            }
#endif
            advanceSoloSeatItems(inventoryFrame,!menuBlocks,walk.eye,seated);
            const auto pressed = [native,menuBlocks](int key) {
                return !menuBlocks && glfwGetWindowAttrib(native,GLFW_FOCUSED) &&
                       glfwGetKey(native,key) == GLFW_PRESS ? 1.f : 0.f;
            };
#ifdef POKER3D_FELT_NORMAL
            const bool f4 = pressed(GLFW_KEY_F4) != 0.f;
            if(f4 && !wasF4) {
                normalDebug=!normalDebug;
                engine->setNormalDebugDraw(normalDebug);
            }
            wasF4=f4;
#endif
            if(showInteractionBounds) {
                for(const auto& layout:liveLayouts)
                    for(unsigned stool=0;stool<seats.size();++stool)
                        setWire(seatWires[layout.id][stool],seatWireMesh,layout.seat(stool).center());
                for(unsigned i=0;i<Stations::count(casinoInterior);++i) {
                    const bool show=soloInventory||onlineInventory;
                    setWire(cashierWires[i],cashierWireMesh,show?std::optional{Stations::bounds(casinoInterior,Stations::Cashier,i).center}:std::nullopt);
                    setWire(prizeWires[i],prizeWireMesh,show?std::optional{Stations::bounds(casinoInterior,Stations::Prize,i).center}:std::nullopt);
                    setWire(jukeboxWires[i],jukeboxWireMesh,show?std::optional{Stations::bounds(casinoInterior,Stations::Jukebox,i).center}:std::nullopt);
                }
                // Same public dropped-item positions and aim volume used by
                // the online pickup ray. Held objects are not in that stream.
                std::size_t used=0;
#ifdef POKER3D_STEAM_PLAYTEST
                if(onlineInventory) onlineItems.visitPickupBounds([&](const auto&,const Poker3D::InteractionBounds& volume) {
                    if(used<itemWires.size()) setWire(itemWires[used++],itemWireMesh,volume.center);
                });
#endif
                if(soloInventory) for(std::size_t i=0;i<itemWires.size();++i)
                    if(const auto volume=worldItems.bounds(i))
                        setWire(itemWires[used++],itemWireMesh,volume->center);
                for(;used<itemWires.size();++used) setWire(itemWires[used],itemWireMesh,{});
            }
            // F3 reserved for the independent network bounds overlay (CAL-118).
            const auto sitAt = [&](unsigned stool,unsigned table=0) {
                const auto seat=tableLayouts[table].seat(stool).anchor;
                pokerStand=walk.eye;
                const auto local=seat-tableOrigin(table);
                seatYaw=std::atan2(-local.x,-local.z);
                walk.eye.x=seat.x; walk.eye.z=seat.z;
                seated=true;
                footsteps.reset();
                Poker3D::playEffect("sit",true);
            };
            const auto standUp = [&] {
                seated=false;
                if(holdem && (peekMix.x+peekMix.y>0.f || peekTo.x+peekTo.y>0.f)) {
                    camera.yaw=savedYaw; camera.pitch=savedPitch;
                }
                peekMix=peekFrom=peekTo=glm::vec2(0.f); peekTime=1.f;
#ifdef POKER3D_STEAM_PLAYTEST
                onlinePeek=0.f;
#endif
                camera.fov=55.f;
                camera.updateVectors();
                cameraOffset={0,1.464f,0};
                footsteps.reset();
                Poker3D::playEffect("stand",true);
                const auto fallback=casinoInterior ? CasinoLayout::lobbySpawn+glm::vec3(0,1.464f,0) :
                    glm::vec3(spawnX[localSlot],1.464f,2.12f);
                walk.eye=walk.chairEgress(walk.eye,pokerStand).value_or(fallback);
                walk.velocity={};
            };
            const bool seatPressed = inside && !doorOwnsE && pressed(GLFW_KEY_E) != 0.f && !pickupEConsumed;
            bool petCat=false;
            std::optional<glm::vec3> petBoundsCenter;
            const bool localCat=static_cast<bool>(cat)
#ifdef POKER3D_STEAM_PLAYTEST
                && !steamRoom
#endif
                ;
            // A grounded player can pet at any movement speed; other E targets
            // still take priority and only a fresh press reaches the cat.
            const bool petInput=!menuBlocks && !pickupPrompt && !pickupEConsumed &&
                !cashierAimed && !prizeAimed && !jukeboxAimed && jump.canSit() &&
                glfwGetWindowAttrib(native,GLFW_FOCUSED);
            if(localCat) {
                auto& npc=cat->behavior;
                const auto target=npc.petPoint();
                if(npc.canPet()) petBoundsCenter=Poker3D::Net::catInteraction(target).center;
                const bool look=inside && !doorOwnsE && npc.canPet() && petInput &&
                    Poker3D::Net::aimsAtCat(npc.position,target,viewOrigin,camera.forward,walk.eye);
                petCat=Poker3D::Net::catPetPress(look,seatPressed,!interactEdge,!holdemSmoke);
                if(holdemSmoke && frames==8) {
                    const auto testActor=target+glm::vec3(0.f,.45f,.55f);
                    const bool testAim=Poker3D::Net::aimsAtCat(npc.position,target,testActor,
                        glm::normalize(target-testActor),testActor);
                    petCat=Poker3D::Net::catPetPress(testAim,true,false,true);
                }
                if(petCat && npc.pet()) {
                    avatars.pet(0,target);
                    if(holdemSmoke) localPetVerified=true;
                }
#ifdef POKER3D_SCREEN_HUD
                roomHud.set("room.cat-pet",look ? "E: Pet Gunther" : "",Caldera::Engine::HudAnchor::Center,0.f,55.f);
#endif
            }
            if(holdem && !petCat && seatPressed && !wasSeat && jump.canSit() && !menuBlocks && !holdemSmoke) {
                if(seated) standUp();
                else if(!rouletteWalletBusy && Poker3D::selectSeat(seats,{walk.eye.x,0,walk.eye.z},viewOrigin,camera.forward)==0u)
                    sitAt(0);
            }
            if(holdem) {
                wasSeat=seatPressed;
                const float step = holdemSmoke ? 1.f/60.f : glm::clamp(dt,0.f,.05f);
                holdem->tick(step,pressed,seated && !menuBlocks,seated);
                if(cat) {
                    auto& npc=cat->behavior;
                    // Test actual chip landings near the table-facing side of the cat.
                    const auto near=npc.position+glm::vec3(-.15f,0.f,.04f);
                    const bool hit=npc.table() && holdem->chipNear(near);
                    if(hit) catChecks|=1;
                    if(holdem->takeCatLaugh()) npc.laugh();
                    const bool bump=!petCat && !seated && glm::length(walk.velocity)>.18f &&
                        glm::distance(glm::vec2(walk.eye.x,walk.eye.z),glm::vec2(npc.position.x,npc.position.z))<.28f;
                    npc.tick(step,holdem->handActive(),hit || bump);
                    if(npc.state==Poker3D::CatBehavior::State::Down) catChecks|=2;
                    if((catChecks&2) && npc.state==Poker3D::CatBehavior::State::Idle && npc.position.y==0.f) catChecks|=4;
                    cat->drawPose();
                }
            }
            const auto peekKeys = [&](bool controls) {
                return seatCardControls.update(controls,
                    glfwGetKey(native,GLFW_KEY_H)==GLFW_PRESS,
                    glfwGetKey(native,GLFW_KEY_K)==GLFW_PRESS);
            };
            if(showInteractionBounds && localCat) setWire(catWire,catWireMesh,petBoundsCenter);
            if(holdem && seated) {
                const float step = holdemSmoke ? 1.f/60.f : glm::clamp(dt,0.f,.05f);
                const auto& roster=holdem->roster();
                const auto [ownKey,boardKey]=peekKeys(!menuBlocks && glfwGetWindowAttrib(native,GLFW_FOCUSED));
                avatars.setItemHeld(0,soloInventory &&
                    holdem->soloPrizes().inventory().held(Poker3D::SoloPrizes::localPlayer)!=nullptr);
                const bool peeking=peekMix.x+peekMix.y>0.f || peekTo.x+peekTo.y>0.f;
                const auto gaze=Poker3D::SeatedGaze::fromView(peeking ? savedYaw : camera.yaw,
                    peeking ? savedPitch : camera.pitch,holdem->hostYaw());
                const bool ownPeek=holdem->hasOwnCards() &&
                    (ownKey || (holdemSmoke && frames>=30 && frames<65));
                const bool boardPeek=holdem->hasBoardCards() &&
                    (boardKey || (holdemSmoke && frames>=78 && frames<108));
                const float renderedFov=gameplayZoomFov(peeking || ownPeek || boardPeek);
                avatars.advance(step,false,holdem->hostPosition(),holdem->hostYaw(),
                                Poker3D::Motion::Sit,0.f,0.f,0,&roster,0.f,gaze,
                                Poker3D::HoldZoom::intensity(renderedFov,baseFov));
                drawPlayerColliders(physicsDebug);
                if(peeking) { camera.yaw=savedYaw; camera.pitch=savedPitch; }
                const bool handView=pressed(GLFW_KEY_V)!=0.f;
                if(handView && !wasHandView && !peeking && !ownPeek && !boardPeek) {
                    handYaw[handOrbit?0:1]=camera.yaw;
                    handPitch[handOrbit?0:1]=camera.pitch;
                    handOrbit=!handOrbit;
                    camera.yaw=handYaw[handOrbit?0:1];
                    camera.pitch=handPitch[handOrbit?0:1];
                }
                wasHandView=handView;
                if(handOrbit) {
                    camera.pitch=glm::clamp(camera.pitch,-83.f,-16.f);
                    camera.fov=51.f;
                    camera.updateVectors();
                    // Keep the orbit attached to the seated red avatar, at upper
                    // torso height. Pull in the boom if the room wall is close.
                    const auto pivot=avatars.hostEyePivot()-glm::vec3(0,.20f,0);
                    camera.position=pivot;
                    for (float d=.06f;d<=1.42f;d+=.06f) {
                        const auto candidate=pivot-camera.forward*d;
                        if(std::abs(candidate.x)>halfWidth-.12f || std::abs(candidate.z)>halfDepth-.12f ||
                           candidate.y<.20f || candidate.y>ceilingY-.16f) break;
                        camera.position=candidate;
                    }
                } else {
                    camera.pitch=glm::clamp(camera.pitch,-85.f,85.f);
                    camera.fov=64.f;
                    camera.updateVectors();
                    // The eye stays at the player's stool, rather than
                    // translating sideways as the viewer turns their head.
                    const float heading=holdem->hostYaw();
                    const glm::vec3 seatForward(std::sin(heading),0,std::cos(heading));
                    camera.position=avatars.hostEyePivot()+.07f*seatForward;
                }
                savedYaw=camera.yaw; savedPitch=camera.pitch;
                const glm::vec2 target=ownPeek ? glm::vec2(1,0) : boardPeek ? glm::vec2(0,1) : glm::vec2(0);
                if(target!=peekTo) { peekFrom=peekMix; peekTo=target; peekTime=0.f; }
                peekTime=glm::min(1.f,peekTime+step/.24f);
                peekMix=glm::mix(peekFrom,peekTo,glm::smoothstep(0.f,1.f,peekTime));
                const float amount=peekMix.x+peekMix.y;
                if(holdemSmoke) {
                    if(peekMix.x>.999f) peekChecks|=1;
                    if(peekMix.y>.999f) peekChecks|=2;
                    if(frames>125 && amount==0.f && camera.yaw==savedYaw && camera.pitch==savedPitch) peekChecks|=4;
                }
                if(amount>0.f) {
                    const auto aim=(Poker3D::HoldemTable::ownCards*peekMix.x+
                                    Poker3D::HoldemTable::boardPoint*peekMix.y)/amount;
                    const float aspect=Poker3D::CardPeek::aspect(hudWidth,hudHeight);
                    const auto handOffset=Poker3D::CardPeek::handOffset(
                        Poker3D::HoldemTable::ownCards,seats[0].anchor,aspect);
                    const auto offset=(handOffset*peekMix.x+
                                       Poker3D::CardPeek::boardOffset(aspect)*peekMix.y)/amount;
                    // The closer framing still leaves the cards beyond the SDK's fixed 10 cm near plane.
                    const auto dir=glm::normalize(-offset);
                    const float aimYaw=glm::degrees(std::atan2(dir.z,dir.x));
                    const float aimPitch=glm::degrees(std::asin(dir.y));
                    camera.position=glm::mix(camera.position,aim+offset,amount);
                    camera.yaw+=std::remainder(aimYaw-camera.yaw,360.f)*amount;
                    camera.pitch=glm::mix(camera.pitch,aimPitch,amount);
                    camera.fov=glm::mix(camera.fov,Poker3D::CardPeek::fov,amount);
                    camera.updateVectors();
                }
                walletHud.refresh(0,holdem->localStack(),
                    soloInventory ? std::optional<unsigned>(holdem->soloPrizes().tickets()):std::nullopt,soloInventory);
#ifdef POKER3D_SCREEN_HUD
                drawTurnNotice(!menuBlocks && holdem->showTurnNotice(),hudHeight);
#endif
                vitalsHud.draw(hudWidth,hudHeight,vitals,!menuBlocks && !inventory.statsVisible() && !inventory.compactStatsVisible());
                roomHud.draw(hudWidth,hudHeight,!menuBlocks && !inventory.statsVisible());
                if(!handOrbit) avatars.maskLocalBodyInFirstPerson();
                drawHeldInventory(soloInventory);
                const bool cardView=amount>.001f || ownPeek || boardPeek;
                if(soloInventory) tickPainting(!cardView && !menuBlocks && glfwGetWindowAttrib(native,GLFW_FOCUSED),dt);
                drawWithGameplayZoom(cardView ? baseFov : renderedFov);
                if(++frames==1) std::cout << "Poker3D first draw completed.\n" << std::flush;
                if(frameLimit && frames>=frameLimit) break;
                paceGameplay(now);
                continue;
            }
            const bool viewPressed = pressed(GLFW_KEY_V) != 0.f;
            if (viewPressed && !wasView) thirdPerson = !thirdPerson;
            wasView = viewPressed;
#ifdef POKER3D_STEAM_PLAYTEST
            if(steamRoom) {
                using namespace Poker3D::Net;
                const bool host=steamRoom->isHost();
                if(prepareNetworkCat()) {
                    auto& npc=cat->behavior;
                    const auto before=host ? catFrame(npc) : catReplica.sample();
                    if(before.pettable) petBoundsCenter=catInteraction(before.petPoint()).center;
                    const float distance=glm::distance(glm::vec2(walk.eye.x,walk.eye.z),glm::vec2(before.pos.x,before.pos.z));
                    const bool look=before.pettable && petInput &&
                        aimsAtCat(before.pos,before.petPoint(),viewOrigin,camera.forward,walk.eye);
                    petCat=catPetPress(look,seatPressed,!interactEdge,true);
                    if(petCat) {
                        if(host) {
                            if(tryPet(npc,{walk.eye.x,jump.height(),walk.eye.z,0,0,0,true})) {
                                catPetter=localSlot; catPetEvent=(catPetEvent+1)&255u;
                                avatars.pet(localSlot,before.petPoint());
                            }
                        } else steamRoom->sendTableIntent(begin(catPet));
                    }
                    tickNetworkCat(distance<.28f && glm::length(walk.velocity)>.18f && !petCat);
#ifdef POKER3D_SCREEN_HUD
                    roomHud.set("room.cat-pet",look ? "E: Pet Gunther" : "",
                    Caldera::Engine::HudAnchor::Center,0.f,55.f);
#endif
                }
            } else
#endif
            if(localCat && !holdem) {
                auto& npc=cat->behavior;
                const float proximity=glm::distance(glm::vec2(walk.eye.x,walk.eye.z),glm::vec2(npc.position.x,npc.position.z));
                const bool bump=proximity<.28f && glm::length(walk.velocity)>.18f && !petCat;
                using CatState=Poker3D::CatBehavior::State;
                if(catSmoke && frames==8 && npc.pet()) catChecks|=1;
                npc.tick(catSmoke ? 1.f/60.f : dt,false,bump || (catSmoke && frames==12));
                if(npc.state==CatState::Down) catChecks|=2;
                if((catChecks&2) && npc.state==CatState::Idle && npc.position.y==0.f) catChecks|=4;
                cat->drawPose();
            }
            if(showInteractionBounds) setWire(catWire,catWireMesh,petBoundsCenter);
            const auto aimedSeat = [&] {
                return Poker3D::selectSeat(seats,{walk.eye.x,0,walk.eye.z},viewOrigin,camera.forward);
            };
#ifdef POKER3D_STEAM_PLAYTEST
            if(steamRoom) {
                const auto onlineSeat=steamRoom->seatTagFor(localSlot);
                const auto assignedTable=Poker3D::TableSeatWire::table(onlineSeat);
                if(assignedTable<tableCount) {
                    if(!seated) sitAt(Poker3D::TableSeatWire::stool(onlineSeat),assignedTable);
                    occupiedTable=assignedTable;
                } else if(seated) standUp();
                seatNoticeTime=std::max(0.f,seatNoticeTime-dt);
                if(pendingSeat && (onlineSeat==*pendingSeat || (seatWait-=glm::clamp(dt,0.f,.2f))<=0.f)) {
                    if(onlineSeat!=*pendingSeat) { seatNotice="That seat is unavailable."; seatNoticeTime=2.f; }
                    pendingSeat.reset();
                }
                if(seatPressed && !wasSeat && jump.canSit() && !pendingSeat && !petCat) {
                    if(seated) {
                        steamRoom->releaseSeat(); pendingSeat=Poker3D::TableSeatWire::noSeat; seatWait=2.f;
                    } else {
                        const glm::vec3 feet{walk.eye.x,0,walk.eye.z};
                        const auto chosen=Poker3D::selectTableSeat(liveLayouts,feet,viewOrigin,camera.forward);
                        const unsigned target=chosen ? Poker3D::TableSeatWire::tag(chosen->table,chosen->stool)
                                                     : Poker3D::TableSeatWire::noSeat;
                        const auto activeHand=localPokerHand();
                        if(chosen && activeHand && chosen->table!=*activeHand) {
                            seatNotice="You're already in a hand at Poker Table "+std::to_string(*activeHand+1)+".";
                            seatNoticeTime=3.f;
                        } else if(target<Poker3D::TableSeatWire::noSeat && (!rouletteWalletBusy || activeHand==chosen->table)) {
                            steamRoom->requestSeat(Poker3D::TableSeatWire::table(target),Poker3D::TableSeatWire::stool(target));
                            pendingSeat=target; seatWait=2.f;
                        } else {
                            seatNotice=chosen ? "Wait for your roulette bet to settle." : "Move closer to a stool.";
                            seatNoticeTime=2.f;
                        }
                    }
                }
#ifdef POKER3D_SCREEN_HUD
                using Caldera::Engine::HudAnchor;
                const auto msg=pendingSeat ? std::string("Waiting for a seat...") : seatNoticeTime>0.f ? seatNotice : std::string{};
                roomHud.set("room.seat-notice",msg,HudAnchor::BottomLeft,24.f,-24.f,
                    pendingSeat ? Poker3D::NeutralHud::Tone::Muted : Poker3D::NeutralHud::Tone::Warning);
                if(showHostId) roomHud.set("room.host-id","Host ID: "+std::to_string(steamRoom->ownSteamId()),HudAnchor::TopRight,-24.f,24.f,Poker3D::NeutralHud::Tone::Muted);
#endif
            } else
#endif
            if (!holdem && seatPressed && !wasSeat && jump.canSit() && !petCat) {
                if(seated) standUp();
                else if(const auto chosen=aimedSeat()) sitAt(static_cast<unsigned>(*chosen));
            }
            wasSeat = seatPressed;
            const float simDt = (chessWalkSmoke || casinoTravelSmoke || crouchSmoke)?1.f/60.f:jumpTest ? 1.f/120.f : dt;
            if(outdoor && (!std::isfinite(walk.eye.y) || !std::isfinite(Door::outsideGround(walk.eye)))) {
                // Never pass a non-finite or unsupported root to the pose or camera.
                walk.eye=Door::outsideEye(Entrance::authoredExterior.spawn);
                walk.velocity={};
                jump={};
                std::cerr<<"Recovered unsupported outdoor avatar at plaza spawn.\n";
            }
            const auto before = walk.eye;
            const auto priorPhase = jump.phase();
            const bool ctrl=pressed(GLFW_KEY_LEFT_CONTROL)!=0.f || pressed(GLFW_KEY_RIGHT_CONTROL)!=0.f ||
                (crouchSmoke && frames>=15 && frames<61);
            jump.step(simDt,(!doorLocksMovement && !ctrl && pressed(GLFW_KEY_SPACE)!=0.f) || (jumpTest && frames==30),seated);
            const float crouched=crouch.step(simDt,ctrl,jump.canSit(),seated);
            const bool airborne = jump.phase() == JumpPhase::Takeoff || jump.phase() == JumpPhase::Fall;
            if (jumpTest && jump.phase() == JumpPhase::Takeoff && priorPhase == JumpPhase::Grounded)
                launchSpeed = glm::length(walk.velocity);
            if (jumpTest && jump.phase() == JumpPhase::Land && priorPhase == JumpPhase::Fall) {
                landingSpeed = glm::length(walk.velocity);
                sawLanding = true;
            }
            const float forwardInput = doorLocksMovement ? 0.f : chessWalkSmoke ? (frames>=6 && frames<145 ? 1.f : 0.f) : pressed(GLFW_KEY_W)-pressed(GLFW_KEY_S);
            const float lateralInput = doorLocksMovement ? 0.f : jumpTest && frames < 30 ? 1.f :
                                       pressed(GLFW_KEY_D)-pressed(GLFW_KEY_A);
            const bool sprintRequested=pressed(GLFW_KEY_LEFT_SHIFT) || pressed(GLFW_KEY_RIGHT_SHIFT);
            const bool fast=vitals.step(simDt,sprintRequested,forwardInput!=0.f || lateralInput!=0.f,
                !menuBlocks && !seated && !doorLocksMovement && !ctrl && crouched==0.f,!airborne);
            if (!seated && !doorLocksMovement) walk.step(simDt,camera.yaw,forwardInput,lateralInput,(ctrl || crouched>.02f) ? Poker3D::Crouch::speed : CasinoLayout::movementSpeed(casinoInterior,fast),
                                   airborne || (jump.phase() == JumpPhase::Land && priorPhase == JumpPhase::Fall));
            else walk.velocity = glm::vec3(0.f);
#ifdef POKER3D_STEAM_PLAYTEST
            // Consume once even if seat/room changed between receipt and this frame.
            if(steamRoom && !seated && steamRoom->seatTagFor(localSlot)>=Poker3D::TableSeatWire::noSeat)
                walk.shove(pendingDuckShove);
            pendingDuckShove={};
#endif
            const auto travel = walk.eye-before;
            const float groundSpeed = glm::length(walk.velocity);
            const bool focused=glfwGetWindowAttrib(native,GLFW_FOCUSED)!=0;
            if(!jumpTest && !frameLimit && focused) {
                if(priorPhase==Poker3D::JumpController::Phase::Fall && jump.phase()==Poker3D::JumpController::Phase::Land)
                    Poker3D::playEffect("land",true);
                const auto clip=footsteps.observe(glm::length(travel),!airborne && jump.canSit(),
                                                   menuBlocks || seated,fast);
                Poker3D::playEffect(clip,true,Poker3D::footstepGain);
            } else footsteps.reset();
            const bool moving = !seated && groundSpeed > .12f;
            const float yaw = glm::radians(camera.yaw);
            const glm::vec3 lookFlat(std::cos(yaw),0,std::sin(yaw));
            // Camera yaw orbits freely in third person. Remember body facing
            // until actual movement has a forward component; backing up or
            // strafing alone doesn't turn the character with the camera.
            if (seated) {
                hostYaw = seatYaw;
            } else if (!thirdPerson || (forwardInput > 0.f && glm::dot(travel,lookFlat) > 1e-5f)) {
                hostYaw = std::atan2(lookFlat.x,lookFlat.z);
            }

            auto motion = seated ? Poker3D::Motion::Sit : !moving ? Poker3D::Motion::Idle :
                          groundSpeed > 2.8f ? Poker3D::Motion::Run : Poker3D::Motion::Walk;
            switch (jump.phase()) {
            case JumpPhase::Takeoff: motion = Poker3D::Motion::Takeoff; break;
            case JumpPhase::Fall: motion = Poker3D::Motion::Fall; break;
            case JumpPhase::Land: motion = Poker3D::Motion::Land; break;
            default: break;
            }
            if (jumpTest) {
                jumpPhases |= 1u << static_cast<unsigned>(jump.phase());
                maxJumpHeight = glm::max(maxJumpHeight,jump.height());
            }
            const float worldFootHeight=(outdoor || (interiorStairs && !seated))
                ? std::max(0.f,walk.eye.y-Door::eyeHeight) : 0.f;
            const glm::vec3 root(walk.eye.x,worldFootHeight+jump.height(),walk.eye.z);
            bool cardViewBlocksZoom=false;
#ifdef POKER3D_STEAM_PLAYTEST
            if(steamRoom) {
                // The online snapshot can change during tick below. Give seated
                // card-view keys priority before transmitting this frame's intent.
                cardViewBlocksZoom=(seated && (pressed(GLFW_KEY_H)!=0.f ||
                                              pressed(GLFW_KEY_K)!=0.f)) || onlinePeek>.001f;
            }
#endif
            const float renderedFov=gameplayZoomFov(cardViewBlocksZoom);
            const float eyeZoom=Poker3D::HoldZoom::intensity(renderedFov,baseFov);
            const auto gaze=motion==Poker3D::Motion::Sit ?
                Poker3D::SeatedGaze::fromView(camera.yaw,camera.pitch,hostYaw) : Poker3D::SeatedGaze{};
#ifdef POKER3D_STEAM_PLAYTEST
            if(steamRoom) {
                const auto scene=casinoTravel ?
                    (outdoor?Poker3D::Net::PoseScene::Exterior:Poker3D::Net::PoseScene::Interior):
                    Poker3D::Net::PoseScene::Legacy;
                steamRoom->tick(simDt,{root.x,root.y,outdoor?root.z-Door::outsideOrigin.z:root.z,hostYaw,
                                      (!seated && jump.canSit()) ? crouched : jump.progress(),
                                      static_cast<std::uint8_t>(motion),true,gaze.encode(),{},Poker3D::Net::packEyeZoom(eyeZoom),scene},
                                [&](unsigned slot){return onlineItems.publicEquipped(*steamRoom,slot);});
                if(steamRoom->lostHost()) {
#ifdef POKER3D_SCREEN_HUD
                    toTitle("The host left or the connection was lost.");
                    continue;
#else
                    break;
#endif
                }
            }
#endif
            const auto* displayPoses=holdem ? &holdem->roster() : remotePoses;
            Poker3D::Net::Room seatedPoses{};
#ifdef POKER3D_STEAM_PLAYTEST
            if(steamRoom && remotePoses) {
                seatedPoses=*remotePoses;
                for(unsigned peer=0;peer<Poker3D::Net::capacity;++peer) {
                    auto& p=seatedPoses[peer];
                    const auto here=outdoor?Poker3D::Net::PoseScene::Exterior:Poker3D::Net::PoseScene::Interior;
                    if(p.scene!=(casinoTravel?here:Poker3D::Net::PoseScene::Legacy)) {p.active=false;continue;}
                    p.z=Arrival::renderPosition(p).z;
                    const auto key=steamRoom->seatTagFor(peer);
                    const auto table=Poker3D::TableSeatWire::table(key), stool=Poker3D::TableSeatWire::stool(key);
                    if(!p.active) continue;
                    if(table<tableCount) {
                        const auto a=tableLayouts[table].seat(stool).anchor;
                        const auto local=a-tableOrigin(table);
                        p.x=a.x; p.y=0.f; p.z=a.z; p.yaw=std::atan2(-local.x,-local.z);
                        if(p.motion!=static_cast<std::uint8_t>(Poker3D::Motion::Sit)) p.gaze={};
                        p.motion=static_cast<std::uint8_t>(Poker3D::Motion::Sit);
                    } else if(const auto rr=rouletteSeatFor(peer); onlineRoulette && rr) {
                        const auto a=Roulette::localToWorld(rouletteSeats[rr->second],rr->first);
                        Poker3D::RouletteSeatPose::useVisualSeat(p,a);
                    } else if(chessRoom && !outdoor && chessRoom->seat(peer)) {
                        const auto side=*chessRoom->seat(peer);
                        const auto at=chessSeatAt(side);
                        p.x=at.x;p.y=at.y;p.z=at.z;p.yaw=side==0?glm::pi<float>():0.f;
                        p.gaze={};p.motion=static_cast<std::uint8_t>(Poker3D::Motion::Sit);
                    } else if(const auto card=cardSeatFor(peer); !outdoor && card) {
                        if(const auto a=cardTableAnchor(card->first,card->second)) {
                            const auto center=CasinoLayout::cardTableOrigin(card->first.game==CW::Game::Blackjack?1:0,card->first.table);
                            const auto towards=center-*a;
                            p.x=a->x; p.y=a->y; p.z=a->z; p.yaw=std::atan2(towards.x,towards.z);
                            if(p.motion!=static_cast<std::uint8_t>(Poker3D::Motion::Sit)) p.gaze={};
                            p.motion=static_cast<std::uint8_t>(Poker3D::Motion::Sit);
                        }
                    } else if(p.motion==static_cast<std::uint8_t>(Poker3D::Motion::Sit)) {
                        p.gaze={}; p.phase=0.f;
                        p.motion=static_cast<std::uint8_t>(Poker3D::Motion::Idle);
                    }
                }
                displayPoses=&seatedPoses;
                playRemoteFootsteps(seatedPoses,root,now,!frameLimit && focused && !menuBlocks && !doorLocksMovement);
            }
#endif
            bool localItemHeld=soloInventory &&
                holdem->soloPrizes().inventory().held(Poker3D::SoloPrizes::localPlayer)!=nullptr;
#ifdef POKER3D_STEAM_PLAYTEST
            localItemHeld=localItemHeld || (onlineInventory && onlineItems.held(0)!=nullptr);
            for(unsigned slot=0;slot<Poker3D::Net::capacity;++slot)
                if(slot!=localSlot) avatars.setItemHeld(slot,
                    Poker3D::Net::remoteEquipped(steamRoom ? displayPoses : nullptr,slot,localSlot)
                        != Poker3D::Net::EquippedVisual::Empty);
#endif
            avatars.setItemHeld(localSlot,localItemHeld);
            avatars.advance(simDt,pressed(GLFW_KEY_R) != 0.f,root,hostYaw,motion,jump.progress(),
                            groundSpeed,localSlot,displayPoses,crouched,gaze,eyeZoom);
            drawPlayerColliders(physicsDebug);
            // Follow the gameplay jump height immediately, but damp the
            // skeletal bob relative to the root so the camera doesn't lurch.
            auto desiredOffset = avatars.hostEyePivot()-root;
            if (thirdPerson && !seated) desiredOffset = {0,1.464f-Poker3D::Crouch::drop*crouched,0};
            cameraOffset = glm::mix(cameraOffset,desiredOffset,1.f-std::exp(-15.f*glm::clamp(simDt,0.f,.05f)));
            const auto target = root+cameraOffset;
            if(crouchSmoke) {
                if(frames==12 && cameraOffset.y>1.42f) crouchChecks|=1;
                if(frames==40 && crouched>.99f && cameraOffset.y<1.16f && (avatars.hostEyePivot()-root).y<1.19f) crouchChecks|=2;
                if(frames==108 && crouched==0.f && cameraOffset.y>1.43f && (avatars.hostEyePivot()-root).y>1.40f) crouchChecks|=4;
            }
            if (thirdPerson) {
                // Shorten the camera boom against the room or table; no wall clipping.
                camera.position = target;
                for (float distance = .10f; distance <= 2.6f; distance += .10f) {
                    const auto next = target-camera.forward*distance;
                    if (std::any_of(stationProps.begin(),stationProps.end(),
                            [&](const auto& prop){return prop.blocksCamera(next,.14f);})) break;
                    if(outdoor) {
                        if(!Door::clearOutsideCamera(next)) break;
                        camera.position=next;
                        continue;
                    }
                    if(interiorStairs && worldFootHeight>.08f) {
                        if(!InteriorStairs::permitsRaisedCamera(walk.eye,next)) break;
                        camera.position=next;
                        continue;
                    }
                    const bool outside=casinoInterior ? !CasinoLayout::permitsFeet(next) :
                        std::abs(next.x)>halfWidth-.12f || std::abs(next.z)>halfDepth-.12f;
                    if (outside || next.y < .16f || next.y > (casinoInterior?CasinoLayout::maxCeiling:ceilingY)-.14f ||
                        (next.y < .92f && !walk.usable(next))) break;
                    camera.position = next;
                }
            } else {
                const glm::vec3 face = seated ? glm::vec3(std::sin(seatYaw),0,std::cos(seatYaw)) : lookFlat;
                const auto eyeAhead=target+.07f*face;
                camera.position=(outdoor && !Door::clearOutsideCamera(eyeAhead)) ||
                    (interiorStairs && !outdoor && worldFootHeight>.08f &&
                     !InteriorStairs::permitsRaisedCamera(walk.eye,eyeAhead)) ? target : eyeAhead;
                // Eye-level camera; only the local head/eyes are masked.
            }
            if(outdoor) exteriorLook.followHorizon(camera.position);
            if (assetPreview) {
                camera.position={.27f,1.38f,.54f};
                const auto d=glm::vec3(-.015f,.765f,-.175f)-camera.position;
                camera.yaw=glm::degrees(std::atan2(d.z,d.x));
                camera.pitch=glm::degrees(std::atan2(d.y,std::hypot(d.x,d.z)));
                camera.fov=49.f;
                camera.updateVectors();
            }
            if(holdem) peekKeys(false);
            std::optional<int> sharedStack=holdem ? std::optional<int>(holdem->localStack()) : std::nullopt;
#ifdef POKER3D_STEAM_PLAYTEST
            if(steamRoom) {
                if(steamRoom->isHost()) {
                    syncOnlineSeats();
                    hostTable.updateAutoStart(Poker3D::Phase2::HostTable::Clock::now());
                }
                publishTable();
                std::optional<unsigned> activeLocal;
                std::string notice;
                for(unsigned table=0;table<tableCount;++table) {
                    const auto& state=onlineSnapshots[table];
                    if(!state) continue;
                    if(state->street>=Poker3D::Street::Preflop && state->street<=Poker3D::Street::River &&
                       localSlot<Poker3D::Net::capacity && state->players[localSlot].inHand) activeLocal=table;
                    const auto countdown=Poker3D::Phase2::countdownNotice(*state);
                    if(notice.empty() && !countdown.empty())
                        notice=twoPokerTables ? "Table "+std::to_string(table+1)+": "+countdown : countdown;
                }
                const unsigned selected=seated ? occupiedTable : activeLocal.value_or(0);
                if(seated && selected<onlineSnapshots.size() && onlineSnapshots[selected]) {
                    const auto& table=*onlineSnapshots[selected];
                    if(table.street==Poker3D::Street::Complete && table.countdownSeconds)
                        notice="Next hand in "+std::to_string(table.countdownSeconds)+(table.countdownSeconds==1?" second":" seconds");
                }
                Poker3D::setPokerCountdown(roomHud,activeLocal?std::string{}:notice);
                if(onlineView && focusedTable!=selected) onlineView->setPresentationFocused(false);
                focusedTable=selected;
                for(unsigned table=0;table<tableCount;++table) {
                    auto& view=onlineViews[table];
                    const bool focus=table==focusedTable;
                    if(!view) view=std::make_unique<Poker3D::OnlineTableView>(
                        *engine,seats,roomHud,Poker3D::TableVisualAnchor{tableOrigin(table),regularV007},false);
                    view->setPresentationFocused(focus);
                    if(onlineSnapshots[table] && renderedRevision[table]!=onlineSnapshots[table]->revision) {
                        view->apply(*onlineSnapshots[table]);
                        renderedRevision[table]=onlineSnapshots[table]->revision;
                    }
                    const bool tableSeated=focus && seated && occupiedTable==table;
                    const bool controls=tableSeated && !pendingSeat && !menuBlocks;
                    if(const auto action=view->tick(glm::clamp(dt,0.f,.05f),pressed,controls,tableSeated)) {
                        if(steamRoom->isHost()) {
                            if(hostTable.submit(0,*action,table)) publishTable();
                        } else steamRoom->sendTableIntent(Poker3D::TableSeatWire::encodeAction(table,*action));
                    }
                }
                onlineView=onlineViews[focusedTable].get();
                sharedStack=onlineView->localStack();
            }
#endif
#ifdef POKER3D_STEAM_PLAYTEST
            if(onlineInventory) walletHud.refreshBalances(onlineWallet ? std::optional{onlineWallet->money}:std::nullopt,
                                                          onlineWallet ? std::optional{onlineWallet->chips}:sharedStack,
                                                          onlineItems.syncedTickets(),true);
            else
#endif
            walletHud.refresh(localSlot,sharedStack,
                soloInventory ? std::optional<unsigned>(holdem->soloPrizes().tickets()):std::nullopt,soloInventory);
#ifdef POKER3D_SCREEN_HUD
#ifdef POKER3D_STEAM_PLAYTEST
            if(steamRoom && onlineView) {
                const bool away=!seated && onlineView->isLocalTurn();
                drawTurnNotice(!menuBlocks && (away || onlineView->showTurnNotice()),hudHeight,away);
            } else
#endif
            if(holdem) drawTurnNotice(!menuBlocks && holdem->isLocalTurn(),hudHeight,true);
            else drawTurnNotice(false,0);
#endif
            vitalsHud.draw(hudWidth,hudHeight,vitals,!menuBlocks && !inventory.statsVisible() && !inventory.compactStatsVisible());
            roomHud.draw(hudWidth,hudHeight,!menuBlocks && !inventory.statsVisible());
            if(!thirdPerson) avatars.maskLocalBodyInFirstPerson();
            drawHeldInventory(soloInventory || onlineInventory);
            if(soloInventory) tickPainting(!menuBlocks && glfwGetWindowAttrib(native,GLFW_FOCUSED),dt);
#ifdef POKER3D_STEAM_PLAYTEST
            drawRemoteHeldItems(steamRoom ? displayPoses : nullptr);
            if(steamRoom && onlineView) {
                const bool controls=seated && occupiedTable==focusedTable && !pendingSeat;
                const auto [ownKey,boardKey]=peekKeys(controls && !menuBlocks && glfwGetWindowAttrib(native,GLFW_FOCUSED));
                if(!controls) onlinePeek=0.f;
                const bool own=ownKey && onlineView->hasOwnCards();
                const bool board=boardKey && onlineView->hasBoardCards();
                if(own || board) {
                    onlinePeekPoint=own ? onlineView->ownCardsPoint() : onlineView->boardCardsPoint();
                    const float aspect=Poker3D::CardPeek::aspect(hudWidth,hudHeight);
                    onlinePeekOffset=Poker3D::CardPeek::boardOffset(aspect);
                    if(own) {
                        const auto stool=Poker3D::TableSeatWire::stool(steamRoom->seatTagFor(localSlot));
                        onlinePeekOffset=Poker3D::CardPeek::handOffset(onlinePeekPoint,
                            tableLayouts[focusedTable].seat(stool).anchor,aspect);
                    }
                }
                const float targetPeek=(own||board)?1.f:0.f;
                onlinePeek=glm::mix(onlinePeek,targetPeek,1.f-std::exp(-16.f*glm::clamp(dt,0.f,.05f)));
                if(onlinePeek>.001f) {
                    const auto ordinaryPosition=camera.position;
                    const float ordinaryYaw=camera.yaw,ordinaryPitch=camera.pitch,ordinaryFov=camera.fov;
                    camera.position=glm::mix(camera.position,onlinePeekPoint+onlinePeekOffset,onlinePeek);
                    const glm::vec3 dir=-onlinePeekOffset;
                    const auto aimYaw=glm::degrees(std::atan2(dir.z,dir.x));
                    const auto aimPitch=glm::degrees(std::atan2(dir.y,std::hypot(dir.x,dir.z)));
                    camera.yaw+=std::remainder(aimYaw-camera.yaw,360.f)*onlinePeek;
                    camera.pitch=glm::mix(camera.pitch,aimPitch,onlinePeek);
                    camera.fov=glm::mix(camera.fov,Poker3D::CardPeek::fov,onlinePeek);
                    camera.updateVectors(); drawWithGameplayZoom(baseFov);
                    camera.position=ordinaryPosition; camera.yaw=ordinaryYaw;
                    camera.pitch=ordinaryPitch; camera.fov=ordinaryFov; camera.updateVectors();
                } else drawWithGameplayZoom(targetPeek>0.f ? baseFov : renderedFov);
            } else
#endif
            drawWithGameplayZoom(renderedFov);
            if (++frames == 1) std::cout << "Poker3D first draw completed.\n" << std::flush;
            if (frameLimit && frames >= frameLimit) break;
            paceGameplay(now);
        }
#ifdef POKER3D_STEAM_PLAYTEST
        for(auto& view:onlineViews) view.reset();
        slotRoom.reset(); chessRoom.reset(); cardTableRoom.reset(); cardGuest.close(); steamRoom.reset(); fixtureCardBinding.reset(); fixtureCardHost.reset();
        if(cardOnlineSmoke && cardFixtureStep!=cardFixtureCount) throw std::runtime_error("Hidden online card app timed out.");
#endif
        if(lightSmoke) {
            if(!liveLight || liveLight->applied()!=3) throw std::runtime_error("Live lighting acceptance missed an edit");
            std::cout<<"Live light PASS: add, move/aim/retune, reject invalid edit, off, same process.\n";
        }
        clearWires();
        if(cashierSmoke) {
            if(cashierFixtureCalls!=1 || cashierFixtureLots!=137 ||
               wallet.cash(0)!=5000-cashierFixtureLots || holdem->localStack()!=1000+cashierFixtureLots ||
               cashier.active())
                throw std::runtime_error("Cashier smoke missed exactly one exchange or final cancel");
            std::cout<<"Cashier actual modal PASS: exactly one accepted exchange; lots="<<cashierFixtureLots
                <<"; Money="<<wallet.cash(0)<<"; Chips="<<holdem->localStack()
                <<"; preview/cancel no debit; resized draw/hit controls; release fence; camera unchanged.\n";
            holdem->tick(0.f,[](int){return 0.f;},true,true);
            const int postBlindStack=holdem->localStack(),postExchangeMoney=wallet.cash(0);
            const auto blocked=holdem->exchangeAtCashier(wallet,{2,Poker3D::ExchangeDirection::SellChips,1});
            if(!holdem->handActive() || blocked==Poker3D::ExchangeResult::Applied ||
               wallet.cash(0)!=postExchangeMoney || holdem->localStack()!=postBlindStack)
                throw std::runtime_error("Cashier allowed mutation during actual seated poker hand");
            std::cout<<"Cashier live ledger PASS: fresh actual exchange; active-hand transfer blocked.\n";
        }
        drawPlayerColliders(false);
        if(rouletteSmoke) {
            if((rouletteRoundSmoke?!rouletteRoundVerified:!rouletteUiVerified) ||
               rouletteSeat>=0 || rouletteMenu || frames!=frameLimit)
                throw std::runtime_error("Roulette smoke missed seating, betting, settlement or exit.");
            if(rouletteSecondSmoke) {
                if(rouletteWireSmokeSteps!=3) throw std::runtime_error("F2 roulette chair smoke skipped a toggle");
                if(!rouletteReseatSmokeVerified) throw std::runtime_error("Roulette mid-spin return with active bet was not verified");
                if(rouletteZoomSmokeSteps!=4) throw std::runtime_error("Roulette seated zoom smoke path was not verified");
                std::cout<<"Roulette seated zoom PASS: held zoom, scroll strength, release, eye intensity.\n";
                std::cout<<"Roulette reseat PASS: returned mid-spin with wager unchanged, then settled away.\n";
                std::cout<<"Roulette chair F2 PASS: six bounds default-off, on at correct anchors, then off.\n";
                const auto active=rouletteSolo[1].round.snapshot(Round::ClockMs(frames)*100);
                const auto untouched=rouletteSolo[0].round.snapshot(Round::ClockMs(frames)*100);
                if(rouletteSolo[1].history.pockets()[0]==Round::noPocket || (active.phase==Round::Phase::Result && rouletteSolo[1].history.pockets()[0]!=active.pocket) ||
                    untouched.phase!=Round::Phase::Idle || rouletteSolo[0].history.pockets()!=Poker3D::RouletteHistory::empty)
                    throw std::runtime_error("Second roulette altered the first station or missed its own history");
                std::cout<<"Four-table casino PASS: second poker state; second roulette settled while away; first roulette untouched.\n";
            }
            if(rouletteRoundSmoke) std::cout<<"Roulette full round PASS: timed play-chip bets, physical landing and ticket settlement.\n";
            std::cout<<"Roulette UI PASS: 50 zones at 3 viewport scales, mixed chip stack, undo, close and stand; 30 hidden draws.\n";
        }
        if(casinoTravelSmoke) {
            if(interiorLighting.enabled() || interiorLighting.changes()!=2 ||
               interiorLighting.registered()!=Poker3D::InteriorLighting::beams.size())
                throw std::runtime_error("Interior lights did not activate indoors then turn off outside using the same five IDs.");
            std::cout<<"v018 interior lights PASS: five native accent spots enabled on entry, disabled on exit, no additional shadow maps.\n";
            const auto beforeRounding=glm::vec3(0.f,.955f,24.799949645996094f);
            const auto afterRounding=beforeRounding+Door::outsideOrigin+glm::vec3(0,Door::eyeHeight,0);
            const auto recovered=Door::moveOutsideEye(afterRounding,{});
            const auto underFloor=Door::outsideEye(Entrance::authoredExterior.spawn)-glm::vec3(0,Door::eyeHeight,0);
            if(!std::isfinite(Entrance::exteriorGround(beforeRounding)) ||
               std::isfinite(Door::outsideGround(afterRounding)) || Door::clearOutsideCamera(afterRounding) ||
               Door::clearOutsideCamera(underFloor) || !std::isfinite(Door::outsideGround(recovered)) ||
               !Door::clearOutsideCamera(recovered))
                throw std::runtime_error("Outside ground/boom regression failed");
            std::cout<<"Exterior support PASS: blocked fountain-edge roundtrip recovered; blocked and below-floor camera points rejected."<<std::endl;
            if(doorCrossings!=2 || doorTravel.scene()!=Entrance::Scene::Exterior ||
               !holdem || seated || window.getWindow()!=native)
                throw std::runtime_error("Casino travel smoke expected exactly two crossings with the same avatar and room.");
            std::cout<<"Player vitals travel PASS: non-default HP/stamina preserved at both crossings.\n";
            std::cout<<"Casino travel PASS: two actual gameplay door crossings, stable window and room."<<std::endl;
        }
        if(partyFxSmoke) {
            if(!fxPass) throw std::runtime_error("Particle smoke did not release scene objects");
            std::cout<<"Party particles PASS: 54 particles across muzzle/flash/smoke/detonation, presented frame, expiry and scene release.\n";
        }
        if(chessSmoke) {
            if(chessSmokeChecks!=511u || frames!=frameLimit) throw std::runtime_error("Chess fixture coverage mask "+std::to_string(chessSmokeChecks)+"/511, frames "+std::to_string(frames));
            std::cout<<"Chess PASS: v005 station, board picking, legal e2-e4, leave/reseat, away checkmate HUD and drawn Vulkan frames.\n";
        }
        if(chessWalkSmoke) {
            const auto dist=glm::distance(glm::vec2(walk.eye.x,walk.eye.z),
                glm::vec2(CasinoLayout::lobbySpawn.x,CasinoLayout::lobbySpawn.z));
            if(frames!=frameLimit || dist<2.f || !chessWalkFirstCount)
                throw std::runtime_error("Chess solo lobby walking fixture: unexpected travel "+std::to_string(dist));
            std::cout<<"Chess startup walk PASS: traveled "<<dist<<" m, stable collider ownership and scene objects over "<<frames<<" draws.\n";
        }
        exteriorLook.hide();
        blackjackCards.clear();
        worldItems.clear();
        zoomInput.detach();
        partyFx.release();
#ifdef POKER3D_SCREEN_SPRITES
#ifdef POKER3D_STEAM_PLAYTEST
        for(auto& visual:baccaratOnlineVisuals) if(visual) visual->shutdown();
#endif
        if(baccaratGame) {
            if(baccaratSmoke) {
                if(baccaratChecks!=7u||frames!=frameLimit) throw std::runtime_error("Baccarat fixture did not observe debit, away settlement and result draw");
                std::cout<<"Baccarat solo PASS: approved v005 table, seated HUD, wager debited, settled once while away and result drawn.\n";
            }
            baccaratGame->shutdown();
        }
#endif
        engine->destroy();
        window.destroy();
        std::cout << "Poker3D completed " << frames << " draw iterations.\n";
        if(catSmoke) {
            if(catChecks!=7 || frames!=240) throw std::runtime_error("Cat smoke did not pet, rise and hop down");
            std::cout<<"Cat smoke PASS: local pet, disturbance, hop down and 240 frames.\n";
        }
        if(crouchSmoke) {
            if(crouchChecks!=7) throw std::runtime_error("Crouch did not lower and restore camera and model");
            std::cout<<"Crouch smoke PASS: Ctrl lowers and restores avatar and camera.\n";
        }
        if(holdemCat && holdemSmoke) {
            if(catChecks!=7 || !localPetVerified)
                throw std::runtime_error("Holdem cat smoke missed pet, actual chip disturbance, or floor landing");
            std::cout<<"Holdem cat smoke PASS: pet accepted, actual chip landing, rise and hop down.\n";
        }
        if(holdemSmoke){
            if(!holdem || !holdem->smokePassed() || peekChecks!=7) return 6;
            std::cout << "Hold'em smoke: four dealt players, fold, all streets, payout and both card peeks rendered.\n";
        }
        if (jumpTest) {
            if (jumpPhases != 15u || maxJumpHeight < .69f || jump.phase() != JumpPhase::Grounded || !sawLanding || launchSpeed < 1.9f || std::abs(landingSpeed-launchSpeed) > .02f)
                return 5;
            std::cout << "Jump smoke: takeoff, fall, land, grounded; height " << maxJumpHeight << " m; launch/landing speed " << launchSpeed << "/" << landingSpeed << " m/s.\n";
        }
        if(blackjackSmoke) {
            if(!blackjackSmokePassed || frames!=frameLimit) throw std::runtime_error("Blackjack fixture incomplete");
            std::cout<<"Blackjack native PASS: authored seat, hidden dealer, two wallet settlements, view restored.\n";
        }
#ifdef POKER3D_STEAM_PLAYTEST
        if(cardOnlineSmoke && cardFixtureStep==cardFixtureCount) return 0;
#endif
        return frames && (!frameLimit || frames == frameLimit) ? 0 : 4;
    } catch (const std::exception& e) {
        std::cerr << "Poker3D: " << e.what() << '\n';
        return 1;
    }
}
