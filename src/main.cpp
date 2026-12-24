#include <Caldera/Engine/Caldera.h>
#include "WalkController.h"
#include "NeonSigns.h"
#include "CatNpc.h"
#include "CatWire.h"
#include "GameAudio.h"
#include "PokerAudioEvent.h"
#include "AvatarPreview.h"
#include "SeatTriggers.h"
#include "CardPeek.h"
#include "HoldZoom.h"
#include "SeatCardControls.h"
#include "JumpController.h"
#include "TableProps.h"
#include "HoldemPlay.h"
#include "WalletHud.h"
#include "CashierMenu.h"
#include "JukeboxMenu.h"
#include "PaintingEasterEgg.h"
#include "OptionalPainting.h"
#include "PrizeBoothMenu.h"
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
#include "SteamLobby.h"
#include "PokerPhase2.h"
#include "RoomPokerTables.h"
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
    const std::string_view mode = argc >= 2 ? std::string_view(argv[1]) : std::string_view{};
    const bool netMode = mode=="--host" || mode=="--join";
    const bool steamCheck = mode=="--steam-check";
#ifdef POKER3D_STEAM_PLAYTEST
    const bool coldInvite=mode=="+connect_lobby";
#else
    constexpr bool coldInvite=false;
#endif
#ifdef POKER3D_SCREEN_HUD
    const bool titleLaunch = argc == 1 || coldInvite;
#else
    const bool titleLaunch = false; // Keep legacy SDKs runnable.
#endif
#ifdef POKER3D_STEAM_PLAYTEST
    constexpr bool steamEnabled = true;
#else
    constexpr bool steamEnabled = false;
#endif
    const bool assetPreview = mode=="--table-asset-preview";
    const bool catSmoke=mode=="--cat-smoke-test";
    const bool crouchSmoke=mode=="--crouch-smoke-test";
    const bool catPreview=catSmoke || mode=="--cat-preview";
    const bool holdemCat=mode=="--holdem-cat" || mode=="--holdem-cat-smoke-test";
    const bool holdemSmoke = mode=="--holdem-smoke-test" || mode=="--holdem-cat-smoke-test";
    const bool holdemTogether = mode=="--holdem-together";
    const bool holdemMode = holdemSmoke || holdemTogether || holdemCat || mode=="--holdem";
    if (holdemSmoke || catSmoke) frameLimit=240; else if (crouchSmoke) frameLimit=120; else if (jumpTest) frameLimit=150;
    else if (netMode || steamCheck || coldInvite || assetPreview || holdemMode || catPreview) { /* validated below */ }
    else if (argc != 1) {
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
        Poker3D::Net::SteamLobby lobby(titleLaunch);
        if(coldInvite && argc==3)
            lobby.queue(Poker3D::Net::decimalSteamId(argv[2]).value_or(0));
        if(coldInvite && (argc!=3 || !Poker3D::Net::decimalSteamId(argv[2])))
            throw std::runtime_error("Invalid Steam lobby launch arguments.");
        std::unique_ptr<Poker3D::Net::SteamRoom> steamRoom;
        if(steamCheck) {
            if(argc!=2 || !SteamAPI_Init()) throw std::runtime_error("Steam sign-in or the private 480 app configuration is unavailable.");
            const bool ready=SteamUser() && SteamUtils() && SteamUtils()->GetAppID()==480 && SteamNetworkingSockets();
            const bool loopback=ready && Poker3D::Net::SteamRoom::loopbackTest();
            SteamAPI_Shutdown();
            if(!ready) throw std::runtime_error("Could not initialize Spacewar networking.");
            if(!loopback) throw std::runtime_error("Three-guest local Steam pose or seat test failed.");
            std::cout << "Steam App ID 480 initialized; three local Steam guests received four player poses, contested seating, an authoritative multiplayer cat, and two complete poker hands.\n";
            return 0;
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
        const std::string title=titleLaunch ? "Poker3D" : netMode ? "Poker3D | Steam 480 | Player "+std::to_string(localSlot+1) :
                                        assetPreview ? "Poker3D | Cards and chips close-up" : "Poker3D | Momentum jump: Space, E sit, V camera";
        if(holdemSmoke || catSmoke || crouchSmoke) {
            if(glfwInit()!=GLFW_TRUE) throw std::runtime_error("Could not initialize hidden smoke window");
            glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
        }
        window.init(title.c_str(), holdemMode ? 1320 : assetPreview ? 1100 : 1000, holdemMode ? 850 : assetPreview ? 780 : 700);
        if(!holdemSmoke && !frameLimit && !jumpTest) Poker3D::warmGameAudio();
        engine->init(&window);
        engine->setCamera(&camera);
        engine->setPhysicsDebugDraw(false); // F1 opts in after entering the room.
        const auto native = window.getWindow();
        if ((holdemSmoke || catSmoke || crouchSmoke) && glfwGetWindowAttrib(native,GLFW_VISIBLE))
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
        constexpr float halfWidth = 4.5f, halfDepth = 4.f, ceilingY = 3.1f;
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

        constexpr float shell = .05f; // box is 10cm thick and lies outside the visible room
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
        // Keep the visible glTF at its floor pivot and the physics body at the
        // fitted box center. The existing SDK requires a renderable to attach
        // a body; a tiny proxy mesh well below the room keeps these independent.
        PreviewGeometry propProxy;
        propProxy.quad({0,-20.f,0},{.01f,0,0},{0,0,.01f},{0,1,0});
        const auto propProxyMesh=engine->addMesh(propProxy.vertices,propProxy.indices);
        if(propProxyMesh==INVALID_ID) throw std::runtime_error("Room prop collider proxy mesh failed");
        for(const auto& prop : Poker3D::roomProps) {
            const auto model=engine->loadModel(prop.model);
            if(model==INVALID_ID) throw std::runtime_error("Room prop asset failed to load");
            auto visual=engine->addModel(model,prop.floorOrigin);
            if(!visual.hasModel()) throw std::runtime_error("Room prop instance failed to load");
            auto collider=engine->addObject(propProxyMesh);
            collider.setPosition(prop.center());
            addStaticBox(collider,prop.center(),prop.halfSize);
        }
        // The model pivot stays independent of these collision shapes.
        for(const auto& box : std::array{
            std::pair{glm::vec3(0,.398f,0),glm::vec3(1.25f,.360f,.60f)},
            std::pair{glm::vec3(0,ceilingY+shell,0),glm::vec3(halfWidth,shell,halfDepth)}}) {
            auto collider=engine->addObject(propProxyMesh);
            collider.setPosition(box.first);
            addStaticBox(collider,box.first,box.second);
        }
        std::cout << "Room props and static hitboxes loaded: cashier, jukebox and prize booth.\n" << std::flush;
        std::cout << "Static floor and wall colliders loaded.\n" << std::flush;
#ifdef POKER3D_FELT_NORMAL
        // Draw only the original felt separately so the other table parts stay unchanged.
        const auto tableModel = engine->loadModel("assets/models/poker-table/table-shell.glb");
        const PreviewGeometry feltMesh{
#include "../assets/models/poker-table/FeltMesh.inl"
        };
        const auto felt = surface(feltMesh, "poker-table-bottle-green-velvet.png");
        const auto normal = engine->addNormalTexture("poker-table-felt-normal.png");
        if (felt.getSceneId()==INVALID_ID || felt.getTextureId()==INVALID_ID || normal==INVALID_ID)
            throw std::runtime_error("Could not create the felt normal material");
        engine->setObjectNormalTextureId(felt.getSceneId(), normal);
#else
        const auto tableModel = engine->loadModel("assets/models/poker-table/poker-table-caldera.glb");
#endif
        const auto table = engine->addModel(tableModel);
        std::cout << "Poker table model loaded.\n" << std::flush;
        Poker3D::tableProps::place(*engine,!holdemMode && !titleLaunch && !netMode);
        std::cout << "Cards and chips: six denominations, eight chip rolls, and three stocked dealer deck slots.\n" << std::flush;
        // Keep the dealer side clear; these four floor anchors are player seats.
        const auto stoolModel = engine->loadModel("assets/models/bar-stool/bar-stool-caldera.glb");
        constexpr std::array<Poker3D::SeatTrigger, 4> seats{{
            {{-1.46f,0,.53f}}, {{-.43f,0,.91f}}, {{.43f,0,.91f}}, {{1.46f,0,.53f}}
        }};
        std::vector<Caldera::Engine::CalderaObject> stools;
        stools.reserve(seats.size());
        for (const auto& seat : seats)
            stools.push_back(engine->addModel(stoolModel,seat.anchor));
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
        const auto catWireMesh=wireMesh(Poker3D::catPetHalf);
        const auto itemWireMesh=wireMesh(Poker3D::looseItemHalf);
        const auto cashierWireMesh=wireMesh(Poker3D::CashierMenu::bounds().half);
        const auto prizeWireMesh=wireMesh(Poker3D::PrizeBoothMenu::bounds().half);
        const auto jukeboxWireMesh=wireMesh(Poker3D::Jukebox::bounds.half);
        std::array<Wire,4> seatWires;
        std::array<Wire,Poker3D::SoloWorldItems::capacity> itemWires;
        Wire catWire,cashierWire,prizeWire,jukeboxWire;
        const auto clearWires=[&] {
            for(auto& wire:seatWires) setWire(wire,INVALID_ID,{});
            for(auto& wire:itemWires) setWire(wire,INVALID_ID,{});
            for(auto* wire:{&catWire,&cashierWire,&prizeWire,&jukeboxWire}) setWire(*wire,INVALID_ID,{});
        };
        std::cout << "F1 physics, F2 interaction bounds, F3 reserved.\n" << std::flush;
        const auto eyeModel = engine->loadModel("assets/models/avatar/avatar-eye-caldera.glb");
        Poker3D::AvatarPreview avatars(*engine,eyeModel,stoolModel,titleLaunch || netMode || holdemMode);
        std::cout << "Red host animation states active; blue walk, yellow run, purple sit reference loops.\n" << std::flush;
        std::unique_ptr<Poker3D::CatNpc> cat;
        const bool catPoseCachePresent=std::filesystem::is_regular_file("assets/models/room-cat/poker-cat-poses.bin");
        if((catPreview && !catPoseCachePresent) || (holdemCat && holdemSmoke && !catPoseCachePresent))
            throw std::runtime_error("Cat-specific checks require the local v21 cat pose cache");
        if(catPoseCachePresent && (catPreview || holdemCat))
            cat=std::make_unique<Poker3D::CatNpc>(*engine,true,catSmoke || holdemSmoke);
        unsigned catChecks=0;
        bool localPetVerified=false;
        constexpr glm::vec3 fixtureMount(0,ceilingY,0);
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
        // Static wall art on the back wall near the jukebox.
        const glm::vec3 paintingMount{1.42f,1.94f,-3.994f};
        Poker3D::PaintingEasterEgg paintingReveal;
        std::optional<Caldera::Engine::CalderaObject> canvasObject;
        uint32_t canvasMesh=INVALID_ID, alternateCanvasMesh=INVALID_ID, canvasTexture=INVALID_ID;
        // Match the installed SDK's texture search root, including portable builds.
        if(Poker3D::paintingAtlasPresent(CORE_TEXTURE_DIR)) {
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
        Poker3D::placeNeonSigns(*engine);
        std::cout << "Three emissive neon signs and matching wall lights loaded.\n" << std::flush;
        std::cout << "Static room and pendant loaded.\n" << std::flush;
        constexpr std::array<float,4> spawnX{0.f,-1.1f,1.1f,2.2f};
        camera.position = {spawnX[localSlot],1.464f,2.12f};
        camera.fov = 55.f;
        const auto d = glm::vec3(0,1.03f,-1.0f)-camera.position;
        camera.yaw = glm::degrees(std::atan2(d.z,d.x));
        camera.pitch = glm::degrees(std::atan2(d.y,std::hypot(d.x,d.z)));
        camera.updateVectors();

        Poker3D::WalkController walk{camera.position,halfWidth,halfDepth};
        Poker3D::NeutralHud roomHud(*engine);
        std::optional<Poker3D::HoldemPlay> holdem;
        if(holdemMode) holdem.emplace(*engine,window,roomHud,seats,holdemTogether,holdemSmoke);
        Poker3D::LocalWallet wallet;
        Poker3D::WalletHud walletHud(roomHud,wallet);
        Poker3D::CashierMenu cashier(*engine);
        Poker3D::PrizeBoothMenu prizeBooth(*engine);
        Poker3D::JukeboxMenu jukebox(*engine);
#ifdef POKER3D_STEAM_PLAYTEST
        std::array<std::uint32_t,Poker3D::Net::capacity> sentJukeboxRevisions{};
#endif
        Poker3D::InventoryMenu inventory(*engine);
        Poker3D::SoloWorldItems worldItems(*engine);
        using ItemVisual=std::optional<Caldera::Engine::CalderaObject>;
        ItemVisual heldItem;
#ifdef POKER3D_STEAM_PLAYTEST
        Poker3D::OnlineItemRoom onlineItems;
        glm::vec2 pendingDuckShove{};
        std::array<ItemVisual,Poker3D::SoloWorldItems::capacity> replicatedItems;
        std::array<ItemVisual,Poker3D::Net::capacity> remoteHeldItems;
        const auto onlineItemCue=[&](const Poker3D::RoomItemWire::Event& event) {
            using Effect=Poker3D::RoomItemWire::Effect;
            if(event.effect==Effect::Throw)
                avatars.playItemThrow(event.actor,steamRoom && steamRoom->seatFor(event.actor)<Poker3D::Net::capacity);
            else if(event.effect==Effect::DuckSqueak) Poker3D::playEffect("duck-squeak");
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
        const auto ensureItemVisual=[&](ItemVisual& visual) {
            ensureItemMesh();
            if(!visual) visual.emplace(engine->addObject(itemMesh)); // SDK default texture.
        };
#ifdef POKER3D_STEAM_PLAYTEST
        const auto drawRemoteHeldItems=[&](const Poker3D::Net::Room* poses) {
            for(unsigned slot=0;slot<remoteHeldItems.size();++slot) {
                const auto visual=Poker3D::Net::remoteEquipped(poses,slot,localSlot);
                const bool equipped=visual!=Poker3D::Net::EquippedVisual::Empty;
                auto& object=remoteHeldItems[slot];
                if(equipped) ensureItemVisual(object);
                if(object) object->setModelMatrix(equipped ? avatars.heldItemSocket(slot) :
                    glm::translate(glm::mat4(1.f),{0.f,-20.f,0.f}));
            }
        };
        const auto drawReplicatedItems=[&](bool show) {
            std::size_t used=0;
            if(show) onlineItems.visitWorld([&](const auto& item) {
                if(used>=replicatedItems.size()) return;
                auto& visual=replicatedItems[used++]; ensureItemVisual(visual);
                visual->setPosition({item.x,item.y,item.z});
            });
            for(;used<replicatedItems.size();++used)
                if(replicatedItems[used]) replicatedItems[used]->setPosition({0.f,-20.f,0.f});
        };
#endif
        const auto drawHeldInventory=[&](bool show) {
            const auto* item=show && holdem ? holdem->soloPrizes().inventory().held(Poker3D::SoloPrizes::localPlayer):nullptr;
#ifdef POKER3D_STEAM_PLAYTEST
            if(show && !holdem) item=onlineItems.held(0);
#endif
            if(item) ensureItemVisual(heldItem);
            if(heldItem) heldItem->setModelMatrix(item ? avatars.hostHeldItemSocket() :
                glm::translate(glm::mat4(1.f),{0.f,-20.f,0.f}));
        };
        bool cashierEWas=false, throwWasDown=false, pickupEConsumed=false;
        // Initialize the two views once; mouse input then owns yaw and pitch.
        const auto towardTable = -seats[0].anchor;
        const float seatedYaw=glm::degrees(std::atan2(towardTable.z,towardTable.x));
        std::array<float,2> handYaw{{seatedYaw,seatedYaw}}, handPitch{{-43.f,-32.f}};
        const bool presentationThirdPerson=assetPreview || catPreview || jumpTest || crouchSmoke || frameLimit!=0;
        bool handOrbit=presentationThirdPerson, wasHandView=false;
        // Keep player view orientation separate while a temporary card view is drawn.
        float savedYaw=0.f,savedPitch=0.f,peekTime=1.f;
        unsigned peekChecks=0;
        glm::vec2 peekMix(0.f),peekFrom(0.f),peekTo(0.f);
        if(holdemMode) {
            camera.yaw=handYaw[handOrbit?0:1]; camera.pitch=handPitch[handOrbit?0:1];
            camera.updateVectors();
        }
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
        bool thirdPerson = presentationThirdPerson, seated = holdemMode, wasView = false, wasSeat = false;
        Poker3D::SeatCardControls seatCardControls;
        if(holdemMode) { walk.eye.x=seats[0].anchor.x; walk.eye.z=seats[0].anchor.z; }
        Poker3D::Crouch crouch{};
        unsigned crouchChecks=0;
        Poker3D::StepSound footsteps;
        bool physicsDebug = false, wasF1 = false, wasF2 = false;
#ifdef POKER3D_FELT_NORMAL
        bool normalDebug = false, wasF4 = false;
#endif
        float seatYaw = holdem ? holdem->hostYaw() : 0.f;
        float hostYaw = std::atan2(camera.forward.x,camera.forward.z);
        bool inRoom = !titleLaunch, wasEsc = false, showHostId = false;
        std::optional<unsigned> pendingSeat;
        float seatWait = 0.f, seatNoticeTime = 0.f;
        std::string seatNotice;
#ifdef POKER3D_STEAM_PLAYTEST
        Poker3D::Phase2::RoomPokerTables hostTable;
        std::optional<Poker3D::Phase2::Snapshot> onlineSnapshot;
        std::optional<Poker3D::CashierWire::State> onlineWallet;
        std::array<std::optional<Poker3D::CashierWire::State>,Poker3D::Net::capacity> sentWallet{};
        std::unique_ptr<Poker3D::OnlineTableView> onlineView;
        std::array<std::optional<std::uint32_t>,Poker3D::Net::capacity> sentRevisions{};
        std::optional<std::uint32_t> renderedRevision;
        Poker3D::Net::CatReplica catReplica;
        bool onlineCatStarted=false;
        float catBroadcast=0.f;
        unsigned lastCatHand=0, catPetEvent=0, catPetter=Poker3D::Net::capacity;
        float onlinePeek=0.f;
        glm::vec3 onlinePeekPoint{}, onlinePeekOffset{};
        const auto syncOnlineSeats = [&] {
            if(!steamRoom || !steamRoom->isHost()) return;
            std::array<bool,4> connected{};
            std::array<int,4> stools{};
            for(unsigned i=0;i<4;++i) {
                connected[i]=steamRoom->peerReady(i);
                const auto stool=steamRoom->seatFor(i);
                stools[i]=stool<4 ? static_cast<int>(stool) : -1;
            }
            hostTable.sync(connected,stools);
        };
        const auto publishTable = [&] {
            if(!steamRoom || !steamRoom->isHost()) return;
            syncOnlineSeats();
            onlineSnapshot=hostTable.snapshot(0);
            onlineWallet=hostTable.cashierState(0);
            for(unsigned i=0;i<Poker3D::Net::capacity;++i)
                if(const auto reward=hostTable.prizeWin(static_cast<int>(i));reward)
                    onlineItems.award(*steamRoom,i,onlineSnapshot->handId,*reward);
            for(unsigned i=1;i<Poker3D::Net::capacity;++i) {
                if(!steamRoom->peerReady(i)) { sentRevisions[i].reset(); sentWallet[i].reset(); continue; }
                if(const auto balance=hostTable.cashierState(static_cast<int>(i));balance && sentWallet[i]!=balance &&
                   steamRoom->sendTableState(i,Poker3D::CashierWire::encodeState(*balance))) sentWallet[i]=balance;
                if(sentRevisions[i]==onlineSnapshot->revision) continue;
                const auto state=hostTable.snapshot(static_cast<int>(i));
                if(steamRoom->sendTableState(i,Poker3D::Phase2::encodeSnapshot(state)))
                    sentRevisions[i]=state.revision;
            }
        };
        const auto onlineHandActive = [&] {
            if(!steamRoom) return false;
            if(steamRoom->isHost()) return hostTable.active();
            if(!onlineSnapshot) return true; // Wait for host state before changing seats.
            return onlineSnapshot->street>=Poker3D::Street::Preflop && onlineSnapshot->street<=Poker3D::Street::River;
        };
#endif
        const auto resetRoomPosition = [&](unsigned slot) {
            walk.eye = {spawnX[slot],1.464f,2.12f};
            walk.velocity = glm::vec3(0.f);
            jump = Poker3D::JumpController{};
            pendingSeat.reset(); seatWait=0.f; seatNoticeTime=0.f;
            seated = false; wasSeat = false; thirdPerson=false; handOrbit=false; crouch={}; seatCardControls={};
            wasView=wasHandView=glfwGetKey(native,GLFW_KEY_V)==GLFW_PRESS;
            camera.fov=55.f;
            footsteps.reset();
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
            inventory.hide(native);
            jukebox.hide(native);
            jukebox.setMode(Poker3D::Jukebox::Mode::Solo);
            paintingReveal.reset(); showPainting(false);
            worldItems.clear(); drawHeldInventory(false);
#ifdef POKER3D_STEAM_PLAYTEST
            pendingDuckShove={};
            drawReplicatedItems(false);
            drawRemoteHeldItems(nullptr);
#endif
            roomHud.remove("inventory.pickup");
            roomHud.remove("room.jukebox");
            drawTurnNotice(false,0);
            for (const char* k : {"wallet.cash","wallet.chips","holdem.pot","holdem.turn",
                                  "holdem.actions","holdem.views","room.host-id","room.seat-notice","room.poker-countdown","room.cat-pet"})
                roomHud.remove(k);
            walletHud.clear();
        };
        const auto toTitle = [&](const std::string& notice = {}) {
#ifdef POKER3D_STEAM_PLAYTEST
            steamRoom.reset(); lobby.leave();
            if(onlineView) onlineView->clear();
            onlineSnapshot.reset(); renderedRevision.reset(); sentRevisions={}; onlineWallet.reset(); sentWallet={};
            hostTable.reset();
            onlineItems.begin(false);
            catReplica={}; onlineCatStarted=false; catBroadcast=0.f;
            lastCatHand=0; catPetEvent=0; catPetter=Poker3D::Net::capacity;
            if(cat) cat->hide();
#endif
            remotePoses=nullptr; localSlot=0; showHostId=false; inRoom=false;
            holdem.reset(); resetRoomPosition(0); avatars.hideAll(); clearRoomHud();
            physicsDebug=false; engine->setPhysicsDebugDraw(false);
            showInteractionBounds=false; clearWires();
            setGameplayCursor(false); glfwSetWindowTitle(native,"Poker3D");
            menus.openTitle(notice);
        };
        if (titleLaunch) clearRoomHud();
#endif
#ifdef POKER3D_STEAM_PLAYTEST
        const auto setRoomPolicy = [&](Poker3D::Net::SteamRoom& room) {
            onlineItems.begin(room.isHost());
            jukebox.setMode(room.isHost()?Poker3D::Jukebox::Mode::Host:Poker3D::Jukebox::Mode::Guest);
            sentJukeboxRevisions={};
            room.setSeatClaimCheck([&](unsigned peer, unsigned stool, const Poker3D::Net::Pose& pose) {
                const auto anchor = seats.at(stool).anchor;
                const float dx=pose.x-anchor.x, dz=pose.z-anchor.z;
                // Mesh bounds + modest slack for 20 Hz movement replication.
                return hostTable.permitsSeatClaim(static_cast<int>(peer),static_cast<int>(stool)) &&
                       pose.active && std::abs(pose.y) < .35f && dx*dx + dz*dz < 1.45f*1.45f;
            });
            // Observe every authority-side seat transition, not only the
            // final seat map after all incoming packets have been processed.
            room.setSeatsChanged(syncOnlineSeats);
            room.setPeerDeparture([&](unsigned peer) {
                hostTable.peerDisconnected(static_cast<int>(peer));
                onlineItems.departed(peer);
                sentJukeboxRevisions.at(peer)=0;
                sentRevisions.at(peer).reset(); sentWallet.at(peer).reset();
            });
            room.setTableHandlers(
                [&](unsigned peer,std::string_view packet) {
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
                    if(steamRoom && onlineItems.fromPeer(*steamRoom,worldItems,peer,packet,halfWidth,halfDepth,
                        itemMesh,Poker3D::roomProps[2].center(),onlineItemCue)) return;
                    if(const auto request=Poker3D::CashierWire::decodeRequest(packet);request && steamRoom &&
                       peer<Poker3D::Net::capacity) {
                        syncOnlineSeats();
                        const auto& pose=steamRoom->poses()[peer];
                        const bool reachable=pose.active && pose.y<=.35f &&
                            Poker3D::CashierMenu::inReach({pose.x,1.4f,pose.z},.30f);
                        hostTable.submitCashier(static_cast<int>(peer),*request,reachable);
                        return;
                    }
                    Poker3D::Phase2::ActionRequest action;
                    if(!Poker3D::Phase2::decodeAction(packet,action)) return;
                    syncOnlineSeats();
                    hostTable.submit(static_cast<int>(peer),action);
                },
                [&](std::string_view packet) {
                    Poker3D::Net::CatFrame f;
                    if(Poker3D::Net::decodeCat(packet,f)) { catReplica.receive(f); return; }
                    if(onlineItems.fromHost(packet,onlineItemCue) || jukebox.acceptRoomState(packet)) return;
                    if(const auto state=Poker3D::CashierWire::decodeState(packet);state) {
                        if(steamRoom && state->recipient==steamRoom->slot()) onlineWallet=state;
                        return;
                    }
                    Poker3D::Phase2::Snapshot next;
                    if(Poker3D::Phase2::decodeSnapshot(packet,next) && steamRoom &&
                       next.recipient==static_cast<int>(steamRoom->slot()) &&
                       (!onlineSnapshot || next.revision>onlineSnapshot->revision))
                        onlineSnapshot=std::move(next);
                });
        };
        if (steamRoom) setRoomPolicy(*steamRoom);
#endif
        while (!glfwWindowShouldClose(native)) {
            const auto now = std::chrono::steady_clock::now();
            const float dt = std::chrono::duration<float>(now-lastFrame).count();
            lastFrame = now;
            window.poll();
            const bool escape=glfwGetKey(native,GLFW_KEY_ESCAPE)==GLFW_PRESS;
            const bool escapeEdge=escape && !wasEsc;
            wasEsc=escape;
            bool menuBlocks=false;
            const bool boothWasOpen=cashier.active() || prizeBooth.active() || jukebox.active() || inventory.active();
#ifdef POKER3D_SCREEN_HUD
#ifdef POKER3D_STEAM_PLAYTEST
            if(titleLaunch) {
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
            if(allowPause && inRoom && !menus.active() && !boothWasOpen && escapeEdge) {
                menus.openPause(
#ifdef POKER3D_STEAM_PLAYTEST
                    lobby.hosting()
#else
                    false
#endif
                );
            } else if(menus.active()) {
                const auto action=menus.tick(native,steamEnabled
#ifdef POKER3D_STEAM_PLAYTEST
                    && lobby.available() && !lobby.busy() && !steamRoom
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
                } else if(!inRoom && !steamRoom && !lobby.busy()) {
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
                engine->draw();
                ++frames;
                std::this_thread::sleep_for(std::chrono::milliseconds(12));
                continue;
            }
            menuBlocks=menus.active();
            if(!allowPause && !boothWasOpen && escapeEdge) break;
#else
            if(!boothWasOpen && escapeEdge) break;
#endif
            const auto viewOrigin = camera.position;
            const Poker3D::HudViewport hudViewport(native);
            const int hudWidth=hudViewport.width,hudHeight=hudViewport.height;
            const bool cashierE=glfwGetKey(native,GLFW_KEY_E)==GLFW_PRESS;
            const bool soloInventory=holdem && !holdemTogether && !holdemSmoke;
#ifdef POKER3D_STEAM_PLAYTEST
            const bool onlineInventory=!holdem && steamRoom && steamRoom->slot()<Poker3D::Net::capacity;
#else
            constexpr bool onlineInventory=false;
#endif
            bool onlineCashier=false;
            int cashierMoney=wallet.cash(0),cashierChips=holdem?holdem->localStack():0;
#ifdef POKER3D_STEAM_PLAYTEST
            onlineCashier=onlineInventory && onlineWallet.has_value();
            if(onlineCashier) {
                cashierMoney=onlineWallet->money; cashierChips=onlineWallet->chips;
                cashier.acceptReceipt(onlineWallet->receipt.sequence,onlineWallet->receipt.result);
            }
#endif
            const bool cashierEligible=(soloInventory || onlineCashier) && !seated && !menuBlocks &&
                                       !prizeBooth.active() && !jukebox.active() && !inventory.active();
            const auto cashierEye=glm::vec3(walk.eye.x,1.4f,walk.eye.z);
            const bool cashierAimed=cashierEligible && Poker3D::CashierMenu::looksAt(viewOrigin,camera.forward,cashierEye);
            const bool cashierHeld=cashier.tick(native,cashierEligible,cashierAimed,cashierE&&!cashierEWas,
                cashierMoney,cashierChips,wallet.cashierRules(),
                [&](Poker3D::CashierRequest request) -> Poker3D::CashierBalances {
#ifdef POKER3D_STEAM_PLAYTEST
                    if(onlineCashier) {
                        if(steamRoom->isHost()) {
                            syncOnlineSeats();
                            const auto result=hostTable.submitCashier(0,request,
                                !seated && jump.canSit() && Poker3D::CashierMenu::inReach(cashierEye));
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
                });
            if(cashierAimed && !cashierHeld)
                roomHud.set("room.cashier","E: Use cashier",Caldera::Engine::HudAnchor::BottomLeft,24.f,-105.f);
            else roomHud.remove("room.cashier");
            const bool prizeEligible=(soloInventory || onlineInventory) && !seated && !menuBlocks && !cashierHeld && !jukebox.active() && !inventory.active();
            const bool prizeAimed=prizeEligible && !cashierAimed && Poker3D::PrizeBoothMenu::looksAt(viewOrigin,camera.forward,cashierEye);
            const bool prizeHeld=
#ifdef POKER3D_STEAM_PLAYTEST
                onlineInventory ? prizeBooth.tick(native,&onlineItems,prizeEligible,prizeAimed,cashierE&&!cashierEWas) :
#endif
                prizeBooth.tick(native,holdem ? &holdem->soloPrizes() : nullptr,
                    prizeEligible,prizeAimed,cashierE&&!cashierEWas);
            if(prizeAimed && !prizeHeld)
                roomHud.set("room.prize","E: Use prize booth",Caldera::Engine::HudAnchor::BottomLeft,24.f,-105.f);
            else roomHud.remove("room.prize");
            const bool jukeboxEligible=(soloInventory || onlineInventory) && !seated && jump.canSit() && !menuBlocks &&
                !cashierHeld && !prizeHeld && !inventory.active() && Poker3D::Jukebox::inReach(cashierEye);
            const bool jukeboxAimed=jukeboxEligible && !cashierAimed && !prizeAimed &&
                Poker3D::Jukebox::looksAt(viewOrigin,camera.forward,cashierEye);
            const bool jukeboxHeld=jukebox.tick(native,jukeboxEligible,jukeboxAimed,cashierE&&!cashierEWas);
#ifdef POKER3D_STEAM_PLAYTEST
            if(onlineInventory && steamRoom->isHost()) {
                const auto state=jukebox.roomState();
                for(unsigned peer=1;peer<sentJukeboxRevisions.size();++peer) {
                    if(!steamRoom->peerReady(peer)) {sentJukeboxRevisions[peer]=0;continue;}
                    if(sentJukeboxRevisions[peer]!=state.revision &&
                       steamRoom->sendTableState(peer,Poker3D::JukeboxRoom::encode(state)))
                        sentJukeboxRevisions[peer]=state.revision;
                }
            }
#endif
            if(jukeboxAimed && !jukeboxHeld)
                roomHud.set("room.jukebox","E: Use jukebox",Caldera::Engine::HudAnchor::BottomLeft,24.f,-105.f);
            else roomHud.remove("room.jukebox");
            const bool interactEdge=cashierE&&!cashierEWas;
            cashierEWas=cashierE;
            const bool inventoryAllowed=!menuBlocks && !cashierHeld && !prizeHeld && !jukeboxHeld;
            const auto inventoryFrame=
#ifdef POKER3D_STEAM_PLAYTEST
                onlineInventory ? inventory.tick(native,&onlineItems,inventoryAllowed) :
#endif
                inventory.tick(native,soloInventory ? &holdem->soloPrizes():nullptr,inventoryAllowed);
            if(inventoryFrame.primaryAction==Poker3D::ItemAction::Squeak) {
#ifdef POKER3D_STEAM_PLAYTEST
                if(onlineInventory) onlineItems.useHeld();
                else
#endif
                    Poker3D::playEffect("duck-squeak");
            }
            menuBlocks |= cashierHeld || prizeHeld || jukeboxHeld || inventoryFrame.consumeGameplay;
            constexpr float baseFov=Caldera::Engine::Engine::defaultViewFieldOfView;
            const auto gameplayZoomFov=[&](bool cardView) {
                return zoomInput.update(!menuBlocks && !cardView && !frameLimit && !assetPreview,baseFov);
            };
            const auto drawWithGameplayZoom=[&](float renderedFov) {
                if(renderedFov==baseFov) engine->draw();
                else engine->drawWithViewFieldOfView(renderedFov);
            };
            const bool throwDown=glfwGetKey(native,GLFW_KEY_G)==GLFW_PRESS;
            if(!cashierE) pickupEConsumed=false;
            // Pickup owns E when both the item and cat aim tests succeed.
            // Publish only the winning hint; both center panels would overlap.
            bool pickupPrompt=false;
            if(soloInventory) {

                if(!menuBlocks && glfwGetWindowAttrib(native,GLFW_FOCUSED)) {
                    constexpr auto player=Poker3D::SoloPrizes::localPlayer;
                    auto& items=holdem->soloPrizes().itemAuthority();
                    const auto anchor=holdem->hostPosition();
                    const glm::vec3 hands=seated ? glm::vec3(anchor.x,1.10f,anchor.z) :
                        walk.eye+glm::vec3(0.f,-.22f,0.f);
                    if(throwDown && !throwWasDown && items.held(player)) {
                        ensureItemMesh();
                        if(worldItems.throwHeld(items,player,hands,camera.forward,halfWidth,halfDepth,itemMesh))
                            avatars.playItemThrow(0,seated);
                    }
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
                if(!menuBlocks && glfwGetWindowAttrib(native,GLFW_FOCUSED)) {
                    if(throwDown && !throwWasDown) onlineItems.throwHeld(camera.forward);
                    const glm::vec3 hands=walk.eye+glm::vec3(0.f,-.22f,0.f);
                    if(const auto hit=onlineItems.aim(camera.position,camera.forward,hands)) {
                        pickupPrompt=true;
                        if(interactEdge) { pickupEConsumed=true; onlineItems.pickup(*hit); }
                        roomHud.set("inventory.pickup","E: Pick up "+std::string(Poker3D::RoomItemWire::sku(hit->kind)),
                            Caldera::Engine::HudAnchor::Center,0.f,75.f);
                    } else roomHud.remove("inventory.pickup");
                } else roomHud.remove("inventory.pickup");
                onlineItems.tick(*steamRoom,worldItems,dt,halfWidth,halfDepth,itemMesh,
                                 Poker3D::roomProps[2].center(),onlineItemCue);
                drawReplicatedItems(!steamRoom->isHost());
            }
#endif
            throwWasDown=throwDown;
            if(cashierHeld || prizeHeld || jukeboxHeld || inventoryFrame.consumeGameplay) engine->update(false);
            else if (!menuBlocks) engine->update(); // Menus own gameplay input, not the remote simulation.
            else { walk.velocity=glm::vec3(0.f); if(soloInventory || onlineInventory) engine->update(false); }
#ifdef POKER3D_STEAM_PLAYTEST
            if(onlineInventory && steamRoom->isHost()) {
                std::array<Poker3D::SoloDuckImpact::AvatarTarget,4> targets{};
                for(unsigned slot=0;slot<targets.size();++slot) {
                    const auto& p=steamRoom->poses()[slot];
                    const auto stool=steamRoom->seatFor(slot);
                    const bool sitting=stool<seats.size();
                    targets[slot]={sitting ? seats[stool].anchor : glm::vec3(p.x,p.y,p.z),p.active,sitting};
                }
                onlineItems.stepDuckImpacts(*steamRoom,worldItems,targets,Poker3D::SoloWorldItems::half,onlineItemCue,halfWidth,halfDepth);
            }
#endif
            if(soloInventory) {
                std::array<Poker3D::SoloDuckImpact::AvatarTarget,4> targets{};
                const auto& people=holdem->roster();
                for(unsigned slot=1;slot<targets.size();++slot) {
                    const auto& pose=people[slot];
                    targets[slot]={{pose.x,pose.y,pose.z},pose.active,
                                   pose.motion==static_cast<unsigned>(Poker3D::Motion::Sit)};
                }
                worldItems.stepSoloDuckImpacts(targets,[&](unsigned slot,bool sitting) {
                    avatars.playItemHit(slot,sitting);
                });
            }
            const auto pressed = [native,menuBlocks](int key) {
                return !menuBlocks && glfwGetWindowAttrib(native,GLFW_FOCUSED) &&
                       glfwGetKey(native,key) == GLFW_PRESS ? 1.f : 0.f;
            };
            const bool f1 = pressed(GLFW_KEY_F1) != 0.f;
            const bool f2 = pressed(GLFW_KEY_F2) != 0.f;
#ifdef POKER3D_FELT_NORMAL
            const bool f4 = pressed(GLFW_KEY_F4) != 0.f;
            if(f4 && !wasF4) {
                normalDebug=!normalDebug;
                engine->setNormalDebugDraw(normalDebug);
            }
            wasF4=f4;
#endif
            if (f1 && !wasF1) {
                physicsDebug = !physicsDebug;
                engine->setPhysicsDebugDraw(physicsDebug);
            }
            if(f2 && !wasF2) {
                showInteractionBounds=!showInteractionBounds;
                if(!showInteractionBounds) clearWires();
            }
            if(showInteractionBounds) {
                for(std::size_t i=0;i<seats.size();++i)
                    setWire(seatWires[i],seatWireMesh,seats[i].center());
                setWire(cashierWire,cashierWireMesh,(soloInventory||onlineInventory) ? std::optional{Poker3D::CashierMenu::bounds().center} : std::nullopt);
                setWire(prizeWire,prizeWireMesh,(soloInventory||onlineInventory) ? std::optional{Poker3D::PrizeBoothMenu::bounds().center} : std::nullopt);
                setWire(jukeboxWire,jukeboxWireMesh,(soloInventory || onlineInventory) ? std::optional{Poker3D::Jukebox::bounds.center} : std::nullopt);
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
            wasF1 = f1;
            wasF2 = f2;
            // F3 reserved for the independent network bounds overlay (CAL-118).
            const auto sitAt = [&](unsigned stool) {
                const auto& seat=seats.at(stool).anchor;
                seatYaw=std::atan2(-seat.x,-seat.z);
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
                const auto radial=glm::vec3(walk.eye.x,0,walk.eye.z);
                if (glm::dot(radial,radial)>1e-6f) {
                    const auto stand=walk.eye + .35f*glm::normalize(radial);
                    if(walk.usable(stand)) walk.eye=stand;
                }
            };
            const bool seatPressed = pressed(GLFW_KEY_E) != 0.f && !pickupEConsumed;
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
                const bool look=npc.canPet() && petInput &&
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
                roomHud.set("room.cat-pet",look ? "E: Pet cat" : "",Caldera::Engine::HudAnchor::Center,0.f,55.f);
#endif
            }
            if(holdem && !petCat && seatPressed && !wasSeat && jump.canSit() && !menuBlocks && !holdemSmoke) {
                if(seated) standUp();
                else if(Poker3D::selectSeat(seats,{walk.eye.x,0,walk.eye.z},viewOrigin,camera.forward)==0u)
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
                roomHud.draw(hudWidth,hudHeight,!menuBlocks);
                if(!handOrbit && peekMix.x+peekMix.y<.01f) avatars.maskLocalHeadInFirstPerson();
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
                if(catPoseCachePresent && !onlineCatStarted && (host || catReplica.ready)) {
                    if(!cat) cat=std::make_unique<Poker3D::CatNpc>(*engine,false);
                    else cat->behavior=Poker3D::CatBehavior(false,std::random_device{}());
                    onlineCatStarted=true;
                }
                if(onlineCatStarted) {
                    auto& npc=cat->behavior;
                    const float step=glm::clamp(dt,0.f,.05f);
                    if(!host) catReplica.tick(step);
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
                    if(host) {
                        bool disturbed=distance<.28f && glm::length(walk.velocity)>.18f && !petCat;
                        for(unsigned i=1;i<capacity;++i) {
                            const auto& p=steamRoom->poses()[i];
                            if(steamRoom->peerReady(i) && p.active && p.motion!=static_cast<unsigned>(Poker3D::Motion::Idle) &&
                               p.motion!=static_cast<unsigned>(Poker3D::Motion::Sit) &&
                               glm::distance(glm::vec2(p.x,p.z),glm::vec2(npc.position.x,npc.position.z))<.28f)
                                disturbed=true;
                        }
                        if(npc.table() && onlineView && onlineView->chipNear(npc.position+glm::vec3(-.15f,0.f,.04f)))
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
#ifdef POKER3D_SCREEN_HUD
                    roomHud.set("room.cat-pet",look ? "E: Pet cat" : "",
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
                unsigned onlineSeat=steamRoom->seatFor(localSlot);
                if(onlineSeat<Poker3D::Net::capacity) { if(!seated) sitAt(onlineSeat); }
                else if(seated) standUp();
                seatNoticeTime=std::max(0.f,seatNoticeTime-dt);
                if(pendingSeat && (onlineSeat==*pendingSeat || (seatWait-=glm::clamp(dt,0.f,.2f))<=0.f)) {
                    if(onlineSeat!=*pendingSeat) { seatNotice="That seat is unavailable."; seatNoticeTime=2.f; }
                    pendingSeat.reset();
                }
                if(seatPressed && !wasSeat && jump.canSit() && !pendingSeat && !petCat) {
                    if(seated) {
                        steamRoom->releaseSeat(); pendingSeat=Poker3D::Net::capacity; seatWait=2.f;
                    } else if(const auto chosen=aimedSeat()) {
                        steamRoom->requestSeat(static_cast<unsigned>(*chosen));
                        pendingSeat=static_cast<unsigned>(*chosen); seatWait=2.f;
                    } else {seatNotice="Move closer to a stool."; seatNoticeTime=2.f;}
                }
#ifdef POKER3D_SCREEN_HUD
                using Caldera::Engine::HudAnchor;
                const auto msg=pendingSeat ? std::string("Waiting for a seat...") : seatNoticeTime>0.f ? seatNotice : std::string{};
                roomHud.set("room.seat-notice",msg,HudAnchor::BottomLeft,24.f,-24.f);
                if(showHostId) roomHud.set("room.host-id","Host ID: "+std::to_string(steamRoom->ownSteamId()),HudAnchor::TopRight,-24.f,24.f,Poker3D::NeutralHud::Tone::Muted);
#endif
            } else
#endif
            if (!holdem && seatPressed && !wasSeat && jump.canSit() && !petCat) {
                if(seated) standUp();
                else if(const auto chosen=aimedSeat()) sitAt(static_cast<unsigned>(*chosen));
            }
            wasSeat = seatPressed;
            const float simDt = crouchSmoke?1.f/60.f:jumpTest ? 1.f/120.f : dt;
            const auto before = walk.eye;
            const auto priorPhase = jump.phase();
            const bool ctrl=pressed(GLFW_KEY_LEFT_CONTROL)!=0.f || pressed(GLFW_KEY_RIGHT_CONTROL)!=0.f ||
                (crouchSmoke && frames>=15 && frames<61);
            jump.step(simDt,(!ctrl && pressed(GLFW_KEY_SPACE)!=0.f) || (jumpTest && frames==30),seated);
            const float crouched=crouch.step(simDt,ctrl,jump.canSit(),seated);
            const bool airborne = jump.phase() == JumpPhase::Takeoff || jump.phase() == JumpPhase::Fall;
            if (jumpTest && jump.phase() == JumpPhase::Takeoff && priorPhase == JumpPhase::Grounded)
                launchSpeed = glm::length(walk.velocity);
            if (jumpTest && jump.phase() == JumpPhase::Land && priorPhase == JumpPhase::Fall) {
                landingSpeed = glm::length(walk.velocity);
                sawLanding = true;
            }
            const bool fast = crouched==0.f && !ctrl && (pressed(GLFW_KEY_LEFT_SHIFT) || pressed(GLFW_KEY_RIGHT_SHIFT));
            const float forwardInput = pressed(GLFW_KEY_W)-pressed(GLFW_KEY_S);
            const float lateralInput = jumpTest && frames < 30 ? 1.f :
                                       pressed(GLFW_KEY_D)-pressed(GLFW_KEY_A);
            if (!seated) walk.step(simDt,camera.yaw,forwardInput,lateralInput,(ctrl || crouched>.02f) ? Poker3D::Crouch::speed : fast ? 3.8f : 2.1f,
                                   airborne || (jump.phase() == JumpPhase::Land && priorPhase == JumpPhase::Fall));
            else walk.velocity = glm::vec3(0.f);
#ifdef POKER3D_STEAM_PLAYTEST
            // Consume once even if seat/room changed between receipt and this frame.
            if(steamRoom && !seated && steamRoom->seatFor(localSlot)>=Poker3D::Net::capacity)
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
                Poker3D::playEffect(clip,true);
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
            const glm::vec3 root(walk.eye.x,jump.height(),walk.eye.z);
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
                steamRoom->tick(simDt,{root.x,root.y,root.z,hostYaw,
                                      (!seated && jump.canSit()) ? crouched : jump.progress(),
                                      static_cast<std::uint8_t>(motion),true,gaze.encode(),{},Poker3D::Net::packEyeZoom(eyeZoom)},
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
                    const unsigned stool=steamRoom->seatFor(peer);
                    if(!p.active) continue;
                    if(stool<Poker3D::Net::capacity) {
                        const auto& a=seats[stool].anchor;
                        p.x=a.x; p.y=0.f; p.z=a.z; p.yaw=std::atan2(-a.x,-a.z);
                        if(p.motion!=static_cast<std::uint8_t>(Poker3D::Motion::Sit)) p.gaze={};
                        p.motion=static_cast<std::uint8_t>(Poker3D::Motion::Sit);
                    } else if(p.motion==static_cast<std::uint8_t>(Poker3D::Motion::Sit)) {
                        p.gaze={}; p.phase=0.f;
                        p.motion=static_cast<std::uint8_t>(Poker3D::Motion::Idle);
                    }
                }
                displayPoses=&seatedPoses;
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
                    if (std::any_of(Poker3D::roomProps.begin(),Poker3D::roomProps.end(),
                            [&](const auto& prop){return prop.blocksCamera(next,.14f);})) break;
                    if (std::abs(next.x) > halfWidth-.12f || std::abs(next.z) > halfDepth-.12f ||
                        next.y < .16f || next.y > ceilingY-.14f || (next.y < .92f && !walk.usable(next))) break;
                    camera.position = next;
                }
            } else {
                const glm::vec3 face = seated ? glm::vec3(std::sin(seatYaw),0,std::cos(seatYaw)) : lookFlat;
                camera.position = target + .07f*face; // Eye-level camera; only the local head/eyes are masked.
            }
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
                if(!onlineView) onlineView=std::make_unique<Poker3D::OnlineTableView>(*engine,seats,roomHud);
                if(steamRoom->isHost()) {
                    syncOnlineSeats();
                    hostTable.updateAutoStart(Poker3D::Phase2::HostTable::Clock::now());
                }
                publishTable();
                roomHud.set("room.poker-countdown",
                    onlineSnapshot ? Poker3D::Phase2::countdownNotice(*onlineSnapshot) : std::string{},
                    Caldera::Engine::HudAnchor::Center,0.f,-335.f,Poker3D::NeutralHud::Tone::Emphasis);
                if(onlineSnapshot && renderedRevision!=onlineSnapshot->revision) {
                    onlineView->apply(*onlineSnapshot);
                    renderedRevision=onlineSnapshot->revision;
                }
                const bool tableSeated=seated && steamRoom->seatFor(localSlot)<Poker3D::Net::capacity;
                const bool controls=tableSeated && !pendingSeat && !menuBlocks;
                if(const auto action=onlineView->tick(glm::clamp(dt,0.f,.05f),pressed,controls,tableSeated)) {
                    if(steamRoom->isHost()) {
                        if(hostTable.submit(0,*action)) publishTable();
                    } else steamRoom->sendTableIntent(Poker3D::Phase2::encodeAction(*action));
                }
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
                const bool away=steamRoom->seatFor(localSlot)>=Poker3D::Net::capacity && onlineView->isLocalTurn();
                drawTurnNotice(!menuBlocks && (away || onlineView->showTurnNotice()),hudHeight,away);
            } else
#endif
            if(holdem) drawTurnNotice(!menuBlocks && holdem->isLocalTurn(),hudHeight,true);
            else drawTurnNotice(false,0);
#endif
            roomHud.draw(hudWidth,hudHeight,!menuBlocks);
            if(!thirdPerson) avatars.maskLocalHeadInFirstPerson();
            drawHeldInventory(soloInventory || onlineInventory);
            if(soloInventory) tickPainting(!menuBlocks && glfwGetWindowAttrib(native,GLFW_FOCUSED),dt);
#ifdef POKER3D_STEAM_PLAYTEST
            drawRemoteHeldItems(steamRoom ? displayPoses : nullptr);
            if(steamRoom && onlineView) {
                const bool controls=seated && !pendingSeat && steamRoom->seatFor(localSlot)<Poker3D::Net::capacity;
                const auto [ownKey,boardKey]=peekKeys(controls && !menuBlocks && glfwGetWindowAttrib(native,GLFW_FOCUSED));
                if(!controls) onlinePeek=0.f;
                const bool own=ownKey && onlineView->hasOwnCards();
                const bool board=boardKey && onlineView->hasBoardCards();
                if(own || board) {
                    onlinePeekPoint=own ? onlineView->ownCardsPoint() : Poker3D::HoldemTable::boardPoint;
                    const float aspect=Poker3D::CardPeek::aspect(hudWidth,hudHeight);
                    onlinePeekOffset=Poker3D::CardPeek::boardOffset(aspect);
                    if(own) {
                        const auto& anchors=Poker3D::HoldemTable::cardAnchors;
                        const auto closest=std::min_element(anchors.begin(),anchors.end(),[&](const auto& a,const auto& b) {
                            return glm::distance(a,onlinePeekPoint)<glm::distance(b,onlinePeekPoint);
                        });
                        const auto stool=static_cast<std::size_t>(closest-anchors.begin());
                        onlinePeekOffset=Poker3D::CardPeek::handOffset(onlinePeekPoint,seats[stool].anchor,aspect);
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
        onlineView.reset();
        steamRoom.reset();
#endif
        clearWires();
        worldItems.clear();
        zoomInput.detach();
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
        return frames && (!frameLimit || frames == frameLimit) ? 0 : 4;
    } catch (const std::exception& e) {
        std::cerr << "Poker3D: " << e.what() << '\n';
        return 1;
    }
}
