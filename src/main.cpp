#define POKER3D_RECOVERY_V006_RUNTIME 1
#if defined(POKER3D_RECOVERY_V006_SYNTHETIC_TEST) || defined(POKER3D_RECOVERY_V006_HOST_DATA)
#error "Synthetic Recovery V006 fixture must never be compiled into the actual game"
#endif
#include <bit>
#include <Caldera/Engine/Caldera.h>
#include "WalkController.h"
#include "DebugFly.h"
#ifdef POKER3D_CASINO_ARCADE
#include "CasinoArcadeCabinet.h"
#endif
#include "NpcNavigation.h"
#include "MixedPatronRoaming.h"
#ifdef POKER3D_STEAM_PLAYTEST
#include "MigratingPatron.h"
#include "LiveNpcPopulation.h"
#endif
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
#include "CosmeticPropPreview.h"
#include "CasinoDoorTravel.h"
#include "CasinoArrival.h"
#include "CasinoExteriorPresentation.h"
#include "CasinoGameplayLayout.h"
#include "CasinoBarStock.h"
#include "BarPintInteraction.h"
#include "BarPintOnline.h"
#include "BarPintHud.h"
#include "SlotGame.h"
#include "SlotPendingDisplay.h"
#include "HostPokerFrame.h"
#include "SlotCabinetLayout.h"
#ifdef POKER3D_SCREEN_HUD
#include "SlotCabinetPresentation.h"
#include "SlotCabinetRuntimeStamp.h"
#include "PinballPresentation.h"
#include "PinballNativeEvents.h"
#include "ArcadePinballSolo.h"
#include "ArcadeScoreHud.h"
#include "PinballCalderaPort.h"
#if defined(POKER3D_STEAM_PLAYTEST) && defined(POKER3D_SCREEN_HUD)
#include "PinballNativeOnline.h"
#include "PinballOnlineSmoke.h"
#endif
#endif
#include "BarShelfDisplay.h"
#include "CasinoInteriorStairs.h"
#include "SceneCollisionDebug.h"
#include "CasinoReservePlan.h"
#include "HighRollerVisuals.h"
#include "CrapsPreview.h"
#include "CrapsSoloStation.h"
#include "CrapsStandLayout.h"
#include "CrapsDiceVisual.h"
#include "CrapsSoloHud.h"
#include "BubbleSoloStation.h"
#include "BubbleSoloVisual.h"
#include "BubbleMultiRuntimeVisual.h"
#include "BubbleMultiRuntimeStation.h"
#include "BubbleMultiSeatPose.h"
#include "BubbleLegacySeat.h"
#include "BubbleMultiRuntimeHud.h"
#ifdef POKER3D_STEAM_PLAYTEST
#include "BubbleRoomClient.h"
#include "BubbleRoomWire.h"
#endif
#include "RoulettePlacement.h"
#include "RouletteSeatPose.h"
#include "RouletteBettingPreview.h"
#include "RouletteRound.h"
#include "RouletteHistory.h"
#include "RoulettePresentation.h"
#include "RouletteHud.h"
#include "RouletteFeedback.h"
#include "ActiveGamesHud.h"
#include "GameTrackerLayout.h"
#ifdef POKER3D_SCREEN_SPRITES
#include "ActiveGameMiniBoard.h"
#include "ActiveGameCards.h"
#endif
#include "TableWaypoints.h"
#include "CasinoDecisionPlaques.h"
#include "WorldGameLabelPolicy.h"
#include "ActiveCardGamesHud.h"
#include "RouletteRefined.h"
#include "RouletteFeltOutline.h"
#include "RouletteWheel.h"
#include "RouletteFoleyPlayer.h"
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
#include "CapturedLookNativeSmoke.h"
#include "SeatCardControls.h"
#include "JumpController.h"
#include "TableProps.h"
#include "HoldemPlay.h"
#include "WalletHud.h"
#include "TableRulesHud.h"
#include "ImpossibleLiveRoom.h"
#include "RecoveryQuizUi.h"
#include "ImpossibleNativeModal.h"
#include "RecoveryClipboard.h"
#include "BlackjackTableUi.h"
#include "CardTableLook.h"
#include "PlayView.h"
#include "TableFocus.h"
#include "BlackjackCardVisuals.h"
#include "BlackjackWagerVisuals.h"
#include "PlayerVitalsHud.h"
#include "DeathHud.h"
#include "CashierAccess.h"
#include "CashierMenu.h"
#include "GrandStations.h"
#include "PrizeStaticDisplayV001.h"
#include "TableServiceVisuals.h"
#include "JukeboxMenu.h"
#include "PaintingEasterEgg.h"
#include "OptionalPainting.h"
#include "CasinoWallDecor.h"
#include "CasinoArchitecturalDecor.h"
#include "CasinoCampaignAdsV007.h"
#include "CasinoGalleryV001.h"
#include "PrizeBoothMenu.h"
#include "PartyToys.h"
#include "PartyEffects.h"
#include "PrizeModelRegistry.h"
#include "HeldPropPresentation.h"
#include "BaccaratPresentation.h"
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
#include "PlayerMapV004.h"
#endif
#ifdef POKER3D_STEAM_PLAYTEST
#include "PokerSteam.h"
#include "MixedPokerSteamCheck.h"
#include "MixedLiveRouterSteamCheck.h"
#include "ImpossibleSteamCheck.h"
#include "CasinoTableSteamRoom.h"
#include "SlotSteamBinding.h"
#ifdef POKER3D_SLOT_BONUS
#include "SlotBonusSteamBinding.h"
#include "SlotBonusUi.h"
static_assert(Poker3D::Net::magic[3]==char(0x40),"Slot bonuses require coordinated protocol 0x40");
#endif
#include "CasinoCardLoopback.h"
#include "RecoveryQuizLoopback.h"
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

static constexpr int labReset=87;
int runRoom(int argc, char** argv,unsigned resets) {
    unsigned frameLimit = 0;
    const bool jumpTest = argc == 2 && std::string_view(argv[1]) == "--jump-smoke-test";
    std::string_view mode = argc >= 2 ? std::string_view(argv[1]) : std::string_view{};
    const bool tableLab=mode=="--table-lab";
    const auto labGame=tableLab && argc>=3?std::string_view(argv[2]):std::string_view{};
    const bool pokerLab=labGame=="poker", sharedLab=tableLab && !pokerLab;
    const bool labOption=tableLab && argc==4;
    const auto labFlag=labOption?std::string_view(argv[3]):std::string_view{};
    const bool labResetSmoke=labFlag=="--reset-smoke";
    if(tableLab && ((argc!=3 && argc!=4) ||
        (labGame!="poker" && labGame!="roulette" && labGame!="blackjack" && labGame!="baccarat" && labGame!="chess") ||
        (labOption && labFlag!="--hidden-smoke" && !labResetSmoke))) {
        std::cerr<<"Usage: Poker3D --table-lab poker|roulette|blackjack|baccarat|chess [--hidden-smoke|--reset-smoke]\n";
        return 2;
    }
#ifndef POKER3D_SCREEN_SPRITES
    if(labGame=="baccarat") {std::cerr<<"Baccarat lab requires the current sprite HUD SDK.\n";return 2;}
#endif
#ifndef POKER3D_SCREEN_HUD
    if(labGame=="chess") {std::cerr<<"Chess lab requires the current HUD SDK.\n";return 2;}
#endif
    const bool pokerLabSmoke=pokerLab && labOption;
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
    if(mode=="--prop-art-preview" || mode=="--prop-art-smoke-test") {
        try {return Poker3D::CosmeticProps::preview(mode=="--prop-art-smoke-test");}
        catch(const std::exception& ex) {std::cerr<<"Poker3D prop art preview: "<<ex.what()<<'\n';return 1;}
    }
    const bool chessSmoke=mode=="--chess-hidden-test" || (labGame=="chess" && labOption);
    const bool waypointSmoke=mode=="--table-waypoints-hidden-test";
    const bool chessWalkSmoke=mode=="--chess-walk-hidden-test";
    const bool stationMenuSmoke=mode=="--station-pair-menu-smoke-test";
    const bool deathHudSmoke=mode=="--death-respawn-smoke-test";
    const bool avatarFallSmoke=mode=="--avatar-articulation-smoke-test" || mode=="--npc-articulation-smoke-test";
    const bool avatarSpinSmoke=mode=="--avatar-spin-smoke-test";
    const bool cashierEastSmoke=mode=="--cashier-east-smoke-test";
    const bool cashierSmoke=mode=="--cashier-smoke-test" || cashierEastSmoke;
    const bool blackjackSmoke=mode=="--blackjack-solo-smoke-test" || (labGame=="blackjack" && labOption);
    const bool blackjackEscrowSmoke=mode=="--blackjack-roulette-escrow-smoke-test";
    const bool blackjackNative=blackjackSmoke || blackjackEscrowSmoke;
#ifdef POKER3D_SCREEN_SPRITES
    const bool baccaratSmoke=mode=="--baccarat-solo-smoke-test" || (labGame=="baccarat" && labOption);
#else
    constexpr bool baccaratSmoke=false;
#endif
    const bool barPrizeSmoke=mode=="--bar-prize-integration-smoke-test";
    const bool rouletteCushionSmoke=mode=="--roulette-cushion-smoke-test";
    const bool throwReleaseSmoke=mode=="--throw-release-smoke-test" || rouletteCushionSmoke;
    const bool rightHandSmoke=mode=="--right-hand-smoke-test" || throwReleaseSmoke;
    const bool prizeOverflowSmoke=mode=="--prize-overflow-smoke-test";
    const bool prizePackSmoke=rightHandSmoke || prizeOverflowSmoke || mode=="--prize-pack-smoke-test" || barPrizeSmoke;
    const bool partyFxSmoke=mode=="--party-fx-smoke-test" || (prizePackSmoke && !prizeOverflowSmoke && !rightHandSmoke);
    const bool rouletteStackSmoke=mode=="--roulette-stack-smoke-test";
    const bool rouletteSecondSmoke=mode=="--roulette-second-away-smoke-test";
    const bool rouletteAwaySmoke=mode=="--roulette-away-smoke-test" || rouletteSecondSmoke;
    const bool rouletteRoundSmoke=mode=="--roulette-round-smoke-test" || rouletteAwaySmoke || (labGame=="roulette" && labOption);
    const bool lightSmoke=mode=="--casino-light-smoke-test";
    const bool contrastSmoke=mode=="--roulette-contrast-smoke-test";
    const bool colliderWireSmoke=mode=="--collider-wire-hidden-test";
    const bool rouletteSmoke=colliderWireSmoke || rouletteStackSmoke || contrastSmoke || mode=="--roulette-ui-smoke-test" || rouletteRoundSmoke || lightSmoke;
    const bool sceneCollisionSmoke=mode=="--scene-collision-smoke-test";
    const bool casinoTravelSmoke=sceneCollisionSmoke || mode=="--casino-travel-smoke-test";
    const bool netMode = mode=="--host" || mode=="--join";
    const bool mixedNpcSteamCheck=mode=="--mixed-npc-steam-check";
    const bool arcadeSteamCheck=mode=="--arcade-steam-check";
    const bool impossibleSteamCheck=mode=="--impossible-steam-check";
    const bool steamCheck = mode=="--steam-check"||mixedNpcSteamCheck||arcadeSteamCheck||impossibleSteamCheck;
    const auto* mixedNpcFlag=std::getenv("POKER3D_ENABLE_NPC_POKER");
    const bool mixedNpcRequested=!steamCheck&&mixedNpcFlag&&std::string_view(mixedNpcFlag)=="1";
#ifdef POKER3D_STEAM_PLAYTEST
    const bool cardGuestSmoke=mode=="--card-guest-hidden-test";
    const bool bubbleOnlineSmoke=mode=="--bubble-room-hidden-test";
    const bool cardOnlineSmoke=cardGuestSmoke || bubbleOnlineSmoke || mode=="--card-online-hidden-test";
#else
    constexpr bool cardOnlineSmoke=false,cardGuestSmoke=false,bubbleOnlineSmoke=false;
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
    const bool pinballSlowSmoke=mode=="--pinball-native-slow-smoke-test";
    const bool pinballSteamSmoke=steamEnabled && mode=="--pinball-online-native-smoke-test";
    const bool pinballFourSmoke=mode=="--pinball-four-native-smoke-test";
    const bool pinballNativeSmoke=pinballFourSmoke||pinballSteamSmoke||pinballSlowSmoke||mode=="--pinball-native-smoke-test";
    const bool slotNativeSmoke=mode=="--slot-native-smoke-test";
    const bool crapsSoloSmoke=mode=="--craps-solo-smoke-test";
    const bool bubbleNativeSmoke=mode=="--bubble-craps-native-smoke-test";
    const bool bubbleMultiMode=mode=="--bubble-multi-solo"; // private opt-in only; never Steam
#if !defined(POKER3D_SCREEN_HUD) || !defined(POKER3D_SCREEN_SPRITES)
    if(bubbleMultiMode){std::cerr<<"Bubble multi preview requires matching sprite HUD SDK.\n";return 2;}
#endif
    const bool bubbleMode=bubbleNativeSmoke||mode=="--bubble-craps-solo"||bubbleMultiMode;
    // Online builds may install the exact optional cabinet; no solo station is created for a Steam room.
    const bool bubbleOnline=steamEnabled&&casinoTravel&&!bubbleMode&&Poker3D::BubblePreview::available();
    const bool sealedShelfSmoke=mode=="--sealed-backbar-hidden-test";
    const bool wallDecorSmoke=mode=="--wall-decor-smoke-test";
    const bool rev03Photo=wallDecorSmoke || mode=="--rev03-layout-smoke-test";
    const bool crapsPhoto=mode=="--craps-preview-smoke-test" || mode=="--craps-preview-absent-smoke-test";
    const bool interiorPhoto=sealedShelfSmoke || crapsPhoto || rev03Photo || mode=="--casino-interior-photo";
    const bool chipLooksSmoke=mode=="--chip-looks-smoke-test";
    const bool holdemGrandHallSmoke=mode=="--holdem-grandhall-smoke-test" || chipLooksSmoke;
    // The authored single pint is available in matching native casino rooms;
    // the standalone offline preview retains its explicit opt-in.
#if defined(POKER3D_SCREEN_HUD) && defined(POKER3D_SCREEN_SPRITES)
    const auto* pintFlag=std::getenv("POKER3D_ENABLE_BAR_PINT");
    bool barPintRequested=pintFlag&&std::string_view(pintFlag)=="1"&&
        mode=="--casino-interior"&&!netMode&&!titleLaunch;
#ifdef POKER3D_STEAM_PLAYTEST
    barPintRequested=barPintRequested||(casinoTravel&&steamEnabled&&!offlineTitle&&(netMode||titleLaunch));
#endif
#else
    constexpr bool barPintRequested=false;
#endif
    const bool casinoInterior=bubbleMode || pinballNativeSmoke || crapsSoloSmoke || slotNativeSmoke || sharedLab || rouletteCushionSmoke || waypointSmoke || avatarSpinSmoke || avatarFallSmoke || deathHudSmoke || holdemGrandHallSmoke || pauseUiSmoke || chessWalkSmoke || chessSmoke || stationMenuSmoke || blackjackNative || baccaratSmoke || barPrizeSmoke || prizeOverflowSmoke || cashierSmoke || rouletteSmoke || casinoTravel || mode=="--casino-interior" || interiorPhoto;
    using CasinoLayout=Poker3D::CasinoGameplayLayout;
    namespace Stations=Poker3D::GrandStations;
    const auto stationProps=Stations::layout(casinoInterior);
    namespace JukeStations=Poker3D::JukeboxStations;
    const auto jukeboxStations=JukeStations::layout(casinoInterior);
    namespace Craps=Poker3D::CrapsPreview;
    bool crapsPreview=false;
    bool pinballPreview=false;
#if defined(POKER3D_STEAM_PLAYTEST) && defined(POKER3D_SCREEN_HUD)
    const auto* onlinePinballFlag=std::getenv("POKER3D_ENABLE_ONLINE_PINBALL");
    const bool pinballOnlineRequested=(!onlinePinballFlag || std::string_view(onlinePinballFlag)!="0") &&
        casinoTravel && !offlineTitle && (titleLaunch || netMode) && Poker3D::PinballPresentation::assetsPresent();
#else
    constexpr bool pinballOnlineRequested=false;
#endif
#ifdef POKER3D_SCREEN_HUD
    // Solo has its explicit launcher, and online exposes only an exact installed cabinet.
    const auto* pinballFlag=std::getenv("POKER3D_ENABLE_PINBALL");
    const bool pinballRequested=pinballOnlineRequested || pinballNativeSmoke || (pinballFlag && std::string_view(pinballFlag)=="1" && mode=="--casino-interior");
    constexpr unsigned pinballCount=4;
    std::array<std::optional<Poker3D::PinballPresentation::Visual>,pinballCount> pinballVisuals;
    auto& pinballVisual=pinballVisuals[0];
    const unsigned pinballLayoutCount=pinballNativeSmoke&&!pinballFourSmoke&&!pinballSteamSmoke?1u:pinballCount;
    const auto cabinetOrigin=[](unsigned cabinet){return Poker3D::PinballPlacement::onlineOrigins.at(cabinet);};
#endif
    bool bubblePreview=false,bubbleMultiPreview=false;
    bool arcadePreview=false;
#ifdef POKER3D_CASINO_ARCADE
    std::optional<Poker3D::CasinoArcade::Cabinet> arcadeCabinet;
    #ifdef POKER3D_STEAM_PLAYTEST
    const bool arcadeOnline=Poker3D::Net::arcadeFeatureEnabled()&&casinoTravel&&!offlineTitle&&(titleLaunch||netMode);
#else
    constexpr bool arcadeOnline=false;
#endif
    const bool arcadeRequested=arcadeOnline||(!bubbleMultiMode&&casinoInterior&&!tableLab&&!netMode&&(!titleLaunch||offlineTitle)&&!interiorPhoto);
#endif
    std::optional<Poker3D::BubbleSoloVisual::Visual> bubbleVisual;
    std::optional<Poker3D::BubbleMultiRuntimeVisual::Visual> bubbleMultiVisual;
    const auto stationBlocksCamera=[&](glm::vec3 eye,float radius){
        if(tableLab) return false;
        for(unsigned i=0;i<stationProps.size();++i)
            if(i%3!=Stations::Jukebox && !casinoInterior &&
               stationProps[i].blocksCamera(eye,radius)) return true;
        if(casinoInterior && Poker3D::ServiceQueues::blocksCamera(eye,radius)) return true;
        for(const auto& station:jukeboxStations)
            if(JukeStations::blocksCamera(station,eye,radius)) return true;
        if(bubbleMultiPreview)for(auto id:Poker3D::BubbleMultiRuntimeVisual::newIds)
            if(Poker3D::BubbleMultiPlacement::blocksCamera(id,true,eye,radius))return true;
        return Poker3D::CasinoArcade::blocksCamera(arcadePreview,eye,radius) || Craps::blocksCamera(crapsPreview,eye,radius) || Poker3D::PinballPlacement::blocksOnlineCamera(pinballPreview,eye,radius) || Poker3D::BubblePreview::blocksCamera(bubblePreview,eye,radius);
    };
    const bool twoPokerTables=!pokerLab && (twoTableTest || rouletteSecondSmoke || casinoInterior);
    auto tableLayouts=Poker3D::pokerTableLayouts;
    if(casinoInterior) for(unsigned t=0;t<tableLayouts.size();++t) tableLayouts[t].origin=CasinoLayout::pokerOrigins[t];
    const auto secondTableOrigin=tableLayouts[1].origin;
    const unsigned tableCount=twoPokerTables?2u:1u;
    namespace Arrival=Poker3D::CasinoArrival;
    const bool assetPreview = mode=="--table-asset-preview";
    const bool catSmoke=mode=="--cat-smoke-test";
    const bool crouchSmoke=mode=="--crouch-smoke-test";
    const bool catPreview=catSmoke || mode=="--cat-preview";
    const bool holdemCat=(!tableLab && casinoInterior && !holdemGrandHallSmoke && !titleLaunch && !netMode && !cardOnlineSmoke) || twoTableSmoke || mode=="--holdem-cat" || mode=="--holdem-cat-smoke-test";
    const bool holdemSmoke = pokerLabSmoke || holdemGrandHallSmoke || twoTableSmoke || mode=="--holdem-smoke-test" || mode=="--holdem-cat-smoke-test";
    const bool holdemTogether = mode=="--holdem-together";
    const bool holdemMode = tableLab || holdemSmoke || holdemTogether || holdemCat || mode=="--holdem";
    if(crapsSoloSmoke) frameLimit=47; else if(slotNativeSmoke) frameLimit=24; else if(sealedShelfSmoke || crapsPhoto) frameLimit=6; else if(avatarSpinSmoke) frameLimit=1; else if(waypointSmoke) frameLimit=9; else if(avatarFallSmoke) frameLimit=90; else if(deathHudSmoke) frameLimit=19; else if(prizeOverflowSmoke || rightHandSmoke) frameLimit=1; else if(rev03Photo) frameLimit=15; else if(titleUiSmoke || pauseUiSmoke) frameLimit=12; else if(chessWalkSmoke) frameLimit=180; else if(chessSmoke) frameLimit=24; else if(cardGuestSmoke) frameLimit=110; else if(cardOnlineSmoke) frameLimit=60; else if(blackjackNative) frameLimit=blackjackEscrowSmoke?8:26; else if(baccaratSmoke) frameLimit=34; else if(stationMenuSmoke || cashierSmoke) frameLimit=36; else if(partyFxSmoke) frameLimit=26; else if(rouletteSmoke) frameLimit=rouletteRoundSmoke?400:30; else if (casinoTravelSmoke) frameLimit=40; else if (holdemSmoke || catSmoke) frameLimit=240; else if (crouchSmoke) frameLimit=120; else if (jumpTest) frameLimit=150;
    else if (netMode || steamCheck || coldInvite || assetPreview || holdemMode || catPreview) { /* validated below */ }
    else if (argc != 1 && !explicitTwoTables && !offlineTitle) {
        if (argc != 3 || std::string_view(argv[1]) != "--frames") {
            std::cerr << "Usage: Poker3D [--host <friend SteamID64> [friend2 friend3] | --join <host SteamID64> | --frames N | --jump-smoke-test | --table-asset-preview | --holdem | --holdem-together | --table-lab poker]\n";
            return 2;
        }
        const std::string_view arg(argv[2]);
        const auto result = std::from_chars(arg.data(), arg.data()+arg.size(), frameLimit);
        if (result.ec != std::errc{} || result.ptr != arg.data()+arg.size() || !frameLimit) return 2;
    }
    try {
        if(casinoInterior) {
            std::cout<<"POKER3D_ROULETTE_SELECTOR_V001\n";
            auto checkRouletteTexture=[](const char* name) {
                if(!std::filesystem::is_regular_file(std::filesystem::path("assets/textures")/name))
                    throw std::runtime_error(std::string("Approved roulette selector overlay missing: ")+name);
            };
            for(const auto& art:Poker3D::RouletteChipArt::textures) {checkRouletteTexture(art.face);checkRouletteTexture(art.side);}
            for(const auto* icon:Poker3D::RouletteSelector::icons) checkRouletteTexture(icon);
        }
        unsigned localSlot=0;
        const Poker3D::Net::Room* remotePoses=nullptr;
#ifdef POKER3D_STEAM_PLAYTEST
        Poker3D::Net::SteamLobby lobby(!tableLab && titleLaunch && !offlineTitle);
        if(coldInvite && argc==3)
            lobby.queue(Poker3D::Net::decimalSteamId(argv[2]).value_or(0));
        if(coldInvite && (argc!=3 || !Poker3D::Net::decimalSteamId(argv[2])))
            throw std::runtime_error("Invalid Steam lobby launch arguments.");
        std::unique_ptr<Poker3D::Net::SteamRoom> fixtureCardHost,steamRoom;
        if(steamCheck) {
            if(argc!=2 || !SteamAPI_Init()) throw std::runtime_error("Steam sign-in or the private 480 app configuration is unavailable.");
            const bool ready=SteamUser() && SteamUtils() && SteamUtils()->GetAppID()==480 && SteamNetworkingSockets();
            const bool loopback=ready && (impossibleSteamCheck?Poker3D::Net::SteamRoom::impossibleLoopbackTest():arcadeSteamCheck?Poker3D::Net::SteamRoom::arcadeAdmissionLoopbackTest():mixedNpcSteamCheck?(Poker3D::Net::SteamRoom::mixedLoopbackTest()&&Poker3D::Net::SteamRoom::mixedLiveRouterTest()):Poker3D::Net::SteamRoom::loopbackTest([](auto& room,auto& sockets,const auto& links){return Poker3D::CasinoRoom::checkCardTableLoopback(room,sockets,links)&&Poker3D::RecoveryQuiz::checkRecoveryV006Loopback(room,sockets,links)&&Poker3D::RecoveryQuiz::checkJointQuizGateLoopback(room,sockets,links);}));
            SteamAPI_Shutdown();
            if(!ready) throw std::runtime_error("Could not initialize Spacewar networking.");
            if(!loopback) throw std::runtime_error(mixedNpcSteamCheck?"Mixed NPC Steam loopback failed.":"Three-guest local Steam pose or seat test failed.");
            if(mixedNpcSteamCheck||arcadeSteamCheck||impossibleSteamCheck)return 0;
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
            steamRoom=std::make_unique<Poker3D::Net::SteamRoom>(host,invites,host ? 0 : readSteamId(argv[2]),false,false,std::function<Poker3D::Net::LobbyAdmission(std::uint64_t)>{},mixedNpcRequested);
            localSlot=steamRoom->slot();
            remotePoses=&steamRoom->poses();
        }
#else
        if(netMode || steamCheck) throw std::runtime_error("Use a build made with POKER3D_STEAM_PLAYTEST=ON for Steam multiplayer.");
#endif
        Caldera::Core::Window window;
        Caldera::Core::Camera camera;
        auto engine = std::make_unique<Caldera::Engine::Engine>();
        const std::string title=tableLab ? "Poker3D | Offline Table Lab: "+std::string(labGame) : casinoInterior ? "Poker3D | White House Grand Palace" : titleLaunch ? "Poker3D" : netMode ? "Poker3D | Steam 480 | Player "+std::to_string(localSlot+1) :
                                        assetPreview ? "Poker3D | Cards and chips close-up" : "Poker3D | Momentum jump: Space, E sit, V camera";
        if(bubbleNativeSmoke || pinballNativeSmoke || crapsSoloSmoke || slotNativeSmoke || sealedShelfSmoke || waypointSmoke || avatarSpinSmoke || avatarFallSmoke || deathHudSmoke || crapsPhoto || rev03Photo || titleUiSmoke || pauseUiSmoke || chessWalkSmoke || chessSmoke || cardOnlineSmoke || blackjackNative || baccaratSmoke || cashierSmoke || stationMenuSmoke || partyFxSmoke || prizeOverflowSmoke || rightHandSmoke || holdemSmoke || catSmoke || crouchSmoke || casinoTravelSmoke || rouletteSmoke) {
            if(glfwInit()!=GLFW_TRUE) throw std::runtime_error("Could not initialize hidden smoke window");
            glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
        }
        window.init(title.c_str(), (titleUiSmoke || pauseUiSmoke) ? 1920 : holdemMode ? 1320 : assetPreview ? 1100 : 1000, (titleUiSmoke || pauseUiSmoke) ? 1080 : holdemMode ? 850 : assetPreview ? 780 : 700);
        if(!pinballNativeSmoke && !offlineTitle && !holdemSmoke && !frameLimit && !jumpTest) Poker3D::warmGameAudio();
        engine->init(&window);
        engine->setCamera(&camera);
        engine->setPhysicsDebugDraw(false); // F1 opts in after entering the room.
        const auto native = window.getWindow();
        if ((bubbleNativeSmoke || pinballNativeSmoke || crapsSoloSmoke || slotNativeSmoke || sealedShelfSmoke || waypointSmoke || avatarSpinSmoke || avatarFallSmoke || deathHudSmoke || crapsPhoto || rev03Photo || titleUiSmoke || pauseUiSmoke || chessWalkSmoke || chessSmoke || cardOnlineSmoke || blackjackNative || baccaratSmoke || cashierSmoke || stationMenuSmoke || partyFxSmoke || prizeOverflowSmoke || rightHandSmoke || holdemSmoke || catSmoke || crouchSmoke || casinoTravelSmoke || rouletteSmoke) && glfwGetWindowAttrib(native,GLFW_VISIBLE))
            throw std::runtime_error("Smoke window must be invisible");
        Poker3D::HoldZoomInput zoomInput(native);
        Poker3D::CapturedLook capturedLook(native);
        const auto setGameplayCursor = [&](bool capture) {
            if(avatarFallSmoke) capture=false;
            if(!capture) zoomInput.cancel();
            const int mode = capture ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL;
            glfwSetInputMode(native, GLFW_CURSOR, mode);
            capturedLook.syncMode();
            if (glfwGetInputMode(native, GLFW_CURSOR) != mode)
                throw std::runtime_error("Could not change game cursor mode");
        };
        setGameplayCursor(!titleLaunch&&!bubbleNativeSmoke&&!bubbleOnlineSmoke&&!pinballSteamSmoke&&!pinballFourSmoke);


        // Build architecture with real static floor/wall boxes. Render panels are local to
        // the box center; the visible surfaces and the interior faces of the boxes coincide.
        constexpr float originalWidth=4.5f, originalDepth=4.f, ceilingY=3.1f;
        const float halfWidth=sharedLab?49.f:pokerLab?3.5f:casinoInterior?CasinoLayout::floorHalf.x:originalWidth;
        const float halfDepth=sharedLab?40.f:pokerLab?3.f:casinoInterior?CasinoLayout::floorHalf.z:originalDepth;
        auto surface = [&](const PreviewGeometry& mesh, const char* texture, glm::vec3 origin = glm::vec3(0)) {
            auto obj = engine->addObject(engine->addMesh(mesh.vertices,mesh.indices),engine->addTexture(texture));
            obj.setPosition(origin);
            return obj;
        };
        std::vector<Poker3D::InteractionBounds> itemVisibilityBoxes;
        auto addStaticBox = [&](Caldera::Engine::CalderaObject& obj, glm::vec3 origin, glm::vec3 extents) {
            const auto id = engine->addBody(origin);
            if (id == INVALID_ID) throw std::runtime_error("Could not allocate static room collider");
            obj.setPhysicsBody(id);
            obj.setStatic(true);
            obj.setColliderHalfExtents(extents);
            itemVisibilityBoxes.push_back({origin,extents});
        };

        PreviewGeometry propProxy;
        propProxy.quad({0,-20.f,0},{.01f,0,0},{0,0,.01f},{0,1,0});
        const auto propProxyMesh=engine->addMesh(propProxy.vertices,propProxy.indices);
        namespace BP=Poker3D::BarPint;
        std::optional<Caldera::Engine::CalderaObject> barPintGlass,barPintLiquid;
        std::uint32_t barLiquidMesh=INVALID_ID;

        if(propProxyMesh==INVALID_ID) throw std::runtime_error("Room prop collider proxy mesh failed");
        static constexpr auto chessOrigin=CasinoLayout::chessOrigin;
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
        if(casinoInterior && !tableLab) {
            for(const auto* asset:CasinoLayout::shellModules) {
                const auto model=engine->loadModel(asset);
                if(model==INVALID_ID || !engine->addModel(model,CasinoLayout::shellOrigin).hasModel())
                    throw std::runtime_error(std::string("Could not load v031 module: ")+asset);
            }
            std::cout<<"Casino interior: 28 modules with B+ lower shell, v032 upper wall repair and physical portal seam. POKER3D_UPPER_WALL_V032_AND_PHYSICAL_PORTAL_SEAM_V001_PROTOCOL_0X3A POKER3D_WEST_RESERVE_RETURN_BAR_V001 POKER3D_EAST_RESERVE_PORTAL_V001 POKER3D_POKER2_WALL_REPAIR_V001_COMPATIBLE\n";
            unsigned mountedWallDecor=0;
            for(const auto& mount:Poker3D::CasinoWallDecor::mounts) {
                std::error_code ec;
                if(!std::filesystem::is_regular_file(mount.model,ec)) continue; // optional overlay
                const auto id=engine->loadModel(mount.model);
                if(id==INVALID_ID) throw std::runtime_error(std::string("Could not load wall decor: ")+mount.model);
                auto visual=engine->addModel(id,mount.shellPosition+CasinoLayout::shellOrigin);
                if(!visual.hasModel()) throw std::runtime_error(std::string("Could not mount wall decor: ")+mount.model);
                visual.setRotation({0.f,mount.yaw,0.f});
                ++mountedWallDecor;
            }
            if(wallDecorSmoke) {
                if(mountedWallDecor!=Poker3D::CasinoWallDecor::mounts.size())
                    throw std::runtime_error("Wall decor smoke requires the complete authored art/sign overlay");
                std::cout<<"Wall decor: all "<<mountedWallDecor<<" verified visual mounts loaded.\n";
            }
            if(Poker3D::CasinoArchitecturalDecor::filesPresent()) {
                namespace Decor=Poker3D::CasinoArchitecturalDecor;
                std::array<decltype(engine->loadModel("")),Decor::models.size()> decorModels{};
                for(unsigned i=0;i<Decor::models.size();++i) {
                    decorModels[i]=engine->loadModel(Decor::models[i]);
                    if(decorModels[i]==INVALID_ID)throw std::runtime_error(std::string("Could not load architectural decor: ")+Decor::models[i]);
                }
                for(const auto& mount:Decor::mounts) {
                    auto visual=engine->addModel(decorModels[mount.model],mount.shellPosition+CasinoLayout::shellOrigin);
                    if(!visual.hasModel())throw std::runtime_error(std::string("Could not mount architectural decor: ")+mount.label);
                    visual.setRotation({0.f,mount.yaw,0.f});
                }
                std::cout<<"ArchitecturalDecorV002 expanded 21 mounts ready.\n";
            }
            if(Poker3D::CasinoCampaignAdsV007::filesPresent()) {
                namespace Ads=Poker3D::CasinoCampaignAdsV007;
                std::array<decltype(engine->loadModel("")),Ads::models.size()> adModels{};
                for(unsigned i=0;i<Ads::models.size();++i) {
                    adModels[i]=engine->loadModel(Ads::models[i]);
                    if(adModels[i]==INVALID_ID)throw std::runtime_error(std::string("Could not load campaign ad: ")+Ads::models[i]);
                }
                for(const auto& mount:Ads::mounts) {
                    auto visual=engine->addModel(adModels[mount.model],mount.shellPosition+CasinoLayout::shellOrigin);
                    if(!visual.hasModel())throw std::runtime_error(std::string("Could not mount campaign ad: ")+mount.label);
                    visual.setRotation({0.f,mount.yaw,0.f});
                }
                std::cout<<"CampaignAdsV007 five mounts ready.\n";
            }
            // Render-only gallery with exact existing wall and optional art.
            if(Poker3D::CasinoGalleryV001::filesPresent()) {
                for(const auto& mount:Poker3D::CasinoGalleryV001::mounts) {
                    const auto id=engine->loadModel(mount.model);
                    if(id==INVALID_ID)throw std::runtime_error("Could not load verified gallery art.");
                    auto visual=engine->addModel(id,mount.shellPosition+CasinoLayout::shellOrigin);
                    if(!visual.hasModel())throw std::runtime_error("Could not mount verified gallery art.");
                    visual.setScale({mount.faceScale,mount.faceScale,1.f});
                    visual.setRotation({0.f,mount.yaw,0.f});
                }
                std::cout<<"POKER3D_GALLERY_V002_REV13 five visual-only mounts ready.\n";
            }
            for(const auto& tablePreview:CasinoLayout::newGamePreviews) {
                const auto id=engine->loadModel(tablePreview.model);
                if(id==INVALID_ID || !engine->addModel(id,tablePreview.origin).hasModel())
                    throw std::runtime_error(std::string("Could not load preview table: ")+tablePreview.model);
                const auto center=tablePreview.origin+tablePreview.bodyOffset;
                auto collider=engine->addObject(propProxyMesh);
                collider.setPosition(center);
                addStaticBox(collider,center,tablePreview.bodyHalf);
            }
            if(Poker3D::CasinoDecisionPlaques::filesPresent()) {
                for(const auto& mount:Poker3D::CasinoDecisionPlaques::mounts) {
                    const auto id=engine->loadModel(mount.model);
                    if(id==INVALID_ID)throw std::runtime_error("Could not load decision plaque.");
                    auto visual=engine->addModel(id,mount.shellPosition+CasinoLayout::shellOrigin);
                    if(!visual.hasModel())throw std::runtime_error("Could not mount decision plaque.");
                    visual.setRotation({0.f,mount.yaw,0.f});
                }
                std::cout<<"DecisionPlaquesV001 three mounted.\n";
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
            // The approved 67-prop arrangement supersedes the four interim sealed shelf placements.
            // All four original beer identities remain in the display LOD catalogue. Do not double-place.
            const auto addDisplay=[&](const auto& part) {
                auto known=std::find_if(barModels.begin(),barModels.end(),[&](const auto& kv){return kv.first==part.model;});
                uint32_t id=INVALID_ID;
                if(known==barModels.end()) {
                    id=engine->loadModel(part.model);
                    if(id==INVALID_ID) throw std::runtime_error(std::string("Could not load approved bar fixture/stock: ")+part.model);
                    barModels.emplace_back(part.model,id);
                } else id=known->second;
                auto model=engine->addModel(id,part.local+CasinoLayout::shellOrigin);
                if(!model.hasModel()) throw std::runtime_error("Could not instantiate approved bar fixture/stock.");
                model.setRotation(part.rotation);
            };
            for(const auto& part:Poker3D::CasinoBars::cabinetFixtures) addDisplay(part);
            for(const auto& part:Poker3D::CasinoBars::curatedStock) addDisplay(part);
            for(const auto& part:Poker3D::CasinoBars::mainBarFinishes) addDisplay(part);
            for(const auto& box:Poker3D::CasinoBars::bodies) {
                const auto p=box.center+CasinoLayout::shellOrigin;
                auto bar=engine->addObject(propProxyMesh);
                bar.setPosition(p);
                addStaticBox(bar,p,box.half);
            }
            // The niche roof is object collision only; it does not block floor navigation.
            const auto roof=Poker3D::CasinoBars::nicheRoof;
            const auto roofAt=roof.center+CasinoLayout::shellOrigin;
            auto roofCollider=engine->addObject(propProxyMesh);
            roofCollider.setPosition(roofAt);
            addStaticBox(roofCollider,roofAt,roof.half);
            namespace Reserve=Poker3D::ReservePlan;
            const auto placeReserve=[&](const char* path,glm::vec3 local,float yaw) {
                if(!path || !std::filesystem::is_regular_file(path)) return false;
                const auto asset=engine->loadModel(path);
                if(asset==INVALID_ID) return false;
                auto prop=engine->addModel(asset,local+CasinoLayout::shellOrigin);
                if(!prop.hasModel()) return false;
                prop.setRotation({0,yaw,0});
                return true;
            };
            unsigned reserveRendered=0;
            for(const auto& prop:Reserve::slots) {
                if(prop.use!=Reserve::Use::PreviewProp) continue;
                const std::string_view label=prop.label;
                const char* art=label=="Reserve Poker"?"assets/models/poker-redesign/high_limit-poker-table-caldera.glb":
                    label=="Reserve Roulette"?"assets/models/roulette/roulette-table-body-high-limit-caldera.glb":
                    label=="Reserve Baccarat"?"assets/models/baccarat/baccarat-burgundy-caldera.glb":
                    label=="Reserve Blackjack"?"assets/models/blackjack/blackjack-burgundy-caldera.glb":prop.model;
                if(!placeReserve(art,prop.shellOrigin,prop.yaw) &&
                   !placeReserve(prop.model,prop.shellOrigin,prop.yaw)) {
                    if(label=="Reserve Bar Service")throw std::runtime_error("Missing exact Reserve bar service unit; install matching v001 assets before loading the room");
                    continue;
                }
                if(label=="Reserve Roulette")
                    for(const auto& part:Reserve::rouletteParts) placeReserve(part.model,part.shell,part.yaw);
                if(label=="Reserve Bar" && std::string_view(art)==Poker3D::CasinoBars::satellite) {
                    unsigned mounted=0;
                    for(const auto& part:Poker3D::HighRollerVisuals::mounts)
                        mounted+=placeReserve(part.model,Poker3D::HighRollerVisuals::toShell(
                            prop.shellOrigin,prop.yaw,part.barLocal),prop.yaw)?1u:0u;
                    std::cout<<"Reserve bar accessories and tap badges: "<<mounted<<"/"
                             <<Poker3D::HighRollerVisuals::mounts.size()<<" visual mounts.\n";
                }
                const float mid=label=="Reserve Roulette"?.59f:label=="Reserve Bar"?.61f:label=="Reserve Bar Service"?.5475f:.43f;
                const auto p=prop.shellOrigin+CasinoLayout::shellOrigin+glm::vec3(0.f,mid,0.f);
                auto body=engine->addObject(propProxyMesh);
                body.setPosition(p);
                addStaticBox(body,p,{prop.halfXZ.x,mid,prop.halfXZ.y});
                ++reserveRendered;
            }
            if(bubbleMode||bubbleOnline){
#ifdef POKER3D_SCREEN_HUD
                bubbleVisual.emplace();
                bubbleVisual->load(*engine,[&](glm::vec3 center,glm::vec3 half){
                    auto proxy=engine->addObject(propProxyMesh);proxy.setPosition(center);addStaticBox(proxy,center,half);
                });
                bubblePreview=true;
                if(bubbleMultiMode){
                    bubbleMultiVisual.emplace();
                    bubbleMultiVisual->load(*engine,[&](glm::vec3 center,glm::vec3 half){
                        auto proxy=engine->addObject(propProxyMesh);proxy.setPosition(center);addStaticBox(proxy,center,half);
                    });
                    bubbleMultiPreview=true;
                }
                std::cout<<"Bubble Craps v007 cabinet loaded; electronic dice and guard fallback.\n";
#else
                throw std::runtime_error("Bubble solo requires matching screen HUD SDK.");
#endif
            }
            if(Craps::available([](const char* file){return std::filesystem::is_regular_file(file);})) {
                std::array<std::uint32_t,Craps::models.size()> art{};
                for(unsigned i=0;i<art.size();++i) art[i]=engine->loadModel(Craps::models[i]);
                if(std::none_of(art.begin(),art.end(),[](auto id){return id==INVALID_ID;})) {
                    for(const auto asset:art)
                        if(!engine->addModel(asset,Craps::origin).hasModel())
                            throw std::runtime_error("Could not instantiate complete regular Craps preview");
                    for(const auto& box:Craps::bodies) {
                        auto body=engine->addObject(propProxyMesh);
                        body.setPosition(box.center);
                        addStaticBox(body,box.center,box.half);
                    }
                    crapsPreview=true;
                    std::cout<<"Regular Craps v003: East South art and collision loaded.\n";
                }
            }
            unsigned vipCount=0,vipBoxes=0;
            for(const auto& furniture:Poker3D::VipSeating::props) {
                if(!placeReserve(furniture.model,furniture.origin,Poker3D::VipSeating::yaw(furniture)))
                    throw std::runtime_error(std::string("Could not load approved VIP seating: ")+furniture.model);
                ++vipCount;
                for(const auto& b:furniture.boxes) {
                    const auto box=Poker3D::VipSeating::shellBox(furniture,b);
                    const auto position=(box.min+box.max)*.5f+CasinoLayout::shellOrigin;
                    auto body=engine->addObject(propProxyMesh);
                    body.setPosition(position);
                    addStaticBox(body,position,(box.max-box.min)*.5f);
                    ++vipBoxes;
                }
            }
            std::cout<<"VIP seating visuals: "<<vipCount<<" models, "<<vipBoxes<<" static proxies.\n";
            // Main Bar lounge is an explicitly configured asset preview.
            // Never derive this choice from local file presence: physics/nav
            // and visual geometry must select the same feature.
            if constexpr(Poker3D::MainBarLounge::enabled) for(const auto& item:Poker3D::MainBarLounge::props){
                const auto& furniture=item.visual;
                if(!placeReserve(furniture.model,furniture.origin,Poker3D::VipSeating::yaw(furniture)))
                    throw std::runtime_error(std::string("Missing Main Bar lounge asset: ")+furniture.model);
                for(const auto& b:furniture.boxes){
                    const auto box=Poker3D::VipSeating::shellBox(furniture,b);
                    const auto position=(box.min+box.max)*.5f+CasinoLayout::shellOrigin;
                    auto body=engine->addObject(propProxyMesh);body.setPosition(position);
                    addStaticBox(body,position,(box.max-box.min)*.5f);
                }
            }
            std::cout<<"Revision 03 Reserve scenery: "<<reserveRendered<<" staged props, no live table IDs.\n";
#ifdef POKER3D_SCREEN_HUD
            if(pinballRequested) {
                Poker3D::PinballPresentation::Visual::SharedMeshes cabinetMeshes;
                for(unsigned cabinet=0;cabinet<pinballLayoutCount;++cabinet){
                auto& visual=pinballVisuals[cabinet];
                visual.emplace();
                visual->load(*engine,[&](glm::vec3 center,glm::vec3 half) {
                    // Keep the obstacle proxy below the authored playfield;
                    // the port supplies the actual inclined floor and rails.
                    constexpr float proxyTop=.84f;
                    const float bottom=center.y-half.y;
                    const glm::vec3 support{center.x,(proxyTop+bottom)*.5f,center.z};
                    auto collider=engine->addObject(propProxyMesh);collider.setPosition(support);
                    addStaticBox(collider,support,{half.x,(proxyTop-bottom)*.5f,half.z});
                },cabinetOrigin(cabinet),&cabinetMeshes);
                }
                pinballPreview=true;
                std::cout<<"POKER3D_PINBALL_MIDNIGHT_V006 local free-play visual and native Caldera board ready.\n";
            }
#endif
#ifdef POKER3D_CASINO_ARCADE
            if(arcadeRequested&&!frameLimit) {
                arcadeCabinet.emplace();
                if(!arcadeCabinet->attach(*engine))throw std::runtime_error("Native Neon Dispatch display attachment failed");
                namespace CA=Poker3D::CasinoArcade;
                const auto center=CA::origin+(CA::low+CA::high)*.5f;
                auto proxy=engine->addObject(propProxyMesh);proxy.setPosition(center);
                addStaticBox(proxy,center,(CA::high-CA::low)*.5f);
                arcadePreview=true;
                std::cout<<"POKER3D_CASINO_NEON_DISPATCH_V002 native curved 1280x960 screen.\n";
            }
#endif
            constexpr const char* glassPath="assets/models/pint-glass/pint-shaker-wh.glb";
            const auto pint=engine->loadModel(glassPath);
            if(pint==INVALID_ID) throw std::runtime_error("Could not import transparent bar glass");
            constexpr std::array<Poker3D::CasinoBars::Visual,2> glassPlacements{{
                {glassPath,BP::glassShell,0.f},
                {glassPath,{-35.88f,6.641f,-11.63f},Poker3D::CasinoBars::quarterTurn},
            }};
            for(unsigned glassIndex=0;glassIndex<glassPlacements.size();++glassIndex) {
                const auto& placement=glassPlacements[glassIndex];
                auto glass=engine->addModel(pint,placement.local+CasinoLayout::shellOrigin);
                if(!glass.hasModel()) throw std::runtime_error("Could not instantiate transparent bar glass");
                glass.setRotation({0,placement.yaw,0});
                if(barPintRequested && glassIndex==0)
                    barPintGlass.emplace(std::move(glass));
            }
            if(barPintGlass) {
                PreviewGeometry liquid;
                const auto mesh=BP::liquidMesh();
                for(const auto& v:mesh.vertices)liquid.vertices.push_back({v.position,v.color,v.normal,v.uv});
                liquid.indices=mesh.indices;
                barLiquidMesh=engine->addMesh(liquid.vertices,liquid.indices);
                if(barLiquidMesh==INVALID_ID)throw std::runtime_error("Bar pint liquid preview could not be created");
            }
            std::cout<<"Casino bars: B+ closed commercial coolers and 67 curated static display props; upstairs Reserve unchanged; two transparent glass props.\n";
            for(const auto& mount:Poker3D::TableService::visuals) {
                const auto model=engine->loadModel(mount.model);
                if(model==INVALID_ID) throw std::runtime_error("Decorative table service asset failed to import");
                auto visual=engine->addModel(model,mount.shell+CasinoLayout::shellOrigin);
                if(!visual.hasModel()) throw std::runtime_error("Decorative table service asset failed to instantiate");
                if(mount.yaw!=0.f) visual.setRotation({0.f,mount.yaw,0.f});
            }
            if(slotNativeSmoke && !Poker3D::Net::slotFeatureEnabled())
                throw std::runtime_error("Native slot smoke requires POKER3D_ENABLE_SLOTS=1 and the verified v007 runtime");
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
        } else if(tableLab) {
            // Playable production tables against simple procedural stage
            // geometry: no casino layout, art pack, or third-party files.
            const auto slab=[&](glm::vec3 center,glm::vec3 r,glm::vec3 u,glm::vec3 normal,glm::vec3 half,glm::vec3 color) {
                PreviewGeometry plane;
                plane.quad(normal*shell,r,u,normal,{1,1},color);
                auto obj=engine->addObject(engine->addMesh(plane.vertices,plane.indices));
                obj.setPosition(center);
                addStaticBox(obj,center,half);
            };
            slab({0,-shell,0},{halfWidth,0,0},{0,0,halfDepth},{0,1,0},
                {halfWidth,shell,halfDepth},{.24f,.29f,.32f});
            for(const float sign:{-1.f,1.f}) {
                slab({0,ceilingY/2.f,sign*(halfDepth+shell)},{halfWidth,0,0},{0,ceilingY/2.f,0},{0,0,-sign},
                    {halfWidth,ceilingY/2.f,shell},{.38f,.42f,.44f});
                slab({sign*(halfWidth+shell),ceilingY/2.f,0},{0,0,halfDepth},{0,ceilingY/2.f,0},{-sign,0,0},
                    {shell,ceilingY/2.f,halfDepth},{.38f,.42f,.44f});
            }
            PreviewGeometry grid;
            for(int x=-static_cast<int>(halfWidth);x<=static_cast<int>(halfWidth);++x)
                grid.quad({float(x),.003f,0},{.007f,0,0},{0,0,halfDepth},{0,1,0},{1,1},{.42f,.46f,.49f});
            for(int z=-static_cast<int>(halfDepth)+1;z<static_cast<int>(halfDepth);++z)
                grid.quad({0,.003f,float(z)},{halfWidth,0,0},{0,0,.007f},{0,1,0},{1,1},{.42f,.46f,.49f});
            engine->addObject(engine->addMesh(grid.vertices,grid.indices));
            if(sharedLab) for(const auto& table:CasinoLayout::newGamePreviews) {
                const auto id=engine->loadModel(table.model);
                if(id==INVALID_ID || !engine->addModel(id,table.origin).hasModel())
                    throw std::runtime_error(std::string("Table lab asset unavailable: ")+table.model);
                auto box=engine->addObject(propProxyMesh);
                box.setPosition(table.origin+table.bodyOffset);
                addStaticBox(box,table.origin+table.bodyOffset,table.bodyHalf);
            }
            std::cout<<"Table lab: "<<labGame<<(sharedLab?", shared practice floor.":", standalone 7m x 6m room.")<<" Offline only.\n";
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
        if(casinoInterior && !tableLab) {
            namespace Reserve=Poker3D::ReserveCashier;
            const auto model=engine->loadModel(Reserve::model);
            if(model==INVALID_ID) throw std::runtime_error("Reserve visual cashier failed to load");
            auto visual=engine->addModel(model,Reserve::origin);
            if(!visual.hasModel()) throw std::runtime_error("Reserve visual cashier failed to instantiate");
            visual.setRotation({0.f,Reserve::yaw,0.f});
            const auto doorModel=engine->loadModel(Reserve::doorModel);
            if(doorModel==INVALID_ID) throw std::runtime_error("Reserve cashier visual door failed to load");
            auto doorVisual=engine->addModel(doorModel,Reserve::doorOrigin);
            if(!doorVisual.hasModel()) throw std::runtime_error("Reserve cashier visual door failed to instantiate");
            doorVisual.setRotation({0.f,Reserve::doorYaw,0.f});
            std::cout<<Reserve::runtimeMarker<<" public front exchange ready, unchanged staff guard\n";
        }
        bool recoveryClipboardReady=false;
        if(casinoInterior && !tableLab) {
            namespace Cage=Poker3D::GroundCashier;
            namespace RC=Poker3D::RecoveryClipboard;
            const auto model=engine->loadModel(Cage::model);
            if(model==INVALID_ID) throw std::runtime_error("Main cashier cage failed to load");
            auto visual=engine->addModel(model,Cage::origin);
            if(!visual.hasModel()) throw std::runtime_error("Main cashier cage failed to instantiate");
            visual.setRotation({0.f,Cage::yaw,0.f});
            // Explicitly fail closed on missing clipboard geometry or texture:
            // the casino remains playable, but neither local nor host offers it.
            const auto exactClipboardFile=[](const char* path,std::uintmax_t bytes){std::error_code ec;return std::filesystem::is_regular_file(path,ec)&&!ec&&std::filesystem::file_size(path,ec)==bytes&&!ec;};
            if(exactClipboardFile(RC::model,RC::modelBytes)&&exactClipboardFile(RC::texture,RC::textureBytes)){
                const auto clipboard=engine->loadModel(RC::model);
                if(clipboard!=INVALID_ID){
                    auto sign=engine->addModel(clipboard,RC::origin);
                    if(sign.hasModel()){sign.setRotation({0.f,RC::yaw,0.f});recoveryClipboardReady=true;std::cout<<RC::runtimeMarker<<"\n";}
                }
            }
            if(!recoveryClipboardReady)std::cerr<<"Recovery clipboard unavailable; recovery access disabled.\n";
            namespace Service=Poker3D::ServiceQueues;
            // Known SDK object orientation sets the associated body orientation.
            // Real oriented rigid collisions still require matched native testing;
            // player/host and reach checks are exact analytic source geometry.
            const auto orientedStatic=[&](glm::vec3 center,glm::vec3 half,float yaw) {
                auto collider=engine->addObject(propProxyMesh);collider.setPosition(center);
                const auto id=engine->addBody(center);
                if(id==INVALID_ID)throw std::runtime_error("Service fixture body allocation failed");
                collider.setPhysicsBody(id);collider.setStatic(true);collider.setColliderHalfExtents(half);
                collider.setRotation({0.f,yaw,0.f});
                // Do not add a world AABB pretending to represent a diagonal
                // security wall. Service reach uses the exact frame instead.
            };
            for(const auto& b:Cage::bodies)orientedStatic(Cage::worldCenter(b),b.half,Cage::yaw);
            if(recoveryClipboardReady){
                const auto& shelf=Service::recoveryClipboardShelf;
                const auto center=(shelf.localMin+shelf.localMax)*.5f;
                orientedStatic(shelf.frame.at(center.z,center.y,center.x),(shelf.localMax-shelf.localMin)*.5f,shelf.frame.yaw);
            }
            const auto addService=[&](const char* path,glm::vec3 at,float yaw) {
                const auto model=engine->loadModel(path);
                if(model==INVALID_ID)throw std::runtime_error(std::string("Service fixture missing: ")+path);
                auto object=engine->addModel(model,at);
                if(!object.hasModel())throw std::runtime_error(std::string("Service fixture render failed: ")+path);
                object.setRotation({0.f,yaw,0.f});
            };
            addService(Service::mainReturn,Cage::origin,Cage::yaw);
            addService(Service::prizeModel,Service::prize.origin,Service::prize.yaw);
            // Optional exact display art entirely inside the already-secured
            // fixture and shallow wall-mounted panels. Never creates an item,
            // transaction, pickup target, body, price or inventory ID.
            if(Poker3D::PrizeStaticDisplayV001::filesPresent()) {
                for(const auto& mount:Poker3D::PrizeStaticDisplayV001::mounts)
                    addService(mount.model,mount.position,mount.yaw);
                std::cout<<"POKER3D_STATIC_PRIZE_DISPLAY_V001: visual stock and neutral directory only\n";
            }
            orientedStatic(Service::prize.at((Service::prizeFront+Service::prizeRear)*.5f,1.26f,0),
                {Service::prizeHalfWidth,1.26f,(Service::prizeFront-Service::prizeRear)*.5f},Service::prize.yaw);
            // Two reusable model resources. Each post and original span is
            // instanced once at the integer-mm deduplicated authored anchor.
            const auto post=engine->loadModel(Service::postModel),rope=engine->loadModel(Service::ropeModel);
            if(post==INVALID_ID||rope==INVALID_ID)throw std::runtime_error("Service queue original art missing");
            for(const auto& q:Service::queues) {
                for(unsigned i=0;i<q.postCount;++i) {
                    auto instance=engine->addModel(post,q.toWorld(q.posts[i]));
                    if(!instance.hasModel())throw std::runtime_error("Service queue post instance failed");
                }
                for(unsigned i=0;i<q.railCount;++i) {
                    auto instance=engine->addModel(rope,q.midpoint(q.rails[i]));
                    if(!instance.hasModel())throw std::runtime_error("Service queue span instance failed");
                    instance.setRotation({0.f,q.ropeYaw(q.rails[i]),0.f});
                }
                for(unsigned i=0;i<q.rugCount;++i)
                    addService(q.rug,q.rugPosition(i),q.frame.yaw);
            }
            std::cout<<"POKER3D_SERVICE_QUEUES_V001: secure main + regular prize, west Reserve visual queue; no staff auth/east prize\n";
        }
        std::array<std::uint32_t,3> stationModels{INVALID_ID,INVALID_ID,INVALID_ID};
        if(!tableLab) for(unsigned i=0;i<stationProps.size();++i) {
            if(i%3==Stations::Jukebox || casinoInterior) continue;
            const auto& prop=stationProps[i];
            auto& model=stationModels[i%3];
            if(model==INVALID_ID) model=engine->loadModel(prop.model);
            if(model==INVALID_ID) throw std::runtime_error("Room prop asset failed to load");
            auto visual=engine->addModel(model,prop.floorOrigin);
            if(!visual.hasModel()) throw std::runtime_error("Room prop instance failed to load");
            if(prop.yawQuarter) visual.setRotation({0.f,prop.yaw(),0.f});
            auto collider=engine->addObject(propProxyMesh);
            collider.setPosition(prop.center());
            addStaticBox(collider,prop.center(),prop.worldHalf());
        }
        if(!tableLab) {
            const auto model=engine->loadModel(Poker3D::roomProps[1].model);
            if(model==INVALID_ID) throw std::runtime_error("Jukebox model could not be loaded");
            for(const auto& station:jukeboxStations) {
                auto visual=engine->addModel(model,station.prop.floorOrigin);
                if(!visual.hasModel()) throw std::runtime_error("Jukebox instance could not be loaded");
                visual.setRotation({0.f,station.yaw,0.f});
                const auto bounds=JukeStations::bounds(station);
                auto collider=engine->addObject(propProxyMesh);
                collider.setPosition(bounds.center);
                addStaticBox(collider,bounds.center,bounds.half);
            }
        }
        // The imported shell supplies the visible floor; existing game bodies
        // share a level floor proxy and the controller uses the GLB walk mask.
        if(casinoInterior && !tableLab) {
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
        if(!tableLab) std::cout << "Room props and static hitboxes loaded: cashier, jukebox and prize booth.\n" << std::flush;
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
        namespace WheelSound=Poker3D::RouletteAudio;
        static_assert(WheelSound::wheelCount==Roulette::tableCount);
        std::array<WheelSound::Trace,WheelSound::wheelCount> wheelSoundTrace;
        namespace Ambience=Poker3D::SceneAmbience;
        const char* ambienceEnv=std::getenv("POKER3D_AMBIENCE");
        WheelSound::Player wheelFoley(Ambience::parse(ambienceEnv?ambienceEnv:"off"));
        Ambience::Envelope smokeAmbience;
        unsigned smokeAmbienceMask=0;
        const auto clearWheelFoley=[&]{
            wheelFoley.setScene(Ambience::Scene::Silent);
            wheelSoundTrace={};
            for(unsigned t=0;t<wheelSoundTrace.size();++t) wheelFoley.set(t,{});
        };
        constexpr auto rouletteSeats=Poker3D::RouletteSeatPose::anchors;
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
        if(colliderWireSmoke) {
            // Actual room/roulette instances and their driven sphere collider,
            // not a standalone mesh. Keep the scene and lens fixed across the
            // F1-off/on/off frames so capture tests can isolate overlay pixels.
            const auto position=engine->getBodyPosition(rouletteModels[0].ball->getPhysicsId());
            if(!position || glfwGetWindowAttrib(native,GLFW_VISIBLE)!=GLFW_FALSE)
                throw std::runtime_error("Hidden roulette collider unavailable");
            camera.position=*position+glm::vec3(.06f,.13f,.24f);
            const auto toBall=glm::normalize(*position-camera.position);
            camera.yaw=glm::degrees(std::atan2(toBall.z,toBall.x));
            camera.pitch=glm::degrees(std::asin(toBall.y));
            camera.updateVectors();
            std::uint64_t previous{};
            for(unsigned frame=0;frame<9;++frame) {
                glfwPollEvents();
                engine->setPhysicsDebugDraw(frame>=3 && frame<6);
                engine->update(false);
                engine->draw();
                const auto rendered=engine->getLastValidDrawnFrameForCurrentSurface();
                if(!rendered || rendered->serial<=previous)
                    throw std::runtime_error("Missing accepted roulette collider draw");
                previous=rendered->serial;
            }
            engine->setPhysicsDebugDraw(false);
            const auto after=engine->getBodyPosition(rouletteModels[0].ball->getPhysicsId());
            if(!after || glm::distance(*position,*after)>0.0001f)
                throw std::runtime_error("Debug toggle changed the roulette sphere position");
            engine->destroy();
            window.destroy();
            std::cout<<"F1 native room capture PASS: nine presented frames at the live roulette sphere with debug off/on/off.\n";
            return 0;
        }
        if(twoPokerTables) {
            if(!engine->addModel(tableModel,secondTableOrigin).hasModel())
                throw std::runtime_error("Could not place second table");
#ifdef POKER3D_FELT_NORMAL
            auto secondFelt=surface(feltMesh,feltAlbedo);
            secondFelt.setPosition(secondTableOrigin);
            engine->setObjectNormalTextureId(secondFelt.getSceneId(),normal);
#endif
            Poker3D::tableProps::place(*engine,false,secondTableOrigin,regularV007,
                Poker3D::CardDecks::forStation(Poker3D::CardDecks::Game::Poker,1));
        }
        std::cout << "Poker table model loaded.\n" << std::flush;
        Poker3D::tableProps::place(*engine,!holdemMode && !titleLaunch && !netMode,{},regularV007,
            Poker3D::CardDecks::forStation(Poker3D::CardDecks::Game::Poker,0));
        std::cout << "Cards and chips: six denominations, eight chip rolls, and three stocked dealer deck slots. CardDecksV004 presentation ready.\n" << std::flush;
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
            const bool hasV010=std::filesystem::is_regular_file(Poker3D::HighRollerVisuals::stool);
            const auto rouletteStoolModel=engine->loadModel(hasV010?Poker3D::HighRollerVisuals::stool:
                                                                  Poker3D::HighRollerVisuals::priorStool);
            if(rouletteStoolModel==INVALID_ID) throw std::runtime_error("Could not load the roulette stool");
            for(unsigned t=0;t<Roulette::tableCount;++t) for(unsigned stool=0;stool<rouletteSeats.size();++stool) {
                const auto anchor=Roulette::localToWorld(rouletteSeats[stool],t);
                auto chair=engine->addModel(rouletteStoolModel,anchor);
                if(!chair.hasModel()) throw std::runtime_error("Could not place roulette chair");
                chair.setScale({1.f,Poker3D::RouletteSeatPose::stoolVerticalScale,1.f});
                chair.setRotation({0.f,Poker3D::RouletteSeatPose::heading(stool),0.f}); // Backrest toward the aisle.
                stools.push_back(std::move(chair));
                addChairCollider(Poker3D::ChairCollisions::roulette(anchor,stool==Poker3D::RouletteSeatPose::endSeat));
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
        // Render the actual local OBB rather than its overlapping world AABB.
        // Each of the five debug windows then matches the exact aiming ray box.
        const auto cashierWireMesh=wireMesh(casinoInterior?glm::vec3(Poker3D::GroundCashier::tellerAimHalf,.36f,.16f):
            Stations::bounds(false,Stations::Cashier,0).half);
        const auto prizeWireMesh=wireMesh(Stations::bounds(casinoInterior,Stations::Prize,0).half);
        const auto jukeboxWireMesh=wireMesh(Poker3D::Jukebox::bounds.half);
        std::array<std::array<Wire,4>,tableLayouts.size()> seatWires;
        std::array<Wire,Poker3D::SoloWorldItems::capacity> itemWires;
        Wire catWire;
        std::array<Wire,Poker3D::GroundCashier::tellerCount> cashierWires;
        std::array<Wire,Stations::copies> prizeWires;
        std::array<Wire,Poker3D::JukeboxRoom::sources> jukeboxWires;
        const auto clearWires=[&] {
            for(auto& wire:chessWires) if(wire) { wire->destroy(); wire.reset(); }
            for(auto& group:seatWires) for(auto& wire:group) setWire(wire,INVALID_ID,{});
            for(auto& group:rouletteSeatWires) for(auto& wire:group) setWire(wire,INVALID_ID,{});
            for(auto& group:newCardSeatWires) for(auto& wire:group) setWire(wire,INVALID_ID,{});
            for(auto& wire:itemWires) setWire(wire,INVALID_ID,{});
            setWire(catWire,INVALID_ID,{});
            for(auto& wire:cashierWires) setWire(wire,INVALID_ID,{});
            for(auto& wire:prizeWires) setWire(wire,INVALID_ID,{});
            for(auto& wire:jukeboxWires) setWire(wire,INVALID_ID,{});
        };
        std::cout << "F1 physics, F2 interaction bounds, F3 reserved, F5 scene collision.\n" << std::flush;
        const auto eyeModel = engine->loadModel("assets/models/avatar/avatar-eye-caldera.glb");
        Poker3D::AvatarPreview avatars(*engine,eyeModel,stoolModel,titleLaunch || netMode || holdemMode);
        if(avatarSpinSmoke) {
            Poker3D::CapturedLookNativeSmoke::run(capturedLook,*engine,camera,avatars);
            capturedLook.detach();zoomInput.detach();engine->destroy();window.destroy();
            return 0;
        }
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
        if(casinoInterior && !tableLab) {
            engine->setAmbientLightStrength(.42f);
            if(casinoTravel) {
                engine->addDirectionalLight(false,{0,9,0},{-.12f,-1.f,-.1f},{.12f,.12f,.12f});
                engine->addSpotLight(false,{0,14.f,0},{0,-1,0},{1.15f,1.03f,.90f},36.f,55.f,67.f);
            } else {
                engine->addDirectionalLight(false,{0,9,0},{-.12f,-1.f,-.1f},{.65f,.59f,.51f});
                interiorLighting.setEnabled(true);
            }
        } else if(tableLab) {
            engine->setAmbientLightStrength(.72f);
            engine->addDirectionalLight(false,{0,3,0},{-.28f,-1.f,-.1f},{.80f,.85f,.90f});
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
        if(!tableLab && !casinoInterior && Poker3D::paintingAtlasPresent(CORE_TEXTURE_DIR)) {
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
        if(!tableLab) {
        catProp("assets/models/room-cat/food-bowl.glb",Poker3D::CatBehavior::foodProp);
        catProp("assets/models/room-cat/water-bowl.glb",Poker3D::CatBehavior::waterProp);
        catProp("assets/models/room-cat/mouse-toy.glb",Poker3D::CatBehavior::mouseProp,1.5707963f);
        std::cout << "Cat v21 food, water, and mouse stations loaded.\n";
        }
        if(!tableLab && !casinoInterior) {
            Poker3D::placeNeonSigns(*engine);
            std::cout << "Three emissive neon signs and matching wall lights loaded.\n" << std::flush;
            std::cout << "Static room and pendant loaded.\n" << std::flush;
        }
        constexpr std::array<float,4> spawnX{0.f,-1.1f,1.1f,2.2f};
        camera.position = casinoInterior ? CasinoLayout::lobbySpawn+glm::vec3(0,1.464f,0) :
            glm::vec3(spawnX[localSlot],1.464f,2.12f);
        if(sharedLab) {
            const auto station=labGame=="roulette"?CasinoLayout::rouletteOrigins[0]:
                labGame=="blackjack"?CasinoLayout::cardTableOrigin(1,0):
                labGame=="baccarat"?CasinoLayout::cardTableOrigin(0,0):CasinoLayout::chessOrigin;
            camera.position=station+glm::vec3(0.f,1.464f,2.8f);
        }
        camera.fov = 55.f;
        const auto d = glm::vec3(0,1.03f,-1.0f)-camera.position;
        camera.yaw = glm::degrees(std::atan2(d.z,d.x));
        camera.pitch = glm::degrees(std::atan2(d.y,std::hypot(d.x,d.z)));
        camera.updateVectors();

        Poker3D::WalkController walk{camera.position,halfWidth,halfDepth};
        walk.chairs=chairColliders;
        if(casinoInterior && !tableLab) walk.roomNavigation=CasinoLayout::permitsFeet;
        walk.grandStations=casinoInterior;
        walk.serviceFixtures=!tableLab;
        walk.crapsPreview=crapsPreview;
        walk.pinballPreview=pinballPreview;
        walk.pinballOnline=pinballPreview&&(!pinballNativeSmoke||pinballFourSmoke);
        walk.bubblePreview=bubblePreview;
        walk.arcadePreview=arcadePreview;
        walk.bubbleMultiPreview=bubbleMultiPreview;
        namespace InteriorStairs=Poker3D::CasinoInteriorStairs;
        const bool interiorStairs=casinoInterior && !tableLab;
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
        Poker3D::BlackjackButtons::KeyboardFence bjKeyFence;
#ifdef POKER3D_SCREEN_HUD
        if(bubbleMultiMode&&!roomHud.rulesPointerReady())throw std::runtime_error("Bubble multi requires a loaded sprite HUD atlas");
#endif
#if defined(POKER3D_SCREEN_HUD) && defined(POKER3D_SCREEN_SPRITES)
        Poker3D::NeutralHud tableRulesHud(*engine);
        Poker3D::NeutralHud recoveryQuizHud(*engine);
        Poker3D::RecoveryQuiz::Controller recoveryUi;
        Poker3D::RecoveryImpossible::NativeModal impossibleUi; bool impossibleNotesHandoff=false;
        Poker3D::NeutralHud impossibleHud(*engine);
        Poker3D::RecoveryClipboard::OpenKey recoveryKey;
        Poker3D::TableRules::Controller tableRules;
        Poker3D::NeutralHud bjButtonsHud(*engine);
        Poker3D::BlackjackButtons::PresetArt bjPresetArt(*engine);
        Poker3D::BlackjackButtons::Pointer bjPointer;
        std::optional<Poker3D::TableRules::Seat> bjDisplayedSeat;
        Poker3D::BlackjackButtons::State bjDisplayedState{};
        int bjDisplayedWidth=0,bjDisplayedHeight=0;
#endif
#if defined(POKER3D_SCREEN_HUD) && defined(POKER3D_SCREEN_SPRITES)
        bool showWaypoints=true, waypointF9Was=false;
        unsigned waypointChecks=0;
#endif
#ifdef POKER3D_SCREEN_HUD
        using ActiveGames=Poker3D::ActiveGamesHud;
        ActiveGames activeGames;
        namespace CardHud=Poker3D::CardGameHud;
        std::array<CardHud::Memory,ActiveGames::Count> cardHudMemory{};
        std::array<std::uint64_t,2> soloBacId{},soloBjId{};
        std::array<bool,2> soloBacBet{},soloBjBet{};
        unsigned activeCardHudChecks=0;
        constexpr std::array<const char*,ActiveGames::Count> activeGameKeys{
            "active.chess","active.roulette.1","active.roulette.2","active.poker.1","active.poker.2",
            "active.baccarat.1","active.baccarat.2","active.blackjack.1","active.blackjack.2"};
#ifdef POKER3D_SCREEN_SPRITES
        Poker3D::ActiveGameMiniBoard trackerChessBoard(*engine);
        Poker3D::ActiveGameCards trackerCards(*engine);
#endif
        const auto clearTrackerArt=[&]{
#ifdef POKER3D_SCREEN_SPRITES
            trackerChessBoard.clear();trackerCards.clear();
            for(const auto* base:activeGameKeys)for(unsigned j=0;j<4;++j){
                const auto key=std::string(base)+(j?".continuation"+std::to_string(j):"");
                for(unsigned r=0;r<5;++r)roomHud.remove(key+".cards."+std::to_string(r));
            }
#endif
        };
        const auto drawActiveGames=[&](double now,bool allowBoard=true,Poker3D::GameTrackerLayout::Focus focus={}) {
            using Tone=Poker3D::NeutralHud::Tone;
            const Poker3D::HudViewport vp(native);
            if(!vp.valid())return;
            bool boardReady=false,cardArtReady=false;
#ifdef POKER3D_SCREEN_SPRITES
            boardReady=allowBoard&&trackerChessBoard.ready();
            cardArtReady=allowBoard&&trackerCards.ready()&&Poker3D::HudViewport::scale(vp.width,vp.height)>=.6f;
            trackerCards.begin();
#endif
            const auto minimap=Poker3D::PlayerMapV004::miniBounds(vp.width,vp.height);
            const auto columns=Poker3D::GameTrackerLayout::columnsAvailable(vp.width,
                Poker3D::HudViewport::scale(vp.width,vp.height),minimap.w>0.f?minimap.x+minimap.w+8.f:0.f);
            auto cards=Poker3D::GameTrackerLayout::plan(activeGames,now,boardReady,columns,cardArtReady,focus);
            std::array<std::array<bool,4>,ActiveGames::Count> visible{};
            std::array<std::array<unsigned,4>,ActiveGames::Count> visibleArt{};
            const auto trackerKey=[&](unsigned slot,unsigned part){return std::string(activeGameKeys[slot])+(part?".continuation"+std::to_string(part):"");};
            bool boardDrawn=false;
            for(const auto& c:cards){
                const auto i=static_cast<unsigned>(c.slot);visible[i][c.part]=true;
                const auto key=trackerKey(i,c.part);roomHud.clearFade(key);
                const auto& e=activeGames.entries[i];
                const bool compact=focus.active&&c.slot!=focus.slot;
                const bool urgent=compact&&Poker3D::GameTrackerLayout::compactUrgent(e.live);
                roomHud.setTracker(key,c.text,Caldera::Engine::HudAnchor::TopRight,c.x,c.y,
                    urgent?Tone::Emphasis:e.live.empty()?(e.result.find("Net -")!=std::string::npos?Tone::Warning:Tone::Emphasis):Tone::Normal);
#ifdef POKER3D_SCREEN_SPRITES
                if(c.board)if(auto board=activeGames.chessBoard(now)){
                    const float s=Poker3D::HudViewport::scale(vp.width,vp.height);
                    trackerChessBoard.draw(*board,float(vp.width)+(c.x-(Poker3D::GameTrackerLayout::panelWidth+Poker3D::GameTrackerLayout::miniature)*.5f)*s,c.boardY*s,26.f*s);
                    boardDrawn=true;
                }
                if(!c.art.empty()){
                    const float s=Poker3D::HudViewport::scale(vp.width,vp.height);
                    const float x=float(vp.width)+(c.x-Poker3D::GameTrackerLayout::panelWidth)*s;
                    visibleArt[i][c.part]=unsigned(c.art.size());
                    for(unsigned r=0;r<c.art.size();++r){
                        const float yy=c.boardY+r*Poker3D::GameTrackerLayout::cardRowReserve;
                        roomHud.setTracker(key+".cards."+std::to_string(r),c.art[r].label,
                            Caldera::Engine::HudAnchor::TopRight,c.x,yy,Tone::Normal);
                        trackerCards.row(c.art[r],x,(yy+Poker3D::GameTrackerLayout::cardLabelHeight)*s,s);
                    }
                }
#endif
            }
            for(unsigned i=0;i<visible.size();++i)for(unsigned j=0;j<4;++j){
                const auto key=trackerKey(i,j);
                if(!visible[i][j])roomHud.remove(key);
                for(unsigned r=visibleArt[i][j];r<5;++r)roomHud.remove(key+".cards."+std::to_string(r));
            }
#ifdef POKER3D_SCREEN_SPRITES
            if(!boardDrawn)trackerChessBoard.clear();
            trackerCards.flush();
#endif
        };
        const auto hideActiveGames=[&]{
            for(const auto* key:activeGameKeys){
                for(unsigned j=0;j<4;++j){
                    const std::string k=std::string(key)+(j?".continuation"+std::to_string(j):"");
                    roomHud.remove(k);
                    for(unsigned r=0;r<5;++r)roomHud.remove(k+".cards."+std::to_string(r));
                }
            }
            clearTrackerArt();
        };
#else
        const auto clearTrackerArt=[]{};
#endif
        std::optional<Poker3D::HoldemPlay> holdem;
        if(holdemMode) holdem.emplace(*engine,window,roomHud,seats,holdemTogether,holdemSmoke,Poker3D::TableVisualAnchor{tableLayouts[0].origin,regularV007},mode=="--casino-interior"||bubbleMode||crapsSoloSmoke||cashierSmoke||sharedLab||slotNativeSmoke||rouletteSmoke||blackjackNative||baccaratSmoke);
        // First playable NPC slice: explicit offline casino practice. Route
        // checks use the existing controller's stage-specific floor and props.
        // Never enroll synthetic IDs in the Steam peer/seat/wallet arrays.
        if(holdem && mode=="--casino-interior" && !frameLimit && !titleLaunch && !netMode) {
            const auto clearPatronFeet=[&](glm::vec3 feet) {
                if(std::abs(feet.y)>.01f)return false;
                auto probe=walk;
                probe.eye=feet+glm::vec3(0,Poker3D::PlayerColliderDebug::standingGuide,0);
                return probe.usable(probe.eye) && probe.supportedStep(probe.eye) &&
                    std::abs(probe.eye.y-Poker3D::PlayerColliderDebug::standingGuide)<.02f;
            };
            Poker3D::NpcPractice::Navigate routePatron=[clearPatronFeet](glm::vec3 from,glm::vec3 to) {
                return Poker3D::NpcPractice::checkedLine(from,to,clearPatronFeet);
            };
            auto livePatronStep=[&walk](glm::vec3 a,glm::vec3 b){return Poker3D::NpcNavigation::segment(walk,a,b);};
            std::optional<glm::vec3> excursion;
#ifdef POKER3D_NPC_NAV
            if(auto mesh=Poker3D::NpcNavigation::load("assets/nav/casino.nav")){
                routePatron=Poker3D::NpcNavigation::provider(walk,std::move(mesh));
                // One patron may take a longer break to the lobby wing.
                // The actual controller must approve the entire round trip.
                const auto goal=Poker3D::CasinoGameplayLayout::shellOrigin+glm::vec3{0,0,15.3f};
                if(Poker3D::NpcNavigation::clear(walk,goal))excursion=goal;
                std::cout<<"NPC navigation: matched baked casino graph loaded.\n";
            } else std::cout<<"NPC navigation: stale or missing graph, local practice routes only.\n";
#endif
            if(holdem->configurePracticePatrons(routePatron,clearPatronFeet,livePatronStep,excursion)) {
                if(!avatars.setPracticePatronColors(*engine))throw std::runtime_error("Missing offline patron color assets");
                std::cout<<"Offline NPC practice: three grey patrons use validated player paths and reserved poker stools.\n";
            } else std::cout<<"Offline NPC practice: no safe local route; retaining existing practice seats.\n";
        }
        // Optional first playable physical table. Preview assets and genuine solo
        // wallet are mandatory, so stock Rev10 and online rooms remain unchanged.
        const auto* crapsFlag=std::getenv("POKER3D_ENABLE_CRAPS_SOLO");
        std::unique_ptr<Poker3D::CrapsSolo::Station<Poker3D::HoldemPlay>> crapsSolo;
        std::unique_ptr<Poker3D::BubbleSolo::Station<Poker3D::HoldemPlay>> bubbleSolo;
        std::unique_ptr<Poker3D::BubbleMultiRuntimeStation::Station<Poker3D::HoldemPlay>> bubbleMulti;
        std::optional<Poker3D::BubbleMultiFocus::View> bubbleMultiRendered;
#ifdef POKER3D_SCREEN_HUD
        Poker3D::BubbleMultiRuntimeHud::Cache bubbleMultiHudCache;
        std::optional<Poker3D::BubbleMultiRuntimeHud::Layout> bubbleMultiHudPending,bubbleMultiHudRendered;
#endif
        std::optional<Caldera::Core::Camera> bubbleMultiSavedCamera;
        std::optional<bool> bubbleMultiSavedThird;
        std::optional<float> bubbleMultiSavedYaw;
        Poker3D::BubbleMultiRuntimeStation::CaptureFence bubbleMultiReleaseFence;
        bool bubbleClickWas=false;
        std::optional<Caldera::Core::Camera> legacyBubbleCamera;
        std::optional<bool> legacyBubbleThird,legacyBubbleCursor,legacyBubbleDeferredCursor;
        std::optional<float> legacyBubbleYaw;
        std::optional<Poker3D::BubbleLegacySeat::View> legacyBubbleRendered;
        int legacyBubbleWidth=0,legacyBubbleHeight=0;
        bool legacyBubbleNeutral=false;
        Poker3D::BubbleMultiRuntimeStation::CaptureFence legacyBubbleFence;
        std::optional<bool> bubblePreviousThirdPerson;
#ifdef POKER3D_SCREEN_HUD
        if(bubbleMode && bubblePreview && holdem && !netMode && !titleLaunch && !holdemTogether)
            bubbleSolo=std::make_unique<Poker3D::BubbleSolo::Station<Poker3D::HoldemPlay>>(*holdem);
#endif
        if(bubbleMultiMode&&bubbleMultiPreview&&holdem&&!netMode&&!titleLaunch&&!holdemTogether)
            bubbleMulti=std::make_unique<Poker3D::BubbleMultiRuntimeStation::Station<Poker3D::HoldemPlay>>(*holdem);
        if(bubbleMultiMode&&!bubbleMulti)throw std::runtime_error("Bubble multi private preview unavailable");
        if(bubbleMode&&!bubbleSolo)throw std::runtime_error("Isolated Bubble solo preview unavailable");
#ifdef POKER3D_SCREEN_HUD
        if(bubbleNativeSmoke) {
            namespace BP=Poker3D::BubblePreview;
            namespace BS=Poker3D::BubbleSolo;
            const auto feet=BP::origin+BP::approach[0];
            if(!BP::near(true,0,feet))throw std::runtime_error("Bubble preview approach missing");
            camera.position=feet+glm::vec3(0,1.464f,0);
            const auto viewDir=glm::normalize(BP::origin+glm::vec3(0,.90f,0)-camera.position);
            camera.yaw=glm::degrees(std::atan2(viewDir.z,viewDir.x));
            camera.pitch=glm::degrees(std::asin(viewDir.y));camera.updateVectors();
            const int original=holdem->localStack(),tickets=holdem->soloPrizes().tickets();
            unsigned rolled=0,draws=0;
            const auto step=[&](BS::Tick time,Poker3D::CrapsSolo::Keys keys={},bool departed=false){
                bubbleSolo->update(keys,time,!departed,departed?std::nullopt:std::optional<unsigned>{0},true,[&]{
                    ++rolled;return Poker3D::CrapsRound::Dice{3,3};
                });
                bubbleVisual->update(bubbleSolo->view());
                Poker3D::CrapsSoloHud::draw(roomHud,bubbleSolo->active(),false,bubbleSolo->busy(),bubbleSolo->text());
                const Poker3D::HudViewport vp(native);
                glfwPollEvents();engine->update(false);roomHud.draw(vp.width,vp.height,true);engine->draw();
                if(!engine->getLastValidDrawnFrameForCurrentSurface())throw std::runtime_error("Bubble native frame not drawn");
                ++draws;
            };
            step(0,{.enter=true});step(1);step(2,{.pass=true});
            const int wager=original-holdem->localStack();
            if(wager<=0||bubbleSolo->view().phase!=BS::Phase::Betting)throw std::runtime_error("Bubble wager failed");
            step(15002);
            if(bubbleSolo->view().shooter!=0u)throw std::runtime_error("Bubble shooter not selected");
            step(15003,{.roll=true});
            if(rolled||bubbleSolo->view().settledDice)throw std::runtime_error("Bubble revealed before settlement");
            step(15903);step(18403);step(33403);step(33404,{.roll=true});step(33405,{.leave=true},true);
            step(34304,{},true);
            if(rolled!=2||bubbleSolo->active()||bubbleSolo->state().point()!=0||
               !bubbleSolo->view().settledDice||holdem->localStack()!=original+wager||
               holdem->soloPrizes().tickets()!=tickets)throw std::runtime_error("Bubble away settlement mismatch");
            std::cout<<"Bubble native PASS: authored station and world displays; exact wager, timed roll, away payout, unchanged tickets; "<<draws<<" Vulkan draws.\n";
            return 0;
        }
#endif

#ifdef POKER3D_SCREEN_HUD
        if((bubbleMultiMode || crapsSoloSmoke || (crapsFlag && std::string_view(crapsFlag)=="1" && mode=="--casino-interior")) &&
           crapsPreview && holdem && !holdemTogether)
            crapsSolo=std::make_unique<Poker3D::CrapsSolo::Station<Poker3D::HoldemPlay>>(*holdem);
        if(bubbleMultiMode&&!crapsSolo)throw std::runtime_error("Traditional Craps assets required for four-table private preview");
#endif
        std::array<std::uint32_t,6> crapsDiceMeshes{};
        std::array<std::optional<Caldera::Engine::CalderaObject>,2> crapsDiceObjects;
        std::array<unsigned,2> crapsDiceValues{};
        const auto clearCrapsDice=[&]{
            for(auto& die:crapsDiceObjects)if(die){die->destroy();die.reset();}
            crapsDiceValues={};
        };
        if(crapsSolo) {
            namespace Die=Poker3D::CrapsDiceVisual;
            const glm::vec3 ivory(.95f,.91f,.82f),ink(.13f,.06f,.045f);
            for(unsigned value=1;value<=6;++value){
                PreviewGeometry mesh;
                const auto faces=Die::faces(value);
                for(unsigned axis=0;axis<3;++axis)for(unsigned side=0;side<2;++side){
                    glm::vec3 n(0),u(0),v(0);
                    n[axis]=side?-1.f:1.f;u[(axis+1)%3]=1.f;v[(axis+2)%3]=1.f;
                    if(glm::dot(glm::cross(u,v),n)>0.f)v=-v;
                    mesh.quad(n*Die::half,u*Die::half,v*Die::half,n,{1,1},ivory);
                    const auto dots=Die::face(faces[axis*2+side]);
                    for(unsigned pip=0;pip<dots.count;++pip){
                        const auto center=n*(Die::half+Die::pipLift)+
                            Die::pipGap*(float(dots.pips[pip].x)*u+float(dots.pips[pip].z)*v);
                        const auto offset=static_cast<std::uint32_t>(mesh.vertices.size());
                        mesh.vertices.push_back({center,ink,n,{.5f,.5f}});
                        constexpr unsigned segments=12;
                        for(unsigned segment=0;segment<segments;++segment){
                            const float angle=glm::two_pi<float>()*float(segment)/float(segments);
                            mesh.vertices.push_back({center+Die::pipRadius*(u*std::cos(angle)+v*std::sin(angle)),
                                ink,n,{.5f,.5f}});
                        }
                        for(unsigned segment=0;segment<segments;++segment)
                            mesh.indices.insert(mesh.indices.end(),{offset,offset+1+segment,offset+1+(segment+1)%segments});
                    }
                }
                crapsDiceMeshes[value-1]=engine->addMesh(mesh.vertices,mesh.indices);
                if(crapsDiceMeshes[value-1]==INVALID_ID) {crapsSolo.reset();break;}
            }
        }
        if(crapsSoloSmoke && !crapsSolo)throw std::runtime_error("Craps solo smoke requires full original assets and dice meshes");
        if(crapsPreview)std::cout<<(crapsSolo?"Regular Craps: opted-in solo station ready.":"Regular Craps: scenery only (solo mode not enabled).")<<"\n";
        const int crapsFixtureChips=crapsSoloSmoke?holdem->localStack():0;
        const int crapsFixtureTickets=crapsSoloSmoke?holdem->soloPrizes().tickets():0;
        bool crapsFixturePassed=false;
        if(chipLooksSmoke) {
            Poker3D::ChipLookTextures authored(*engine);
            std::array<std::uint32_t,4> faces{};
            for(const auto look:Poker3D::ChipLooks::values) {
                if(!authored.ready(look)) throw std::runtime_error("Chip looks smoke found incomplete original art");
                faces[static_cast<unsigned>(look)]=authored.get(look,0)[0];
            }
            auto sorted=faces;std::sort(sorted.begin(),sorted.end());
            if(std::adjacent_find(sorted.begin(),sorted.end())!=sorted.end())
                throw std::runtime_error("Chip look names alias one runtime texture");
            auto& solo=holdem->soloPrizes();
            solo.applyRouletteTickets(25);
            if(solo.chipLooks().active!=Poker3D::ChipLooks::houseDefault ||
               !solo.equipChipLook(Poker3D::ChipLook::Heritage) ||
               solo.buyChipLook(Poker3D::ChipLook::Deco) || solo.buyChipLook(Poker3D::ChipLook::Reserve) ||
               solo.equipChipLook(Poker3D::ChipLook::Reserve) || solo.tickets()!=25 ||
               !solo.equipChipLook(Poker3D::ChipLook::Deco))
                throw std::runtime_error("Chip looks smoke failed House default / Reserve hold policy");
        }
        Poker3D::LocalWallet wallet;
        namespace RQ=Poker3D::RecoveryQuiz;
        namespace RQW=Poker3D::RecoveryQuiz::Wire;
        RQ::Authority recoveryAuthority;
        namespace RI=Poker3D::RecoveryImpossible;
        namespace RIW=RI::Wire;
        RI::LiveRoom impossibleRoom;
        RQW::SessionGate recoverySessions;
        bool recoveryProvisionAttempted=false;
        const auto provisionRecoveryHost=[&]{if(!recoveryProvisionAttempted){recoveryProvisionAttempted=true;recoveryAuthority=RQ::Authority(RQ::loadHostBank());
            std::cout<<(recoveryAuthority.available()?"Recovery V006 host provision ready.\n":"Recovery V006 host provision unavailable; quiz disabled.\n");}};
        const auto recoveryClock=[] {return static_cast<RQ::Tick>(std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now().time_since_epoch()).count());};
        struct SoloBlackjackStation {
            Poker3D::BlackjackTableUi ui;
            Poker3D::BlackjackCardVisuals cards;
            Poker3D::BlackjackWagerVisuals wagers;
            bool showCards=false;
            bool resultWagersPending=false;
            std::uint64_t actionEpoch=0,cueEpoch=0;
        };
        // Models retain many small card objects. Keep station pools off the Windows main stack.
        auto blackjackSoloStorage=std::make_unique<std::array<SoloBlackjackStation,cardTableCopies>>();
        auto& blackjackSolo=*blackjackSoloStorage;
        for(unsigned t=0;t<blackjackSolo.size();++t)
            blackjackSolo[t].cards.setDeck(Poker3D::CardDecks::forStation(Poker3D::CardDecks::Game::Blackjack,t));
        unsigned blackjackTable=0;
#ifdef POKER3D_STEAM_PLAYTEST
        auto blackjackOnlineCardStorage=std::make_unique<std::array<Poker3D::BlackjackCardVisuals,2>>();
        auto& blackjackOnlineCards=*blackjackOnlineCardStorage;
        for(unsigned t=0;t<blackjackOnlineCards.size();++t)
            blackjackOnlineCards[t].setDeck(Poker3D::CardDecks::forStation(Poker3D::CardDecks::Game::Blackjack,t));
        std::array<Poker3D::BlackjackWagerVisuals,2> blackjackOnlineWagers;
        std::array<Poker3D::BlackjackPresentation::TurnCue,2> blackjackOnlineCue;
        std::array<Poker3D::BlackjackPresentation::DeferredReceipt,2> blackjackTrackerReceipt,blackjackWagerReceipt;
#endif
        bool blackjackEWas=false, blackjackSmokePassed=false;
        int blackjackEscrowStart=0; unsigned blackjackEscrowChecks=0;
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
        bool baccaratMenu=false,baccaratBWas=false,baccaratPointer=false,baccaratMWas=false;
        bool blackjackEngaged=false,blackjackBWas=false;
        using CardLook=Poker3D::CardTableLook;
        CardLook::PeekGate blackjackPeeks,onlineCardPeeks;
        const auto peekPoint=[](glm::vec3 origin,CardLook::Peek peek,unsigned seat,unsigned hand,bool split) {
            const auto local=peek==CardLook::Peek::Dealer?Poker3D::BlackjackCards::dealerPeek():
                Poker3D::BlackjackCards::playerPeek(seat,hand,split);
            return origin+glm::vec3(local.x,local.y,local.z);
        };
        const auto aimCardSeat=[&](glm::vec3 eye,glm::vec3 aim) {
            camera.position=eye;
            const auto direction=glm::normalize(aim-eye);
            camera.yaw=glm::degrees(std::atan2(direction.z,direction.x));
            camera.pitch=glm::degrees(std::asin(direction.y));camera.updateVectors();
        };
        Poker3D::WalletHud walletHud(roomHud,wallet);
#ifdef POKER3D_SCREEN_HUD
        Poker3D::RouletteHud::View rouletteHud(*engine,casinoInterior);
#endif
#ifdef POKER3D_SCREEN_SPRITES
        auto baccaratSoloStorage=std::make_unique<std::array<std::optional<Poker3D::BaccaratGame>,cardTableCopies>>();
        auto& baccaratSolo=*baccaratSoloStorage;
        unsigned baccaratTable=0;
        if(casinoInterior && holdem && !netMode && !titleLaunch && (!frameLimit || baccaratSmoke))
            for(unsigned t=0;t<baccaratSolo.size();++t)
                baccaratSolo[t].emplace(*engine,roomHud,CasinoLayout::cardTableOrigin(0,t),baccaratSmoke,
                    Poker3D::CardDecks::forStation(Poker3D::CardDecks::Game::Baccarat,t));
#ifdef POKER3D_STEAM_PLAYTEST
        std::array<std::optional<Poker3D::BaccaratGame>,cardTableCopies> baccaratOnlineVisuals;
#endif
        bool baccaratWasE=false;
        unsigned baccaratChecks=0;
        int baccaratInitial=0,baccaratSecondInitial=0;
#endif
        const auto soloBaccaratActive=[&]() {
#ifdef POKER3D_SCREEN_SPRITES
            return baccaratSolo[baccaratTable] && baccaratSolo[baccaratTable]->active();
#else
            return false;
#endif
        };
        Poker3D::PlayerVitals vitals;
        namespace Death=Poker3D::Death;
        Death::Life death;
        Poker3D::DeathHud deathHud(*engine);
        std::optional<Death::Spawn> respawning;
        bool respawnClear=true;
        std::uint64_t soloLifeRevision=0;
        const auto avatarFixtureFloorClear=[&](glm::vec3 feet,bool seated) {
            // Main-floor clear zones only. Preserve the authored hit fallback
            // at furniture, walls, stairs, or while seated until CAL-135.
            if(!casinoInterior || seated || feet.y>.18f || feet.y<-.01f) return false;
            const auto eye=glm::vec3(feet.x,Door::eyeHeight,feet.z);
            const auto grid=glm::vec3(.20f,0,.20f);
            for(int row=-12;row<=12;++row)
                for(int col=-12;col<=12;++col) {
                    if(row*row+col*col>144) continue;
                    if(!walk.usable(eye+glm::vec3(float(col),0,float(row))*grid)) return false;
                }
            return true;
        };
        // Neutral death presentation only. Sample the same scene support used
        // by the walk controller; do not mutate the live player's controller.
        const auto queueSpecificAvatarFall=[&](Poker3D::AvatarPreview& avatar,unsigned slot,glm::vec3 feet,bool seated,const Poker3D::WalkController& controller) {
            if(!casinoInterior || seated || !std::isfinite(feet.y)) return false;
            auto probe=controller;
            const auto originEye=feet+glm::vec3(0,Door::eyeHeight,0);
            probe.eye=originEye;
            if(!probe.supportedStep(originEye)||std::abs(probe.eye.y-originEye.y)>.065f)return false;
            feet.y=probe.eye.y-Door::eyeHeight;
            const auto patch=Poker3D::AvatarArticulation::FloorPatch::sample(feet,[&](glm::vec3 point){
                probe.eye=point+glm::vec3(0,Door::eyeHeight,0);
                const auto eye=probe.eye;
                return probe.supportedStep(eye)&&std::abs(probe.eye.y-eye.y)<=.035f;
            });
            if(!patch.contains(feet))return false;
            avatar.requestFloorFall(slot,patch);
            return true;
        };
        const auto queueAvatarFall=[&](unsigned slot,glm::vec3 feet,bool seated){return queueSpecificAvatarFall(avatars,slot,feet,seated,walk);};
        if(holdem)holdem->setPatronLifePresentation([&](const Poker3D::NpcPractice::Patron& p,bool dead){
            if(dead)queueAvatarFall(p.stool,p.feet,false);
            else avatars.clearFloorFall(p.stool);
        });
        // Explicit local developer fixture controls; no production combat input.
        const bool npcLifeDev=std::getenv("POKER3D_NPC_LIFECYCLE_DEV") && !netMode && !titleLaunch;
        std::array<bool,4> npcLifeEdges{};
        // Generic actor-scoped receiver for authority-issued health state.
        // Human event producers remain unchanged; patrons use stable IDs
        // rather than Steam player slots or render indices.
        namespace AW=Poker3D::ActorWorld;
        namespace AH=Poker3D::ActorHealth;
        AW::Registry actorRegistry;
        std::uint64_t localActorLife=1,localActorHealthRevision=0;
        const auto refreshActorRegistry=[&](bool seated=false,float crouchAmount=0.f) {
            actorRegistry.clear();
            const auto feet=walk.eye-glm::vec3(0,Door::eyeHeight,0);
            const auto scene=!casinoInterior?AW::Scene::Practice:
                casinoTravel && doorTravel.scene()==Entrance::Scene::Exterior?AW::Scene::Exterior:AW::Scene::Interior;
            const auto guide=Poker3D::PlayerColliderDebug::sample(!death.active(),feet,crouchAmount,seated,true);
            if(!actorRegistry.add({{AH::Domain::LocalPlayer,1,localActorLife},1,localActorHealthRevision,
                                  AW::Authority::LocalRoom,scene,feet,guide,!death.active()}))return false;
            return !holdem || holdem->practicePatrons().registerActors(actorRegistry);
        };
        const auto receiveActorHealth=[&](const AH::Event& event,Death::Cause cause=Death::Cause::Other) {
            const auto receive=[&](const AH::Event& accepted) {
                return AH::dispatch(accepted,[&](const AH::Event& local){
                vitals.syncHealth(local.health);
                localActorHealthRevision=local.revision;
                if(local.health==0.f && death.begin(local.revision,cause)) {
                    respawnClear=true;return AH::Result::Died;
                }
                return AH::Result::Updated;
            },[&](const AH::Event& patron){
                return holdem && !netMode ? holdem->receivePatronHealth(patron):AH::Result::Rejected;
                });
            };
            // Do not reinterpret legacy Steam peer slot/revision semantics.
            // Only the real offline actor roster uses current-life registry routing.
            if(netMode || titleLaunch || !holdem || !holdem->practicePatrons().enabled()) {
                return event.actor.domain==AH::Domain::LocalPlayer?receive(event):AH::Result::Rejected;
            }
            if(!refreshActorRegistry())return AH::Result::Rejected;
            return actorRegistry.route(event,receive);
        };
        const auto observeHealth=[&](unsigned hp,std::uint64_t revision,Death::Cause cause) {
            receiveActorHealth({{AH::Domain::LocalPlayer,1,localActorLife},revision,static_cast<float>(hp)},cause);
        };
        Poker3D::PartyEffects partyFx(*engine);
        std::size_t fxSceneBefore=0;
        std::uint64_t fxSerial=0;
        bool fxPass=false;
        if(casinoTravelSmoke) { vitals.damage(23.f); for(int i=0;i<40;++i) vitals.step(.1f,true,true,true,true); }
        Poker3D::PlayerVitalsHud vitalsHud(*engine);
        Poker3D::CashierMenu cashier(*engine);
        std::optional<Poker3D::CashierAccess::Site> cashierOpenSite;
        unsigned cashierFixtureCalls=0;
        int cashierFixtureLots=0;
        Poker3D::PrizeBoothMenu prizeBooth(*engine);
        Poker3D::JukeboxMenu jukebox(*engine,casinoInterior);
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
                const auto offset=Stations::approach(true,kind,side,kind==Stations::Prize?1.48f:1.8f)-p.floorOrigin;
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
            const std::array<Poker3D::LocalMusic::Track,2> demo{{{"Silent one",{},"silent-one"},{"Silent two",{},"silent-two"}}};
            const auto pointJukebox=[&](unsigned source){
                const auto& station=jukeboxStations[source];
                camera.position=station.prop.floorOrigin+glm::vec3(
                    1.6f*std::sin(station.yaw),1.464f,1.6f*std::cos(station.yaw));
                const auto d=glm::normalize(station.prop.center()-camera.position);
                camera.yaw=glm::degrees(std::atan2(d.z,d.x));camera.pitch=glm::degrees(std::asin(d.y));
                camera.updateVectors();
            };
            Poker3D::JukeboxRoom::Guest jukeboxGuest;
            if(jukebox.sourceCount()!=5 || JukeStations::layout(false).size()!=1)
                throw std::runtime_error("Unexpected casino or starter jukebox count");
            for(unsigned source=0;source<jukebox.sourceCount();++source) {
                pointJukebox(source);
                const auto music=[&](Input in,bool interact=false) {
                    const auto aim=JukeStations::aim(jukeboxStations,camera.position,camera.forward,camera.position);
                    const Poker3D::JukeboxMenu::HiddenInput test{in,demo};
                    const bool active=jukebox.tick(native,true,aim==source,interact,aim.value_or(0),&test);
                    // Draw each room panel once on opening and once with an
                    // accepted selection; do not render every hidden key edge.
                    if(interact || in.confirm) draw();
                    return active;
                };
                const auto before=jukebox.roomState(source).revision;
                if(!music({},true)||!jukebox.active()) throw std::runtime_error("Jukebox did not open for "+
                    std::string(jukeboxStations[source].name));
                if(source%2) {music(Input{.next=true});music({});}
                music(Input{.confirm=true});
                const auto state=jukebox.roomState(source);
                if(state.source!=jukeboxStations[source].wireSource || state.id!=demo[source%2].id || state.revision<=before ||
                    JukeStations::acceptState(jukeboxGuest,jukeboxStations,Poker3D::JukeboxRoom::encode(state))!=source)
                    throw std::runtime_error("Jukebox selected wrong source or did not publish action");
                music(Input{.back=true});music({});music({});
                if(jukebox.active()) throw std::runtime_error("Jukebox did not close");
            }
            for(unsigned source=0;source<jukebox.sourceCount();++source)
                if(jukebox.roomState(source).id!=demo[source%2].id ||
                   jukeboxGuest.state(jukeboxStations[source].wireSource).id!=demo[source%2].id)
                    throw std::runtime_error("Jukebox selection replaced another source");
            std::cout<<"Room station menus PASS: both prize buys with one wallet; "<<jukebox.sourceCount()
                <<" independent jukeboxes on wire with silent fixture; "<<draws<<" Vulkan draws.\\n";
            capturedLook.detach();
            zoomInput.detach();
            engine->destroy();
            window.destroy();
            return 0;
        }
#ifdef POKER3D_STEAM_PLAYTEST
        std::array<std::array<std::uint32_t,Poker3D::JukeboxRoom::sources>,Poker3D::Net::capacity> sentJukeboxRevisions{};
#endif
        Poker3D::InventoryMenu inventory(*engine);
        Poker3D::InventoryReference pokerResultOverlay(*engine,"poker.result.overlay.");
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
        const auto resetHeldModelCache=[](ItemVisual& item) {
            if(item.object) item.object->destroy();
            if(item.trim) item.trim->destroy();
            item={};
        };
        std::array<Poker3D::CosmeticProps::Clock::time_point,Poker3D::Net::capacity> houseAccentStarted{};
        struct OrdinaryAccent {Poker3D::PrizeKind kind=Poker3D::PrizeKind::Count;Poker3D::CosmeticProps::Clock::time_point at{};};
        std::array<OrdinaryAccent,Poker3D::Net::capacity> ordinaryAccent{};
        const auto playOrdinaryAccent=[&](unsigned slot,Poker3D::PrizeKind kind) {
            if(slot<ordinaryAccent.size()) ordinaryAccent[slot]={kind,Poker3D::CosmeticProps::Clock::now()};
        };
        const auto hammerHeadScale=[&](unsigned slot) {
            if(slot>=ordinaryAccent.size() || avatars.propThrowActive(slot)) return 0.f;
            const auto& cue=ordinaryAccent[slot];
            if(cue.kind!=Poker3D::PrizeKind::Hammer || cue.at==Poker3D::CosmeticProps::Clock::time_point{}) return 0.f;
            const float age=std::chrono::duration<float>(Poker3D::CosmeticProps::Clock::now()-cue.at).count();
            return (age>=0.f && age<.23f)?std::max(0.f,std::sin(3.14159265f*age/.23f)):0.f;
        };
        const auto ordinaryItemPose=[&](glm::mat4 palm,unsigned slot,Poker3D::PrizeKind kind) {
            if(slot>=ordinaryAccent.size() || avatars.propThrowActive(slot)) return palm;
            if(kind==Poker3D::PrizeKind::Pistol) {
                palm=Poker3D::HeldPropPresentation::uprightPalm(palm,avatars.heldItemFacing(slot));
                return Poker3D::CosmeticProps::heldAccent(palm,houseAccentStarted[slot]);
            }
            const auto& cue=ordinaryAccent[slot];
            if(cue.kind!=kind || cue.at==Poker3D::CosmeticProps::Clock::time_point{}) return palm;
            const float age=std::chrono::duration<float>(Poker3D::CosmeticProps::Clock::now()-cue.at).count();
            if(kind==Poker3D::PrizeKind::OrangeToy && age>=0.f && age<.86f) {
                const float phase=age/.86f;
                const float weight=std::sin(3.14159265f*phase);
                palm=glm::translate(palm,{-.028f*weight,.058f*weight,.014f*weight});
                return glm::rotate(palm,.68f*weight,{0.f,1.f,0.f});
            }
            if(kind==Poker3D::PrizeKind::Hammer && age>=0.f && age<.23f) {
                const float w=std::sin(3.14159265f*age/.23f);
                return glm::rotate(palm,-.35f*w,{0.f,0.f,1.f});
            }
            if(kind==Poker3D::PrizeKind::Chicken && age>=0.f && age<.44f) {
                const float t=age/.44f, weight=std::sin(3.14159265f*t);
                return glm::rotate(palm,.34f*weight*std::sin(t*9.f),{0.f,0.f,1.f});
            }
            if(kind==Poker3D::PrizeKind::RubberDuck && age>=0.f && age<.20f) {
                const float weight=std::sin(3.14159265f*age/.20f);
                return glm::scale(palm,{1.f+.08f*weight,1.f-.17f*weight,1.f+.05f*weight});
            }
            return palm;
        };
        const auto audioPoint=[](glm::vec3 p){return Poker3D::ItemAudio::Point{p.x,p.y,p.z};};
        const auto ballThump=[&](glm::vec3 at,float strength) {
            Poker3D::playItemEffect("large-ball-thump",Poker3D::ItemAudio::gains(
                audioPoint(walk.eye),audioPoint(at),glm::radians(camera.yaw),.67f*strength));
        };
        const auto playCushionCue=[&](glm::vec3 at) {
            Poker3D::playItemEffect("cushion-pfft",Poker3D::ItemAudio::gains(
                audioPoint(walk.eye),audioPoint(at),glm::radians(camera.yaw),.52f));
            if(glm::distance(walk.eye,at)<3.f) showPrizeGag();
        };
        const auto popConfetti=[&](glm::vec3 at) {
            partyFx.confetti(at);
            Poker3D::playItemEffect("confetti-pop",Poker3D::ItemAudio::gains(
                audioPoint(walk.eye),audioPoint(at),glm::radians(camera.yaw),.53f));
        };
        const auto playSqueakyToy=[&](unsigned slot,Poker3D::PrizeKind kind,glm::vec3 at) {
            playOrdinaryAccent(slot,kind);
            Poker3D::playItemEffect(kind==Poker3D::PrizeKind::Hammer?"hammer-bonk":"chicken-squawk",
                Poker3D::ItemAudio::gains(audioPoint(walk.eye),audioPoint(at),glm::radians(camera.yaw),.59f));
        };
        const auto playPistolPop=[&](glm::vec3 source) {
            constexpr float level=.62f;
            Poker3D::playItemEffect("pistol-pop",Poker3D::ItemAudio::gains(
                audioPoint(walk.eye),audioPoint(source),glm::radians(camera.yaw),level));
        };
        const auto houseVisualFx=[&](unsigned slot,glm::vec3 fallback) {
            if(!avatars.heldPoseVisible(slot)) return fallback;
            const auto* prop=Poker3D::PrizeModels::find("pistol");
            if(!prop) return fallback;
            const auto socket=ordinaryItemPose(avatars.heldItemSocket(slot),slot,Poker3D::PrizeKind::Pistol);
            const auto model=Poker3D::HeldPropPresentation::modelAtPalm(socket,prop->grip);
            return Poker3D::HeldPropPresentation::sameVisualOr(Poker3D::HeldPropPresentation::frontPoint(model),fallback);
        };
        const auto currentItemScene=[&] {
            return !casinoTravel?Poker3D::Net::PoseScene::Legacy:
                doorTravel.scene()==Entrance::Scene::Exterior?Poker3D::Net::PoseScene::Exterior:Poker3D::Net::PoseScene::Interior;
        };
        const auto playHeldDuck=[&](glm::vec3 grip,glm::vec3 fallback) {
            const auto source=Poker3D::ItemAudio::anchor(audioPoint(grip),audioPoint(fallback));
            Poker3D::playItemEffect("duck-squeak",Poker3D::ItemAudio::gains(
                audioPoint(walk.eye),source,glm::radians(camera.yaw),Poker3D::ItemAudio::duckGain));
        };
#ifdef POKER3D_STEAM_PLAYTEST
        Poker3D::OnlineItemRoom onlineItems;
        onlineItems.setPropReleaseSocket([&](unsigned slot){return avatars.propReleaseSocket(slot);});
        glm::vec2 pendingDuckShove{};
        std::array<ItemVisual,Poker3D::SoloWorldItems::capacity> replicatedItems;
        std::array<ItemVisual,Poker3D::Net::capacity> remoteHeldItems;
        const auto onlineItemCue=[&](const Poker3D::RoomItemWire::Event& event) {
            using Effect=Poker3D::RoomItemWire::Effect;
            if(event.effect==Effect::CushionCue) {
                if(currentItemScene()==event.scene) playCushionCue({event.point[0],event.point[1],event.point[2]});
            } else if(event.effect==Effect::BallLand) {
                if(currentItemScene()==event.scene) ballThump({event.point[0],event.point[1],event.point[2]},event.hp*.01f);
            } else if(event.effect==Effect::PistolFx || event.effect==Effect::GrenadeFx || event.effect==Effect::NoveltyFx) {
                const auto scene=casinoTravel ?
                    (doorTravel.scene()==Entrance::Scene::Interior?Poker3D::Net::PoseScene::Interior:Poker3D::Net::PoseScene::Exterior):
                    Poker3D::Net::PoseScene::Legacy;
                if(scene!=event.scene) return;
                const glm::vec3 at(event.point[0],event.point[1],event.point[2]);
                if(event.effect==Effect::PistolFx) {
                    houseAccentStarted[event.actor]=Poker3D::CosmeticProps::Clock::now();
                    partyFx.muzzle(houseVisualFx(event.actor,at));
                    playPistolPop(at); // Host-confirmed once; never also predict on the shooter.
                }
                else if(event.effect==Effect::GrenadeFx) partyFx.explosion(at);
                else if(event.item.kind==Poker3D::PrizeKind::Confetti) popConfetti(at);
                else if(event.item.kind==Poker3D::PrizeKind::OrangeToy) playOrdinaryAccent(event.actor,event.item.kind);
                else if(event.item.kind==Poker3D::PrizeKind::SprayCan) partyFx.puff(at);
                else if(event.item.kind==Poker3D::PrizeKind::Hammer || event.item.kind==Poker3D::PrizeKind::Chicken)
                    playSqueakyToy(event.actor,event.item.kind,at);
                else showPrizeGag();
            } else if(event.effect==Effect::PropWindup || event.effect==Effect::PropCancel || event.effect==Effect::Throw) {
                const bool sat=steamRoom && (steamRoom->seatTagFor(event.actor)<Poker3D::TableSeatWire::noSeat ||
                    (event.actor<steamRoom->poses().size() && steamRoom->poses()[event.actor].motion==
                        static_cast<uint8_t>(Poker3D::Motion::Sit)));
                if(event.effect==Effect::PropWindup) avatars.beginPropThrow(event.actor,sat);
                else if(event.effect==Effect::PropCancel) avatars.finishPropThrow(event.actor,false);
                else if(event.item.kind==Poker3D::PrizeKind::Grenade) avatars.playItemThrow(event.actor,sat);
                else if(avatars.propThrowActive(event.actor)) avatars.finishPropThrow(event.actor,true);
            }
            else if(event.effect==Effect::PartyHit && steamRoom && event.actor<Poker3D::Net::capacity) {
                const auto& target=steamRoom->poses()[event.actor];
                if(event.actor==localSlot) observeHealth(event.hp,event.stamp.revision,
                    event.item.kind==Poker3D::PrizeKind::Pistol?Death::Cause::Pistol:Death::Cause::Grenade);
                if(target.scene!=Poker3D::Net::PoseScene::Exterior) {
                    const bool downWhileSeated=target.motion==static_cast<unsigned>(Poker3D::Motion::Sit);
                    avatars.playItemHit(event.actor,downWhileSeated);
                    if(event.hp==0) queueAvatarFall(event.actor,{target.x,target.y,target.z},downWhileSeated);

                    roomHud.set("party.toys","Player "+std::to_string(event.actor+1)+" HP: "+std::to_string(event.hp),
                                Caldera::Engine::HudAnchor::BottomLeft,24.f,-150.f);
                }
            }
            else if(event.effect==Effect::Respawn) {
                avatars.clearFloorFall(event.actor);
                if(event.actor<remoteHeldItems.size() && event.actor!=localSlot) {
                    avatars.resetHeldPresentationAfterRespawn(event.actor);
                    resetHeldModelCache(remoteHeldItems[event.actor]);
                }
                if(event.actor==localSlot && death.finish(event.item.id))
                    respawning=Death::Spawn{{event.point[0],event.point[1],event.point[2]},
                        event.scene==Poker3D::Net::PoseScene::Interior};
            } else if(event.effect==Effect::RespawnDenied && event.actor==localSlot && death.token==event.item.id) {
                death.pending=false;respawnClear=false;
            }
            else if(event.effect==Effect::DuckSqueak && steamRoom && event.actor<Poker3D::Net::capacity) {
                // Accepted online actions play only through this host-authoritative
                // event; the initiating client does not preview them locally.
                if(event.actor==localSlot) {
                    playOrdinaryAccent(event.actor,Poker3D::PrizeKind::RubberDuck);
                    playHeldDuck(glm::vec3(avatars.hostHeldItemSocket()[3]),walk.eye-glm::vec3(0,.35f,0));
                }
                else {
                    const auto& pose=steamRoom->poses()[event.actor];
                    const auto scene=currentItemScene();
                    if(Poker3D::ItemAudio::sameScene(pose.active,pose.scene==scene)) {
                        playOrdinaryAccent(event.actor,Poker3D::PrizeKind::RubberDuck);
                        playHeldDuck(glm::vec3(avatars.heldItemSocket(event.actor)[3]),{pose.x,pose.y+1.12f,pose.z});
                    }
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
        worldItems.setPickupBoxes(itemVisibilityBoxes);
        worldItems.setSecureServiceFixtures(casinoInterior&&!tableLab);
        if(prizePackSmoke) {
            unsigned cleanPrizeModels=0;
            for(const auto& authored:Poker3D::PrizeModels::entries)
                if(std::string_view(authored.path).starts_with("assets/models/prize-items/")) ++cleanPrizeModels;
            if(cleanPrizeModels!=22) throw std::runtime_error("Missing approved Prize v006 model mapping.");
            std::cout<<"Prize v006 clean paths PASS: 22 stable item mappings, preserved atlas and deliberate starter fallback.\n";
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
            using PS=Poker3D::PrizeSession;
            namespace PC=Poker3D::PrizeCatalog;
            for(const auto kind:{Poker3D::PrizeKind::FartPack,Poker3D::PrizeKind::TigerPack,Poker3D::PrizeKind::CrackBlowPack}) {
                PS props(3);
                int budget=20;
                const auto sku=PC::sku(kind), single=PC::sku(PC::accessory(kind));
                if(props.purchase(1,{1,sku},budget,true)!=Poker3D::PrizeResult::Applied || !props.selectSlot(1,0) ||
                   !props.unpackHeld(1) || !props.unpackHeld(1))
                    throw std::runtime_error("Novelty pack fixture purchase or extraction failed.");
                const auto box=props.describe(1,{PS::Region::Hotbar,0});
                const auto first=props.describe(1,{PS::Region::Hotbar,1});
                const auto second=props.describe(1,{PS::Region::Hotbar,2});
                if(!box || box->sku!=sku || box->packRemaining!=8 || !first || !second ||
                   first->sku!=single || second->sku!=single || first->id==second->id ||
                   first->id==box->id || second->id==box->id)
                    throw std::runtime_error("Novelty pack fixture changed identity or failed to create separate accessories.");
                if(!worldItems.throwHeld(props,1,{0.f,1.4f,2.f},{0.f,0.f,-1.f},halfWidth,halfDepth,itemMesh) ||
                   !worldItems.items()[0] || !worldItems.items()[0]->visual.hasModel() ||
                   worldItems.items()[0]->transfer.packRemaining!=8)
                    throw std::runtime_error("Partially used novelty pack did not retain its count as an authored world prop.");
                if(worldItems.pickup(0,props,2)!=Poker3D::SoloWorldItems::Pickup::Applied ||
                   props.describe(2,{PS::Region::Hotbar,0})->id!=box->id || !props.selectSlot(2,0) ||
                   !props.unpackHeld(2) || props.describe(2,{PS::Region::Hotbar,0})->packRemaining!=7)
                    throw std::runtime_error("Novelty pack pickup did not transfer its exact remainder.");
                const auto accessory=props.describe(2,{PS::Region::Hotbar,1});
                if(!accessory || accessory->sku!=single || !props.selectSlot(2,1) ||
                   !worldItems.throwHeld(props,2,{0.f,1.4f,2.f},{0.f,0.f,-1.f},halfWidth,halfDepth,itemMesh) ||
                   !worldItems.items()[0] || !worldItems.items()[0]->visual.hasModel() ||
                   worldItems.items()[0]->transfer.id!=accessory->id)
                    throw std::runtime_error("Extracted novelty accessory did not use the authored world model.");
                engine->draw();
                worldItems.clear();
            }
            std::cout<<"Novelty packs native PASS: all three authored packs and accessories, extraction, partial throw, new-owner pickup and exact remaining count.\n";
        }
        if(prizeOverflowSmoke) {
            const auto originalCamera=camera;
            using Input=Caldera::Engine::InteractionMenu::Input;
            using PR=Poker3D::PrizeResult;
            using Session=Poker3D::PrizeSession;
            Poker3D::SoloPrizes store;
            constexpr auto buyer=Poker3D::SoloPrizes::localPlayer,collector=buyer+1;
            store.applyRouletteTickets(100);
            auto& authority=store.itemAuthority();
            for(unsigned i=1;i<Session::slotCount+Session::backpackCount;++i)
                if(!authority.grantItem(buyer,"test-cube")) throw std::runtime_error("Could not fill buyer inventory.");
            const auto before=engine->getSceneObjectCount();
            for(unsigned side=0;side<Stations::copies;++side) {
                const auto booth=Stations::prop(true,Stations::Prize,side).center();
                const auto pad=Stations::prizeDropPad(booth);
                if(!pad || !CasinoLayout::permitsFeet(pad->mouth))
                    throw std::runtime_error("Prize ejection pad is blocked.");
                camera.position=Stations::approach(true,Stations::Prize,side,1.48f);
                const auto direction=glm::normalize(pad->mouth-camera.position);
                camera.yaw=glm::degrees(std::atan2(direction.z,direction.x));
                camera.pitch=glm::degrees(std::asin(direction.y));
                camera.updateVectors();
                unsigned attempts=0;
                const auto drop=[&](auto transfer){++attempts;return worldItems.dropPurchased(transfer,booth,itemMesh);};
                const auto press=[&](Input input={},bool open=false) {
                    prizeBooth.tick(native,&store,true,true,open,&input,{},drop);
                };
                ensureItemMesh();
                press({},true);
                for(unsigned i=0;i<6;++i) {press(Input{.next=true});press();}
                press(Input{.confirm=true});press(Input{.confirm=true});
                const auto start=worldItems.bounds(0);
                if(!start || attempts!=1 || store.tickets()!=100-3*int(side+1) ||
                   !worldItems.items()[0]->visual.hasModel() || !worldItems.items()[0]->transfer.boothDrop())
                    throw std::runtime_error("Full inventory booth purchase did not deliver one modeled drop.");
                press(Input{.back=true});press();press();
                for(unsigned i=0;i<65;++i) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(12));
                    glfwPollEvents();engine->update(false);engine->draw();
                }
                const auto landed=worldItems.bounds(0);
                if(!landed || glm::dot(landed->center-start->center,pad->direction)<.12f ||
                   landed->center.y>.45f || landed->center.y<-.02f)
                    throw std::runtime_error("Prize did not travel outward and land on the floor.");
                if(worldItems.pickup(0,authority,buyer)!=Poker3D::SoloWorldItems::Pickup::BackpackFull ||
                   worldItems.pickup(0,authority,collector)!=Poker3D::SoloWorldItems::Pickup::Applied ||
                   worldItems.items()[0] || engine->getSceneObjectCount()!=before)
                    throw std::runtime_error("Prize drop did not transfer once to a free inventory.");
            }
            const int beforeFail=store.tickets();
            if(store.buy({99,"rubber-duck"},true,[](auto){return false;})!=PR::InventoryFull ||
               store.tickets()!=beforeFail) throw std::runtime_error("Failed overflow charged Tickets.");
            camera=originalCamera;
            std::cout<<"Prize overflow PASS: real full-inventory menu purchases at both booths, outward physics, floor landing, one debit and third-party pickup.\n";
        }
        constexpr auto hammerHandleFile="assets/models/prize-prop-pack/squeaky-hammer-held-handle.glb";
        constexpr auto hammerHeadFile="assets/models/prize-prop-pack/squeaky-hammer-held-head.glb";
        uint32_t hammerHandleModel=INVALID_ID,hammerHeadModel=INVALID_ID;
        bool hammerAttempted=false;
        const auto presentItem=[&](ItemVisual& visual,PrizeKind kind,const glm::mat4& socket,bool held,float squash=0.f) {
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
                if(held && kind==PrizeKind::Hammer) {
                    if(!hammerAttempted) {
                        hammerAttempted=true;
                        hammerHandleModel=engine->loadModel(hammerHandleFile);
                        hammerHeadModel=engine->loadModel(hammerHeadFile);
                    }
                    if(hammerHandleModel!=INVALID_ID && hammerHeadModel!=INVALID_ID) {
                        visual.object.emplace(engine->addModel(hammerHandleModel,glm::vec3(0.f)));
                        visual.trim.emplace(engine->addModel(hammerHeadModel,glm::vec3(0.f)));
                        if(!visual.object->hasModel() || !visual.trim->hasModel()) {
                            visual.object->destroy();visual.trim->destroy();
                            visual.object.reset();visual.trim.reset();
                        }
                    }
                }
                if(!visual.object && model!=INVALID_ID) visual.object.emplace(engine->addModel(model,glm::vec3(0.f)));
                if(!visual.object) {ensureItemMesh();visual.object.emplace(engine->addObject(itemMesh));}
                if(!visual.object->isRenderable()) {
                    visual.object->destroy();ensureItemMesh();visual.object.emplace(engine->addObject(itemMesh));
                }
                if(kind==PrizeKind::Cigar && visual.object->hasModel()) {
                    const auto trim=prizeModel(Poker3D::PrizeCatalog::trim(kind));
                    if(trim!=INVALID_ID) visual.trim.emplace(engine->addModel(trim,glm::vec3(0.f)));
                }
                visual.kind=kind;
            }
            const auto placement=spec && held && visual.object->hasModel() ? Poker3D::HeldPropPresentation::modelAtPalm(socket,spec->grip) : socket;
            visual.object->setModelMatrix(placement);
            if(visual.trim && kind==PrizeKind::Hammer) {
                // Anchor the molded head to the original stem contact line.
                const glm::vec3 base{0,.0515f,0};
                auto head=glm::translate(placement,base);
                head=glm::scale(head,{1.f+.10f*squash,1.f-.24f*squash,1.f+.08f*squash});
                visual.trim->setModelMatrix(glm::translate(head,-base));
            } else if(visual.trim) visual.trim->setModelMatrix(glm::translate(placement,{.033f,0.f,0.f}));
        };
#ifdef POKER3D_STEAM_PLAYTEST
        const auto drawRemoteHeldItems=[&](const Poker3D::Net::Room* poses) {
            for(unsigned slot=0;slot<remoteHeldItems.size();++slot) {
                const auto visual=Poker3D::Net::remoteEquipped(poses,slot,localSlot);
                const auto kind=!avatars.heldPresentationReady(slot) || avatars.propReleased(slot)?
                    PrizeKind::Count:Poker3D::Net::kindFor(visual);
                const auto& palm=avatars.heldItemSocket(slot);
                presentItem(remoteHeldItems[slot],kind,ordinaryItemPose(palm,slot,kind),true,hammerHeadScale(slot));
            }
        };
        const auto drawReplicatedItems=[&](bool show) {
            std::size_t used=0;
            if(show) onlineItems.visitWorld([&](const auto& item) {
                if(used>=replicatedItems.size() || (item.scene==Poker3D::Net::PoseScene::Exterior)!=
                     (currentItemScene()==Poker3D::Net::PoseScene::Exterior)) return;
                presentItem(replicatedItems[used++],item.item.kind,
                    glm::translate(glm::mat4(1.f),{item.x,item.y,item.z}),false);
            });
            for(;used<replicatedItems.size();++used)
                presentItem(replicatedItems[used],PrizeKind::Count,glm::mat4(1.f),false);
        };
#endif
        const auto drawHeldInventory=[&](bool show) {
            show=show && avatars.heldPresentationReady(localSlot);
            const auto* item=show && holdem ? holdem->soloPrizes().inventory().held(Poker3D::SoloPrizes::localPlayer):nullptr;
#ifdef POKER3D_STEAM_PLAYTEST
            if(show && !holdem) item=onlineItems.held(0);
#endif
            const auto kind=item?Poker3D::PrizeCatalog::kind(item->sku):PrizeKind::Count;
            const auto& palm=avatars.hostHeldItemSocket();
            presentItem(heldItem,kind,ordinaryItemPose(palm,localSlot,kind),true,hammerHeadScale(localSlot));
        };
        if(prizePackSmoke) {
            ItemVisual split;
            const auto palm=glm::translate(glm::mat4(1.f),{0.f,1.1f,0.f});
            presentItem(split,PrizeKind::Hammer,palm,true,0.f);
            if(!split.object || !split.object->hasModel() || !split.trim || !split.trim->hasModel())
                throw std::runtime_error("Held hammer did not load both authored mesh partitions.");
            const auto handle=split.object->getModelMatrix(), head=split.trim->getModelMatrix();
            presentItem(split,PrizeKind::Hammer,palm,true,1.f);
            const auto squeezed=split.trim->getModelMatrix();
            const glm::vec4 anchor{0,.0515f,0,1};
            if(handle!=split.object->getModelMatrix() || glm::distance(head*anchor,squeezed*anchor)>.0001f ||
               std::abs(glm::length(glm::vec3(squeezed[1]))-.76f)>.0001f)
                throw std::runtime_error("Hammer squash moved its handle or separated its contact point.");
            engine->draw();
            split.object->destroy();split.trim->destroy();
            std::cout<<"Held hammer native PASS: authored handle unchanged, attached head compresses 24 percent, both render.\n";
        }
        if(throwReleaseSmoke) {
            {
                using Cushion=Poker3D::CushionSeats;
                Poker3D::PrizeSession items(3);
                ensureItemMesh();
                const auto id=items.grantItem(1,"novelty-whoopee-cushion-burgundy");
                const auto anchor=tableLayouts[0].seat(0).anchor;
                const Cushion::Seat seat{{Cushion::Game::Poker,0,0},anchor+glm::vec3(0,.508f,0),false};
                const auto feet=anchor+glm::vec3(0,0,.95f), eye=feet+glm::vec3(0,1.464f,0);
                const auto aimed=Cushion::aim(std::array{seat},feet,eye,glm::normalize(seat.top-eye));
                if(!id || !items.selectSlot(1,0) || !aimed || !worldItems.seatCushion(items,1,*aimed,feet,itemMesh) ||
                   items.held(1) || !worldItems.items()[0]->visual.hasModel() || worldItems.items()[0]->body!=INVALID_ID ||
                   glm::distance(worldItems.bounds(0)->center,seat.top)>.005f)
                    throw std::runtime_error("Poker cushion placement failed to anchor authored prop.");
                unsigned played=0;
                const auto cue=[&](auto,glm::vec3 at){if(at==seat.top) ++played;};
                worldItems.observeCushion(seat.key,true,cue);
                worldItems.observeCushion(seat.key,true,cue);
                engine->draw();
                if(played!=1 || worldItems.pickup(0,items,2)!=Poker3D::SoloWorldItems::Pickup::Missing)
                    throw std::runtime_error("Poker cushion occupancy behavior failed.");
                worldItems.observeCushion(seat.key,false,cue);
                if(worldItems.pickup(0,items,2)!=Poker3D::SoloWorldItems::Pickup::Applied ||
                   items.hotbarId(2,0)!=id || worldItems.items()[0])
                    throw std::runtime_error("Poker cushion retrieval failed.");
                std::cout<<"Poker cushion PASS: authored static seat prop drawn, single cue on occupancy, retrieval after stand.\n";
                if(casinoInterior) {
                    const auto rouletteAnchor=Roulette::localToWorld(rouletteSeats[1],1);
                    const Cushion::Seat rseat{{Cushion::Game::Roulette,1,1},
                        rouletteAnchor+glm::vec3(0,.859f*Poker3D::RouletteSeatPose::stoolVerticalScale,0),false};
                    const auto rfeet=rouletteAnchor+glm::vec3(0,0,.80f), reye=rfeet+glm::vec3(0,1.464f,0);
                    const auto aimedRoulette=Cushion::aim(std::array{seat,rseat},rfeet,reye,glm::normalize(rseat.top-reye));
                    if(!aimedRoulette || aimedRoulette->key!=rseat.key || !items.selectSlot(2,0) ||
                       !worldItems.seatCushion(items,2,*aimedRoulette,rfeet,itemMesh) ||
                       std::abs(worldItems.bounds(0)->center.y-rseat.top.y)>.005f)
                        throw std::runtime_error("Second roulette cushion failed to anchor or use its leather seat height.");
                    worldItems.observeCushion(seat.key,true,cue);
                    const auto received=[&](auto,glm::vec3 at){if(at==rseat.top) ++played;};
                    worldItems.observeCushion(rseat.key,true,received);
                    worldItems.observeCushion(rseat.key,true,received);
                    engine->draw();
                    if(played!=2 || worldItems.pickup(0,items,1)!=Poker3D::SoloWorldItems::Pickup::Missing)
                        throw std::runtime_error("Roulette cushion key isolation or occupied pickup failed.");
                    worldItems.observeCushion(rseat.key,false,received);
                    if(worldItems.pickup(0,items,1)!=Poker3D::SoloWorldItems::Pickup::Applied || items.hotbarId(1,0)!=id)
                        throw std::runtime_error("Roulette cushion did not return to inventory after stand.");
                    std::cout<<"Roulette cushion PASS: second table, measured cushion height, poker key isolation, once-only cue and retrieval.\n";
                }
            }
            if(rouletteCushionSmoke) {worldItems.clear();window.destroy();return 0;}
            Poker3D::PrizeSession example(3);
            if(!example.grantStarter(1) || !example.selectSlot(1,0))
                throw std::runtime_error("Outdoor item fixture could not acquire the starter cube.");
            const auto eye=Door::outsideEye(Entrance::authoredExterior.spawn);
            const auto grip=glm::translate(glm::mat4(1.f),eye-glm::vec3(0.f,.19f,0.f));
            ensureItemMesh();
            if(!worldItems.throwFromGrip(example,1,grip,{1.f,0.f,0.f},halfWidth,halfDepth,itemMesh,Poker3D::Net::PoseScene::Exterior))
                throw std::runtime_error("Outdoor throw rejected a supported launch.");
            const auto atRelease=worldItems.bounds(0);
            for(int i=0;i<420;++i) worldItems.advanceExterior(1.f/60.f);
            const auto rest=worldItems.bounds(0);
            if(!atRelease || !rest || glm::distance(atRelease->center,rest->center)<.50f ||
               std::abs(rest->center.y-Door::outsideGround(rest->center)-Poker3D::SoloWorldItems::half)>.01f)
                throw std::runtime_error("Outdoor item did not move and land on authored support.");
            const auto near=rest->center-glm::vec3(.3f,0.f,0.f);
            if(worldItems.aim(near,{1.f,0.f,0.f},near,Poker3D::Net::PoseScene::Interior) ||
               worldItems.aim(near,{1.f,0.f,0.f},near,Poker3D::Net::PoseScene::Exterior)!=0 ||
               worldItems.pickup(0,example,1)!=Poker3D::SoloWorldItems::Pickup::Applied || !example.held(1))
                throw std::runtime_error("Outdoor pickup scene and ownership check failed.");
            std::cout<<"Outdoor item PASS: real authored ground, launch and landing, scene-safe aim and recovery.\n";
            const auto testBall=[&](std::string_view sku,float radius) {
                Poker3D::PrizeSession b(3);
                int tickets=100;
                if(!b.grantStarter(1) || b.purchase(1,{1,sku},tickets,true)!=Poker3D::PrizeResult::Applied || !b.selectSlot(1,1))
                    throw std::runtime_error("Ball fixture prize acquisition failed.");
                if(!worldItems.throwFromGrip(b,1,grip,{1.f,0.f,0.f},halfWidth,halfDepth,itemMesh,
                        Poker3D::Net::PoseScene::Exterior) || !worldItems.items()[0]->visual.hasModel())
                    throw std::runtime_error("Centered ball model could not be launched.");
                unsigned landings=0;
                for(int i=0;i<600;++i) {
                    worldItems.advanceExterior(1.f/60.f);
                    worldItems.observeBallMotion(1.f/60.f);
                    worldItems.takeLargeBallLandings([&](auto,glm::vec3,float strength,bool ext) {
                        if(!ext || strength<=0.f || strength>1.f) throw std::runtime_error("Invalid ball landing pulse.");
                        ++landings;
                    });
                }
                const auto at=worldItems.bounds(0);
                if(!at || std::abs(at->center.y-Door::outsideGround(at->center)-radius)>.008f ||
                   (sku=="bouncy-ball-large" && (landings==0 || landings>7)))
                    throw std::runtime_error("Centered ball floor contact or landing count failed.");
                worldItems.clear();
            };
            testBall("bouncy-ball-small",.0225f);
            testBall("bouncy-ball-medium",.036f);
            testBall("bouncy-ball-large",.050f);
            std::cout<<"Ball fit PASS: three real centered models, authored plaza floor clearance, bounded large ball landing pulses.\n";
            Poker3D::PrizeSession flyer(3);int flyerTickets=10;
            if(!flyer.grantStarter(1) || flyer.purchase(1,{1,"novelty-paper-airplane"},flyerTickets,true)!=Poker3D::PrizeResult::Applied ||
               !flyer.selectSlot(1,1) ||
               !worldItems.throwFromGrip(flyer,1,grip,{1.f,0.f,0.f},halfWidth,halfDepth,itemMesh,Poker3D::Net::PoseScene::Exterior))
                throw std::runtime_error("Paper airplane did not launch.");
            const auto originPlane=worldItems.bounds(0)->center;
            bool steered=false;
            for(int i=0;i<38;++i) {
                worldItems.advanceExterior(1.f/120.f);
                const auto& plane=*worldItems.items()[0];
                steered|=plane.glide && plane.glide->age>.25f && plane.exterior->position.x-originPlane.x>.65f;
            }
            for(int i=0;i<310;++i) worldItems.advanceExterior(1.f/60.f);
            const auto* plane=worldItems.items()[0]?&*worldItems.items()[0]:nullptr;
            const auto restPlane=worldItems.bounds(0);
            if(!steered || !plane || !restPlane || !plane->exterior || !plane->exterior->landed ||
               std::abs(restPlane->center.y-Door::outsideGround(restPlane->center)-.0131f)>.004f ||
               std::abs(plane->exterior->rotation.z)>.001f ||
               worldItems.pickup(0,flyer,1)!=Poker3D::SoloWorldItems::Pickup::Applied)
                throw std::runtime_error("Paper airplane did not glide, settle flat and return to inventory.");
            std::cout<<"Paper airplane PASS: centered thin fit, short forward glide, flat plaza landing, same-world pickup.\n";
            const auto before=engine->getSceneObjectCount();
            const auto at=camera.position+camera.forward*.8f;
            popConfetti(at);
            if(partyFx.active()!=30) throw std::runtime_error("Confetti did not emit one paper burst.");
            for(int i=0;i<12;++i) popConfetti(at);
            if(partyFx.active()!=48) throw std::runtime_error("Confetti capacity is not bounded.");
            for(int i=0;i<25;++i) {partyFx.frame(camera,.05f);engine->draw();}
            if(partyFx.active()) throw std::runtime_error("Confetti did not expire.");
            partyFx.release();
            if(engine->getSceneObjectCount()!=before)
                throw std::runtime_error("Confetti did not clean up preview objects.");
            const glm::mat4 neutral(1.f);
            for(const auto kind:{PrizeKind::OrangeToy,PrizeKind::RubberDuck,PrizeKind::Hammer,PrizeKind::Chicken}) {
                playOrdinaryAccent(0,kind);
                ordinaryAccent[0].at-=std::chrono::milliseconds(100);
                if(ordinaryItemPose(neutral,0,kind)==neutral)
                    throw std::runtime_error("Ordinary cosmetic action did not change the held pose.");
                ordinaryAccent[0].at-=std::chrono::seconds(1);
                if(ordinaryItemPose(neutral,0,kind)!=neutral)
                    throw std::runtime_error("Ordinary action did not return to rest.");
            }
            ordinaryAccent={};
            std::cout<<"Ordinary toy art PASS: flourish/squeeze returns to rest, 30-paper burst, bounded capacity, native draw and cleanup.\n";
        }
        if(rightHandSmoke) {
            const auto original=camera;
            const glm::vec3 localFeet{0,0,1.8f},remoteFeet{1.2f,0,1.8f};
            for(const float heading:{0.f,1.5707963f,3.14159265f,-1.5707963f}) {
                const glm::vec3 forward{std::sin(heading),0,std::cos(heading)};
                camera.yaw=glm::degrees(std::atan2(forward.z,forward.x));camera.pitch=-23.f;
                camera.updateVectors();
                for(const bool seatedTest:{false,true}) {
                    avatars.hideAll();
                    avatars.setItemHeld(0,true);avatars.setItemHeld(1,true);
                    const auto motion=seatedTest?Poker3D::Motion::Sit:Poker3D::Motion::Idle;
                    Poker3D::Net::Room peers{};
                    peers[1]={remoteFeet.x,remoteFeet.y,remoteFeet.z,heading,0.f,static_cast<std::uint8_t>(motion),true};
                    for(int i=0;i<24;++i)
                        avatars.advance(1.f/60.f,false,localFeet,heading,motion,0,0,0,&peers);
                    const auto localGrip=avatars.hostHeldItemSocket();
                    const auto remoteGrip=avatars.heldItemSocket(1);
                    if(glm::dot(glm::vec3(localGrip[3])-localFeet,camera.right)<.05f ||
                       glm::dot(glm::vec3(remoteGrip[3])-remoteFeet,camera.right)<.05f ||
                       glm::determinant(glm::mat3(localGrip))<.99f || glm::determinant(glm::mat3(remoteGrip))<.99f)
                        throw std::runtime_error("Item did not follow the true right palm.");
                    camera.position=avatars.hostEyePivot()+forward*.07f;
                    avatars.maskLocalBodyInFirstPerson();
                    presentItem(heldItem,PrizeKind::RubberDuck,localGrip,true);
                    engine->draw();
                    if(!heldItem.object || !heldItem.object->isRenderable() ||
                       !engine->getLastValidDrawnFrameForCurrentSurface())
                        throw std::runtime_error("Right-handed carry did not produce a frame.");
                    // Exercise the render transform and effect anchor without a
                    // gameplay action. Relative art points must face out of
                    // both right palms, whether seated or standing.
                    const auto* shell=Poker3D::PrizeModels::find("pistol");
                    if(!shell) throw std::runtime_error("Held visual has no artwork registration.");
                    ItemVisual localShell,remoteShell;
                    for(unsigned slot=0;slot<2;++slot) {
                        auto& shown=slot==0?localShell:remoteShell;
                        const auto& socket=avatars.heldItemSocket(slot);
                        presentItem(shown,PrizeKind::Pistol,ordinaryItemPose(socket,slot,PrizeKind::Pistol),true);
                        if(!shown.object || !shown.object->hasModel())
                            throw std::runtime_error("Held visual did not use the authored shell.");
                        const auto model=shown.object->getModelMatrix();
                        const auto palm=glm::vec3(model*glm::vec4(shell->grip,1.f));
                        const auto front=Poker3D::HeldPropPresentation::frontPoint(model);
                        if(glm::distance(palm,glm::vec3(socket[3]))>.0001f ||
                           glm::dot(glm::normalize(glm::vec3(model[2])),forward)<.99f ||
                           glm::distance(houseVisualFx(slot,palm),front)>.0001f)
                            throw std::runtime_error("Visible grip and effect point do not agree.");
                    }
                    partyFx.muzzle(houseVisualFx(0,glm::vec3(localGrip[3])));
                    engine->draw();
                    localShell.object->destroy(); remoteShell.object->destroy();
                    avatars.playItemThrow(0,seatedTest);
                    avatars.advance(.035f,false,localFeet,heading,motion,0,0,0,&peers);
                    const auto throwGrip=avatars.hostHeldItemSocket();
                    if(glm::determinant(glm::mat3(throwGrip))<.99f)
                        throw std::runtime_error("Mirrored animation reflected item winding.");
                    if(throwReleaseSmoke) for(const float step:{1.f/30.f,1.f/60.f,1.f/144.f}) {
                        Poker3D::PrizeSession itemTest(3);
                        const bool usingDuck=step<.025f;
                        int tickets=10;
                        if(!itemTest.grantStarter(1) ||
                           (usingDuck && itemTest.purchase(1,{1,"rubber-duck"},tickets,true)!=Poker3D::PrizeResult::Applied) ||
                           !itemTest.selectSlot(1,usingDuck?1:0))
                            throw std::runtime_error("Could not create release fixture item.");
                        const auto id=itemTest.hotbarId(1,usingDuck?1:0);
                        avatars.beginPropThrow(0,seatedTest);
                        avatars.beginPropThrow(1,seatedTest);
                        const auto releaseMotion=!seatedTest && step<.01f?Poker3D::Motion::Walk:motion;
                        peers[1].motion=static_cast<std::uint8_t>(releaseMotion);
                        peers[1].phase=0.f;
                        for(int frame=0;frame<60 && !avatars.propReleaseSocket(0);++frame) {
                            if(!itemTest.held(1) || worldItems.items()[0])
                                throw std::runtime_error("Release occurred during windup.");
                            avatars.advance(step,false,localFeet,heading,releaseMotion,0,2.f,0,&peers);
                        }
                        const auto local=avatars.propReleaseSocket(0);
                        const auto remote=avatars.propReleaseSocket(1);
                        if(!local || !remote || glm::length((glm::vec3((*local)[3])-localFeet)-
                               (glm::vec3((*remote)[3])-remoteFeet))>.002f)
                            throw std::runtime_error("Local and remote release markers differ.");
                        ensureItemMesh();
                        if(worldItems.throwFromGrip(itemTest,1,*local,forward,.01f,.01f,itemMesh) ||
                           !itemTest.held(1) || !worldItems.throwFromGrip(itemTest,1,*local,forward,halfWidth,halfDepth,itemMesh))
                            throw std::runtime_error("Throw did not preserve ownership on failure or commit on success.");
                        const auto p=worldItems.bounds(0);
                        const auto& thrown=*worldItems.items()[0];
                        if(usingDuck && !thrown.visual.hasModel())
                            throw std::runtime_error("Release fixture did not load the authored duck model.");
                        const auto* modelSpec=usingDuck?Poker3D::PrizeModels::find("rubber-duck"):nullptr;
                        const auto expected=glm::vec3(*local*glm::vec4(modelSpec?-modelSpec->grip:glm::vec3(0.f),1.f));
                        if(!p || glm::distance(p->center,expected)>.002f ||
                           itemTest.hotbarId(1,usingDuck?1:0) || thrown.transfer.id!=id)
                            throw std::runtime_error("World object did not start at the visible hand.");
                        const auto& matrix=thrown.visual.getModelMatrix();
                        for(int axis=0;axis<3;++axis)
                            if(glm::distance(glm::vec3(matrix[axis]),glm::vec3((*local)[axis]))>.002f)
                                throw std::runtime_error("Release changed the held object's orientation.");
                        avatars.finishPropThrow(0,true);
                        avatars.finishPropThrow(1,true);
                        worldItems.clear();
                    }
                }
            }
            presentItem(heldItem,PrizeKind::Count,glm::mat4(1.f),true);
            avatars.hideAll();camera=original;
            if(throwReleaseSmoke) std::cout<<"Throw release PASS: 24 native cases, exact release origin, local/remote standing, walking or seated, 30/60/144 FPS, blocked spawn retains item.\n";
            std::cout<<"Right hand PASS: first-person rendered item, local and remote palm, four directions, seated and standing; linked throw pose.\n";
        }
        bool cashierEWas=false, throwWasDown=false, pickupEConsumed=false;
        Poker3D::PrizeSession::InstanceId pendingSoloThrow{};
        glm::vec3 pendingSoloThrowAim{};
        float pendingSoloThrowAge{};
        Poker3D::Net::PoseScene pendingSoloThrowScene{};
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
        BP::Room barPintRoom(1);BP::Controls barPintControls;
        namespace BPW=Poker3D::BarPintOnline;
        std::uint64_t barPintSequence=0;
        bool pintAbandonSent=false;
        std::optional<unsigned> priorPintHolder;
        if(barPintGlass && !barPintRoom.bind(0,1,1))throw std::runtime_error("Could not bind offline pint authority");
#ifdef POKER3D_STEAM_PLAYTEST
        std::optional<BPW::Host> barPintHost;
        BPW::Replica barPintReplica;
        std::array<std::optional<BPW::State>,Poker3D::Net::capacity> pintSent{};
#endif
        const auto barPintSnapshot=[&]() -> BP::Snapshot {
#ifdef POKER3D_STEAM_PLAYTEST
            if(steamRoom) {
                if(steamRoom->isHost())return barPintHost?barPintHost->snapshot():BP::Snapshot{};
                return barPintReplica.snapshot();
            }
#endif
            return barPintRoom.snapshot();
        };
        const auto pintHolder=[&]() -> std::optional<unsigned> {
            if(!barPintGlass)return {};
            const auto view=barPintSnapshot();
            if(view.contents==BP::Contents::RestingEmpty||!view.holder||view.holder>Poker3D::Net::capacity)return {};
            return static_cast<unsigned>(view.holder-1);
        };
        const auto updatePintAvatar=[&] {
            if(!barPintGlass)return;
            const auto holder=pintHolder();
            if(priorPintHolder&&priorPintHolder!=holder) {
                const auto slot=*priorPintHolder;
                bool hasItem=false;
                if(slot==localSlot&&holdem)hasItem=holdem->soloPrizes().inventory().held(Poker3D::SoloPrizes::localPlayer)!=nullptr;
#ifdef POKER3D_STEAM_PLAYTEST
                if(steamRoom)hasItem=slot==localSlot?onlineItems.held(0)!=nullptr:
                    Poker3D::Net::remoteEquipped(&steamRoom->poses(),slot,localSlot)!=Poker3D::Net::EquippedVisual::Empty;
#endif
                avatars.setItemHeld(slot,hasItem);
            }
            priorPintHolder=holder;
            if(holder)avatars.setItemHeld(*holder,true);
        };
        const auto renderBarPint=[&] {
            if(!barPintGlass)return;
            const auto snapshot=barPintSnapshot();
            const auto holder=pintHolder();
            bool gripReady=holder&&avatars.heldPresentationReady(*holder);
            if(holder&&*holder==localSlot&&holdem&&holdem->soloPrizes().inventory().held(Poker3D::SoloPrizes::localPlayer))
                gripReady=false;
#ifdef POKER3D_STEAM_PLAYTEST
            if(holder&&*holder==localSlot&&steamRoom&&onlineItems.held(0))gripReady=false;
            if(holder&&steamRoom&&*holder!=localSlot) {
                const auto& pose=steamRoom->poses()[*holder];
                gripReady=gripReady&&pose.active&&pose.scene==Poker3D::Net::PoseScene::Interior&&
                    pose.equipped==Poker3D::Net::EquippedVisual::Empty;
            }
#endif
            // Hide a held vessel until its admitted avatar grip is available:
            // never recreate a rest copy while another player owns the glass.
            const auto matrix=holder?(gripReady?BP::atPalm(avatars.heldItemSocket(*holder),avatars.heldItemFacing(*holder)):
                glm::translate(glm::mat4(1.f),glm::vec3(0,-200.f,0))):glm::translate(glm::mat4(1.f),BP::glassWorld);
            barPintGlass->setModelMatrix(matrix);
            if(gripReady&&snapshot.contents==BP::Contents::HeldFull) {
                if(!barPintLiquid)barPintLiquid.emplace(engine->addObject(barLiquidMesh));
                barPintLiquid->setModelMatrix(matrix);
            }else if(barPintLiquid){barPintLiquid->destroy();barPintLiquid.reset();}
        };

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
        bool thirdPerson = !holdemGrandHallSmoke && (presentationThirdPerson || casinoTravel), seated = holdemMode && (!casinoInterior || holdemGrandHallSmoke), wasView = false, wasSeat = false;
        Poker3D::SeatCardControls seatCardControls;
        using Cushion=Poker3D::CushionSeats;
        std::optional<unsigned> soloCushionSeat;
        constexpr unsigned rouletteCushionBase=Poker3D::RouletteSeatPose::cushionBase;
        static_assert(rouletteCushionBase+Roulette::tableCount*rouletteSeats.size()<=Cushion::capacity);
        const auto cushionId=[&](Cushion::Key key) -> unsigned {
            return key.game==Cushion::Game::Roulette ?
                Poker3D::RouletteSeatPose::cushionId(key.table,key.chair) :
                key.table*unsigned(seats.size())+key.chair;
        };
        std::optional<Cushion::Key> soloRouletteCushionSeat;
        std::function<bool(unsigned,unsigned)> onlineRouletteCushionOccupied;
        const auto cushionSeat=[&](unsigned id) -> std::optional<Cushion::Seat> {
            if(id>=rouletteCushionBase) {
                const unsigned table=Poker3D::RouletteSeatPose::cushionTable(id);
                const unsigned stool=Poker3D::RouletteSeatPose::cushionStool(id);
                if(!casinoInterior || table>=Roulette::tableCount) return {};
                const Cushion::Key key{Cushion::Game::Roulette,table,stool};
                constexpr float top=.859f*Poker3D::RouletteSeatPose::stoolVerticalScale;
                const auto anchor=Roulette::localToWorld(rouletteSeats[stool],table);
                const bool occupied=onlineRouletteCushionOccupied ? onlineRouletteCushionOccupied(table,stool) :
                    soloRouletteCushionSeat==key;
                return Cushion::Seat{key,anchor+glm::vec3(0,top,0),occupied};
            }
            const unsigned table=id/unsigned(seats.size()), stool=id%unsigned(seats.size());
            if(table>=tableCount) return {};
            const auto anchor=tableLayouts[table].seat(stool).anchor;
            bool occupied=soloCushionSeat==id;
#ifdef POKER3D_STEAM_PLAYTEST
            if(steamRoom) {
                occupied=false;
                for(unsigned peer=0;peer<Poker3D::Net::capacity;++peer) {
                    const auto key=steamRoom->seatTagFor(peer);
                    if(Poker3D::TableSeatWire::table(key)==table && Poker3D::TableSeatWire::stool(key)==stool) occupied=true;
                }
            }
#endif
            return Cushion::Seat{{Cushion::Game::Poker,table,stool},anchor+glm::vec3(0,.508f,0),occupied};
        };
#ifdef POKER3D_STEAM_PLAYTEST
        onlineItems.setCushionSeatLookup(cushionSeat);
#endif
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
        bool sceneCollisionEnabled=false, wasF5=false;
        unsigned sceneCollisionChecks=0;
        std::array<Wire,2> sceneCollisionWires;
        std::array<uint32_t,2> sceneCollisionMeshes{INVALID_ID,INVALID_ID};
        const auto clearSceneCollision=[&] {
            for(auto& wire:sceneCollisionWires) setWire(wire,INVALID_ID,{});
        };
        const auto updateSceneCollision=[&](bool outside) {
            namespace Debug=Poker3D::SceneCollisionDebug;
            const unsigned slot=outside?1u:0u;
            setWire(sceneCollisionWires[1u-slot],INVALID_ID,{});
            if(!sceneCollisionEnabled || (!outside && !casinoInterior)) {
                setWire(sceneCollisionWires[slot],INVALID_ID,{});
                return;
            }
            if(sceneCollisionWires[slot]) return;
            if(sceneCollisionMeshes[slot]==INVALID_ID) {
                PreviewGeometry geometry;
                const auto segment=[&](glm::vec3 a,glm::vec3 b,Debug::Layer layer) {
                    const auto axis=(b-a)*.5f;
                    if(glm::dot(axis,axis)<1.e-8f) return;
                    const auto direction=glm::normalize(axis);
                    const auto side=std::abs(direction.y)>.95f ? glm::vec3(1,0,0) :
                        glm::normalize(glm::cross(direction,glm::vec3(0,1,0)));
                    const auto other=glm::cross(direction,side);
                    const auto tint=layer==Debug::Layer::Floor?glm::vec3(.05f,2.4f,2.4f):
                        layer==Debug::Layer::Raised?glm::vec3(.95f,.45f,2.4f):glm::vec3(2.4f,.1f,.4f);
                    const auto center=(a+b)*.5f+glm::vec3(0,.035f,0);
                    for(const float sign:{-1.f,1.f}) {
                        geometry.quad(center,axis,side*.012f,other*sign,{1,1},tint);
                        geometry.quad(center,axis,other*.012f,side*sign,{1,1},tint);
                    }
                };
                if(outside) Debug::exterior(segment);
                else Debug::interior(segment);
                if(geometry.indices.empty()) throw std::runtime_error("Empty scene collision guide.");
                sceneCollisionMeshes[slot]=engine->addMesh(geometry.vertices,geometry.indices);
                if(sceneCollisionMeshes[slot]==INVALID_ID) throw std::runtime_error("Could not upload scene collision guide.");
                std::cout<<"Scene collision "<<(outside?"exterior":"interior")<<": "<<geometry.indices.size()/24<<" debug edges.\n";
            }
            setWire(sceneCollisionWires[slot],sceneCollisionMeshes[slot],
                outside?Door::outsideOrigin:glm::vec3(0));
        };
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

        std::optional<unsigned> pendingSeat;
        bool pokerLeaveQueued=false, pokerLeaveKeyWasDown=false;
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
        int slotFixtureBefore=0,slotFixtureStake=0,slotFixtureAfter=0;
        std::uint64_t slotFixtureSerial=0;
        unsigned slotFixtureCompleted=0;
        glm::vec3 slotFixtureWalkEye{};
        bool slotEWas=false,slotSpaceWas=false,slotUpWas=false,slotDownWas=false,slotMouseWas=false,slotMaxWas=false,slotPayWas=false,slotCancelClaim=false;
        std::optional<unsigned> slotPaytableMachine,slotControlsMachine;
#ifdef POKER3D_SLOT_BONUS
        std::array<bool,6> priorBonusKeys{};
#endif
        std::string slotNotice;
        std::optional<decltype(camera)> slotSavedCamera;
        Poker3D::NeutralInputRelease pinballJumpRelease;
#ifdef POKER3D_SCREEN_HUD
        std::array<Poker3D::PinballNativeEvents::Session,pinballCount> soloPinballGames;
        // Explicit private developer opt-in; no automated test or Steam room writes live scores.
        const auto* arcadeScoreFlag=std::getenv("POKER3D_ENABLE_ARCADE_SCORES");
        const bool arcadeScoresRequested=arcadeScoreFlag&&std::string_view(arcadeScoreFlag)=="1"&&pinballPreview&&!pinballNativeSmoke&&!pinballOnlineRequested&&!netMode&&!titleLaunch&&!frameLimit;
        std::unique_ptr<Poker3D::ArcadeHighScores::SoloPinballScores> arcadeScores;
        if(arcadeScoresRequested)try{
            namespace AS=Poker3D::ArcadeHighScores;
            arcadeScores=std::make_unique<AS::SoloPinballScores>(AS::defaultDataRoot(),AS::Lane::Live);
            arcadeScores->open(AS::utcNow());arcadeScores->close();
        }catch(const Poker3D::ArcadeHighScores::StoreError& e){std::cerr<<"Arcade scores unavailable: "<<e.what()<<"\n";}
        std::array<std::unique_ptr<Poker3D::PinballCaldera::Port>,pinballCount> soloPinballPhysics;
        auto& pinballGame=soloPinballGames[0];
        auto& pinballPhysics=soloPinballPhysics[0];
        const auto soloPinballPort=[&](unsigned cabinet){
            auto& physics=soloPinballPhysics.at(cabinet);
            if(!physics)physics=std::make_unique<Poker3D::PinballCaldera::Port>(*engine,propProxyMesh,pinballNativeSmoke,cabinetOrigin(cabinet));
        };
        if(pinballPreview&&pinballNativeSmoke&&!pinballOnlineRequested)soloPinballPort(0);
        const auto syncPinballCabinet=[&](unsigned cabinet,double elapsed=0.){
            Poker3D::PinballNativeEvents::sync(soloPinballPhysics[cabinet].get(),soloPinballGames[cabinet],elapsed);
        };
        const auto syncPinballPhysics=[&](double elapsed=0.){syncPinballCabinet(0,elapsed);};
#ifdef POKER3D_STEAM_PLAYTEST
        if(pinballSteamSmoke) {
            constexpr unsigned testedCabinet=2;
            soloPinballPort(testedCabinet);
            auto& port=soloPinballPhysics[testedCabinet];
            auto& visual=pinballVisuals[testedCabinet];
            if(!port || !visual)throw std::runtime_error("Online Pinball smoke missing exact native assets.");
            camera.position=Poker3D::PinballPlacement::viewEyeAt(cabinetOrigin(testedCabinet));
            const auto facing=glm::normalize(Poker3D::PinballPlacement::viewTargetAt(cabinetOrigin(testedCabinet))-camera.position);
            camera.yaw=glm::degrees(std::atan2(facing.z,facing.x));
            camera.pitch=glm::degrees(std::asin(facing.y));camera.updateVectors();
            Poker3D::PinballOnlineSmoke::run(*port,
                [&](const auto& v,const auto& received){
                    visual->update(v,1./60.,true);
                    const Poker3D::HudViewport viewport(native);
                    roomHud.set("pinball.fixture","P1 SCORE "+std::to_string(received.scores[0])+
                        " | P"+std::to_string(received.active+1)+" UP",Caldera::Engine::HudAnchor::TopLeft,24.f,24.f);
                    roomHud.draw(viewport.width,viewport.height,true);
                    const auto before=engine->getLastValidDrawnFrameForCurrentSurface();
                    engine->drawWithViewFieldOfView(Poker3D::PinballPlacement::fitFov(viewport.width,viewport.height));
                    const auto after=engine->getLastValidDrawnFrameForCurrentSurface();
                    if(!after || (before && after->serial<=before->serial))
                        throw std::runtime_error("Online Pinball smoke did not draw a fresh native frame.");
                },[&]{glfwPollEvents();engine->update(false);});
            for(auto& p:soloPinballPhysics)p.reset();engine->destroy();window.destroy();return 0;
        }
#endif
        if(pinballFourSmoke){
            namespace PP=Poker3D::PinballPlacement;
            namespace PB=Poker3D::PinballCaldera;
            namespace PM=Poker3D::PinballMidnight;
            std::array<std::uint32_t,pinballCount> bodyIds{};
            std::array<double,pinballCount> rear{};
            std::array<unsigned,pinballCount> drains{}, retries{};
            const auto step=[&](PM::Input input,unsigned draw=4,std::optional<unsigned> only={}) {
                for(unsigned i=0;i<pinballCount;++i){
                    soloPinballGames[i].advanceInput(1./60.,(!only||*only==i)?input:PM::Input{});syncPinballCabinet(i,1./60.);
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(17));
                glfwPollEvents();engine->update(false);
                if(draw<pinballCount){
                    const auto o=cabinetOrigin(draw);
                    camera.position=PP::viewEyeAt(o);
                    const auto facing=glm::normalize(PP::viewTargetAt(o)-camera.position);
                    camera.yaw=glm::degrees(std::atan2(facing.z,facing.x));
                    camera.pitch=glm::degrees(std::asin(facing.y));camera.updateVectors();
                    for(unsigned i=0;i<pinballCount;++i)
                        pinballVisuals[i]->update(soloPinballGames[i].view(),1./60.,i==draw);
                    const Poker3D::HudViewport viewport(native);
                    engine->drawWithViewFieldOfView(PP::fitFov(viewport.width,viewport.height));
                    if(!engine->getLastValidDrawnFrameForCurrentSurface())throw std::runtime_error("Four Pinball native frame missing.");
                }
            };
            for(unsigned i=0;i<pinballCount;++i){
                soloPinballPort(i);
                if(!pinballVisuals[i]||!soloPinballGames[i].open())throw std::runtime_error("Native Pinball cabinet missing.");
            }
            step({});
            for(unsigned n=0;n<48;++n)step({true,false,false});
            step({});
            for(unsigned i=0;i<pinballCount;++i){
                if(!soloPinballPhysics[i]->currentBallPosition())throw std::runtime_error("Pinball cabinet failed to launch.");
                bodyIds[i]=soloPinballPhysics[i]->currentBallId();
                for(unsigned j=0;j<i;++j)if(bodyIds[i]==bodyIds[j])throw std::runtime_error("Pinball cabinets shared a body ID.");
            }
            for(unsigned n=0;n<1800;++n){
                bool done=true;
                for(unsigned i=0;i<pinballCount;++i){
                    const auto& state=soloPinballGames[i].view();
                    if(soloPinballGames[i].commands().sameBallReturn){
                        done=false;
                        if(++retries[i]>3)throw std::runtime_error("One cabinet repeatedly returned its ball.");
                        const auto p=soloPinballPhysics[i]->currentBallPosition();
                        const auto beforeBall=state.ballNumber;
                        step({},pinballCount,i);for(unsigned j=0;j<48;++j)step({true,false,false},pinballCount,i);
                        step({},i,i);
                        if(!p||soloPinballPhysics[i]->currentBallId()!=bodyIds[i]||soloPinballGames[i].view().phase!=PM::Phase::Playing||soloPinballGames[i].view().ballNumber!=beforeBall)
                            throw std::runtime_error("Four-cabinet same-body retry failed.");
                    }
                    if(state.phase==PM::Phase::Playing){
                        done=false;
                        if(const auto pos=soloPinballPhysics[i]->currentBallPosition()){
                            const auto local=PB::sample(*pos,cabinetOrigin(i));
                            if(std::abs(local.xy.x)>.62||soloPinballPhysics[i]->currentBallId()!=bodyIds[i])
                                throw std::runtime_error("Pinball body escaped its cabinet or changed identity.");
                            rear[i]=std::max(rear[i],local.xy.s);
                        }
                    }else if(state.ballNumber==2&&!soloPinballPhysics[i]->currentBallPosition())drains[i]=1;
                }
                if(done)break;
                step({},n<4?n:pinballCount);
            }
            for(unsigned i=0;i<pinballCount;++i){
                if(!drains[i]||rear[i]<.65||!soloPinballGames[i].view().score)
                    throw std::runtime_error("Pinball cabinet missed native rear travel, scoring, or independent drain.");
                soloPinballPhysics[i].reset();
            }
            std::cout<<"Four Pinball native PASS: four independent live spheres, boards, scores and natural drains.\n";
            engine->destroy();window.destroy();return 0;
        }
        if(pinballNativeSmoke) {
            namespace PB=Poker3D::PinballCaldera;
            using PM=Poker3D::PinballMidnight::Phase;
            if(!pinballPhysics||!pinballVisual||!pinballGame.open())throw std::runtime_error("Native pinball smoke could not bind cabinet");
            camera.position=Poker3D::PinballPlacement::viewEye;
            const auto facing=glm::normalize(Poker3D::PinballPlacement::viewTarget-camera.position);
            camera.yaw=glm::degrees(std::atan2(facing.z,facing.x));
            camera.pitch=glm::degrees(std::asin(facing.y));camera.updateVectors();
            unsigned draws=0,updates=0,totalLaunches=0,totalDrains=0,totalRetries=0;
            auto step=[&](Poker3D::PinballMidnight::Input input={},bool draw=false){
                pinballGame.advanceInput(1./60.,input);syncPinballPhysics(1./60.);
                std::this_thread::sleep_for(std::chrono::milliseconds(pinballSlowSmoke?34:17));
                glfwPollEvents();engine->update(false);++updates;
                pinballVisual->update(pinballGame.view(),1./60.,true);
                if(draw){const Poker3D::HudViewport viewport(native);
                    engine->drawWithViewFieldOfView(Poker3D::PinballPlacement::fitFov(viewport.width,viewport.height));++draws;}
            };
            step({},true);
            for(unsigned i=0;i<9;++i)step({false,true,true});
            const auto paddles=pinballPhysics->paddleAngles();
            if(std::abs(paddles[0]-Poker3D::PinballMidnight::upAngles[0])>.001||
               std::abs(paddles[1]-Poker3D::PinballMidnight::upAngles[1])>.001||
               pinballGame.view().score||pinballPhysics->currentBallPosition())
                throw std::runtime_error("Native paddle actuation spawned/scored without a ball");
            for(unsigned b=1;b<=3;++b){
                step();
                for(unsigned i=0;i<48;++i)step({true,false,false},i==0);
                step({},true);
                if(pinballGame.view().phase!=PM::Playing||!pinballPhysics->currentBallPosition())
                    throw std::runtime_error("Native plunger release did not create and acknowledge one sphere.");
                ++totalLaunches;
                const auto body=pinballPhysics->currentBallId();
                double maxRear=0.,minForward=2.;
                bool paused=false;
                PB::Sample finalSample{};
                unsigned retries=0;
                for(unsigned i=0;i<1800&&(pinballGame.view().phase==PM::Playing||
                        pinballGame.commands().sameBallReturn);++i) {
                    if(pinballGame.commands().sameBallReturn){
                        if(++retries>3)throw std::runtime_error("Pinball repeatedly returned without moving into main board");
                        ++totalRetries;const auto p=pinballPhysics->currentBallPosition();
                        step();for(unsigned j=0;j<48;++j)step({true,false,false});
                        step({},true);
                        if(!p||pinballPhysics->currentBallId()!=body||
                           pinballGame.view().phase!=PM::Playing||pinballGame.view().ballNumber!=b)
                            throw std::runtime_error("Same-body pinball retry failed");
                        continue;
                    }
                    if(const auto pose=pinballPhysics->currentBallPosition()){
                        const auto q=PB::sample(*pose);
                        finalSample=q;
                        maxRear=std::max(maxRear,q.xy.s);
                        minForward=std::min(minForward,q.xy.s);
                        if(pinballPhysics->currentBallId()!=body)
                            throw std::runtime_error("Native pinball replaced the live ball during an ordinary launch.");
                        if(b==1&&!paused&&q.xy.s>.27) {
                            const auto score=pinballGame.view().score;
                            pinballGame.close();syncPinballPhysics();for(int j=0;j<5;++j)step();
                            const auto frozen=pinballPhysics->currentBallPosition();
                            for(int j=0;j<18;++j)step();
                            const auto after=pinballPhysics->currentBallPosition();
                            if(!frozen||!after||glm::distance(*frozen,*after)>.001f||pinballGame.view().score!=score)
                                throw std::runtime_error("Native pinball moved or scored while closed.");
                            if(!pinballGame.open())throw std::runtime_error("Native pinball could not reopen.");
                            syncPinballPhysics();paused=true;
                        }
                    }
                    step({},i%15==0);
                }
                const auto& v=pinballGame.view();
                std::cout<<"Pinball GPU ball "<<b<<" max rear="<<maxRear<<" min forward="<<minForward
                         <<" score="<<v.score<<" phase="<<unsigned(v.phase)<<" pause proof="<<paused<<" final x/s/h="<<finalSample.xy.x<<"/"<<finalSample.xy.s<<"/"<<finalSample.height<<"\n"<<std::flush;
                if(v.phase==PM::Playing||pinballGame.commands().sameBallReturn||pinballPhysics->currentBallPosition()||maxRear<.65||(b==1&&!paused))
                    throw std::runtime_error("Native pinball did not traverse and physically drain.");
                ++totalDrains;
            }
            if(pinballGame.view().phase!=PM::GameOver||pinballGame.view().score==0||!pinballGame.restart()||
               pinballGame.view().score!=0||pinballGame.view().best==0)
                throw std::runtime_error("Native pinball missed live score or failed the three-ball restart/best check.");
            step({},true);
            std::cout<<"Native pinball PASS: "<<totalLaunches<<" real Caldera launches, "<<totalDrains
                     <<" natural drains, native sampled scoring, frozen same ball on reentry, both paddles and reset. Updates="
                     <<updates<<" draws="<<draws<<" same-ball retries="<<totalRetries<<"\n";
            pinballPhysics.reset();engine->destroy();window.destroy();return 0;
        }
        std::optional<decltype(camera)> pinballSavedCamera;
        std::optional<unsigned> pinballFocusCabinet;
        bool pinballKeysArmed=false,pinballRestartWas=false;
        Poker3D::NeutralInputRelease pinballExitRelease;
        const auto closePinball=[&](bool recapture) {
            if(pinballSavedCamera){camera=*pinballSavedCamera;pinballSavedCamera.reset();if(recapture)setGameplayCursor(true);}
            if(pinballFocusCabinet&&!pinballOnlineRequested){
                const auto cabinet=*pinballFocusCabinet;
                soloPinballGames[cabinet].close();syncPinballCabinet(cabinet);
                if(pinballVisuals[cabinet])pinballVisuals[cabinet]->update(soloPinballGames[cabinet].view(),0.);
            }
            pinballFocusCabinet.reset();pinballKeysArmed=false;pinballExitRelease.suppress();
            if(arcadeScores)arcadeScores->close();
            for(const char* key:{"pinball.score","pinball.progress","pinball.bank","pinball.event","pinball.controls","pinball.exit","pinball.prompt","pinball.highscores"})roomHud.remove(key);
            walletHud.suppress(false);
        };
#endif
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
        #ifdef POKER3D_SLOT_BONUS
        using SlotRoomBinding=Slot::Bonus::SteamBinding;
#else
        using SlotRoomBinding=Slot::SteamBinding;
#endif
        std::unique_ptr<SlotRoomBinding> slotRoom;
        namespace BR=Poker3D::BubbleRoom;
        namespace BW=Poker3D::BubbleRoomWire;
        std::unique_ptr<BR::Host> bubbleHost;
        std::optional<BR::OwnState> bubbleState;
        BR::ClientControls bubbleControls;
        Poker3D::BubbleLegacySeat::Fence legacyBubbleAuthority;
        std::array<std::string,Poker3D::Net::capacity> bubbleSent{};
        BR::Serial bubbleToastRound=0;
        BR::Tick bubbleToastUntil=0;
        std::mt19937 bubbleDice(std::random_device{}());
        const auto bubbleHeld=[&](unsigned peer){const auto s=bubbleHost?bubbleHost->own(peer):std::nullopt;return s&&s->stand!=BR::noStand;};
        const auto bubbleReserved=[&](unsigned peer){return bubbleHost&&bubbleHost->reservedGross(peer)!=0;};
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
        std::array<bool,2> baccaratStakeWas{};
        std::array<bool,3> blackjackStakeWas{};
        int blackjackOnlineWager=Poker3D::BlackjackStake::defaultBet;
        unsigned baccaratStakeIndex=0;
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
        onlineRouletteCushionOccupied=[&](unsigned t,unsigned stool) {
            if(!steamRoom) return soloRouletteCushionSeat==Cushion::Key{Cushion::Game::Roulette,t,stool};
            const auto& occupied=steamRoom->isHost()?rouletteNet[t].gate.occupied():rouletteNet[t].state.seat;
            return std::find(occupied.begin(),occupied.end(),stool)!=occupied.end();
        };
        const auto rouletteSeatFor=[&](unsigned peer) -> std::optional<std::pair<unsigned,unsigned>> {
            for(unsigned t=0;t<rouletteNet.size();++t)
                if(rouletteNet[t].state.seat[peer]<RW::seats) return std::pair{t,unsigned(rouletteNet[t].state.seat[peer])};
            return {};
        };
        const auto netClock=[] {
            return static_cast<Round::ClockMs>(std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count());
        };
#ifdef POKER3D_SCREEN_HUD
        namespace PBN=Poker3D::PinballNativeOnline;
        namespace PBR=Poker3D::PinballRoom;
        namespace PBW=Poker3D::PinballRoomWire;
        const auto createPinballAuthorities=[]{
            return std::array<PBN::Authority,pinballCount>{PBN::Authority{0},PBN::Authority{1},PBN::Authority{2},PBN::Authority{3}};
        };
        auto pinballAuthorities=createPinballAuthorities();
        PBW::CabinetGuest pinballReplicas;
        std::array<std::unique_ptr<Poker3D::PinballCaldera::Port>,pinballCount> pinballRoomPhysics;
        std::array<std::uint32_t,PBR::seats> pinballLobbySequences{};
        std::uint64_t pinballJoinAt=0,pinballJoinBase=0,pinballSendAt=0,pinballBroadcastAt=0;
        std::uint32_t pinballSequence=0;
        std::optional<PBR::Token> pinballInputToken;
        std::optional<unsigned> pinballLastControls;
        Poker3D::NeutralInputRelease pinballOnlineExit;
        bool pinballOnlineArmed=false;
        const auto clearOnlinePinball=[&] {
            for(auto& port:pinballRoomPhysics)port.reset();
            pinballAuthorities=createPinballAuthorities();pinballReplicas.reset();pinballLobbySequences={};
            pinballJoinAt=pinballJoinBase=pinballSendAt=pinballBroadcastAt=0;
            pinballSequence=0;pinballInputToken.reset();pinballLastControls.reset();
            pinballOnlineArmed=false;pinballOnlineExit.suppress();
            if(pinballSavedCamera)closePinball(false);
        };
#endif
        std::array<std::optional<Poker3D::Phase2::Snapshot>,2> onlineSnapshots;
        std::array<std::optional<Poker3D::NextHand::Status>,2> onlineNextHand;
        std::array<std::array<std::optional<Poker3D::NextHand::Status>,Poker3D::Net::capacity>,2> sentNextHand{};
        Poker3D::NextHand::KeyEdge nextHandKey;
        namespace Mixed=Poker3D::MixedPoker;
        namespace MixedWire=Poker3D::MixedPoker::Wire;
        constexpr unsigned npcPokerTable=1;
        const auto roomPatron=Mixed::Identity::npc(101,1);
        namespace ONL=Poker3D::OnlineNpcLife;
        std::unique_ptr<ONL::Authority> onlinePatronLife;
        std::optional<ONL::Replica> guestPatronLife;
        std::optional<ONL::LootOffer> guestPatronLoot;
        std::uint32_t patronLootSequence=0;
        std::optional<Mixed::Identity> displayedPatronLife;
        bool displayedPatronDead=false,patronDevWas=false;
        const auto* patronDevFlag=std::getenv("POKER3D_NPC_LIFECYCLE_DEV");
        const bool patronLifeDev=patronDevFlag&&std::string_view(patronDevFlag)=="1";
        std::optional<Mixed::View> onlineMixedView;
        MixedWire::PoseReplica mixedPatronPose;
        Mixed::RoamingPatron roamingPatron;
        std::unique_ptr<Mixed::MigratingPatron> migratingPatron;
        Poker3D::NpcPractice::Navigate patronNav;
        std::function<bool(glm::vec3)> patronClear;
        std::function<bool(glm::vec3,glm::vec3)> patronStep;
        bool patronHasCache=false;
        namespace NP=Poker3D::NpcPopulation;
        NP::LiveRoam livePopulation;
        NP::LiveReplica remotePopulation;
        MixedWire::BaccaratSeatOwner populationSeatOwner{};
        std::array<NP::LiveRoam::PeerCursor,Poker3D::Net::capacity> populationCursors;
        std::array<std::unique_ptr<Poker3D::AvatarPreview>,8> populationAvatars;
        std::array<std::optional<Mixed::Identity>,8> populationVisualLife;
        std::array<bool,8> populationVisualDead{};
        bool populationDevWas=false;
        const auto clearPopulation=[&]{livePopulation={};remotePopulation.clear();populationCursors={};populationSeatOwner={};populationVisualLife={};populationVisualDead={};populationDevWas=false;
            for(auto& avatar:populationAvatars)if(avatar)avatar->hideAll();};
        auto patronWalk=walk;
        std::uint32_t patronPoseSequence=0;
        Round::ClockMs patronSendAt=0;
        std::unique_ptr<Poker3D::AvatarPreview> patronAvatar,baccaratPatronAvatar,blackjackPatronAvatar;
        const auto patronFrame=[&](std::uint32_t seq){return migratingPatron?migratingPatron->frame(seq):roamingPatron.frame(seq);};
        const auto patronPose=[&] {return patronFrame(1).pose;};
        const auto patronFeet=[&] {return migratingPatron?migratingPatron->feet():roamingPatron.feet();};
        const auto patronEnabled=[&] {return migratingPatron?migratingPatron->enabled():roamingPatron.enabled();};
        const auto updatePatronAvatar=[&](bool inside,float dt) {
            if(steamRoom&&steamRoom->isHost()&&onlinePatronLife){
                const auto before=onlinePatronLife->snapshot();
                const bool trigger=patronLifeDev&&inside&&glfwGetWindowAttrib(native,GLFW_FOCUSED)&&
                    glfwGetKey(native,GLFW_KEY_LEFT_CONTROL)==GLFW_PRESS&&glfwGetKey(native,GLFW_KEY_LEFT_SHIFT)==GLFW_PRESS&&
                    glfwGetKey(native,GLFW_KEY_4)==GLFW_PRESS;
                if(trigger&&!patronDevWas&&before.alive)if(const auto feet=migratingPatron?migratingPatron->neutralDeathFeet():roamingPatron.neutralDeathFeet()){
                    onlinePatronLife->setFeet(before.who,*feet);
                    onlineItems.receiveResolvedActorHealth({onlineItems.hostNpcEpoch(),
                        {ONL::address(before.who),onlinePatronLife->nextHealthRevision(),0.f}});
                }
                patronDevWas=trigger;
                if(onlinePatronLife->snapshot().alive){
                    if(migratingPatron)migratingPatron->tick(dt);else roamingPatron.tick(dt,hostTable);
                    onlinePatronLife->setFeet(onlinePatronLife->snapshot().who,patronFeet());
                } else if(onlinePatronLife->tick(dt,[&]()->std::optional<glm::vec3>{
                    const auto spawn=migratingPatron?migratingPatron->respawnFeet():roamingPatron.respawnFeet();if(!spawn)return {};
                    for(unsigned peer=0;peer<Poker3D::Net::capacity;++peer)if(steamRoom->peerReady(peer)){
                        const auto& p=steamRoom->poses()[peer];
                        if(p.active&&p.scene==Poker3D::Net::PoseScene::Interior&&glm::distance(*spawn,glm::vec3(p.x,p.y,p.z))<.8f)return {};
                    }
                    return spawn;
                })){
                    const auto state=onlinePatronLife->snapshot();
                    if(!(migratingPatron?migratingPatron->resume(state.who,state.feet):roamingPatron.resume(state.who,state.feet)))throw std::runtime_error("NPC respawn path rejected");
                    patronPoseSequence=0;patronSendAt=0;
                }
            }
            if(steamRoom&&steamRoom->isHost()&&steamRoom->mixedEnabled()){
                const bool trigger=patronLifeDev&&inside&&glfwGetWindowAttrib(native,GLFW_FOCUSED)&&
                    glfwGetKey(native,GLFW_KEY_LEFT_CONTROL)==GLFW_PRESS&&glfwGetKey(native,GLFW_KEY_LEFT_SHIFT)==GLFW_PRESS&&
                    glfwGetKey(native,GLFW_KEY_5)==GLFW_PRESS;
                if(trigger&&!populationDevWas){
                    for(const auto& life:livePopulation.states())if(life.alive){
                        if(onlineItems.receiveResolvedActorHealth({onlineItems.hostNpcEpoch(),
                            {ONL::address(life.who),livePopulation.nextHealthRevision(life.who),0.f}})==AH::Result::Died)break;
                    }
                }
                populationDevWas=trigger;
                livePopulation.tick(dt,[&](glm::vec3 spawn){
                    for(unsigned peer=0;peer<Poker3D::Net::capacity;++peer)if(steamRoom->peerReady(peer)){
                        const auto& p=steamRoom->poses()[peer];
                        if(p.active&&p.scene==Poker3D::Net::PoseScene::Interior&&glm::distance(spawn,glm::vec3(p.x,p.y,p.z))<.8f)return true;
                    }
                    return patronEnabled()&&glm::distance(spawn,patronFeet())<.8f;
                },[&](glm::vec3 feet)->std::optional<glm::vec3>{
                    std::optional<glm::vec3> nearest;float distance=2.f;
                    for(unsigned peer=0;peer<Poker3D::Net::capacity;++peer)if(steamRoom->peerReady(peer)){
                        const auto& pose=steamRoom->poses()[peer];const glm::vec3 p{pose.x,pose.y,pose.z};
                        if(!pose.active||pose.scene!=Poker3D::Net::PoseScene::Interior||onlineItems.down(peer)||std::abs(p.y-feet.y)>.35f)continue;
                        const float d=glm::distance(p,feet);if(d<distance){distance=d;nearest=p;}
                    }return nearest;
                });
            }
            if(inside&&steamRoom&&steamRoom->mixedEnabled()&&localSlot<Poker3D::Net::capacity){
                const auto& viewer=steamRoom->poses()[localSlot];
                std::vector<MixedWire::PoseFrame> frames;
                if(steamRoom->isHost())frames=livePopulation.all();
                else for(const auto& [id,frame]:remotePopulation.all()){(void)id;frames.push_back(frame);}
                std::vector<ONL::PublicState> lives;
                if(steamRoom->isHost())lives=livePopulation.states();
                else for(const auto& [id,replica]:remotePopulation.lives()){(void)id;if(replica.view())lives.push_back(*replica.view());}
                for(const auto& life:lives)if(!life.alive){
                    Poker3D::Net::Pose p{life.feet.x,life.feet.y,life.feet.z,0,0,0,true};p.scene=Poker3D::Net::PoseScene::Interior;
                    frames.push_back({life.who,1,p,2,4});
                }
                std::array<bool,8> shown{};
                for(const auto& frame:frames){const auto& p=frame.pose;
                    const auto it=std::find(NP::roamingIds.begin(),NP::roamingIds.end(),frame.npc.id);
                    if(it==NP::roamingIds.end()||glm::distance(glm::vec3(p.x,p.y,p.z),glm::vec3(viewer.x,viewer.y,viewer.z))>60.f)continue;
                    if(frame.table==1&&!steamRoom->isHost()&&!remotePopulation.pokerOwner(frame.npc))continue;
                    if(frame.table==MixedWire::baccaratSeatTable){
                        const auto state=cardTableRoom?cardTableRoom->view(CW::npcBaccaratKey):std::optional<CW::State>{};
                        if(!state||!CW::hasBaccaratPatron(*state)||(!steamRoom->isHost()&&!remotePopulation.seatedOwner(frame.npc)))continue;
                    }
                    const auto index=std::size_t(it-NP::roamingIds.begin());
                    auto& avatar=populationAvatars[index];
                    if(!avatar)avatar=std::make_unique<Poker3D::AvatarPreview>(*engine,eyeModel,stoolModel,true,unsigned(index%3)+1,&avatars);
                    const auto life=std::find_if(lives.begin(),lives.end(),[&](const auto& value){return value.who==frame.npc;});
                    if(life==lives.end())continue;
                    if(populationVisualLife[index]!=life->who){avatar->clearFloorFall(0);populationVisualLife[index]=life->who;populationVisualDead[index]=false;}
                    if(!life->alive&&!populationVisualDead[index]){
                        queueSpecificAvatarFall(*avatar,0,life->feet,false,patronWalk);populationVisualDead[index]=true;
                    }
                    avatar->advance(std::clamp(dt,0.f,.05f),false,{p.x,p.y,p.z},p.yaw,static_cast<Poker3D::Motion>(p.motion),p.phase,0.f);shown[index]=true;
                }
                for(std::size_t i=0;i<shown.size();++i)if(!shown[i]&&populationAvatars[i]){
                    populationAvatars[i]->hideAll();populationVisualLife[i].reset();populationVisualDead[i]=false;
                }
            } else {for(auto& avatar:populationAvatars)if(avatar)avatar->hideAll();populationVisualLife={};populationVisualDead={};}
            if(blackjackPatronAvatar) {
                const auto state=cardTableRoom?cardTableRoom->view(CW::npcBlackjackKey):std::optional<CW::State>{};
                const auto anchor=cardTableAnchor(CW::npcBlackjackKey,CW::npcBlackjackChair);
                if(inside&&steamRoom&&steamRoom->mixedEnabled()&&state&&CW::hasBlackjackPatron(*state)&&anchor) {
                    const auto towards=CasinoLayout::cardTableOrigin(1,CW::npcBlackjackKey.table)-*anchor;
                    blackjackPatronAvatar->advance(std::clamp(dt,0.f,.05f),false,*anchor,
                        std::atan2(towards.x,towards.z),Poker3D::Motion::Sit,1.f,0.f);
                } else blackjackPatronAvatar->hideAll();
            }
            if(!patronAvatar)return;
            std::optional<Poker3D::Net::Pose> pose;
            std::optional<ONL::PublicState> life;
            if(inside&&steamRoom&&steamRoom->mixedEnabled()){
                if(steamRoom->isHost()&&onlinePatronLife)life=onlinePatronLife->snapshot();
                else if(guestPatronLife&&guestPatronLife->view())life=*guestPatronLife->view();
                if(life&&!life->alive) {
                    pose=Poker3D::Net::Pose{life->feet.x,life->feet.y,life->feet.z,0,0,0,true};
                } else if(life&&steamRoom->isHost()&&patronEnabled())pose=patronPose();
                else if(life&&mixedPatronPose.frame()&&mixedPatronPose.frame()->npc==life->who&&
                        (mixedPatronPose.frame()->table!=MixedWire::baccaratSeatTable||remotePopulation.seatedOwner(life->who)))pose=mixedPatronPose.frame()->pose;
            }
            if(!pose){patronAvatar->hideAll();displayedPatronLife.reset();displayedPatronDead=false;return;}
            if(displayedPatronLife!=life->who){patronAvatar->clearFloorFall(0);displayedPatronLife=life->who;displayedPatronDead=false;}
            if(!life->alive&&!displayedPatronDead){
                queueSpecificAvatarFall(*patronAvatar,0,life->feet,false,patronWalk);
                displayedPatronDead=true;
            }
            patronAvatar->advance(std::clamp(dt,0.f,.05f),false,{pose->x,pose->y,pose->z},pose->yaw,
                static_cast<Poker3D::Motion>(pose->motion),pose->phase,0.f);
        };
        auto& onlineSnapshot=onlineSnapshots[0]; // The cat still belongs to table 1.
        const auto localPokerHand=[&]() -> std::optional<unsigned> {
            if(!steamRoom || localSlot>=Poker3D::Net::capacity) return {};
            if(steamRoom->isHost()) return hostTable.activeTable(localSlot);
            for(unsigned table=0;table<tableCount;++table) {
                const auto& state=onlineSnapshots[table];
                if(state && state->street>=Poker3D::Street::Preflop && state->street<=Poker3D::Street::River &&
                   Poker3D::Phase2::validPeer(state->recipient)&&state->players[state->recipient].inHand) return table;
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
        std::array<std::array<Poker3D::ChipLook,4>,2> renderedChipLooks{};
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
            std::array<std::uint32_t,4> generations{};
            if(steamRoom->mixedEnabled())for(unsigned i=0;i<4;++i)generations[i]=steamRoom->mixedGeneration(i);
            hostTable.sync(connected,seatsForRouter,generations);
            for(const auto& entry:worldItems.items()) if(entry && entry->chair) {
                const auto key=entry->chair->key;
                unsigned occupant=Poker3D::Net::capacity;
                for(unsigned peer=0;peer<seatsForRouter.size();++peer)
                    if(connected[peer] && (key.game==Cushion::Game::Roulette ?
                       (key.table<rouletteNet.size() && rouletteNet[key.table].gate.occupied()[peer]==key.chair) :
                       (seatsForRouter[peer] && seatsForRouter[peer]->table==key.table &&
                        seatsForRouter[peer]->stool==static_cast<int>(key.chair)))) {occupant=peer;break;}
                onlineItems.observeCushion(*steamRoom,worldItems,key,occupant<Poker3D::Net::capacity,
                    occupant<Poker3D::Net::capacity?occupant:0u,onlineItemCue);
            }
        };
        const auto updatePokerAutoStart=[&] {
            const auto now=Poker3D::Phase2::HostTable::Clock::now();
            std::array<bool,Poker3D::Net::capacity> pendingRoulette{};
            for(unsigned peer=0;peer<pendingRoulette.size();++peer)
                pendingRoulette[peer]=!RW::availableForOtherGame(rouletteNet,peer,netClock()) ||
                    bubbleReserved(peer)||(cardTableRoom && cardTableRoom->walletBusy(peer));
            Poker3D::advanceHostPokerFrame(hostTable,now,[&](auto handActive) {
                steamRoom->completePokerLeaves(handActive);
            },{},pendingRoulette);
        };
        const auto netWallet=[&](unsigned peer) {
            const auto w=hostTable.cashierState(static_cast<int>(peer));
            return Round::Wallet{w?static_cast<unsigned>(std::max(0,w->chips)):0,onlineItems.hostTickets(peer)};
        };
        const auto setNetChips=[&](unsigned p,const Round::Wallet& w) {
            if(w.chips>Round::chipLimit) return false;
            std::array<std::optional<int>,Round::SeatCount> next{};
            next[p]=static_cast<int>(w.chips);
            return hostTable.commitRouletteBalances(next);
        };
        const auto rouletteFree=[&](unsigned peer,Round::ClockMs time,unsigned skip=Roulette::tableCount) {
            return RW::availableForOtherGame(rouletteNet,peer,time,skip);
        };
        std::array<RQ::Identity,Poker3D::Net::capacity> recoveryIdentity{};
        const auto recoveryBalance=[&](unsigned peer)->RI::Balance {
            if(!steamRoom||!steamRoom->isHost()||peer>=Poker3D::Net::capacity||!steamRoom->peerReady(peer))return{};
            const auto& pose=steamRoom->poses()[peer];
            const auto eye=peer==0?glm::vec3(walk.eye.x,1.4f,walk.eye.z):glm::vec3(pose.x,1.4f,pose.z);
            const bool floor=peer==0?jump.canSit()&&std::abs(walk.eye.y-1.464f)<.35f:pose.active&&std::abs(pose.y)<.35f&&pose.motion<=static_cast<unsigned>(Poker3D::Motion::Run);
            const bool insideRoom=!casinoTravel||(peer==0?doorTravel.scene()==Entrance::Scene::Interior:pose.scene==Poker3D::Net::PoseScene::Interior);
            const bool rouletteSeated=std::any_of(rouletteNet.begin(),rouletteNet.end(),[&](const auto& station){return station.gate.seated(peer);});
            bool pinballRecoveryBusy=false;
#ifdef POKER3D_SCREEN_HUD
            pinballRecoveryBusy=std::any_of(pinballAuthorities.begin(),pinballAuthorities.end(),[&](const auto& cabinet){
                return PBR::maskContains(cabinet.queue(),peer)||
                    (cabinet.state().phase==PBR::Phase::Playing&&PBR::maskContains(cabinet.state().present,peer));
            });
#endif
            const bool clear=floor&&insideRoom&&!pinballRecoveryBusy&&!onlineItems.down(peer)&&hostTable.recoveryStanding(peer)&&!slotHeld(peer)&&!bubbleHeld(peer)&&!bubbleReserved(peer)&&rouletteFree(peer,netClock())&&!rouletteSeated&&
                !(cardTableRoom&&(cardTableRoom->walletBusy(peer)||cardTableRoom->seat(peer)))&&!(chessRoom&&chessRoom->seat(peer))&&recoveryClipboardReady&&Poker3D::RecoveryClipboard::publicReach(casinoInterior,eye);
            auto funds=hostTable.cashierState(peer);if(!funds)return {};
            return RI::Balance{funds->money,funds->chips,clear?0:1,clear,clear,false};
        };
        const auto recoveryHost=[&](unsigned peer,RQW::Intent intent,bool polling=false)->std::optional<RQW::OwnView> {
            if(!steamRoom||!steamRoom->isHost()||peer>=Poker3D::Net::capacity||!steamRoom->peerReady(peer))return {};
            const auto id=steamRoom->authenticatedPeer(peer);if(!id)return {};
            if(recoveryIdentity[peer]&&recoveryIdentity[peer]!=id)recoverySessions.disconnect(peer,recoveryAuthority);
            recoveryIdentity[peer]=id;syncOnlineSeats();const auto funds=recoveryBalance(peer);
            const bool clear=funds.clear&&!impossibleRoom.active(id);
            RQ::Balance b{funds.money,funds.chips,clear?0:1,clear};
            if(polling){(void)recoveryAuthority.status(id,b,recoveryClock());return {};}
            return recoverySessions.dispatch(recoveryAuthority,peer,id,intent,b,recoveryClock(),[&](int credit,bool chips){return clear&&(chips?hostTable.creditRecoveryChips(peer,credit):hostTable.creditRecovery(peer,credit));});
        };
        const auto impossibleHost=[&](unsigned peer,RIW::Request request)->std::optional<RIW::OwnView>{
            if(!steamRoom||!steamRoom->isHost()||peer>=Poker3D::Net::capacity||!steamRoom->peerReady(peer))return{};
            const auto id=steamRoom->authenticatedPeer(peer);if(!id)return{};syncOnlineSeats();
            return impossibleRoom.request(peer,id,std::move(request));
        };
        const auto bubblePermit=[&](unsigned peer,unsigned stand){
            if(!steamRoom||peer>=Poker3D::Net::capacity||!steamRoom->peerReady(peer)||onlineItems.down(peer)||
               slotHeld(peer)||(chessRoom&&chessRoom->seat(peer))||(cardTableRoom&&cardTableRoom->seat(peer))||
               Poker3D::TableSeatWire::table(steamRoom->seatTagFor(peer))<tableCount||
               std::any_of(rouletteNet.begin(),rouletteNet.end(),[&](const auto& station){return station.gate.seated(peer);}))return false;
            const auto& p=steamRoom->poses()[peer];
            const auto feet=peer==0?walk.eye-glm::vec3(0,1.464f,0):glm::vec3(p.x,p.y,p.z);
            return p.active&&p.scene==Poker3D::Net::PoseScene::Interior&&Poker3D::BubblePreview::near(bubblePreview,stand,feet);
        };
        const auto bubbleOtherGross=[&](unsigned p)->std::uint64_t{
            return hostTable.pendingPokerChipCeiling(p)+RW::otherExposure(rouletteNet,p,static_cast<unsigned>(rouletteNet.size())).chips;
        };
        BR::Tick bubbleTestOffset{};
        const auto bubbleClock=[&]{return static_cast<BR::Tick>(netClock())+bubbleTestOffset;};
        const auto handleBubble=[&](unsigned peer,const BR::Intent& cmd){
            if(!bubbleHost||!steamRoom||!steamRoom->peerReady(peer))return false;
            syncOnlineSeats();
            bubbleHost->connect(peer);
            // For an existing reservation, other table mutations are fenced
            // at their authority. Non-funding actions remain possible.
            const auto permitted=[&](unsigned p,unsigned stand){
                return bubblePermit(p,stand)&&(cmd.action!=BR::Action::Place||
                    (rouletteFree(p,netClock())&&!hostTable.activeTable(p)&&
                     !(cardTableRoom&&cardTableRoom->walletBusy(p))));
            };
            const auto receipt=bubbleHost->consume(peer,cmd,bubbleClock(),permitted,bubbleOtherGross);
            if(receipt==BR::Status::Applied){
                if(cmd.action==BR::Action::Claim){
                    const auto& p=steamRoom->poses()[peer];
                    legacyBubbleAuthority.capture(peer,peer==0?walk.eye-glm::vec3(0,1.464f,0):glm::vec3(p.x,p.y,p.z));
                }else if(cmd.action==BR::Action::Leave)legacyBubbleAuthority.clear(peer);
            }
            return true;
        };
        const auto sendBubble=[&](const BR::Intent& cmd){
            if(!steamRoom)return false;
            if(steamRoom->isHost())return handleBubble(0,cmd);
            if(cmd.action==BR::Action::Claim){
                const auto feet=walk.eye-glm::vec3(0,1.464f,0);
                steamRoom->checkpointGuestPose({feet.x,feet.y,feet.z,std::atan2(camera.forward.x,camera.forward.z),0.f,
                    static_cast<std::uint8_t>(Poker3D::Motion::Idle),true,{},{},{},Poker3D::Net::PoseScene::Interior});
            }
            return steamRoom->sendBubbleIntent(cmd);
        };
        const auto updateBubbleRoom=[&]{
            if(!bubbleHost||!steamRoom)return;
            syncOnlineSeats();
            for(unsigned peer=0;peer<Poker3D::Net::capacity;++peer)
                if(steamRoom->peerReady(peer))bubbleHost->connect(peer);
            bubbleHost->tick(bubbleClock(),bubblePermit,bubbleOtherGross,[&]{
                if(bubbleOnlineSmoke)return BR::Dice{3,4};
                std::uniform_int_distribution<unsigned> die(1,6);
                return BR::Dice{static_cast<std::uint8_t>(die(bubbleDice)),static_cast<std::uint8_t>(die(bubbleDice))};
            });
            for(unsigned peer=0;peer<BR::seats;++peer)if(!bubbleHost->stand(peer))legacyBubbleAuthority.clear(peer);
            bubbleState=bubbleHost->own(0);
            for(unsigned peer=1;peer<Poker3D::Net::capacity;++peer)if(steamRoom->peerReady(peer)){
                if(const auto own=bubbleHost->own(peer)){
                    const auto payload=BW::encodeState(*own);
                    if(!payload.empty()&&bubbleSent[peer]!=payload&&steamRoom->sendBubbleState(peer,*own))bubbleSent[peer]=payload;
                }
            }
        };
        const auto handleRoulette=[&](unsigned peer,RW::Command cmd) {
            if(!steamRoom || !steamRoom->isHost() || !casinoInterior || peer>=Poker3D::Net::capacity || cmd.table>=rouletteNet.size()) return;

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
            auto other=RW::otherExposure(rouletteNet,peer,cmd.table);
            other.chips+=hostTable.pendingPokerChipCeiling(peer);
            if(hostTable.activeTable(peer)) other.tickets+=3;
            const bool zeroPokerStack=cmd.action==RW::Action::Place && RW::valid(cmd) &&
                w.chips>=RW::denominations[cmd.chip] &&
                !hostTable.rouletteDebitAllowed(peer,static_cast<int>(w.chips-RW::denominations[cmd.chip]));
            if(rouletteGate.apply(peer,cmd,{steamRoom->peerReady(peer),pose.active &&
                pose.scene==Poker3D::Net::PoseScene::Interior, near && glm::length(glm::vec2(p.x-sp.x,p.z-sp.z))<.90f,
                steamRoom->seatTagFor(peer)<Poker3D::TableSeatWire::noSeat || slotHeld(peer) || bubbleHeld(peer) || zeroPokerStack ||
                (cmd.action==RW::Action::Place&&bubbleReserved(peer)) ||
                (cardTableRoom && (cardTableRoom->seat(peer) ||
                    (cmd.action==RW::Action::Place && cardTableRoom->walletBusy(peer)))) ||
                (chessRoom && chessRoom->seat(peer)) ||
                !RW::canSitAtRoulette(rouletteNet,peer,cmd.table)},
                time,netRound,w,other)==RW::Result::Accepted) {
                if(w.chips!=prior) {
                    if(!setNetChips(peer,w)) netRound=oldRound;
                    else station.sendAt=0; // Publish the confirmed debit/refund on the next host update.
                }
                if(cmd.action==RW::Action::Sit && netRound.snapshot(time).phase==Round::Phase::Idle) netRound.open(time);
                if(cmd.action==RW::Action::Sit || cmd.action==RW::Action::Stand) syncOnlineSeats();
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
        const auto pintHostActor=[&](unsigned peer){
            BP::Actor actor;
            if(!steamRoom||!steamRoom->isHost()||!steamRoom->peerReady(peer))return actor;
            actor.pose=steamRoom->poses()[peer];
            const bool rouletteSeated=std::any_of(rouletteNet.begin(),rouletteNet.end(),[&](const auto& station){return station.gate.seated(peer);});
            bool pinballSeated=false;
#ifdef POKER3D_SCREEN_HUD
            pinballSeated=std::any_of(pinballAuthorities.begin(),pinballAuthorities.end(),[&](const auto& cabinet){
                return PBR::maskContains(cabinet.queue(),peer)||
                    (cabinet.state().phase==PBR::Phase::Playing&&PBR::maskContains(cabinet.state().present,peer));
            });
#endif
            actor.standing=actor.pose.active&&actor.pose.motion<=static_cast<unsigned>(Poker3D::Motion::Run)&&
                steamRoom->seatTagFor(peer)==Poker3D::TableSeatWire::noSeat&&!slotHeld(peer)&&!bubbleHeld(peer)&&!rouletteSeated&&
                !pinballSeated&&!(cardTableRoom&&cardTableRoom->seat(peer))&&!(chessRoom&&chessRoom->seat(peer));
            actor.emptyOtherHand=onlineItems.publicEquipped(*steamRoom,peer)==Poker3D::Net::EquippedVisual::Empty;
            actor.interactionAllowed=!onlineItems.down(peer);
            return actor;
        };
        const auto updateBarPintHost=[&]{
            if(!barPintHost||!steamRoom||!steamRoom->isHost())return;
            for(unsigned peer=0;peer<Poker3D::Net::capacity;++peer) {
                if(!steamRoom->peerReady(peer)){barPintHost->depart(peer);pintSent[peer].reset();continue;}
                if(!barPintHost->bind(peer,steamRoom->authenticatedPeer(peer)))continue;
                barPintHost->reconcile(peer,pintHostActor(peer));
            }
            for(unsigned peer=1;peer<Poker3D::Net::capacity;++peer)
                if(auto state=barPintHost->frame(peer);state&&state!=pintSent[peer]&&steamRoom->sendTableState(peer,BPW::encode(*state)))pintSent[peer]=state;
        };
        const auto publishTable = [&] {
            if(!steamRoom || !steamRoom->isHost()) return;
            syncOnlineSeats();impossibleRoom.expire();
            updateBarPintHost();
            for(unsigned peer=0;peer<recoveryIdentity.size();++peer)if(recoveryIdentity[peer]&&recoveryAuthority.active(recoveryIdentity[peer])){
                if(!steamRoom->peerReady(peer)){recoverySessions.disconnect(peer,recoveryAuthority);recoveryIdentity[peer]=0;continue;}
                // Losing the desk or opening any game invalidates the outstanding attempt, even without a new quiz packet.
                (void)recoveryHost(peer,RQW::Intent{RQW::Action::Open},true);
            }
            onlineWallet=hostTable.cashierState(0);
            for(unsigned table=0;table<tableCount;++table) {
                auto& local=onlineSnapshots[table];
                local=hostTable.snapshot(0,table);
                if(hostTable.mixedEnabled(table))onlineMixedView=hostTable.mixedView(0);
                onlineNextHand[table]=hostTable.nextHandStatus(0,table);
                if(local->street==Poker3D::Street::Complete && rewardedHand[table]!=local->handId) {
                    rewardedHand[table]=local->handId;
                    const auto rewardId=++roomReward;
                    for(unsigned i=0;i<Poker3D::Net::capacity;++i)
                        if(const auto reward=hostTable.prizeWin(static_cast<int>(i),table);reward)
                            onlineItems.award(*steamRoom,i,rewardId,*reward);
                    hostTable.markResultPublished(table,local->handId);
                }
            }
            for(unsigned i=1;i<Poker3D::Net::capacity;++i) {
                if(!steamRoom->peerReady(i)) {
                    for(auto& sent:sentRevisions) sent[i].reset();
                    for(auto& sent:sentNextHand) sent[i].reset();
                    sentWallet[i].reset(); continue;
                }
                if(const auto balance=hostTable.cashierState(static_cast<int>(i));balance && sentWallet[i]!=balance &&
                   steamRoom->sendTableState(i,Poker3D::CashierWire::encodeState(*balance))) sentWallet[i]=balance;
                for(unsigned table=0;table<tableCount;++table) {
                    const auto state=hostTable.snapshot(static_cast<int>(i),table);
                    if(sentRevisions[table][i]!=state.revision || sentCountdown[table][i]!=state.countdownSeconds ||
                       (hostTable.mixedEnabled(table)&&netClock()>=patronSendAt)) {
                        const auto mixed=hostTable.mixedEnabled(table)?hostTable.mixedView(i):std::nullopt;
                        const bool sent=mixed?steamRoom->sendMixedState(i,MixedWire::encodeView(*mixed)):
                            (!hostTable.mixedEnabled(table)&&steamRoom->sendTableState(i,Poker3D::TableSeatWire::encodeSnapshot(table,state)));
                        if(sent) {
                            sentRevisions[table][i]=state.revision; sentCountdown[table][i]=state.countdownSeconds;
                        }
                    }
                    const auto vote=hostTable.nextHandStatus(static_cast<int>(i),table);
                    if(sentNextHand[table][i]!=vote &&
                       steamRoom->sendTableState(i,Poker3D::NextHand::encode(vote)))
                        sentNextHand[table][i]=vote;
                }
            }
            if(hostTable.mixedEnabled(npcPokerTable)&&onlinePatronLife&&netClock()>=patronSendAt) {
                patronSendAt=netClock()+100;
                const auto life=onlinePatronLife->snapshot();
                Mixed::Identity actualOwner{};
                if(cardTableRoom)if(auto* bac=cardTableRoom->migratingBaccaratAuthority())if(auto who=bac->seatedBaccaratPatron())actualOwner=Mixed::Identity::npc(who->id,who->generation);
                if(populationSeatOwner.revision==0||populationSeatOwner.who!=actualOwner){populationSeatOwner.who=actualOwner;++populationSeatOwner.revision;}
                const auto packet=life.alive?MixedWire::encodePoseFrame(patronFrame(++patronPoseSequence)):std::string{};
                for(unsigned peer=1;peer<Poker3D::Net::capacity;++peer)
                    if(steamRoom->peerReady(peer)){
                    steamRoom->sendMixedState(peer,MixedWire::encodeBaccaratSeatOwner(populationSeatOwner));
                    steamRoom->sendMixedState(peer,MixedWire::encodeLife(life));
                    steamRoom->sendMixedState(peer,MixedWire::encodeLootOffer(onlinePatronLife->offer()));
                    if(life.alive){steamRoom->sendMixedState(peer,MixedWire::encodeRoster({life.who}));steamRoom->sendMixedState(peer,packet);}
                    const auto& viewer=steamRoom->poses()[peer];
                    for(const auto& update:livePopulation.collectUpdates({viewer.x,viewer.y,viewer.z},float(netClock())/1000.f,populationCursors[peer])){
                        steamRoom->sendMixedState(peer,MixedWire::encodeLife(update.life));
                        if(!update.life.alive)steamRoom->sendMixedState(peer,MixedWire::encodeLootOffer(update.offer));
                        if(update.pose)steamRoom->sendMixedState(peer,MixedWire::encodeRoamer(*update.pose));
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
        std::optional<glm::vec2> pokerEntryLook;
        float rouletteBlend=0.f;
        Poker3D::RouletteCinematic::View rouletteCinematic;
        int rouletteSeat=-1;
        unsigned rouletteTable=0;
        bool rouletteMenu=false,rouletteJustSat=false,rouletteWasE=false,rouletteWasB=false,rouletteWasMouse=false;
        bool rouletteWasPlus=false,rouletteWasMinus=false,rouletteWasUndo=false;
        const auto resetRoomPosition = [&](unsigned slot) {
            pokerEntryLook.reset();
            rouletteSeat=-1;rouletteTable=0;rouletteMenu=false;rouletteJustSat=false;
            rouletteWasE=rouletteWasB=rouletteWasMouse=rouletteWasPlus=rouletteWasMinus=rouletteWasUndo=false;
            rouletteBlend=0.f;rouletteCinematic={};rouletteBets={};
            walk.eye = casinoInterior ? CasinoLayout::lobbySpawn+glm::vec3(0,1.464f,0) :
                glm::vec3(spawnX[slot],1.464f,2.12f);
            walk.velocity = glm::vec3(0.f);
            jump = Poker3D::JumpController{};
            pendingSeat.reset(); seatWait=0.f; seatNoticeTime=0.f; pokerLeaveQueued=false;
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
        menus.bindSettings([&]{return jukebox.settingsGains();},[&](const auto& draft){jukebox.applySettingsGains(draft);});
#if defined(POKER3D_SCREEN_SPRITES)
        Poker3D::PlayerMapV004::Model playerMap;
        std::optional<Poker3D::PlayerMapV004::View> playerMapView;
        if(casinoInterior && !tableLab && !frameLimit && Poker3D::PlayerMapV004::assetsPresent())playerMapView.emplace(*engine);
#endif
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
            pendingSoloThrow=0; avatars.finishPropThrow(0,false);
            houseAccentStarted={};ordinaryAccent={};
            worldItems.clear(); drawHeldInventory(false);
#ifdef POKER3D_STEAM_PLAYTEST
            pendingDuckShove={};
            drawReplicatedItems(false);
            drawRemoteHeldItems(nullptr);
#endif
#ifdef POKER3D_SCREEN_HUD
            activeGames={};cardHudMemory={};soloBacId={};soloBjId={};soloBacBet={};soloBjBet={};
            for(const auto* key:activeGameKeys){roomHud.remove(key);for(unsigned j=1;j<4;++j)roomHud.remove(std::string(key)+".continuation"+std::to_string(j));}
#ifdef POKER3D_SCREEN_SPRITES
            trackerChessBoard.clear();trackerCards.clear();
#endif
#endif
            for(const char* k:{"chess.turn","chess.status","chess.help","chess.prompt","chess.export","chess.export-notice"}) roomHud.remove(k);
            roomHud.remove("inventory.pickup");
            for(const char* k:{"slots.prompt","slots.title","slots.reels","slots.stake","slots.controls","slots.notice","slots.bonus.title","slots.bonus.0","slots.bonus.1","slots.bonus.2","slots.bonus.3","slots.bonus.4","slots.bonus.5",
                "craps.prompt","craps.status","craps.selection","craps.controls","craps.away"}) roomHud.remove(k);
            roomHud.remove("room.jukebox");
            drawTurnNotice(false,0);
            for (const char* k : {"wallet.cash","wallet.chips","holdem.pot","holdem.turn",
                                  "holdem.actions","holdem.views","room.host-id","room.seat-notice","room.poker-countdown","room.poker-leave","room.cat-pet",
                                  "roulette.status","roulette.bet","roulette.enter","roulette.winner","roulette.prompt","seat.escrow"})
                roomHud.remove(k);
            Poker3D::RouletteHud::clear(roomHud);
            rouletteHud.clear();
            walletHud.clear();
            vitalsHud.clear();
            vitals={};death={};respawning.reset();respawnClear=true;
            deathHud.input(native,false,false);deathHud.draw(native,death);
        };
#ifdef POKER3D_CASINO_ARCADE
        std::optional<decltype(camera)> arcadeSaved;
        workshop::KeyFence arcadeKeys;
        bool arcadeNeutralFence=false,arcadeFocused=false;
        Poker3D::NeutralHud arcadeHud(*engine);
#endif
        const auto toTitle = [&](const std::string& notice = {}) {
            clearWheelFoley();
#ifdef POKER3D_CASINO_ARCADE
            if(arcadeCabinet)arcadeCabinet->leave();
            arcadeSaved.reset();arcadeNeutralFence=arcadeFocused=false;
            arcadeHud.remove("arcade.controls");
#endif
#ifdef POKER3D_STEAM_PLAYTEST
            if(pinballOnlineRequested)clearOnlinePinball();
#endif
#ifdef POKER3D_STEAM_PLAYTEST
            localCardPending.reset(); pendingCardBet.reset(); cardWasSeated=false; cardOnlineEngaged=false; cardBWas=false; cardKeysWas={}; baccaratStakeWas={}; baccaratStakeIndex=0; blackjackStakeWas={}; blackjackOnlineWager=Poker3D::BlackjackStake::defaultBet;
            bubbleHost.reset();bubbleState.reset();bubbleControls.reset();legacyBubbleAuthority={};legacyBubbleCamera.reset();legacyBubbleThird.reset();legacyBubbleYaw.reset();legacyBubbleCursor.reset();legacyBubbleDeferredCursor.reset();legacyBubbleRendered.reset();legacyBubbleFence={};legacyBubbleNeutral=true;bubbleSent={};bubbleToastRound=0;bubbleToastUntil=0;
            migratingPatron.reset(); slotRoom.reset(); chessRoom.reset(); cardTableRoom.reset(); steamRoom.reset(); lobby.leave();
            barPintHost.reset();barPintReplica.reset();pintSent={};barPintSequence=0;pintAbandonSent=false;barPintControls={};
            barPintRoom=BP::Room(1);(void)barPintRoom.bind(0,1,1);updatePintAvatar();renderBarPint();roomHud.remove("bar.pint");
            remoteFootsteps.reset();
            for(auto& view:onlineViews) if(view) view->clear();
            onlineView=nullptr; onlineSnapshots={}; onlineNextHand={}; sentNextHand={}; renderedRevision={}; sentRevisions={}; sentCountdown={};
            focusedTable=occupiedTable=0; rewardedHand={}; roomReward=0; onlineWallet.reset(); sentWallet={};
            onlinePatronLife.reset();guestPatronLife.reset();guestPatronLoot.reset();patronLootSequence=0;displayedPatronLife.reset();displayedPatronDead=false;patronDevWas=false;
            hostTable.reset();clearPopulation();migratingPatron.reset();patronNav={};patronClear={};patronStep={};patronHasCache=false;onlineMixedView.reset();mixedPatronPose={};roamingPatron=Mixed::RoamingPatron{};patronPoseSequence=0;patronSendAt=0;
            if(patronAvatar)patronAvatar->hideAll();
            if(baccaratPatronAvatar)baccaratPatronAvatar->hideAll();
            if(blackjackPatronAvatar)blackjackPatronAvatar->hideAll();
            recoveryAuthority=RQ::Authority{};recoverySessions=RQW::SessionGate{};recoveryProvisionAttempted=false;recoveryIdentity={};impossibleRoom.reset();
#if defined(POKER3D_SCREEN_HUD) && defined(POKER3D_SCREEN_SPRITES)
            recoveryUi.reset();impossibleUi.resetConnection();impossibleNotesHandoff=false;RQ::draw(recoveryQuizHud,recoveryUi,Poker3D::HudViewport(native),false);impossibleUi.draw(impossibleHud,Poker3D::HudViewport(native),RI::Clock::now());
#endif
            onlineItems.begin(false);
            catReplica={}; onlineCatStarted=false; catBroadcast=0.f;
            lastCatHand=0; catPetEvent=0; catPetter=Poker3D::Net::capacity;
            if(cat) cat->hide();
#endif
            resetSlotApp();
            localChess=chess::Room{}; chessOwn.reset(); chessPending=false; chessSelected=chessPromotionTarget=-1;
            remotePoses=nullptr; localSlot=0; showHostId=false; inRoom=false;
            clearCrapsDice(); bubblePreviousThirdPerson.reset(); bubbleSolo.reset(); crapsSolo.reset(); holdem.reset(); resetRoomPosition(0); avatars.hideAll(); clearRoomHud();
            physicsDebug=false; engine->setPhysicsDebugDraw(false); drawPlayerColliders(false);
            showInteractionBounds=false; clearWires();
            sceneCollisionEnabled=false; clearSceneCollision();
            setGameplayCursor(false); glfwSetWindowTitle(native,"Poker3D");
            menus.openTitle(notice);
        };
        if (titleLaunch) clearRoomHud();
#endif
#ifdef POKER3D_STEAM_PLAYTEST
#ifdef POKER3D_SCREEN_HUD
        const auto pinballPeerPermitted=[&](unsigned slot,unsigned cabinet,bool facing) {
            if(!steamRoom || !steamRoom->isHost() || !steamRoom->peerReady(slot) || onlineItems.down(slot) ||
               slotHeld(slot) || bubbleHeld(slot) || (cardTableRoom && cardTableRoom->seat(slot)) || (chessRoom && chessRoom->seat(slot)) ||
               steamRoom->seatTagFor(slot)<Poker3D::TableSeatWire::noSeat) return false;
            for(const auto& r:rouletteNet)if(r.gate.seated(slot))return false;
            const auto& p=steamRoom->poses()[slot];
            namespace PB=Poker3D::PinballPlacement;
            if(!p.active || p.scene!=Poker3D::Net::PoseScene::Interior ||
               p.motion==static_cast<std::uint8_t>(Poker3D::Motion::Sit))return false;
            const glm::vec3 feet(p.x,p.y,p.z);
            const glm::vec3 aim(std::sin(p.yaw),0,std::cos(p.yaw));
            const auto origin=cabinetOrigin(cabinet);
            const auto to=origin-feet;
            return PB::approach(true,feet,facing?aim:to,origin);
        };
        const auto handlePinball=[&](unsigned peer,const PBW::TaggedIntent& message){
            if(!steamRoom||!steamRoom->isHost()||peer>=PBR::seats||message.cabinet>=pinballCount)return false;
            const auto& req=message.intent;
            if(PBN::lobbyIntent(req)){
                if(req.sequence<=pinballLobbySequences[peer])return false;
                pinballLobbySequences[peer]=req.sequence;
                if(req.action==PBR::Action::Join)for(unsigned i=0;i<pinballCount;++i){
                    const auto& other=pinballAuthorities[i];
                    if(PBR::maskContains(other.queue(),peer)||
                       (other.state().phase==PBR::Phase::Playing&&PBR::maskContains(other.state().present,peer)))return false;
                }
            }
            return pinballAuthorities[message.cabinet].intent(peer,req,
                pinballPeerPermitted(peer,message.cabinet,true),netClock());
        };
#endif
        const auto acceptPatronLoot=[&](unsigned peer,std::uint32_t generation,const ONL::LootIntent& request){
            if(!steamRoom||!steamRoom->isHost()||!steamRoom->peerReady(peer)||
               steamRoom->mixedGeneration(peer)!=generation)return false;
            const auto resolve=[&](Mixed::Identity human)->std::optional<ONL::HumanContext>{
                    const auto& pose=steamRoom->poses()[human.id];
                    if(!pose.active||pose.scene!=Poker3D::Net::PoseScene::Interior||pose.motion==Poker3D::Net::seatedPoseMotion||
                       steamRoom->seatTagFor(human.id)<Poker3D::TableSeatWire::noSeat||
                       (cardTableRoom&&cardTableRoom->seat(human.id))||(chessRoom&&chessRoom->seat(human.id))||
                       slotHeld(human.id)||bubbleHeld(human.id)||
                       std::any_of(rouletteNet.begin(),rouletteNet.end(),[&](const auto& t){return t.gate.seated(human.id);}))return {};
                    const auto owner=onlineItems.hostNpcLootOwner(*steamRoom,human.id);
                    if(!owner)return {};
                    return ONL::HumanContext{*owner,{pose.x,pose.y,pose.z}};
                };const auto clear=[&](glm::vec3 person,glm::vec3 corpse){
                    return Poker3D::BallPickup::clear(person+glm::vec3(0,1.2f,0),corpse+glm::vec3(0,.2f,0),
                        Poker3D::Net::PoseScene::Interior,itemVisibilityBoxes);
                };
            const auto human=Mixed::Identity::human(peer,generation);
            const bool accepted=request.corpse.id==101&&onlinePatronLife?onlinePatronLife->loot(human,request,resolve,clear):
                livePopulation.loot(human,request,resolve,clear);
            if(accepted){onlineItems.hostNpcLootChanged(peer);patronSendAt=0;}
            return accepted;
        };
        const auto setRoomPolicy = [&](Poker3D::Net::SteamRoom& room) {
            impossibleRoom.reset();
            if(room.isHost())if(auto bank=RI::Provision::fromEnvironment()){
                const bool ready=impossibleRoom.open(std::move(*bank),recoveryBalance,
                   [&](unsigned peer,int amount){return RI::creditImpossible(hostTable,peer,amount);},
                   [&](RI::Identity id){return recoveryAuthority.active(id);});
                if(!ready)std::cerr<<"Impossible host provision unavailable.\n";
            }
#if defined(POKER3D_SCREEN_HUD) && defined(POKER3D_SCREEN_SPRITES)
            impossibleUi.resetConnection();impossibleNotesHandoff=false;
#endif
            barPintHost.reset();barPintReplica.reset();pintSent={};barPintSequence=0;pintAbandonSent=false;barPintControls={};
            if(barPintGlass&&room.isHost()) {
                // Never reuse a room's epoch; per-connection host tokens are independent.
                const auto epoch=static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
                barPintHost.emplace(epoch?epoch:1);
            }
            onlinePatronLife.reset();guestPatronLife.reset();guestPatronLoot.reset();patronLootSequence=0;displayedPatronLife.reset();displayedPatronDead=false;patronDevWas=false;
            clearPopulation();migratingPatron.reset();patronNav={};patronClear={};patronStep={};patronHasCache=false;onlineMixedView.reset();mixedPatronPose={};roamingPatron=Mixed::RoamingPatron{};patronPoseSequence=0;patronSendAt=0;
            if(room.mixedEnabled()) {
                room.setNpcLootHandler([&](unsigned peer,std::uint32_t generation,const ONL::LootIntent& intent){acceptPatronLoot(peer,generation,intent);});
                if(!casinoInterior||tableCount<=npcPokerTable)throw std::runtime_error("NPC trial needs casino Poker 2.");
                if(room.isHost()&&!hostTable.enableMixed(tableLayouts[npcPokerTable]))
                    throw std::runtime_error("NPC test table could not acquire the room authority.");
                patronWalk=walk;patronWalk.roomTravel=nullptr;
                patronWalk.roomNavigation=CasinoLayout::permitsFeet;
                patronWalk.roomSupport=InteriorStairs::support;
                if(room.isHost()){
                    const auto clear=[&](glm::vec3 feet){return Poker3D::NpcNavigation::clear(patronWalk,feet);};
                    const auto step=[&](glm::vec3 a,glm::vec3 b){return Poker3D::NpcNavigation::segment(patronWalk,a,b);};
                    Poker3D::NpcPractice::Navigate route=[step](glm::vec3 a,glm::vec3 b)->std::optional<Poker3D::NpcPractice::Path>{
                        if(!step(a,b))return {};return Poker3D::NpcPractice::Path{b};};
                    std::optional<glm::vec3> longRest;
#ifdef POKER3D_NPC_NAV
                    if(auto mesh=Poker3D::NpcNavigation::load("assets/nav/casino.nav")){
                        route=Poker3D::NpcNavigation::provider(patronWalk,std::move(mesh));patronHasCache=true;
                        longRest=CasinoLayout::shellOrigin+glm::vec3{-36,0,0};
                    }
#endif
                    patronNav=route;patronClear=clear;patronStep=step;
                    if(!roamingPatron.configure(roomPatron,tableLayouts[npcPokerTable],route,clear,step,longRest))
                        std::cout<<"Mixed patron: no safe route, no physical NPC claim.\n";
                    else std::cout<<"Mixed patron: host-authoritative wandering, long route "<<roamingPatron.hasLongRest()<<"\n";
                }
                if(room.isHost()&&patronHasCache&&roamingPatron.enabled()){
                    const unsigned count=NP::configuredCount(std::getenv("POKER3D_NPC_COUNT"));
                    if(livePopulation.configure(count-2,hostTable.npcWallets(),patronNav,patronClear,patronStep,roamingPatron.feet()))
                        {for(const auto& frame:livePopulation.all())if(!hostTable.mixedAuthority()->registerNpc(frame.npc))throw std::runtime_error("NPC Poker registration failed");
                        std::cout<<"Experimental NPC population: "<<count<<" requested, "<<livePopulation.size()<<" additional host roaming patrons.\n";}
                    else std::cout<<"Experimental NPC population: no complete safe route set; additional patrons disabled.\n";
                }
                if(!patronAvatar)patronAvatar=std::make_unique<Poker3D::AvatarPreview>(*engine,eyeModel,stoolModel,true,2,&avatars);
                patronAvatar->hideAll();
                room.setMixedHandlers({},[&](std::string_view packet){
                    Mixed::View view;MixedWire::PoseFrame pose;MixedWire::RosterFrame roster;ONL::PublicState life;ONL::LootOffer offer;MixedWire::BaccaratSeatOwner seatOwner;
                    if(MixedWire::decodeBaccaratSeatOwner(packet,seatOwner)||(MixedWire::decodeLife(packet,life)&&NP::roamingId(life.who.id))||
                       (MixedWire::decodeLootOffer(packet,offer)&&NP::roamingId(offer.corpse.id))||
                       MixedWire::decodeRoamer(packet,pose)){remotePopulation.receive(packet);return;}
                    if(MixedWire::decodeLootOffer(packet,offer)){
                        if(guestPatronLife&&guestPatronLife->view()&&guestPatronLife->view()->room==offer.room&&
                           guestPatronLife->view()->who==offer.corpse&&guestPatronLife->view()->revision==offer.revision)
                            guestPatronLoot=offer;
                    } else if(MixedWire::decodeLife(packet,life)){
                        if(!guestPatronLife)guestPatronLife.emplace(life.room,101);
                        if(guestPatronLife->accept(life)){
                            guestPatronLoot.reset();if(!life.alive)mixedPatronPose.retire(life.who);
                        }
                    } else if(MixedWire::decodeView(packet,view)){
                        if(onlineMixedView&&(view.poker.revision<onlineMixedView->poker.revision||
                            (view.poker.revision==onlineMixedView->poker.revision&&
                             view.poker.countdownSeconds==onlineMixedView->poker.countdownSeconds)))return;
                        remotePopulation.observePokerView(view);onlineMixedView=view;onlineSnapshots[npcPokerTable]=view.poker;

                    } else if(MixedWire::decodeRoster(packet,roster)) {
                        if(guestPatronLife&&guestPatronLife->view()&&guestPatronLife->view()->alive&&guestPatronLife->view()->who==roster.npc)mixedPatronPose.observeRoster(roster);
                    } else if(MixedWire::decodePoseFrame(packet,pose)) {
                        if(!guestPatronLife||!guestPatronLife->view()||!guestPatronLife->view()->alive||guestPatronLife->view()->who!=pose.npc)return;
                        mixedPatronPose.observe(pose,tableLayouts,[&](Mixed::Identity who,unsigned table,unsigned stool){
                            if(table==MixedWire::baccaratSeatTable){
                                const auto state=cardTableRoom?cardTableRoom->view(CW::npcBaccaratKey):std::optional<CW::State>{};
                                return who.id==101&&remotePopulation.seatedOwner(who)&&stool==CW::npcBaccaratChair&&state&&CW::hasBaccaratPatron(*state);
                            }
                            if(table!=npcPokerTable||!onlineMixedView)return false;
                            for(unsigned i=0;i<onlineMixedView->participants.size();++i)
                                if(onlineMixedView->participants[i]==who&&onlineMixedView->physicalStools[i]==int(stool))return true;
                            return false;
                        },[&](unsigned stool){return cardTableAnchor(CW::npcBaccaratKey,stool);});
                    }
                });
            }
            bubbleHost.reset();bubbleState.reset();bubbleControls.reset();legacyBubbleAuthority={};legacyBubbleCamera.reset();legacyBubbleThird.reset();legacyBubbleYaw.reset();legacyBubbleCursor.reset();legacyBubbleDeferredCursor.reset();legacyBubbleRendered.reset();legacyBubbleFence={};legacyBubbleNeutral=true;bubbleSent={};bubbleToastRound=0;bubbleToastUntil=0;
            if(bubbleOnline&&bubblePreview&&room.isHost())bubbleHost=std::make_unique<BR::Host>(hostTable);
#ifdef POKER3D_SCREEN_HUD
            if(pinballOnlineRequested)clearOnlinePinball();
#endif
            if((cardTableAppAccepted || cardOnlineSmoke) && casinoTravel) {
                const auto insideRoom=[&,authority=&room](unsigned slot) {
                    if(slot>=Poker3D::Net::capacity || !authority->peerReady(slot) || onlineItems.down(slot)) return false;
                    const auto& p=authority->poses()[slot];
                    return p.active && p.scene==Poker3D::Net::PoseScene::Interior;
                };
                cardTableRoom=std::make_unique<CR::SteamBinding>(room,hostTable,
                    [&,authority=&room,insideRoom](unsigned slot,CW::Key key,unsigned chair) {
                        if(!insideRoom(slot) || slotHeld(slot) || bubbleHeld(slot) || (chessRoom && chessRoom->seat(slot))) return false;
                        const auto tag=authority->seatTagFor(slot);
                        if(Poker3D::TableSeatWire::table(tag)<tableCount) return false;
                        if(std::any_of(rouletteNet.begin(),rouletteNet.end(),
                            [&](const auto& t){return t.gate.seated(slot);})) return false;
                        const auto anchor=cardTableAnchor(key,chair);
                        if(!anchor) return false;
                        const auto& p=authority->poses()[slot];
                        return cardSeatNear({p.x,p.y,p.z},*anchor);
                    },insideRoom,syncOnlineSeats,netClock,CR::SteamBinding::BlackjackDeck{},
                    [&](unsigned slot){return !bubbleReserved(slot)&&rouletteFree(slot,netClock()) && !hostTable.activeTable(slot);});
                if(room.mixedEnabled()&&room.isHost()&&patronHasCache&&roamingPatron.enabled()&&
                   cardTableAnchor(CW::npcBaccaratKey,CW::npcBaccaratChair)){
                    auto migration=std::make_unique<Mixed::MigratingPatron>(hostTable,*cardTableRoom,
                        tableLayouts[npcPokerTable],CasinoLayout::cardTableOrigin(0,1));
                    if(migration->configure(roomPatron,roamingPatron.feet(),patronNav,patronClear,patronStep)){
                        migratingPatron=std::move(migration);
                        std::cout<<"NPC101: one host actor roaming between Poker2 and Baccarat2.\n";
                    } else std::cout<<"NPC101: cross-venue route unavailable, Poker2 local wandering only.\n";
                }
                if(room.mixedEnabled()&&room.isHost()&&livePopulation.size())if(auto* bac=cardTableRoom->migratingBaccaratAuthority()){
                    const auto center=CasinoLayout::cardTableOrigin(0,1);
                    const auto anchor=center+Poker3D::BaccaratPresentation::seats[CW::npcBaccaratChair];
                    const auto approach=anchor+glm::normalize(anchor-center)*.59f;
                    livePopulation.enableGame({approach,anchor,center,
                        [bac](auto who){return bac->registeredBaccaratBalance({who.id,who.generation}).value_or(0)>=20&&bac->canClaimRegisteredBaccarat({who.id,who.generation},CW::npcBaccaratChair);},
                        [&,bac,approach](auto who,glm::vec3 feet){return patronClear(feet)&&glm::distance(feet,approach)<=.01f&&bac->claimRegisteredBaccarat({who.id,who.generation},CW::npcBaccaratChair,netClock(),true);},
                        [bac](auto who){return bac->baccaratPatronBusy({who.id,who.generation});},
                        [bac](auto who){return bac->standBaccaratPatron({who.id,who.generation});},Mixed::Wire::baccaratSeatTable,2,
                        [bac](auto who){return bac->suspendSharedBaccaratPatron({who.id,who.generation});},{},
                        [&]{for(unsigned peer=0;peer<Poker3D::Net::capacity;++peer)if(auto seat=cardTableRoom->seat(peer);seat&&seat->key==CW::npcBaccaratKey)return true;return false;}});
                }
                if(room.mixedEnabled()&&room.isHost()&&livePopulation.size()){
                    const auto layout=tableLayouts[npcPokerTable];const auto anchor=layout.seat(2).anchor;
                    const auto approach=anchor+glm::normalize(anchor-layout.origin)*.59f;
                    livePopulation.enableGame({approach,anchor,layout.origin,
                        [&](auto who){return hostTable.npcWallets().balance(who).value_or(0)>=20&&hostTable.permitsMixedNpcSeat(Mixed::Identity::npc(who.id,who.generation),2);},
                        [&,approach](auto who,glm::vec3 feet){return patronClear(feet)&&glm::distance(feet,approach)<=.01f&&hostTable.claimMixedNpc(Mixed::Identity::npc(who.id,who.generation),2,feet);},
                        [&](auto){return hostTable.active(npcPokerTable);},
                        [&](auto who){return hostTable.standMixedNpc(Mixed::Identity::npc(who.id,who.generation));},npcPokerTable,2,
                        [&](auto who){return hostTable.mixedAuthority()->suspendRegisteredNpc(Mixed::Identity::npc(who.id,who.generation));},
                        [&](auto prior,auto next){return hostTable.mixedAuthority()->resumeRegisteredNpc(Mixed::Identity::npc(prior.id,prior.generation),Mixed::Identity::npc(next.id,next.generation));},
                        [&]{return hostTable.mixedAuthority()->npcHumanPresent();}});
                }
                if(room.mixedEnabled()&&cardTableAnchor(CW::npcBlackjackKey,CW::npcBlackjackChair)) {
                    if(room.isHost()&&!cardTableRoom->enableBlackjackPatron())
                        throw std::runtime_error("NPC Blackjack trial could not reserve the independent stool.");
                    if(!blackjackPatronAvatar)blackjackPatronAvatar=std::make_unique<Poker3D::AvatarPreview>(*engine,eyeModel,stoolModel,true,1,&avatars);
                    blackjackPatronAvatar->hideAll();
                }
            }
            if(hasChess && casinoTravel) {
                const auto insideChess=[&,authority=&room](unsigned p) {
                    if(p>=Poker3D::Net::capacity || !authority->peerReady(p) || onlineItems.down(p)) return false;
                    const auto& pose=authority->poses()[p];
                    return pose.active && pose.scene==Poker3D::Net::PoseScene::Interior;
                };
                chessRoom=std::make_unique<chess::SteamBinding>(room,
                    [&,authority=&room,insideChess](unsigned peer,int side) {
                        if(!insideChess(peer) || slotHeld(peer) || bubbleHeld(peer) ||
                           Poker3D::TableSeatWire::table(authority->seatTagFor(peer))<tableCount ||
                           (cardTableRoom && cardTableRoom->seat(peer)) ||
                           std::any_of(rouletteNet.begin(),rouletteNet.end(),
                               [&](const auto& station){return station.gate.seated(peer);})) return false;
                        const auto& pose=authority->poses()[peer];
                        return nearChessSeat({pose.x,pose.y,pose.z},side);
                    },insideChess);
            }
            room.setPoseAdmission([&, authority=&room](unsigned slot,Poker3D::Net::Pose prior,Poker3D::Net::Pose next) {
                if(onlineItems.down(slot)) return false;
                if(bubbleHost)if(const auto stand=bubbleHost->stand(slot))return legacyBubbleAuthority.admit(slot,*stand,next);
                if(!casinoTravel) return next.scene==Poker3D::Net::PoseScene::Legacy;
                if(next.scene==Poker3D::Net::PoseScene::Interior){
                    const auto dest=Arrival::coordinates(next);
                    if(Poker3D::CasinoArcade::blocksWalk(arcadePreview,dest)||
                       (prior.active&&prior.scene==Poker3D::Net::PoseScene::Interior&&
                        Poker3D::CasinoArcade::blocksSweep(arcadePreview,Arrival::coordinates(prior),dest)))return false;
                }
                if(next.scene!=Poker3D::Net::PoseScene::Interior || next.y>.8f)
                    return Arrival::admitPose(slot,prior,next);
                const auto tag=authority->seatTagFor(slot);
                const auto table=Poker3D::TableSeatWire::table(tag), stool=Poker3D::TableSeatWire::stool(tag);
                std::optional<glm::vec3> authorizedSeat;
                if(table<tableCount && stool<seats.size()) authorizedSeat=tableLayouts[table].seat(stool).anchor;
                else {
                    // The host gate changes at the accepted request; the replicated
                    // render snapshot may not reflect that chair until the next send.
                    for(unsigned t=0;t<rouletteNet.size();++t) {
                        const auto chair=rouletteNet[t].gate.occupied()[slot];
                        if(chair<rouletteSeats.size()) {
                            authorizedSeat=Roulette::localToWorld(rouletteSeats[chair],t);break;
                        }
                    }
                    if(!authorizedSeat && chessRoom && chessRoom->seat(slot))
                        authorizedSeat=chessSeatAt(*chessRoom->seat(slot));
                    if(!authorizedSeat && cardTableRoom) {
                        if(const auto chosen=cardTableRoom->seat(slot))
                            authorizedSeat=cardTableAnchor(chosen->key,chosen->chair);
                    }
                }
                if(next.scene==Poker3D::Net::PoseScene::Interior &&
                   (Craps::blocksFeet(crapsPreview,Arrival::coordinates(next))||Poker3D::BubblePreview::blocksFeet(bubblePreview,Arrival::coordinates(next)))) return false;
                return Arrival::admitPose(slot,prior,next,authorizedSeat) &&
                    Poker3D::ChairCollisions::admitsPose(chairColliders,Arrival::coordinates(next),
                        authorizedSeat,next.motion==static_cast<std::uint8_t>(Poker3D::Motion::Sit));
            });
            rouletteNet={};
            #ifdef POKER3D_SCREEN_HUD
            if(Slot::Cabinet::enabled && casinoTravel) {
                slotRoom=std::make_unique<SlotRoomBinding>(room,hostTable,
                    [&,authority=&room](unsigned peer,unsigned machine) {
                        if(peer>=Poker3D::Net::capacity || !authority->peerReady(peer) || onlineItems.down(peer)) return false;
                        const auto& pose=authority->poses()[peer];
                        return pose.active && pose.scene==Poker3D::Net::PoseScene::Interior &&
                            pose.motion!=static_cast<std::uint8_t>(Poker3D::Motion::Sit) && !bubbleHeld(peer) &&
                            authority->seatTagFor(peer)>=Poker3D::TableSeatWire::noSeat &&
                            !std::any_of(rouletteNet.begin(),rouletteNet.end(),
                                [&](const auto& t){return t.gate.seated(peer);}) &&
                            !(cardTableRoom && cardTableRoom->seat(peer)) &&
                            !(chessRoom && chessRoom->seat(peer)) &&
                            Slot::Cabinet::approachNear(machine,{pose.x,pose.y,pose.z});
                    },syncOnlineSeats,slotClock,[&](unsigned slot){
                        return !bubbleReserved(slot)&&rouletteFree(slot,netClock()) && !hostTable.activeTable(slot) &&
                            !(cardTableRoom && cardTableRoom->walletBusy(slot));
                    });
            }
            #endif
            // Private Steam playtests fund fresh participants without touching solo balances.
            if(room.isHost())provisionRecoveryHost();
            onlineItems.begin(room.isHost(),100);
            if(room.isHost()&&room.mixedEnabled()&&patronEnabled()){
                onlinePatronLife=std::make_unique<ONL::Authority>(*hostTable.mixedAuthority(),*onlineItems.hostNpcInventory(),onlineItems.hostNpcEpoch());
                if(!onlinePatronLife->attach(roomPatron,UINT64_MAX-101,patronFeet()))throw std::runtime_error("NPC host life admission failed");
                onlineItems.setPatronActor([&]()->std::optional<Poker3D::RoomActors::Entry>{
                    if(!onlinePatronLife)return {};
                    const auto life=onlinePatronLife->snapshot();
                    const auto frame=patronFrame(1); // same-ID Poker/Baccarat migration, or safe local route fallback
                    if(life.alive&&(!patronEnabled()||frame.npc!=life.who||!frame.pose.active))return {};
                    const auto actor=onlinePatronLife->actorSnapshot(life.alive&&frame.pose.motion==Poker3D::Net::seatedPoseMotion);
                    if(!actor)return {};
                    auto pose=frame.pose;
                    pose.x=actor->feet.x;pose.y=actor->feet.y;pose.z=actor->feet.z;pose.active=actor->alive;
                    if(!actor->alive)pose.motion=0;
                    return Poker3D::RoomActors::Entry{*actor,pose,{}};
                });
                onlineItems.setResolvedPatronHealth([&](const AH::Event& result){
                    if(result.actor.id!=101)return livePopulation.health(result);
                    if(!onlinePatronLife)return AH::Result::Rejected;
                    const auto accepted=onlinePatronLife->health(result);
                    if(accepted==AH::Result::Died&&migratingPatron&&!migratingPatron->suspend())
                        throw std::runtime_error("NPC venue life suspension rejected");
                    return accepted;
                });
                if(livePopulation.size()&&!livePopulation.attachLife(*onlineItems.hostNpcInventory(),onlineItems.hostNpcEpoch()))throw std::runtime_error("NPC extra life admission failed");
                livePopulation.setGenerationRenewal([&](auto prior,auto next){return hostTable.mixedAuthority()->renewIdleRegisteredNpc(Mixed::Identity::npc(prior.id,prior.generation),Mixed::Identity::npc(next.id,next.generation));});
                onlineItems.setAdditionalPatronActors([&]{return livePopulation.actorEntries();});
            }
            onlineItems.setRespawnPlacement([&,authority=&room](unsigned peer)->std::optional<Poker3D::Net::Pose> {
                const auto spawn=Death::selectBar(casinoInterior,peer,[&](const auto& p) {
                    return walk.usable(p+glm::vec3(0,Door::eyeHeight,0));
                },[&](const auto& p) {
                    for(unsigned other=0;other<Poker3D::Net::capacity;++other) {
                        if(other==peer || !authority->peerReady(other)) continue;
                        const auto& o=authority->poses()[other];
                        if(o.active && o.scene==(casinoTravel?Poker3D::Net::PoseScene::Interior:Poker3D::Net::PoseScene::Legacy) &&
                           std::abs(o.y-p.y)<1.f && std::hypot(o.x-p.x,o.z-p.z)<.8f) return true;
                    }
                    return false;
                });
                if(!spawn) return {};
                if(bubbleHost)bubbleHost->forceLeave(peer);
                if(slotRoom) slotRoom->forceStand(peer);
                if(cardTableRoom) cardTableRoom->forceStand(peer);
                if(chessRoom) chessRoom->forceStand(peer);
                for(auto& station:rouletteNet) if(station.gate.forceStand(peer)) station.sendAt=0;
                const auto& p=spawn->feet;
                return Poker3D::Net::Pose{p.x,p.y,p.z,glm::pi<float>(),0,0,true,{},{},0,
                    casinoTravel?Poker3D::Net::PoseScene::Interior:Poker3D::Net::PoseScene::Legacy};
            });
            jukebox.setMode(room.isHost()?Poker3D::Jukebox::Mode::Host:Poker3D::Jukebox::Mode::Guest);
            sentJukeboxRevisions={};
            room.setTableSeatClaimCheck(tableCount,[&](unsigned peer,unsigned table,unsigned stool,const Poker3D::Net::Pose& pose) {
                const bool rouletteSeated=std::any_of(rouletteNet.begin(),rouletteNet.end(),
                    [&](const auto& station){return station.gate.seated(peer);});
                if(onlineItems.down(peer) || slotHeld(peer) || bubbleHeld(peer) || rouletteSeated || (cardTableRoom && cardTableRoom->seat(peer)) || (chessRoom && chessRoom->seat(peer)) || table>=tableCount ||
                   (casinoTravel && pose.scene!=Poker3D::Net::PoseScene::Interior)) return false;
                if(steamRoom&&steamRoom->mixedEnabled())syncOnlineSeats();
                return hostTable.permitsSeatClaim(static_cast<int>(peer),{table,static_cast<int>(stool)}) &&
                       pose.active && tableLayouts[table].acceptsClaim(stool,{pose.x,pose.y,pose.z});
            });
            // Observe every authority-side seat transition, not only the
            // final seat map after all incoming packets have been processed.
            room.setSeatsChanged(syncOnlineSeats);
            room.setPeerDeparture([&](unsigned peer) {
                if(barPintHost){barPintHost->depart(peer);pintSent.at(peer).reset();}
                impossibleRoom.depart(peer);
                if(peer<recoveryIdentity.size()&&recoveryIdentity[peer]){recoverySessions.disconnect(peer,recoveryAuthority);recoveryIdentity[peer]=0;}
                if(bubbleHost)(void)bubbleHost->departResetSession(peer,bubbleHost->generation(peer));
                bubbleSent.at(peer).clear();
#ifdef POKER3D_SCREEN_HUD
                if(pinballOnlineRequested){
                    for(auto& authority:pinballAuthorities)authority.departure(peer);
                    pinballLobbySequences.at(peer)=0;
                }
#endif
                if(slotRoom) slotRoom->depart(peer);
                if(cardTableRoom) cardTableRoom->depart(peer);
                if(chessRoom) chessRoom->depart(peer);
                for(auto& station:rouletteNet) {
                    station.gate.disconnect(peer,station.round.snapshot(netClock()));
                    station.history.forgetPeer(peer); // before transport slot can be reused
                }
                hostTable.peerDisconnected(static_cast<int>(peer));
                onlineItems.departed(peer);
                sentJukeboxRevisions.at(peer)={};
                for(auto& sent:sentRevisions) sent.at(peer).reset();
                for(auto& sent:sentNextHand) sent.at(peer).reset();
                sentWallet.at(peer).reset();
            });
            room.setBubbleHandlers([&](unsigned peer,const BR::Intent& intent){handleBubble(peer,intent);},
                [&](const BR::OwnState& own){
                    if(bubbleOnline&&steamRoom&&own.recipient==steamRoom->slot()&&
                       Poker3D::BubbleLegacySeat::accept(bubbleState,own))bubbleState=own;
                });
            room.setTableHandlers(
                [&](unsigned peer,std::string_view packet) {
                    if(auto viewPacket=packet;Poker3D::Net::type(viewPacket,RIW::intentType)){
                        if(auto request=RIW::decodeRequest(packet))if(auto reply=impossibleHost(peer,*request))
                            if(reply->recipient==peer)steamRoom->sendTableState(peer,RIW::encode(peer,reply->sequence,reply->nonce,reply->view));
                        return;
                    }
                    if(BPW::family(packet)) {
                        if(barPintHost&&steamRoom&&steamRoom->isHost()&&steamRoom->peerReady(peer))
                            if(auto intent=BPW::decodeIntent(packet);intent&&barPintHost->bind(peer,steamRoom->authenticatedPeer(peer)))
                                (void)barPintHost->submit(peer,steamRoom->authenticatedPeer(peer),pintHostActor(peer),*intent);
                        updateBarPintHost();return;
                    }
                    if(const auto recovery=RQW::decodeIntent(packet)){
                        if(auto reply=recoveryHost(peer,*recovery))steamRoom->sendTableState(peer,RQW::encodeOwnFor(peer,*reply));
                        return;
                    }
#ifdef POKER3D_SCREEN_HUD
                    auto pinballPacket=packet;
                    if(Poker3D::Net::type(pinballPacket,PBW::intentType)) {
                        if(pinballOnlineRequested && pinballPreview && steamRoom && steamRoom->isHost() &&
                           peer<PBR::seats && !onlineItems.down(peer)) {
                            if(const auto intent=PBW::decodeTaggedIntent(packet))handlePinball(peer,*intent);
                        }
                        return;
                    }
#endif
                    if(const auto vote=Poker3D::NextHand::decodeRequest(packet)) {
                        if(steamRoom && peer<Poker3D::Net::capacity && !onlineItems.down(peer)) {
                            syncOnlineSeats();
                            hostTable.submitReady(static_cast<int>(peer),*vote);
                        }
                        return;
                    }
                    // Jukebox state is host-to-guest only; no peer can start a cabinet.
                    auto jukeboxPacket=packet;
                    if(Poker3D::Net::type(jukeboxPacket,Poker3D::JukeboxRoom::stateMsg)) return;
                    if(auto cmd=RW::decodeCommand(packet)) {if(!onlineItems.down(peer)) handleRoulette(peer,*cmd);return;}
                    if(steamRoom && peer<Poker3D::Net::capacity) {
                        const auto& p=steamRoom->poses()[peer];
                        if(onlineItems.fromPeer(*steamRoom,worldItems,peer,packet,halfWidth,halfDepth,
                            itemMesh,Stations::nearest(casinoInterior,Stations::Prize,{p.x,p.y,p.z}),onlineItemCue)) return;
                    }
                    if(casinoTravel && steamRoom && peer<Poker3D::Net::capacity &&
                       steamRoom->poses()[peer].scene!=Poker3D::Net::PoseScene::Interior) return;
                    if(onlineItems.down(peer)) return;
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
                        const auto cashierSite=Poker3D::CashierAccess::peerSite(casinoInterior,pose);
                        const bool reachable=Poker3D::CashierAccess::permits(cashierSite,*request);
                        hostTable.submitCashier(static_cast<int>(peer),*request,reachable && !slotHeld(peer) && rouletteFree(peer,netClock()) &&
                            !bubbleReserved(peer) && !(cardTableRoom && cardTableRoom->blackjackWalletBusy(peer)));
                        return;
                    }
                    Poker3D::Phase2::ActionRequest action;
                    unsigned table;
                    if(!Poker3D::TableSeatWire::decodeAction(packet,table,action)) return;
                    syncOnlineSeats();
                    hostTable.submit(static_cast<int>(peer),action,table);
                },
                [&](std::string_view packet) {
                    if(auto viewPacket=packet;Poker3D::Net::type(viewPacket,RIW::viewType)){
#if defined(POKER3D_SCREEN_HUD) && defined(POKER3D_SCREEN_SPRITES)
                        if(auto view=RIW::decodeView(packet);view&&steamRoom&&view->recipient==steamRoom->slot())impossibleUi.receive(*view,steamRoom->slot(),RI::Clock::now());
#endif
                        return;
                    }
                    if(BPW::family(packet)) {
                        if(barPintGlass&&steamRoom&&!steamRoom->isHost())
                            if(auto state=BPW::decodeState(packet,steamRoom->slot()))(void)barPintReplica.accept(*state,steamRoom->slot());
                        return;
                    }
                    if(auto view=RQW::decodeView(packet)){
#if defined(POKER3D_SCREEN_HUD) && defined(POKER3D_SCREEN_SPRITES)
                        if(steamRoom&&view->recipient==steamRoom->slot())recoveryUi.receive(std::move(*view),recoveryClock(),steamRoom->slot());
#endif
                        return;
                    }
#ifdef POKER3D_SCREEN_HUD
                    auto pinballPacket=packet;
                    if(Poker3D::Net::type(pinballPacket,PBW::stateType)) {
                        if(pinballOnlineRequested && pinballPreview)
                            if(const auto frame=PBW::decodeTaggedFrame(packet))pinballReplicas.receive(*frame);
                        return;
                    }
#endif
                    if(const auto vote=Poker3D::NextHand::decodeStatus(packet)) {
                        if(steamRoom && vote->table<tableCount && vote->recipient==steamRoom->slot())
                            onlineNextHand[vote->table]=*vote;
                        return;
                    }
                    if(steamRoom) if(const auto snapshot=RW::decodeState(packet)) {
                        auto& station=rouletteNet[snapshot->table];
                        if(station.replica.accept(*snapshot,steamRoom->slot())) station.received=std::chrono::steady_clock::now();
                        return;
                    }
                    Poker3D::Net::CatFrame f;
                    if(Poker3D::Net::decodeCat(packet,f)) {
                        catReplica.receive(f,!casinoTravel || doorTravel.scene()==Entrance::Scene::Interior);
                        return;
                    }
                    if(onlineItems.fromHost(packet,onlineItemCue) || jukebox.acceptRoomState(packet)) return;
                    if(const auto state=Poker3D::CashierWire::decodeState(packet);state) {
                        if(steamRoom && state->recipient==steamRoom->slot()) onlineWallet=state;
                        return;
                    }
                    Poker3D::Phase2::Snapshot next;
                    unsigned table;
                    if(Poker3D::TableSeatWire::decodeSnapshot(packet,table,next) && table<tableCount && steamRoom &&
                       next.recipient==static_cast<int>(steamRoom->slot()) && !(steamRoom->mixedEnabled()&&table==npcPokerTable)) {
                        auto& state=onlineSnapshots[table];
                        if(!state || next.revision>state->revision || (next.revision==state->revision &&
                            next.countdownSeconds!=state->countdownSeconds)) state=std::move(next);
                    }
                });
        };
        if (steamRoom) {
            setRoomPolicy(*steamRoom);
#ifdef POKER3D_SCREEN_HUD
            if(bubbleOnlineSmoke){
                namespace BP=Poker3D::BubblePreview;
                if(!bubbleHost||!bubbleVisual||!cardGuest.handle)throw std::runtime_error("Missing online Bubble cabinet or Steam transport");
                auto guest=Poker3D::Net::SteamRoom::hiddenCardClient(cardGuest.handle);
                if(!guest)throw std::runtime_error("Missing fixture Bubble guest");
                using Pose=Poker3D::Net::Pose;
                using Scene=Poker3D::Net::PoseScene;
                const auto pos=[](glm::vec3 v){Pose p{};p.x=v.x;p.y=v.y;p.z=v.z;p.scene=Scene::Interior;p.active=true;return p;};
                const auto p0=BP::origin+BP::approach[0],p1=BP::origin+BP::approach[1];
                const auto h=pos(p0),g=pos(p1);
                walk.eye=p0+glm::vec3(0,1.464f,0);
                // The fixture injects exactly one authored approach in place
                // of traversing exterior and doors; the real Bubble admission
                // and wallet callbacks still validate each received request.
                steamRoom->setPoseAdmission([&](unsigned peer,Pose,Pose next){
                    return peer==1&&next.active&&next.scene==Scene::Interior&&BP::near(true,1,{next.x,next.y,next.z});
                });
                std::optional<BR::OwnState> remote;
                guest->setBubbleHandlers({},[&](const BR::OwnState& own){remote=own;});
                const auto pump=[&]{
                    for(unsigned n=0;n<24;++n){
                        guest->tick(.05f,g);steamRoom->tick(.05f,h);updateBubbleRoom();
                        std::this_thread::sleep_for(std::chrono::milliseconds(4));
                    }
                };
                pump();
                if(!bubbleState||!remote||remote->stand!=BR::noStand||!remote->balance)throw std::runtime_error("No initial Bubble seat state");
                const auto chips=*remote->balance;
                const auto entry=[&](BR::Action action,unsigned stand,std::uint32_t amount=0){
                    return guest->sendBubbleIntent({remote->version,remote->acknowledged+1,remote->token,action,stand,BR::Bet::Pass,amount});
                };
                if(!entry(BR::Action::Claim,1))throw std::runtime_error("Bubble claim transport rejected");
                pump();
                if(remote->stand!=1||remote->receipt!=BR::Status::Applied||bubbleState->occupants[1]!=1)
                    throw std::runtime_error("Bubble shared seat missing");
                if(!entry(BR::Action::Place,1,25))throw std::runtime_error("Bubble wager transport rejected");
                pump();
                if(remote->balance!=chips-25||BR::ClientControls::stake(*remote)!=25||BR::ClientControls::stake(*bubbleState)!=0)
                    throw std::runtime_error("Bubble wallet/private state mismatch");
                if(!entry(BR::Action::Leave,1))throw std::runtime_error("Bubble leave transport rejected");
                pump();
                if(remote->stand!=BR::noStand||BR::ClientControls::stake(*remote)!=25)
                    throw std::runtime_error("Bubble leave lost escrow");
                bubbleTestOffset+=Poker3D::BubbleSolo::bettingMs; pump();
                bubbleTestOffset+=Poker3D::BubbleSolo::rollingMs; pump();
                if(remote->balance!=chips+25||!remote->ownLast||!remote->display.settledDice||
                   !bubbleState->display.settledDice||remote->display.settledDice->total()!=7||
                   bubbleState->display.settledDice->total()!=7||bubbleState->ownLast)
                    throw std::runtime_error("Bubble settlement not shared or not private");
                bubbleVisual->update(bubbleState->display);
                camera.position=walk.eye;camera.forward=glm::normalize(BP::origin+glm::vec3(0,1,0)-walk.eye);
                glfwPollEvents();engine->update(false);engine->draw();
                if(!engine->getLastValidDrawnFrameForCurrentSurface())throw std::runtime_error("Bubble online Vulkan frame not drawn");
                std::cout<<"Bubble online application PASS: real Steam peer, authored approach, private wager, shared dice, and exact payout after leaving.\n";
                return 0;
            }
#endif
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
                *engine,seats,roomHud,Poker3D::TableVisualAnchor{secondTableOrigin,regularV007,1},false);
            onlineViews[1]->apply(publicView);
            if(glm::distance(onlineViews[1]->boardCardsPoint(),
                             Poker3D::HoldemTable::boardPoint+secondTableOrigin)>.001f ||
               onlineViews[1]->hasOwnCards())
                throw std::runtime_error("Secondary offline view anchors or card privacy mismatch");
            std::cout<<"Two-table scene smoke: second mesh, four stools, collision, translated public view; no Steam connection."<<std::endl;
        }
#endif
        bool rouletteUiVerified=false, rouletteRoundVerified=false, rouletteWasNext=false;
        bool rouletteAwayResultSeen=false,rouletteAwayNetWin=false;
        unsigned rouletteAwayWinCues=0;
        struct SoloRouletteTable {
            Round::Table round{};
            Poker3D::RouletteHistory::History history;
            Wheel::Simulation wheel;
            Round::ClockMs resultUntil{};
        };
        std::array<SoloRouletteTable,Roulette::tableCount> rouletteSolo;
        std::mt19937 rouletteRandom(std::random_device{}());
        Poker3D::CrapsSolo::RuleReplayFence crapsReplayFence,bubbleViewFence;
        std::optional<std::mt19937> crapsRandom;
        if(crapsSolo||bubbleSolo)crapsRandom.emplace(std::random_device{}());
        const auto rouletteStartTime=std::chrono::steady_clock::now();
        if(rouletteSmoke) {
            walk.eye=Roulette::localToWorld(rouletteSeats[1],rouletteSecondSmoke?1u:0u)+glm::vec3(0,1.464f,.54f);
            camera.position=walk.eye;camera.yaw=Poker3D::RouletteSeatPose::cameraYaw(1);camera.pitch=-18.f;camera.updateVectors();
        }
        if(cashierSmoke) {
            glfwSetWindowSize(native,1280,720);
            const auto side=cashierEastSmoke?1u:0u;
            walk.eye=Stations::approach(casinoInterior,Stations::Cashier,side,1.8f);
            camera.position=walk.eye;const auto aim=glm::normalize(Stations::prop(casinoInterior,Stations::Cashier,side).center()-walk.eye);
            camera.yaw=glm::degrees(std::atan2(aim.z,aim.x));camera.pitch=glm::degrees(std::asin(aim.y));camera.updateVectors();
        }
        Poker3D::PartyToys partyToys;
        const auto applySpawn=[&](const Death::Spawn& spawn) {
            // Explicit transport grant is consumed once at the frame boundary.
            // Existing reservations remain in their table authorities; the
            // avatar is placed back in the public aisle, not another chair.
            ++localActorLife;localActorHealthRevision=0;
            vitals.respawn();partyToys.restoreHealth(0);
            avatars.clearFloorFall(localSlot);
            avatars.resetHeldPresentationAfterRespawn(localSlot);
            resetHeldModelCache(heldItem);
            seated=false;pendingSeat.reset();seatWait=seatNoticeTime=0.f;
            rouletteSeat=-1;rouletteMenu=false;rouletteJustSat=false;
            rouletteBlend=0.f;rouletteCinematic={};rouletteBets={};
            jump={};crouch={};walk.velocity={};seatCardControls={};
            localChess.stand(1);chessOwn.reset();chessPending=false;chessSelected=chessPromotionTarget=-1;
#ifdef POKER3D_STEAM_PLAYTEST
            cardWasSeated=cardOnlineEngaged=false;localCardPending.reset();pendingCardBet.reset();
#endif
            if(spawn.grand && casinoTravel) {
                doorTravel.restore(Entrance::Scene::Interior);
                walk.roomTravel=nullptr;
                exteriorLook.hide();interiorLighting.setEnabled(true);
                engine->setAmbientLightStrength(.42f);
                window.setTitle("Poker3D | White House Grand Palace");
            }
            const float height=Door::eyeHeight;
            walk.eye=spawn.feet+glm::vec3(0,height,0);camera.position=walk.eye;
            camera.yaw=-90.f;camera.pitch=0;camera.fov=55.f;camera.updateVectors();
            hostYaw=glm::pi<float>();cameraOffset={0,height,0};
            footsteps.reset();zoomInput.cancel();engine->update(false);
            setGameplayCursor(true);
        };
        if(avatarFallSmoke) {
            // Neutral avatar rig witness started from the current walking pose.
            // No room action, items, damage, or game mechanics are run here.
            std::optional<glm::vec3> pad;
            float best=std::numeric_limits<float>::infinity();
            for(int z=-25;z<=9;++z)
                for(int x=-15;x<=23;++x) {
                    const glm::vec3 candidate(float(x),0.f,float(z));
                    const auto separation=glm::length(candidate-glm::vec3(4,0,5));
                    if(separation<best && avatarFixtureFloorClear(candidate,false) && avatarFixtureFloorClear(candidate+glm::vec3(0,0,1.15f),false) && avatarFixtureFloorClear(candidate+glm::vec3(0,0,-1.15f),false)) {best=separation;pad=candidate;}
                }
            if(!pad) throw std::runtime_error("No clear Grand Hall fixture pad after checking all candidate positions");
            const auto at=*pad;
            std::cout<<"Articulated avatar clear-floor witness pad: "<<at.x<<", "<<at.z<<'\n';
            camera.position=at+glm::vec3(1.75f,1.4f,1.3f);
            const auto aim=glm::normalize(at+glm::vec3(0,.75f,0)-camera.position);
            camera.yaw=glm::degrees(std::atan2(aim.z,aim.x));camera.pitch=glm::degrees(std::asin(aim.y));camera.updateVectors();
            Poker3D::Net::Room renderedPeers{};
            auto& guest=renderedPeers[1];
            guest.active=true;
            guest.x=at.x;
            guest.y=at.y;
            guest.z=at.z-1.15f;
            guest.motion=static_cast<unsigned>(Poker3D::Motion::Walk);
            // The same slot identities used by the offline practice roster.
            auto& second=renderedPeers[2];
            second=guest;second.z=at.z+1.15f;
            for(unsigned i=0;i<frameLimit;++i) {
                if(i==8) {
                    if(queueAvatarFall(0,{4.f,0,70.f},false) || queueAvatarFall(0,at,true))
                        throw std::runtime_error("Blocked-space or seated articulated fall should use the fallback");
                    if(!queueAvatarFall(0,at,false))
                        throw std::runtime_error("Real clear-floor rig fixture did not find a safe pad");
                    // Isolate presentation from packet delivery and game events;
                    // feed a same-scene guest rig the same accepted fall request.
                    if(!queueAvatarFall(1,{guest.x,guest.y,guest.z},false) ||
                       !queueAvatarFall(2,{second.x,second.y,second.z},false))
                        throw std::runtime_error("Neutral practice patron support patch unavailable");
                }
                if(i==73) guest.active=false; // same render path as despawn/scene filtering
                if(i==78) guest.active=true; // reappears without inheriting an old fall
                if(i==85) {avatars.clearFloorFall(0);avatars.clearFloorFall(2);}
                avatars.advance(1.f/60.f,false,at,0.f,Poker3D::Motion::Walk,0.f,1.5f,0,&renderedPeers);
                if(i>=10 && i<85 && (!avatars.floorFallActive(0) || avatars.floorFallJointError(0)>.045f))
                    throw std::runtime_error("Articulated local rig lost continuity or began outside a clear floor pad");
                if(i>=10 && i<73 && (!avatars.floorFallActive(1) || avatars.floorFallJointError(1)>.045f))
                    throw std::runtime_error("Articulated guest rig lost continuity");
                if(i>=73 && avatars.floorFallActive(1))
                    throw std::runtime_error("Guest fall leaked after scene filtering or rejoin");
                if(i>=10 && i<85 && (!avatars.floorFallActive(2) || avatars.floorFallJointError(2)>.045f))
                    throw std::runtime_error("Independent practice patron rig lost continuity");
                if(i>=85 && (avatars.floorFallActive(0)||avatars.floorFallActive(2)))
                    throw std::runtime_error("Local articulated avatar pose persisted after reset");
                glfwPollEvents();engine->update(false);engine->draw();
            }
            std::cout<<"Articulated avatar PASS: native local and two practice-patron-slot walk-to-fall, joint continuity, "
                <<"guest scene-filter/rejoin and local clear to authored pose; "<<frameLimit<<" hidden Vulkan draws.\n";
            engine->destroy();window.destroy();return 0;
        }
        if(deathHudSmoke) {
            const auto spawn=Death::selectBar(true,0,[&](const auto& p){return walk.usable(p+glm::vec3(0,Door::eyeHeight,0));},
                [](auto){return false;});
            if(!spawn) throw std::runtime_error("No valid bar-front spawn in the casino collision scene");
            camera.position=spawn->feet+glm::vec3(0,1.464f,2.f);camera.yaw=-90.f;camera.pitch=0;camera.updateVectors();
            if(!holdem) throw std::runtime_error("Respawn cosmetic fixture needs solo inventory");
            constexpr auto player=Poker3D::SoloPrizes::localPlayer;
            auto& inventory=holdem->soloPrizes().itemAuthority();
            const auto duck=inventory.grantItem(player,"rubber-duck");
            std::optional<unsigned> duckSlot;
            for(unsigned i=0;i<Poker3D::PrizeSession::slotCount;++i)
                if(inventory.hotbarId(player,i)==duck) duckSlot=i;
            if(!duck || !duckSlot || !inventory.selectSlot(player,*duckSlot))
                throw std::runtime_error("Could not select neutral held prop for respawn fixture");
            avatars.setItemHeld(localSlot,true);
            const auto oldFeet=spawn->feet+glm::vec3(1.f,0.f,1.f);
            avatars.advance(.05f,false,oldFeet,0.f,Poker3D::Motion::Idle,0.f,0.f,localSlot);
            drawHeldInventory(true);
            if(!heldItem.object || !heldItem.object->hasModel())
                throw std::runtime_error("Missing authored neutral held mesh before respawn");
            const auto oldGrip=heldItem.object->getModelMatrix()[3];
            observeHealth(0,1,Death::Cause::Other);
            unsigned deathSprites=0;
            for(unsigned i=0;i<18;++i) {
                glfwPollEvents();
                if(deathHud.input(native,death.active(),death.pending))
                    throw std::runtime_error("Unexpected respawn without player input");
                deathHud.draw(native,death);
                const Poker3D::HudViewport view(native);
                deathSprites=0;
                engine->screenSprites().submit(float(view.width),float(view.height),[&](const auto&,float,float){++deathSprites;});
                engine->update(false);engine->draw();
            }
            if(!death.active() || vitals.health()!=0 || deathSprites<30 || death.finish(2))
                throw std::runtime_error("Death HUD, idle death, or wrong-token guard failed");
            if(!death.finish(1) || death.finish(1)) throw std::runtime_error("Matching respawn grant was not single-use");
            deathHud.input(native,false,false);deathHud.draw(native,death);
            applySpawn(*spawn);
            drawHeldInventory(true);
            if(heldItem.object || avatars.heldPresentationReady(localSlot) ||
               inventory.selectedSlot(player)!=duckSlot || inventory.hotbarId(player,*duckSlot)!=duck)
                throw std::runtime_error("Respawn changed selected item or reused stale hand/model");
            avatars.setItemHeld(localSlot,true);
            avatars.advance(.05f,false,spawn->feet,hostYaw,Poker3D::Motion::Idle,0.f,0.f,localSlot);
            drawHeldInventory(true);
            if(!heldItem.object || !heldItem.object->hasModel() || !heldItem.object->isRenderable() ||
               glm::distance(glm::vec3(oldGrip),glm::vec3(heldItem.object->getModelMatrix()[3]))<.4f)
                throw std::runtime_error("Selected authored duck did not rebind to the new local palm");
#ifdef POKER3D_STEAM_PLAYTEST
            Poker3D::Net::Room testPeers{};
            testPeers[1]={oldFeet.x,oldFeet.y,oldFeet.z,0.f,0.f,0,true};
            testPeers[1].scene=Poker3D::Net::PoseScene::Interior;
            testPeers[1].equipped=Poker3D::Net::EquippedVisual::RubberDuck;
            avatars.setItemHeld(1,true);
            avatars.advance(.05f,false,spawn->feet,hostYaw,Poker3D::Motion::Idle,0.f,0.f,localSlot,&testPeers);
            drawRemoteHeldItems(&testPeers);
            if(!remoteHeldItems[1].object || !remoteHeldItems[1].object->hasModel())
                throw std::runtime_error("Replica could not render an equipped neutral prop");
            avatars.beginPropThrow(1,false);avatars.finishPropThrow(1,true);
            if(!avatars.propReleased(1)) throw std::runtime_error("Could not stage stale replica presentation");
            avatars.resetHeldPresentationAfterRespawn(1);
            resetHeldModelCache(remoteHeldItems[1]);
            drawRemoteHeldItems(&testPeers);
            if(remoteHeldItems[1].object || avatars.propReleased(1))
                throw std::runtime_error("Replica retained its corpse-era grip or release overlay");
            testPeers[1].x=spawn->feet.x-1.f;testPeers[1].z=spawn->feet.z;
            Poker3D::Net::Room received{};
            if(!Poker3D::Net::decodeRoom(Poker3D::Net::encodeRoom(testPeers),received))
                throw std::runtime_error("Respawn equipped replica packet did not round-trip");
            avatars.advance(.05f,false,spawn->feet,hostYaw,Poker3D::Motion::Idle,0.f,0.f,localSlot,&received);
            drawRemoteHeldItems(&received);
            if(!remoteHeldItems[1].object || !remoteHeldItems[1].object->hasModel() ||
               glm::distance(glm::vec3(remoteHeldItems[1].object->getModelMatrix()[3]),glm::vec3(avatars.heldItemSocket(1)[3]))>.15f)
                throw std::runtime_error("Replica duck failed to rebind to its fresh palm");
#endif
            engine->draw();
            std::cout<<"Held respawn PASS: retained neutral selection, discarded stale grip, authored local and replica duck resolve on fresh pose.\n";
            if(vitals.health()!=100.f || vitals.stamina()!=100.f || walk.eye.x!=spawn->feet.x || walk.eye.z!=spawn->feet.z)
                throw std::runtime_error("Respawn did not restore the player and move to the validated bar pad");
            std::cout<<"Death HUD PASS: explicit-only death, stale grant rejected, "<<deathSprites<<
                " HUD sprites, single revive, full vitals and bar-front placement ("<<walk.eye.x<<","<<walk.eye.z<<").\n";
            engine->destroy();window.destroy();return 0;
        }
        Poker3D::DebugFly::Session<decltype(camera)> debugFly;
#ifdef POKER3D_SCREEN_HUD
        Poker3D::NeutralHud debugFlyHud(*engine);

#endif
        bool manualReset=false;
        bool resetReleased=false;
        const auto resetGrace=std::chrono::steady_clock::now()+std::chrono::milliseconds(resets?650:0);
        while (!glfwWindowShouldClose(native)) {
#ifdef POKER3D_SCREEN_HUD
            rouletteHud.clearPublic();
#endif
            if(tableLab) {
                const bool pressed=glfwGetKey(native,GLFW_KEY_F6)==GLFW_PRESS;
                if(!pressed && std::chrono::steady_clock::now()>=resetGrace) resetReleased=true;
                if((!labOption && pressed && resetReleased) || (labResetSmoke && !resets && frames==4)) {
                    manualReset=true;break;
                }
            }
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
                auto localPos=view=='B'?glm::vec3(3,2.55f,-28.2f):
                                    view=='D'?glm::vec3(-6,7.4f,0.f):glm::vec3(0,4.6f,-24.8f);
                auto localAim=view=='B'?glm::vec3(0,1.9f,-35.f):
                                    view=='D'?glm::vec3(0,25,-8):glm::vec3(.4f,5,-7);
                if(wallDecorSmoke) {
                    constexpr std::array<unsigned,5> views{0,2,4,8,14};
                    const auto& mount=Poker3D::CasinoWallDecor::mounts[views[std::min<unsigned>(frames/3,4)]];
                    const bool sign=views[std::min<unsigned>(frames/3,4)]<8u;
                    localAim=mount.shellPosition+glm::vec3(0,sign?0.f:.45f,0);
                    localPos=localAim+glm::vec3(std::sin(mount.yaw),.02f,std::cos(mount.yaw))*2.35f;
                } else if(sealedShelfSmoke) {
                    localPos=glm::vec3{frames<3?0.f:.24f,1.60f,-32.70f}+Poker3D::CasinoBars::counterShift;
                    localAim=glm::vec3{0.f,1.51f,-36.86f}+Poker3D::CasinoBars::backbarShift;
                } else if(rev03Photo) {
                    constexpr std::array<glm::vec3,5> eyes{{{0.f,3.2f,-2.2f},{-30.f,2.9f,5.2f},
                        {-31.9f,8.1f,-17.5f},{32.6f,8.1f,-18.1f},{31.f,2.7f,-18.4f}}};
                    constexpr std::array<glm::vec3,5> aims{{{0,.7f,-16.f},{-37.3f,.5f,1.7f},
                        {-41.f,6.0f,-22.7f},{41.4f,6.0f,-23.4f},{39.f,.8f,-22.8f}}};
                    const auto shot=std::min(frames/3,4u);
                    localPos=eyes[shot];localAim=aims[shot];
                }
                if(crapsPhoto) {
                    const bool expected=mode=="--craps-preview-smoke-test";
                    if(crapsPreview!=expected || walk.clearGroundProps(Craps::origin)==expected ||
                       !walk.clearGroundProps(Craps::origin+Craps::stands[0]))
                        throw std::runtime_error("Regular Craps preview, dependency or player-clearance mismatch");
                    localPos=Craps::shell+glm::vec3(-4.2f,2.85f,3.05f);
                    localAim=Craps::shell+glm::vec3(0,.75f,0);
                }
                const auto direction=localAim-localPos;
                camera.position=CasinoLayout::shellOrigin+localPos;
                camera.yaw=glm::degrees(std::atan2(direction.z,direction.x));
                camera.pitch=glm::degrees(std::atan2(direction.y,std::hypot(direction.x,direction.z)));
                camera.updateVectors();
                engine->drawWithViewFieldOfView(sealedShelfSmoke?35.f:view=='B'?56.f:62.f);
                if(++frames==1) std::cout<<"Interior photo first draw completed."<<std::endl;
                if(sealedShelfSmoke && frames==frameLimit) {
                    const auto frame=engine->getLastValidDrawnFrameForCurrentSurface();
                    if(!frame || !frame->serial || glfwGetWindowAttrib(native,GLFW_VISIBLE))
                        throw std::runtime_error("Sealed shelf fixture requires a hidden presented frame");
                    std::cout<<"Sealed backbar PASS: 67 curated stationary props and closed cooler fixtures, two guest angles and "<<frames<<" hidden draws.\n";
                    break;
                }
                if(crapsPhoto && frames==frameLimit) {
                    std::cout<<"Regular Craps native PASS: six hidden frames, visual group "
                        <<(crapsPreview?"installed and collidable":"absent, no collider")
                        <<", standing space preserved.\n";
                    break;
                }
                if(rev03Photo && frames==frameLimit){
                    std::cout<<(wallDecorSmoke?"Wall decor PASS: five mounted native views drawn.\n":"Revision 03 layout PASS: five native views drawn.\n");
                    break;
                }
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
            capturedLook.syncMode();
            window.poll();
#ifdef POKER3D_SCREEN_HUD
            // A local inspection camera, never a player transform: no fly pose enters movement,
            // physics, door/seat/item interaction, wallet logic or multiplayer replication.
            const auto flyDown=[&](int k){return glfwGetKey(native,k)==GLFW_PRESS;};
            const bool flyToggle=debugFly.edge(flyDown(GLFW_KEY_F3));
            const bool flyFocused=glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE;
            bool flyOffline=!netMode && (!titleLaunch || offlineTitle) && !tableLab && !frameLimit;
#ifdef POKER3D_STEAM_PLAYTEST
            flyOffline=flyOffline&&!steamRoom;
#endif
            const bool flyInterior=casinoInterior&&inRoom&&(!casinoTravel||doorTravel.scene()==Entrance::Scene::Interior);
            bool flyUnoccupied=!seated&&!pendingSeat&&rouletteSeat<0&&!rouletteMenu&&!chessOwn&&!chessPending&&
                !menus.active()&&!death.active()&&!inventory.active()&&!cashier.active()&&!prizeBooth.active()&&!jukebox.active()&&
                !doorTravel.busy()&&!pinballSavedCamera&&!slotOwnSeat()&&!slotClaimPending&&!slotLeavePending&&
                !(crapsSolo&&(crapsSolo->active()||crapsSolo->busy()))&&!(bubbleSolo&&(bubbleSolo->active()||bubbleSolo->busy()))&&
                !(holdem&&holdem->handActive())&&
                !std::any_of(blackjackSolo.begin(),blackjackSolo.end(),[](const auto& station){
                    return station.ui.seated||station.ui.clock.walletBusy(station.ui.round);})&&
                !std::any_of(rouletteSolo.begin(),rouletteSolo.end(),[](const auto& station){
                    const auto phase=station.round.snapshot(0).phase;
                    return phase==Round::Phase::Betting||phase==Round::Phase::Spinning;});
#if defined(POKER3D_SCREEN_SPRITES)
            flyUnoccupied=flyUnoccupied&&!playerMap.active()&&!tableRules.open()&&!recoveryUi.capture()&&!impossibleUi.capture()&&
                !std::any_of(baccaratSolo.begin(),baccaratSolo.end(),[](const auto& game){
                    return game&&(game->active()||(!game->table().paid()&&
                    std::any_of(game->table().stakes().begin(),game->table().stakes().end(),[](int n){return n>0;})));});
#endif
            #ifdef POKER3D_CASINO_ARCADE
            const bool arcadeUnoccupied=flyUnoccupied;
            flyUnoccupied=flyUnoccupied&&!arcadeSaved&&!arcadeNeutralFence;
#endif
            const auto flyAccess=Poker3D::DebugFly::Access{flyOffline,flyInterior,jump.canSit(),flyUnoccupied,
                flyFocused&&glfwGetInputMode(native,GLFW_CURSOR)==GLFW_CURSOR_DISABLED};
            const bool flyingBefore=debugFly.active();
            if(flyingBefore&&(flyToggle||flyDown(GLFW_KEY_ESCAPE)||!flyOffline||!flyInterior||!flyUnoccupied)) {
                debugFly.end(camera);walk.velocity={};zoomInput.cancel();
            } else if(flyToggle&&!flyingBefore&&debugFly.begin(camera,walk.eye,flyAccess)) {
                walk.velocity={};zoomInput.cancel();footsteps.reset();
            }
            bool flyNeutral=true;
            if(debugFly.fence) {
                for(int key=GLFW_KEY_SPACE;key<=GLFW_KEY_LAST;++key) if(flyDown(key)){flyNeutral=false;break;}
                for(int button=GLFW_MOUSE_BUTTON_1;button<=GLFW_MOUSE_BUTTON_LAST;++button)
                    if(glfwGetMouseButton(native,button)==GLFW_PRESS){flyNeutral=false;break;}
            }
            const bool flyFence=debugFly.consumeFence(flyNeutral);
            if(debugFly.active()||flyFence) {
                const auto before=camera.position;
                // Engine mouse-look is preserved; discard its keyboard translation and use fly controls.
                engine->update(debugFly.active()&&flyFocused);
                if(debugFly.active()&&flyFocused) {
                    const auto axis=[&](int a,int b){return float(flyDown(a))-float(flyDown(b));};
                    camera.position=Poker3D::DebugFly::advance(before,debugFly.anchor,camera.forward,camera.right,
                        axis(GLFW_KEY_W,GLFW_KEY_S),axis(GLFW_KEY_D,GLFW_KEY_A),
                        float(flyDown(GLFW_KEY_SPACE))-float(flyDown(GLFW_KEY_LEFT_CONTROL)||flyDown(GLFW_KEY_RIGHT_CONTROL)),
                        flyDown(GLFW_KEY_LEFT_SHIFT)||flyDown(GLFW_KEY_RIGHT_SHIFT),dt);
                } else camera.position=before;
                const Poker3D::HudViewport vp(native);
                roomHud.draw(vp.width,vp.height,false);
                debugFlyHud.set("debug.fly",debugFly.active()?
                    "NOCLIP FLY (OFFLINE) | F3/Esc Return | WASD | Space/Ctrl | Shift Fast":
                    "Released fly camera - release controls",Caldera::Engine::HudAnchor::TopLeft,24.f,84.f,
                    Poker3D::NeutralHud::Tone::Warning);
                debugFlyHud.draw(vp.width,vp.height,true);
                engine->draw();++frames;paceGameplay(now);continue;
            }
            debugFlyHud.remove("debug.fly");
#ifdef POKER3D_CASINO_ARCADE
            if(arcadeCabinet&&!arcadeOnline) {
                namespace CA=Poker3D::CasinoArcade;
                const bool focus=flyFocused;
                const auto raw=flyDown;
                const auto feet=walk.eye-glm::vec3(0,1.464f,0);
                const bool eligible=flyOffline&&flyInterior&&arcadeUnoccupied&&jump.canSit();
                const bool near=eligible&&CA::approach(true,feet,camera.forward);
                if(flyInterior)arcadeCabinet->start(); // one hidden trusted cartridge, idle while not playing
                arcadeCabinet->poll(arcadeSaved.has_value()&&focus);
                if(!focus || (focus&&!arcadeFocused)) arcadeKeys.rebase(raw);
                arcadeFocused=focus;
                const bool e=arcadeKeys.edge(GLFW_KEY_E,raw(GLFW_KEY_E));
                const bool esc=arcadeKeys.edge(GLFW_KEY_ESCAPE,raw(GLFW_KEY_ESCAPE));
                const bool enter=arcadeKeys.edge(GLFW_KEY_ENTER,raw(GLFW_KEY_ENTER));
                bool started=false;
                if(!arcadeSaved&&!arcadeNeutralFence&&near&&focus&&arcadeCabinet->ready()&&(e||enter)) {
                    arcadeSaved=camera;walk.velocity={};zoomInput.cancel();footsteps.reset();
                    setGameplayCursor(false);arcadeKeys.rebase(raw);started=true;
                }
                if(arcadeSaved&&(!eligible||arcadeCabinet->failed()||(focus&&esc))) {
                    arcadeCabinet->leave();camera=*arcadeSaved;arcadeSaved.reset();
                    walk.velocity={};setGameplayCursor(true);arcadeKeys.rebase(raw);arcadeNeutralFence=true;
                }
                roomHud.set("arcade.prompt",near&&!arcadeSaved?(arcadeCabinet->ready()?"E / ENTER: Neon Dispatch (free)":arcadeCabinet->failed()?"Arcade unavailable - Node.js / browser required":"Arcade starting..."):"",Caldera::Engine::HudAnchor::Center,0.f,130.f);
                if(arcadeSaved||arcadeNeutralFence) {
                    const bool playing=arcadeSaved.has_value();
                    inventory.suspendInput(native);vitalsHud.clear();
#if defined(POKER3D_SCREEN_SPRITES)
                    if(playerMapView)playerMapView->clear();
#endif
                    if(playing) {
                        camera.position=CA::view;const auto f=glm::normalize(CA::screen-camera.position);
                        camera.yaw=glm::degrees(std::atan2(f.z,f.x));camera.pitch=glm::degrees(std::asin(f.y));camera.updateVectors();
                        const auto held=[&](int k){return focus&&arcadeKeys.held(k,raw(k));};
                        const auto edge=[&](int k){return focus&&arcadeKeys.edge(k,raw(k));};
                        const auto bits=uint8_t((started||enter?1:0)|(edge(GLFW_KEY_R)?2:0)|(edge(GLFW_KEY_P)?4:0)|(edge(GLFW_KEY_SPACE)?8:0));
                        arcadeCabinet->input(focus,held(GLFW_KEY_LEFT)||held(GLFW_KEY_A),held(GLFW_KEY_RIGHT)||held(GLFW_KEY_D),bits,
                            held(GLFW_KEY_UP)||held(GLFW_KEY_W),held(GLFW_KEY_DOWN)||held(GLFW_KEY_S));
                    } else if(focus) {
                        bool neutral=true;for(int k=GLFW_KEY_SPACE;k<=GLFW_KEY_LAST;++k)if(raw(k)){neutral=false;break;}
                        for(int b=GLFW_MOUSE_BUTTON_1;b<=GLFW_MOUSE_BUTTON_LAST;++b)if(glfwGetMouseButton(native,b)==GLFW_PRESS)neutral=false;
                        if(neutral)arcadeNeutralFence=false; // still consume this frame
                    }
                    walk.velocity={};zoomInput.cancel();engine->update(false);
                    if(playing)avatars.maskLocalBodyInFirstPerson();
                    const Poker3D::HudViewport vp(native);roomHud.draw(vp.width,vp.height,false);
                    arcadeHud.set("arcade.controls",playing?(focus?"NEON DISPATCH | WASD / Arrows | Space Jam | P Pause | R Reset | Esc Leave":"PAUSED | Focus to resume"):"Release arcade controls",Caldera::Engine::HudAnchor::TopLeft,24.f,84.f);
                    arcadeHud.draw(vp.width,vp.height,true);
                    if(playing)engine->drawWithViewFieldOfView(CA::fitFov(vp.width,vp.height));else engine->draw();
                    ++frames;paceGameplay(now);continue;
                }
                arcadeHud.remove("arcade.controls");
                const Poker3D::HudViewport vp(native);arcadeHud.draw(vp.width,vp.height,false);
            }
#endif
#endif
#ifdef POKER3D_CASINO_ARCADE
            const bool arcadeCaptures=arcadeOnline&&(arcadeSaved||arcadeNeutralFence);
#else
            constexpr bool arcadeCaptures=false;
#endif
#if defined(POKER3D_SCREEN_HUD) && defined(POKER3D_SCREEN_SPRITES)
            const bool recoveryOpenEdge=recoveryKey.poll(glfwGetKey(native,GLFW_KEY_E)==GLFW_PRESS,!arcadeCaptures&&glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE);
            roomHud.remove("recovery.hint"); // never leave the old desk prompt on an early branch
#endif
            // Rules owns local input only; existing game clocks, authority,
            // host ticks, snapshots and settlement branches continue.
            bool rulesCapture=false, rulesOpen=false;
            namespace BJB=Poker3D::BlackjackButtons;
            std::optional<BJB::Action> bjClick;
            BJB::State bjCurrentState{},bjClickedState{};
            bool bjButtonsReady=false;
#if defined(POKER3D_SCREEN_HUD) && defined(POKER3D_SCREEN_SPRITES)
            namespace TR=Poker3D::TableRules;
            const auto rulesSeat=[&]() -> std::optional<TR::Seat> {
                if(arcadeCaptures || recoveryUi.capture() || impossibleUi.capture() || !inRoom || frameLimit || menus.active() || death.active() || inventory.active() ||
                   cashier.active() || prizeBooth.active() || jukebox.active() || doorTravel.busy() || pinballSavedCamera.has_value() ||
                   (bubbleSolo && bubbleSolo->active()) || (bubbleMulti && (bubbleMulti->active()||bubbleMultiReleaseFence.pending())) || !tableRulesHud.rulesPointerReady())return {};
                if(crapsSolo && crapsSolo->active() && crapsSolo->stand())return TR::Seat{TR::Game::Craps,0,*crapsSolo->stand()};
                if(chessOwn && !chessPending)return TR::Seat{TR::Game::Chess,0,unsigned(*chessOwn)};
#ifdef POKER3D_STEAM_PLAYTEST
                if(cardTableRoom && cardWasSeated && !localCardPending)if(const auto own=cardSeatFor(localSlot))
                    return TR::Seat{own->first.game==CW::Game::Blackjack?TR::Game::Blackjack:TR::Game::Baccarat,
                        own->first.table,own->second};
#endif
                if(blackjackSolo[blackjackTable].ui.seated)return TR::Seat{TR::Game::Blackjack,blackjackTable,unsigned(blackjackSolo[blackjackTable].ui.seat)};
                if(soloBaccaratActive())return TR::Seat{TR::Game::Baccarat,baccaratTable,0};
                if(rouletteSeat>=0)return TR::Seat{TR::Game::Roulette,rouletteTable,unsigned(rouletteSeat)};
                if(seated&&!pendingSeat){
#ifdef POKER3D_STEAM_PLAYTEST
                    return TR::Seat{TR::Game::Poker,occupiedTable,localSlot};
#else
                    return TR::Seat{TR::Game::Poker,0,localSlot};
#endif
                }
                return {};
            };
            const auto rawRulesKey=[&](int key){return glfwGetKey(native,key)==GLFW_PRESS;};
            const auto rawRulesMouse=[&](int button){return glfwGetMouseButton(native,button)==GLFW_PRESS;};
            const auto neutralRulesInput=[&]{
                if(!tableRules.needsNeutral())return true;
                if(rawRulesMouse(GLFW_MOUSE_BUTTON_LEFT)||rawRulesMouse(GLFW_MOUSE_BUTTON_RIGHT)||rawRulesMouse(GLFW_MOUSE_BUTTON_MIDDLE))return false;
                for(int k=GLFW_KEY_SPACE;k<=GLFW_KEY_LAST;++k)if(rawRulesKey(k))return false;
                return true;
            };
            const auto sampledRulesSeat=rulesSeat();
            const Poker3D::HudViewport rulesVp(native);
            const auto rulesFocus=glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE;
            const bool rulesPointerNormal=glfwGetInputMode(native,GLFW_CURSOR)==GLFW_CURSOR_NORMAL;
            double rulesX=0,rulesY=0;glfwGetCursorPos(native,&rulesX,&rulesY);
            const auto rulesPointer=rulesVp.toFramebuffer(rulesX,rulesY);
            const auto rulesLayout=TR::Layout::make(rulesVp.width,rulesVp.height,tableRulesHud.usesDecoTypography(),
                sampledRulesSeat?sampledRulesSeat->game:TR::Game::Poker,tableRules.page());
            const auto rulesHit=[&](const auto& box){return rulesVp.hasPointer()&&box.contains(rulesPointer.x,rulesPointer.y);};
            const bool sharedCrapsRules=sampledRulesSeat&&sampledRulesSeat->game==TR::Game::Craps;
            const auto rulesResult=tableRules.update({sampledRulesSeat,rulesFocus,rawRulesKey(GLFW_KEY_F7)||(sharedCrapsRules&&rawRulesKey(GLFW_KEY_R)),
                rawRulesKey(GLFW_KEY_ESCAPE),rawRulesKey(GLFW_KEY_LEFT),rawRulesKey(GLFW_KEY_RIGHT),
                rawRulesKey(GLFW_KEY_LEFT_ALT)||rawRulesKey(GLFW_KEY_RIGHT_ALT),rawRulesMouse(GLFW_MOUSE_BUTTON_LEFT),
                rulesPointerNormal,neutralRulesInput(),rulesHit(rulesLayout.open),rulesHit(rulesLayout.prev),
                rulesHit(rulesLayout.next),rulesHit(rulesLayout.close),
                inRoom&&!menus.active()&&!death.active()&&!inventory.active()&&!cashier.active()&&!prizeBooth.active()&&!jukebox.active()&&!doorTravel.busy()});
            rulesCapture=rulesResult.consume||recoveryUi.capture()||impossibleUi.capture();rulesOpen=tableRules.open()||recoveryUi.open()||impossibleUi.open();
            bjButtonsReady=rulesFocus&&sampledRulesSeat&&sampledRulesSeat->game==TR::Game::Blackjack&&bjButtonsHud.rulesPointerReady();
            // Early title/menu/death/seat-loss paths may never call drawRules.
            if(!bjButtonsReady||rulesOpen){BJB::draw(bjButtonsHud,BJB::Layout{},rulesVp.width,rulesVp.height);bjPresetArt.draw(BJB::Layout{});bjDisplayedSeat.reset();bjDisplayedState={};bjDisplayedWidth=bjDisplayedHeight=0;}
            const bool bjClickEdge=bjPointer.update(rawRulesMouse(GLFW_MOUSE_BUTTON_LEFT),bjButtonsReady&&tableRules.pointer()&&!rulesOpen,rulesFocus);
            if(bjClickEdge&&bjDisplayedSeat==sampledRulesSeat&&rulesVp.hasPointer()&&bjDisplayedWidth==rulesVp.width&&bjDisplayedHeight==rulesVp.height){
                const auto l=BJB::Layout::make(bjDisplayedState,rulesVp.width,rulesVp.height,bjButtonsHud.usesDecoTypography(),rulesLayout.open,bjPresetArt.ready());
                bjClick=l.hit(rulesPointer.x,rulesPointer.y);bjClickedState=bjDisplayedState;
            }
            if(rulesResult.captureCursor)setGameplayCursor(*rulesResult.captureCursor);
            if(rulesCapture){zoomInput.cancel();walk.velocity={};}
            if(!sampledRulesSeat)TR::draw(tableRulesHud,tableRules,rulesVp,false);
            const auto drawRules=[&]{
                const auto confirmed=rulesSeat();
                const auto vp=Poker3D::HudViewport(native);
                TR::draw(tableRulesHud,tableRules,vp,confirmed&&confirmed==sampledRulesSeat);
                const bool bjVisible=bjButtonsReady&&confirmed&&confirmed==sampledRulesSeat&&!rulesOpen&&!inventory.active();
                const auto l=bjVisible?BJB::Layout::make(bjCurrentState,vp.width,vp.height,bjButtonsHud.usesDecoTypography(),TR::Layout::make(vp.width,vp.height,tableRulesHud.usesDecoTypography(),TR::Game::Blackjack,tableRules.page()).open,bjPresetArt.ready()):BJB::Layout{};
                BJB::draw(bjButtonsHud,l,vp.width,vp.height);bjPresetArt.draw(l);
                bjDisplayedSeat=bjVisible?confirmed:std::nullopt;bjDisplayedState=bjVisible?bjCurrentState:BJB::State{};bjDisplayedWidth=vp.width;bjDisplayedHeight=vp.height;
            };
#else
            const bool sharedCrapsRules=false;
            const auto drawRules=[]{};
#endif
            BP::Controls::Frame pintInput{};
            if(barPintGlass) {
                const bool focused=glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE;
                const auto feet=walk.eye-glm::vec3(0,Door::eyeHeight,0);
                const bool outdoorPint=casinoTravel&&doorTravel.scene()==Entrance::Scene::Exterior;
                BP::Actor actor;
                actor.pose.x=feet.x;actor.pose.y=std::max(0.f,feet.y);actor.pose.z=feet.z;
                actor.pose.yaw=std::atan2(camera.forward.x,camera.forward.z);
                actor.pose.active=inRoom;actor.pose.scene=outdoorPint?Poker3D::Net::PoseScene::Exterior:Poker3D::Net::PoseScene::Interior;
                actor.standing=jump.canSit()&&!seated&&!pendingSeat&&!chessOwn&&!chessPending&&
                    rouletteSeat<0&&!blackjackSolo[blackjackTable].ui.seated&&!soloBaccaratActive()&&
                    !(crapsSolo&&crapsSolo->active())&&!(bubbleSolo&&bubbleSolo->active())&&
                    !slotOwnSeat()&&!slotClaimPending&&!slotLeavePending;
#ifdef POKER3D_SCREEN_HUD
                actor.standing=actor.standing&&!pinballSavedCamera;
#endif
                actor.emptyOtherHand=holdem&&!holdem->soloPrizes().inventory().held(Poker3D::SoloPrizes::localPlayer);
                actor.interactionAllowed=!rulesCapture&&!arcadeCaptures&&!(bubbleMulti&&(bubbleMulti->active()||bubbleMultiReleaseFence.pending()))&&
                    !menus.active()&&!death.active()&&!inventory.active()&&!cashier.active()&&!prizeBooth.active()&&!jukebox.active()&&!doorTravel.busy();
#if defined(POKER3D_SCREEN_SPRITES)
                if(playerMapView&&playerMap.active())actor.interactionAllowed=false;
#endif
                bool connectedPint=false,readyPint=true;
                std::uint64_t localOwner=1;
#ifdef POKER3D_STEAM_PLAYTEST
                connectedPint=steamRoom!=nullptr;
                if(connectedPint){
                    localOwner=std::uint64_t(localSlot)+1;
                    actor.emptyOtherHand=onlineItems.held(0)==nullptr;
                    actor.standing=actor.standing&&localSlot<Poker3D::Net::capacity&&
                        steamRoom->seatTagFor(localSlot)==Poker3D::TableSeatWire::noSeat&&!cardSeatFor(localSlot)&&
                        !(bubbleState&&bubbleState->stand!=BR::noStand);
                    readyPint=steamRoom->isHost()?bool(barPintHost&&barPintHost->frame(0)):bool(barPintReplica.frame());
                    if(steamRoom->isHost()&&barPintHost)barPintHost->reconcile(0,actor);
                }
#endif
                if(!connectedPint)barPintRoom.reconcile(0,actor);
                const auto before=barPintSnapshot();
                const auto target=readyPint?BP::target(before,localOwner,actor,camera.forward):std::nullopt;
                const bool holdingPint=readyPint&&BP::standingInterior(actor)&&before.holder==localOwner;
                const bool canDrink=holdingPint&&before.contents==BP::Contents::HeldFull;
                const bool pointerCaptured=glfwGetInputMode(native,GLFW_CURSOR)==GLFW_CURSOR_DISABLED;
                pintInput=barPintControls.update(focused,
                    glfwGetKey(native,GLFW_KEY_E)==GLFW_PRESS,glfwGetKey(native,GLFW_KEY_F)==GLFW_PRESS,
                    pointerCaptured?target:std::nullopt,pointerCaptured&&holdingPint,pointerCaptured&&canDrink);
                const auto sendPintAction=[&](BP::Action action)->bool {
#ifdef POKER3D_STEAM_PLAYTEST
                    if(connectedPint) {
                        if(!readyPint)return false;
                        if(steamRoom->isHost()){
                            const auto state=barPintHost->frame(0);
                            if(!state)return false;
                            const bool accepted=barPintHost->submit(0,steamRoom->authenticatedPeer(0),actor,
                                BPW::intent(*state,++barPintSequence,action,camera.forward));
                            updateBarPintHost();return accepted;
                        }
                        if(action!=BP::Action::Abandon&&actor.standing&&BP::standingInterior(actor))
                            steamRoom->checkpointGuestPose(actor.pose); // accepted movement precedes reliable intent
                        const auto state=barPintReplica.frame();
                        if(!state)return false;
                        const auto seq=std::max(state->ack,barPintSequence)+1;
                        if(!steamRoom->sendTableIntent(BPW::encode(BPW::intent(*state,seq,action,camera.forward))))return false;
                        barPintSequence=seq;return true;
                    }
#endif
                    (void)barPintRoom.apply(0,1,1,actor,camera.forward,{1,barPintRoom.snapshot().revision,++barPintSequence,action});
                    return true;
                };
                if(readyPint&&before.holder==localOwner&&!BP::standingInterior(actor)) {
                    if(!pintAbandonSent)pintAbandonSent=sendPintAction(BP::Action::Abandon);
                } else pintAbandonSent=false;
                if(pintInput.action)(void)sendPintAction(*pintInput.action);
                const auto current=readyPint?BP::target(barPintSnapshot(),localOwner,actor,camera.forward):std::nullopt;
#if defined(POKER3D_SCREEN_HUD) && defined(POKER3D_SCREEN_SPRITES)
                BP::drawPrompt(roomHud,readyPint&&focused&&actor.interactionAllowed&&pointerCaptured?BP::prompt(barPintSnapshot(),localOwner,current,actor,camera.forward):"",Poker3D::HudViewport(native),current.has_value());
#endif
            }
            const bool legacyBubbleEarlyCapture=legacyBubbleFence.pending()
#ifdef POKER3D_STEAM_PLAYTEST
                || (bubbleOnline&&bubbleControls.capture(bubbleState))
#endif
                ;
            const auto gameplayKey=[&](int key){return legacyBubbleEarlyCapture|| rulesCapture||arcadeCaptures||(bubbleMulti&&(bubbleMulti->active()||bubbleMultiReleaseFence.pending()))||
                (key==GLFW_KEY_E&&pintInput.consumeE)||(key==GLFW_KEY_F&&pintInput.consumeF)?GLFW_RELEASE:glfwGetKey(native,key);};
            constexpr std::array bjActionKeys{GLFW_KEY_D,GLFW_KEY_H,GLFW_KEY_S,GLFW_KEY_P,GLFW_KEY_UP,GLFW_KEY_DOWN,GLFW_KEY_END};
            const bool bjKeyNeutral=std::none_of(bjActionKeys.begin(),bjActionKeys.end(),[&](int k){return glfwGetKey(native,k)==GLFW_PRESS;});
            const bool bjKeyReady=bjKeyFence.update(glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE&&!rulesCapture&&!inventory.active()&&!menus.active(),bjKeyNeutral);
            const auto gameplayMouse=[&](int button){return (legacyBubbleEarlyCapture||rulesCapture||arcadeCaptures||(bubbleMulti&&(bubbleMulti->active()||bubbleMultiReleaseFence.pending())))?GLFW_RELEASE:glfwGetMouseButton(native,button);};
#ifdef POKER3D_STEAM_PLAYTEST
            const bool nextHandPressed=nextHandKey.poll(glfwGetKey(native,GLFW_KEY_N)==GLFW_PRESS,
                glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE && !rulesCapture && !arcadeCaptures);
#endif
            const bool escape=cardGuestSmoke ? frames%24==16 : gameplayKey(GLFW_KEY_ESCAPE)==GLFW_PRESS;
            const bool escapeEdge=escape && !wasEsc;
            wasEsc=escape;
            bool menuBlocks=false;
            bool crapsBusy=false,crapsCapture=false,bubbleViewCapture=false,bubbleMultiCapture=false,legacyBubbleCapture=false; // neutral without optional HUD activation
            bool boothWasOpen=legacyBubbleEarlyCapture || rulesCapture || arcadeCaptures ||
#ifdef POKER3D_SCREEN_HUD
                pinballSavedCamera.has_value() ||
#endif
#ifdef POKER3D_STEAM_PLAYTEST
                (cardTableRoom && (cardWasSeated || localCardPending || cardSeatFor(localSlot))) ||
                (bubbleOnline&&bubbleControls.capture(bubbleState)) ||
#endif
                (crapsSolo && crapsSolo->active()) || (bubbleSolo && bubbleSolo->active()) || (bubbleMulti && (bubbleMulti->active()||bubbleMultiReleaseFence.pending())) ||
                slotOwnSeat().has_value() || slotClaimPending.has_value() || slotLeavePending.has_value() ||
                chessOwn.has_value() || chessPending || cashier.active() || prizeBooth.active() || jukebox.active() || inventory.active() || rouletteMenu || (rouletteSeat>=0 && rouletteBlend>.001f) || blackjackSolo[blackjackTable].ui.seated || soloBaccaratActive();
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
                            hosting,Poker3D::Net::Slots{},hosting ? 0 : lobby.owner(),true,true,std::move(admit),mixedNpcRequested);
                        setRoomPolicy(*steamRoom);
                        showHostId=false;
                        if(!hosting) menus.openTitle("Connecting... Esc cancels");
                    } catch(const std::exception& e) { toTitle(e.what()); }
                }
                if(auto issue=lobby.takeIssue(); !issue.empty()) menus.status(std::move(issue));
            }
#endif
#if defined(POKER3D_SCREEN_SPRITES)
            bool mapConsumes=false;
            bool minimapVisible=false;
            if(playerMapView) {
                const bool wasMap=playerMap.active();
                const Poker3D::HudViewport mapViewport(native);
                const auto mapLayout=Poker3D::PlayerMapV004::Layout::make(mapViewport.width,mapViewport.height);
                double pointerX=0,pointerY=0;glfwGetCursorPos(native,&pointerX,&pointerY);
                const auto pointer=mapViewport.toFramebuffer(pointerX,pointerY);
                const auto down=[&](int k){return gameplayKey(k)==GLFW_PRESS;};
                const auto position=Poker3D::PlayerMapV004::Pose{walk.eye.x,walk.eye.z,walk.eye.y-Door::eyeHeight,camera.forward.x,camera.forward.z,casinoTravel && doorTravel.scene()==Entrance::Scene::Exterior};
                namespace PM=Poker3D::PlayerMapV004;
                std::array<std::optional<PM::PeerPose>,4> mapPeers{};
                unsigned mapOwnSlot=0;
#ifdef POKER3D_STEAM_PLAYTEST
                if(steamRoom) {
                    mapOwnSlot=steamRoom->slot();
                    for(unsigned peer=0;peer<mapPeers.size();++peer) if(const auto seq=steamRoom->mapPoseSequence(peer)) {
                        const auto& root=steamRoom->poses()[peer];
                        using Poker3D::Net::PoseScene;
                        if(!Poker3D::Net::valid(root) || root.scene==PoseScene::Legacy)continue;
                        const bool exterior=root.scene==PoseScene::Exterior;
                        static_assert(static_cast<unsigned>(Poker3D::Motion::Takeoff)==4u &&
                                      static_cast<unsigned>(Poker3D::Motion::Fall)==5u);
                        mapPeers[peer]=PM::PeerPose{peer,{root.x,root.z+(exterior?Door::outsideOrigin.z:0.f),
                            PM::supportFeetY(root.y,root.motion,root.phase),
                            std::sin(root.yaw),std::cos(root.yaw),exterior},*seq};
                    }
                }
#endif
                playerMap.updatePeers(mapPeers,mapOwnSlot,std::chrono::duration<double>(now.time_since_epoch()).count());
                const auto mapAccess=PM::availability(inRoom&&!menus.active()&&!boothWasOpen&&!seated&&!pendingSeat&&!death.active()&&!doorTravel.busy()&&rouletteSeat<0&&playerMapView->ready()&&mapViewport.valid(),jump.canSit());
                const bool mapFocused=glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE;
                mapConsumes=playerMap.update({mapAccess.mini,mapFocused,down(GLFW_KEY_M),escape,down(GLFW_KEY_LEFT),down(GLFW_KEY_RIGHT),down(GLFW_KEY_P),
                    gameplayMouse(GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS,mapLayout.unfit({pointer.x,pointer.y}),down(GLFW_KEY_F10),mapAccess.full},position);
                if(wasMap!=playerMap.active()){
                    if(playerMap.active())setGameplayCursor(false);
                    else if(inRoom&&!menus.active()&&!boothWasOpen&&!seated&&!pendingSeat&&!death.active()&&!doorTravel.busy())setGameplayCursor(true);
                }
                if(playerMap.active()) playerMapView->draw(mapViewport,playerMap,position,Poker3D::Slots::Cabinet::enabled);
                else {
                    minimapVisible=playerMap.miniVisible(mapAccess.mini&&!mapConsumes&&!escapeEdge,mapFocused,mapViewport.width,mapViewport.height);
                    playerMapView->drawMini(mapViewport,playerMap,position,mapAccess.mini&&!mapConsumes&&!escapeEdge,mapFocused,Poker3D::Slots::Cabinet::enabled);
                }
                boothWasOpen|=mapConsumes;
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
                const auto action=menus.tick(native,(titleUiSmoke && mode=="--title-ui-smoke-ready") || (steamEnabled && !offlineTitle && !tableLab
#ifdef POKER3D_STEAM_PLAYTEST
                    && lobby.available() && !lobby.busy() && !steamRoom
                    ) , (titleUiSmoke && (mode=="--title-ui-smoke-host" || mode=="--title-ui-smoke-join" || mode=="--title-ui-smoke-connect")) || (!offlineTitle && !inRoom && (lobby.busy() || (steamRoom && steamRoom->connecting())))
#else
                    )
#endif
                );
                using Poker3D::MenuAction;
                if(action.action==MenuAction::Exit) break;
#ifdef POKER3D_STEAM_PLAYTEST
                if(action.action==MenuAction::CancelPending && !inRoom && steamRoom && steamRoom->connecting())
                    toTitle("Join cancelled.");
#endif
                if(action.action==MenuAction::Resume) {
                    menus.close();
                    setGameplayCursor(true);
                } else if(action.action==MenuAction::LeaveToTitle) {
                    if(tableLab) break;
                    toTitle();
                }
#ifdef POKER3D_STEAM_PLAYTEST
                else if(action.action==MenuAction::Invite) {
                    if(!lobby.inviteFriends()) menus.status("Steam Overlay is unavailable. Enable it to invite friends.");
                } else if(!tableLab && !offlineTitle && !inRoom && !steamRoom && !lobby.busy()) {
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
                pokerResultOverlay.clear();
                engine->draw();
                ++frames;
                if(titleUiSmoke && frames>=frameLimit) break;
                std::this_thread::sleep_for(std::chrono::milliseconds(12));
                continue;
            }
            menuBlocks=menus.active();
#if defined(POKER3D_SCREEN_SPRITES)
            menuBlocks|=mapConsumes;
#endif
            if(!allowPause && !boothWasOpen && escapeEdge) {
                if(cardGuestSmoke) throw std::runtime_error("Hidden guest did not reach confirmed card modal before Escape.");
                break;
            }
#else
            if(!boothWasOpen && escapeEdge) break;
#endif
            const bool respawnPress=deathHud.input(native,death.active(),death.pending,!menuBlocks&&!rulesCapture);
            if(respawnPress) {
#ifdef POKER3D_STEAM_PLAYTEST
                if(steamRoom && steamRoom->slot()<Poker3D::Net::capacity) {
                    if(onlineItems.requestRespawn(death.token)) {
                        death.pending=true;
                        if(!onlineItems.flushRespawn(*steamRoom,worldItems,onlineItemCue))
                            death.pending=false;
                    }
                } else
#endif
                {
                    respawning=Death::selectBar(casinoInterior,0,[&](const auto& p) {
                        return walk.usable(p+glm::vec3(0,Door::eyeHeight,0));
                    },[&](const auto& p) {
                        if(!holdem) return false;
                        const auto& roster=holdem->roster();
                        for(unsigned slot=1;slot<roster.size();++slot) {
                            const auto& o=roster[slot];
                            if(o.active && std::abs(o.y-p.y)<1.f && std::hypot(o.x-p.x,o.z-p.z)<.8f) return true;
                        }
                        return false;
                    });
                    if(respawning) death.finish(death.token);
                    else respawnClear=false;
                }
            }
            if(respawning) {
                deathHud.input(native,false,false);
                applySpawn(*respawning);respawning.reset();
            }
            if(death.active()) {menuBlocks=true;walk.velocity={};zoomInput.cancel();}
            deathHud.draw(native,death,respawnClear);
            const bool lookAtDoor=casinoTravel && !chessOwn && !chessPending && !seated && rouletteSeat<0 && jump.canSit() &&
                Door::eligible(doorTravel.scene(),walk.eye,camera.forward);
            bool outdoor=casinoTravel && doorTravel.scene()==Entrance::Scene::Exterior;
            const bool playerF1=gameplayKey(GLFW_KEY_F1)==GLFW_PRESS;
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
                gameplayKey(GLFW_KEY_E)==GLFW_PRESS;
            bool crossedDoor=false;
#ifdef POKER3D_STEAM_PLAYTEST
            const auto sendDoorCheckpoint=[&](bool outside) {
                if(!steamRoom || steamRoom->isHost()) return;
                const auto feet=walk.eye-glm::vec3(0,Door::eyeHeight,0);
                const auto local=outside?feet-Door::outsideOrigin:feet;
                const float yaw=std::atan2(camera.forward.x,camera.forward.z);
                steamRoom->checkpointGuestPose({local.x,std::max(0.f,local.y),local.z,yaw,0.f,
                    static_cast<std::uint8_t>(Poker3D::Motion::Idle),true,{}, {}, {},
                    outside?Poker3D::Net::PoseScene::Exterior:Poker3D::Net::PoseScene::Interior});
            };
#endif
            if(casinoTravel) if(const auto next=doorTravel.update(casinoTravelSmoke?1.f/60.f:dt,
                                                                 doorInputAllowed,useDoor,lookAtDoor)) {
                const auto healthBeforeDoor=vitals.health(), staminaBeforeDoor=vitals.stamina();
                crossedDoor=true;
#ifdef POKER3D_STEAM_PLAYTEST
                sendDoorCheckpoint(outdoor);
#endif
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
#ifdef POKER3D_STEAM_PLAYTEST
                sendDoorCheckpoint(outdoor);
#endif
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
#ifdef POKER3D_STEAM_PLAYTEST
            updatePatronAvatar(inside&&inRoom,dt);
#endif
#ifdef POKER3D_STEAM_PLAYTEST
            if(outdoor) catReplica.clearPetPresentation();
#endif
            worldItems.advanceExterior(dt);
            worldItems.advanceNativeGlides(dt);
            worldItems.observeBallMotion(dt);
            const auto soundScene=Ambience::select(casinoInterior,outdoor);
            wheelFoley.setScene(soundScene);
            if(casinoTravelSmoke) {
                smokeAmbience.aim(soundScene,Ambience::Level::Quiet);
                const auto mix=smokeAmbience.advance(Ambience::sampleRate/60);
                if(outdoor && !doorCrossings && mix[1]>0.f && mix[0]==0.f) smokeAmbienceMask|=1u;
                if(crossedDoor && inside && mix[1]>0.f && mix[0]>0.f) smokeAmbienceMask|=2u;
                if(crossedDoor && outdoor && mix[1]>0.f && mix[0]>0.f) smokeAmbienceMask|=4u;
            }
            const bool f5=sceneCollisionSmoke ? (frames<=1 || frames==34 || frames==36) :
                gameplayKey(GLFW_KEY_F5)==GLFW_PRESS;
            if(f5 && !wasF5 && doorInputAllowed && casinoTravel)
                sceneCollisionEnabled=!sceneCollisionEnabled;
            wasF5=f5;
            updateSceneCollision(outdoor);
#if defined(POKER3D_SCREEN_HUD) && defined(POKER3D_SCREEN_SPRITES)
            const bool waypointF9=waypointSmoke?(frames==4 || frames==6):gameplayKey(GLFW_KEY_F9)==GLFW_PRESS;
            if(waypointF9 && !waypointF9Was && !menuBlocks && (waypointSmoke || glfwGetWindowAttrib(native,GLFW_FOCUSED)))
                showWaypoints=!showWaypoints;
            waypointF9Was=waypointF9;
#endif
            if(sceneCollisionSmoke) {
                if(physicsDebug || showInteractionBounds || (sceneCollisionWires[0] && sceneCollisionWires[1]))
                    throw std::runtime_error("F5 changed F1/F2 or displayed both scenes.");
                if(frames==1 && sceneCollisionWires[1]) sceneCollisionChecks|=1u;
                if(inside && sceneCollisionWires[0] && engine->getLastValidDrawnFrameForCurrentSurface()) sceneCollisionChecks|=2u;
                if(outdoor && doorCrossings==2 && sceneCollisionWires[1]) sceneCollisionChecks|=4u;
                if(frames==35 && !sceneCollisionWires[0] && !sceneCollisionWires[1]) sceneCollisionChecks|=8u;
                if(frames==37 && sceneCollisionWires[1]) sceneCollisionChecks|=16u;
            }
            Poker3D::CasinoExteriorBounds::applyViewRange(*engine,outdoor);
            const bool f2 = cardGuestSmoke ? (frames==1 || frames==3) : rouletteSecondSmoke ? (frames==4 || frames==6)
                                                : !menuBlocks && glfwGetWindowAttrib(native,GLFW_FOCUSED) && gameplayKey(GLFW_KEY_F2)==GLFW_PRESS;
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
            jukebox.setListener(walk.eye,camera.forward,inside);
#ifdef POKER3D_STEAM_PLAYTEST
            if(inRoom && steamRoom && steamRoom->isHost()) {
                for(unsigned peer=1;peer<sentJukeboxRevisions.size();++peer) {
                    auto& sent=sentJukeboxRevisions[peer];
                    if(!steamRoom->peerReady(peer)){sent={};continue;}
                    unsigned sentNow=0;
                    for(unsigned side=0;side<jukebox.sourceCount() && sentNow<4;++side) {
                        const auto state=jukebox.roomState(side);
                        if(sent[side]==state.revision) continue;
                        // Silent never-used cabinets need no connect-time messages.
                        if(state.revision==1 && state.id.empty()){sent[side]=1;continue;}
                        if(steamRoom->sendTableState(peer,Poker3D::JukeboxRoom::encode(state))) {
                            sent[side]=state.revision;++sentNow;
                        }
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
            if(inRoom)updateBubbleRoom();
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
                       (pet->petter==localSlot || (steamRoom->poses()[pet->petter].active &&
                                  (!casinoTravel || steamRoom->poses()[pet->petter].scene==PoseScene::Interior))))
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
            std::array<bool,Roulette::tableCount> heardWheel{};
            const auto updateWheelFoley=[&](unsigned t,Round::Phase phase,std::uint64_t round,
                                            glm::vec3 localBall,float yaw,float step) {
                heardWheel[t]=true;
                const auto origin=Roulette::localToWorld(Roulette::wheelMount+localBall,t);
                const auto mode=phase==Round::Phase::Spinning?WheelSound::Stage::Roll:
                    phase==Round::Phase::Result?WheelSound::Stage::Result:WheelSound::Stage::Idle;
                const auto& state=wheelSoundTrace[t].update(inside,round,mode,
                    {localBall.x,localBall.y,localBall.z},yaw,{origin.x,origin.y,origin.z},
                    {walk.eye.x,walk.eye.y,walk.eye.z},glm::radians(camera.yaw),step);
                wheelFoley.set(t,state);
            };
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
                        // Retired wagers cannot credit a replacement session. Settle a copy;
                        // publish Result only after the entire live shared wallet commit succeeds.
                        for(unsigned peer=0;peer<wallets.size();++peer)
                            if(rouletteGate.creditAllowed(peer) && steamRoom->peerReady(peer)) wallets[peer]=netWallet(peer);
                        auto settledRound=netRound;
                        std::array<std::optional<int>,Round::SeatCount> next{};
                        bool committed=settledRound.settle(*pocket,wallets);
                        if(committed) {
                            const auto result=settledRound.snapshot(time);
                            for(unsigned peer=0;peer<wallets.size();++peer)
                                if(result.staked[peer] && rouletteGate.creditAllowed(peer) && steamRoom->peerReady(peer))
                                    next[peer]=static_cast<int>(wallets[peer].chips);
                            committed=hostTable.commitRouletteBalances(next);
                        }
                        if(committed) {
                            netRound=settledRound;
                            station.resultUntil=time+5000;
                            state=netRound.snapshot(time);
                            std::array<bool,Round::SeatCount> credited{};
                            for(unsigned peer=0;peer<credited.size();++peer)
                                credited[peer]=rouletteGate.creditAllowed(peer) && steamRoom->peerReady(peer);
                            station.history.append(state,credited);
                            const auto reward=++roomReward;
                            for(unsigned peer=0;peer<wallets.size();++peer)
                                if(state.staked[peer] && rouletteGate.creditAllowed(peer) && steamRoom->peerReady(peer)) {
                                    onlineItems.award(*steamRoom,peer,reward,state.awards[peer].chips>0);
                                }
                        }
                    }
                }
                rouletteGate.advance(state);
                const auto w=netWheel.frame();
                const auto make=[&](unsigned peer) {
                    return RW::makeState(++station.serial,peer,state,netRound,rouletteGate,netWallet(peer),
                        {w.ballLocal.x,w.ballLocal.y,w.ballLocal.z,w.rotorYaw},station.history.pockets(),t,station.history.outcome());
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
                const auto elapsed=std::chrono::duration<float>(now-station.received).count();
                const auto w=steamRoom->isHost()?localRoulette.wheel:station.replica.sample(elapsed/.070f);
                updateWheelFoley(t,localRoulette.phase,localRoulette.round,{w.x,w.y,w.z},w.yaw,dt);
                if(rouletteBall && rouletteRotor && localRoulette.phase!=Round::Phase::Idle) {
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
            if(soloInventory) worldItems.takeLargeBallLandings([&](auto,glm::vec3 at,float strength,bool exterior) {
                if(exterior==(currentItemScene()==Poker3D::Net::PoseScene::Exterior)) ballThump(at,strength);
            });
#ifdef POKER3D_STEAM_PLAYTEST
            const bool onlineInventory=!holdem && steamRoom && steamRoom->slot()<Poker3D::Net::capacity;
            if(onlineInventory) onlineItems.stepBallLandings(*steamRoom,worldItems,casinoTravel?Poker3D::Net::PoseScene::Interior:
                Poker3D::Net::PoseScene::Legacy,onlineItemCue);
#else
            constexpr bool onlineInventory=false;
#endif
            static Poker3D::PartyToys::ArmInput popArm;
            static Poker3D::PartyToys::AimPresentation pistolAim;
            bool pistolEquipped=false;
            pistolAim.step(dt);
            const auto aimingFov=[&](bool allowed,float ordinary) {
                const bool gameCursor=!rulesCapture && glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE &&
                    glfwGetInputMode(native,GLFW_CURSOR)==GLFW_CURSOR_DISABLED;
                const bool sight=pistolAim.update(allowed && pistolEquipped && gameCursor,
                    gameplayMouse(GLFW_MOUSE_BUTTON_RIGHT)==GLFW_PRESS);
                if(sight) roomHud.set("party.sights","+",
                    Caldera::Engine::HudAnchor::Center,0.f,0.f);
                else roomHud.remove("party.sights");
                return pistolEquipped ? pistolAim.fov(ordinary,sight) : zoomInput.update(allowed&&!rulesCapture,ordinary);
            };
            constexpr float ordinaryCardFov=Caldera::Engine::Engine::defaultViewFieldOfView;
            const auto drawCardRoom=[&](float fov) {
                if(fov==ordinaryCardFov) engine->draw();
                else engine->drawWithViewFieldOfView(fov);
            };

            static Poker3D::PrizeSession::InstanceId soloHeldPop{};
            static Poker3D::PartyToys::Tick soloStarted{};
            const auto pokerContext=[&]()->std::optional<Poker3D::PokerResultUi::Context> {
#ifdef POKER3D_STEAM_PLAYTEST
                if(steamRoom) {
                    if(occupiedTable<onlineSnapshots.size()&&onlineSnapshots[occupiedTable]) {
                        if(seated) {
                            const auto& view=onlineViews[occupiedTable];
                            if(!view)return {};
                            return Poker3D::PokerResultUi::project(view->presentationFor(*onlineSnapshots[occupiedTable]));
                        }
                        return Poker3D::PokerResultUi::project(*onlineSnapshots[occupiedTable]);
                    }
                    return {};
                }
#endif
                if(holdem)return holdem->pokerContext();
                return {};
            };
            // Wallet and inventory labels always show the latest confirmed ledger,
            // independently of the paced card/result presentation.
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
                inventory.setPokerContext(compactPoker,compactPoker?pokerContext():std::nullopt);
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
                    onlineInventory ? inventory.tick(native,&onlineItems,inventoryAllowed&&!rulesCapture,now,allowClosedGameplay&&!rulesCapture,fixture) :
    #endif
                    inventory.tick(native,soloInventory ? &holdem->soloPrizes():nullptr,inventoryAllowed&&!rulesCapture,now,allowClosedGameplay&&!rulesCapture,fixture);
                walletHud.suppress(inventory.drawCompactStats(Poker3D::HudViewport(native),compactPoker&&inventoryAllowed&&!rulesOpen) || inventory.statsVisible());
                if(inventory.statsVisible()) vitalsHud.clear();
                if(inventoryFrame.primaryAction==Poker3D::ItemAction::Squeak) {
    #ifdef POKER3D_STEAM_PLAYTEST
                    if(onlineInventory) onlineItems.useHeld();
                    else
#endif
                    {
                        playOrdinaryAccent(0,Poker3D::PrizeKind::RubberDuck);
                        playHeldDuck(glm::vec3(avatars.hostHeldItemSocket()[3]),walk.eye-glm::vec3(0,.35f,0));
                    }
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
                        partyToys.popHeld(0,[&](unsigned,unsigned hp){
                            observeHealth(hp,++soloLifeRevision,Death::Cause::Grenade);avatars.playItemHit(0,seated);
                            if(hp==0) queueAvatarFall(0,walk.eye-glm::vec3(0,Door::eyeHeight,0),seated);
                        });
                    }
                    soloHeldPop=0;
                }
                Poker3D::ItemAction heldToy=Poker3D::ItemAction::None;
                if(soloInventory) heldToy=holdem->soloPrizes().inventory().heldAction(Poker3D::SoloPrizes::localPlayer);
#ifdef POKER3D_STEAM_PLAYTEST
                if(onlineInventory) heldToy=onlineItems.heldAction(0);
#endif
                pistolEquipped=heldToy==Poker3D::ItemAction::Pistol;
                const bool eligible=!rulesCapture && inside && inventoryAllowed && allowClosedGameplay && !inventory.active() &&
                    heldToy==Poker3D::ItemAction::Grenade && glfwGetWindowAttrib(native,GLFW_FOCUSED);
                if(popArm.update(tick,eligible,started,gameplayMouse(GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS))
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
                const auto* actionItem=soloInventory?holdem->soloPrizes().inventory().held(Poker3D::SoloPrizes::localPlayer)
#ifdef POKER3D_STEAM_PLAYTEST
                    : onlineInventory?onlineItems.held(0)
#endif
                    : nullptr;
                const bool ordinaryOutdoor=actionItem && Poker3D::PrizeCatalog::outdoorToy(Poker3D::PrizeCatalog::kind(actionItem->sku));
                if((inside || ordinaryOutdoor) && (action==IA::Unpack || action==IA::Novelty || action==IA::Confetti || action==IA::Spray)) {
#ifdef POKER3D_STEAM_PLAYTEST
                    if(onlineInventory && !(actionItem && Poker3D::PrizeCatalog::isCushion(Poker3D::PrizeCatalog::kind(actionItem->sku)))) onlineItems.useHeld();
                    else if(onlineInventory) {
                        if(inside && !seated) {
                            std::vector<Cushion::Seat> choices;
                            for(unsigned id=0;id<Cushion::capacity;++id) if(auto seat=cushionSeat(id)) choices.push_back(*seat);
                            if(auto seat=Cushion::aim(choices,walk.eye-glm::vec3(0,1.464f,0),camera.position,camera.forward); seat && !seat->occupied)
                                onlineItems.placeCushion(cushionId(seat->key));
                        }
                    }
                    else
#endif
                    if(soloInventory) {
                        auto& items=holdem->soloPrizes().itemAuthority();
                        constexpr auto actor=Poker3D::SoloPrizes::localPlayer;
                        const auto at=glm::vec3(avatars.hostHeldItemSocket()[3]);
                        if(action==IA::Unpack) items.unpackHeld(actor);
                        else if(action==IA::Confetti) {if(items.releaseHeld(actor)) popConfetti(at);}
                        else if(action==IA::Spray) partyFx.puff(at+camera.forward*.30f);
                        else if(actionItem && Poker3D::PrizeCatalog::kind(actionItem->sku)==Poker3D::PrizeKind::OrangeToy)
                            playOrdinaryAccent(0,Poker3D::PrizeKind::OrangeToy);
                        else if(actionItem && Poker3D::PrizeCatalog::isCushion(Poker3D::PrizeCatalog::kind(actionItem->sku))) {
                            if(inside && !seated) {
                                std::vector<Cushion::Seat> choices;
                                for(unsigned id=0;id<Cushion::capacity;++id) if(auto seat=cushionSeat(id)) choices.push_back(*seat);
                                const auto feet=walk.eye-glm::vec3(0,1.464f,0);
                                if(auto seat=Cushion::aim(choices,feet,camera.position,camera.forward)) {
                                    ensureItemMesh();
                                    worldItems.seatCushion(items,actor,*seat,feet,itemMesh);
                                }
                            }
                        }
                        else if(actionItem) {
                            const auto kind=Poker3D::PrizeCatalog::kind(actionItem->sku);
                            if(kind==Poker3D::PrizeKind::Hammer || kind==Poker3D::PrizeKind::Chicken)
                                playSqueakyToy(0,kind,at);
                            else playHeldDuck(at,walk.eye-glm::vec3(0,.35f,0));
                        }
                    }
                }
                return inventoryFrame;
            };
            const bool throwDown=gameplayKey(GLFW_KEY_G)==GLFW_PRESS;
            const bool throwEdge=throwDown && !throwWasDown;
            throwWasDown=throwDown;
            const auto throwItem=[&](bool sitting) {
#ifdef POKER3D_STEAM_PLAYTEST
                if(onlineInventory) {onlineItems.throwHeld(camera.forward);return;}
#endif
                if(!soloInventory || pendingSoloThrow) return;
                constexpr auto player=Poker3D::SoloPrizes::localPlayer;
                auto& items=holdem->soloPrizes().itemAuthority();
                if(!items.held(player) || items.heldAction(player)==Poker3D::ItemAction::Grenade ||
                   (outdoor && !Poker3D::PrizeCatalog::outdoorToy(Poker3D::PrizeCatalog::kind(items.held(player)->sku)))) return;
                const auto selected=items.selectedSlot(player);
                if(!selected) return;
                pendingSoloThrow=items.hotbarId(player,*selected).value_or(0);
                if(!pendingSoloThrow) return;
                pendingSoloThrowAim=camera.forward;
                pendingSoloThrowScene=currentItemScene();
                pendingSoloThrowAge=0.f;
                avatars.beginPropThrow(0,sitting);
            };
            // Render-path independent simulation: timers and launched items continue
            // while seated or while a game/inventory overlay owns the controls.
            const auto advanceSoloSeatItems=[&](const Poker3D::InventoryMenu::Result& inventoryFrame,
                                               bool allowActions,glm::vec3 itemEye,bool sitting) {
            if(pendingSoloThrow) {
                pendingSoloThrowAge+=std::clamp(dt,0.f,.1f);
                bool cancel=!soloInventory || currentItemScene()!=pendingSoloThrowScene || pendingSoloThrowAge>.8f;
                if(!cancel) {
                    constexpr auto player=Poker3D::SoloPrizes::localPlayer;
                    auto& items=holdem->soloPrizes().itemAuthority();
                    const auto selected=items.selectedSlot(player);
                    cancel=!selected || items.hotbarId(player,*selected)!=pendingSoloThrow;
                    if(!cancel) if(const auto grip=avatars.propReleaseSocket(0)) {
                        ensureItemMesh();
                        const bool placed=worldItems.throwFromGrip(items,player,*grip,pendingSoloThrowAim,
                            halfWidth,halfDepth,itemMesh,pendingSoloThrowScene);
                        avatars.finishPropThrow(0,placed);
                        pendingSoloThrow=0;
                    }
                }
                if(cancel) {avatars.finishPropThrow(0,false);pendingSoloThrow=0;}
            }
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
                            houseAccentStarted[0]=Poker3D::CosmeticProps::Clock::now();
                            partyFx.muzzle(houseVisualFx(localSlot,pop));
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
                if(inside && allowActions && throwEdge) throwItem(true);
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
                    drawReplicatedItems(!steamRoom->isHost());
                }
#endif
            };
            const bool actualRound=!rouletteSmoke || rouletteRoundSmoke;
            const auto elapsedRoulette=std::chrono::duration_cast<std::chrono::milliseconds>(now-rouletteStartTime).count();
            const std::int64_t blackjackNow=blackjackEscrowSmoke?std::int64_t(frames)*250:blackjackSmoke?
                std::int64_t(frames)*250+Poker3D::BlackjackSoloClock::bettingMs*((frames>=3)+(frames>=7)+(frames>=19)):
                std::max<std::int64_t>(0,elapsedRoulette);
            if(holdem && !netMode) {
                const int previous=holdem->localStack();
                int chips=previous;
                for(unsigned t=0;t<blackjackSolo.size();++t){
                    auto& station=blackjackSolo[t];
                    const auto changed=station.ui.clock.tick(blackjackNow,chips,station.ui.round,[&] {
                        if(blackjackSmoke) return (t==1 || frames<6)?blackjackDoubleDeck:blackjackSplitDeck;
                        return Poker3D::BlackjackRound::shuffled(std::random_device{}());
                    });
                    if(changed.dealt || changed.settled) {
                        if(changed.dealt)++station.actionEpoch;
                        station.resultWagersPending=station.ui.seated && station.ui.round.phase()==Poker3D::BlackjackRound::Phase::Result;
                        if(!station.resultWagersPending)station.wagers.observeSolo(unsigned(station.ui.seat),station.ui.round,false);
                        if(station.ui.seated){
                            station.cards.sync(*engine,CasinoLayout::cardTableOrigin(1,t),unsigned(station.ui.seat),
                                station.ui.round,true,changed.dealt,0.f);
                            station.showCards=true;
                            // Existing hidden fixture advances actual visual simulation before its next scripted action.
                            if(blackjackSmoke)for(int i=0;i<12;++i)station.cards.advanceOnline(*engine,CasinoLayout::cardTableOrigin(1,t),.25f);
                        }
                    }
                }
                if(chips!=previous) holdem->applyRouletteBalance(chips,holdem->soloPrizes().tickets());
            }
            const auto roundClock=rouletteRoundSmoke?Round::ClockMs(frames)*100:
                static_cast<Round::ClockMs>(std::max<int64_t>(0,elapsedRoulette));
            const auto getWallet=[&] {return Round::Wallet{
                static_cast<uint32_t>(std::max(0,holdem->localStack())),
                static_cast<uint32_t>(std::max(0,holdem->soloPrizes().tickets()))};};
            const auto applyWallet=[&](const Round::Wallet& w) {
                const auto limit=static_cast<uint32_t>(std::numeric_limits<int>::max());
                if(w.chips>limit || w.tickets>limit) throw std::runtime_error("Unrepresentable session wallet invariant");
                if(!holdem->applyRouletteBalance(static_cast<int>(w.chips),static_cast<int>(w.tickets)))
                    throw std::runtime_error("Shared wallet change violated the dealt poker stack");
            };
#ifdef POKER3D_SCREEN_SPRITES
            const std::int64_t baccaratNow=baccaratSmoke?std::int64_t(frames)*1000:std::max<std::int64_t>(0,elapsedRoulette);
            const auto baccaratWallet=[&](std::int64_t delta) {
                const auto have=std::int64_t(holdem->localStack());
                if(delta < -have || delta > std::numeric_limits<int>::max()-have) return false;
                const auto current=getWallet();
                applyWallet({static_cast<std::uint32_t>(have+delta),current.tickets});
                return true;
            };
            // Both rounds own their own shoe and timers. Tick each before any
            // seated mode can finish the frame, so payouts survive walking away.
            if(holdem) for(auto& game:baccaratSolo) if(game) {
                game->advance(baccaratNow,baccaratWallet);
                if(inside) game->tickCards(baccaratSmoke?.125f:dt);
            }
#endif
            if(blackjackEscrowSmoke && holdem && (frames==0 || frames==4)) {
                auto& round=rouletteSolo[0].round;
                if(frames==0) {
                    auto w=getWallet(); blackjackEscrowStart=static_cast<int>(w.chips);
                    if(!round.open(roundClock) || !round.place(roundClock,0,0,5,w))
                        throw std::runtime_error("Could not stage actual roulette escrow for blackjack fixture");
                    applyWallet(w);
                } else {
                    std::array<Round::Wallet,Round::SeatCount> credited{getWallet()};
                    if(!round.tick(roundClock+Round::BettingMs) || !round.settle("00",credited))
                        throw std::runtime_error("Could not settle roulette escrow at blackjack chair");
                    applyWallet(credited[0]);rouletteSolo[0].history.append(round.snapshot(roundClock));
                    rouletteSolo[0].resultUntil=roundClock+5000;
                }
            }
            // Deterministic solo wager on the real roulette table during the hidden chess fixture.
            if(chessSmoke && holdem && (frames==8 || frames==13)) {
                auto& station=rouletteSolo[0];
                if(frames==8) {
                    auto wallet=getWallet();
                    if(!station.round.open(roundClock) || !station.round.place(roundClock,0,0,5,wallet))
                        throw std::runtime_error("Active games fixture could not accept roulette bet.");
                    applyWallet(wallet);
                } else {
                    std::array<Round::Wallet,Round::SeatCount> wallets{};
                    wallets[0]=getWallet();
                    if(!station.round.tick(roundClock+Round::BettingMs) || !station.round.settle("0",wallets))
                        throw std::runtime_error("Active games fixture could not settle roulette bet.");
                    applyWallet(wallets[0]); station.resultUntil=roundClock+5000;
                }
            }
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
                const auto audioWheel=rouletteSim.frame();
                updateWheelFoley(t,rouletteAllViews[t].phase,rouletteAllViews[t].roundId,
                    audioWheel.ballLocal,audioWheel.rotorYaw,rouletteRoundSmoke?.10f:dt);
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
            for(unsigned t=0;t<heardWheel.size();++t) if(!heardWheel[t]) {
                wheelSoundTrace[t].update(false,0,WheelSound::Stage::Idle,{},0.f,{},{},0.f,0.f);
                wheelFoley.set(t,wheelSoundTrace[t].state());
            }
            auto roulettePlayerLooks=Poker3D::ChipLooks::houseLooks;
#ifdef POKER3D_STEAM_PLAYTEST
            if(onlineInventory) roulettePlayerLooks=onlineItems.publicChipLooks();
            else
#endif
            if(soloInventory) roulettePlayerLooks[0]=holdem->soloPrizes().chipLooks().active;
            if(casinoInterior) for(unsigned t=0;t<Roulette::tableCount;++t) {
                rouletteChipViews[t].update(*engine,rouletteAllStakes[t],t,roulettePlayerLooks);
                const auto& v=rouletteAllViews[t];
                rouletteWinnerViews[t].update(*engine,outdoor?Round::Phase::Idle:v.phase,v.pocket,t);
            }
#ifdef POKER3D_SCREEN_HUD
            // Local cabinet controls own all interaction edges while the
            // admitted player stands at the machine. Visual camera never moves
            // their accepted physical root or claims a poker/card chair.
            const unsigned slotFixtureFrame=frames%12u;
            const bool slotFixtureReserve=frames>=12u;
            const unsigned slotFixtureMachine=slotFixtureReserve?Slot::houseMachines:0u;
            const int slotFixtureControl=slotFixtureFrame==1u?1:
                (slotFixtureFrame==2u || slotFixtureFrame==3u)?4:
                slotFixtureFrame==4u?3:slotFixtureFrame==5u?2:slotFixtureFrame==10u?5:-1;
            if(slotNativeSmoke && slotFixtureFrame==0u) {
                if(!holdem || !Slot::Cabinet::enabled) throw std::runtime_error("Slot smoke requires the real solo room");
                slotFixtureBefore=holdem->localStack();slotFixtureStake=0;
                const auto front=Slot::Cabinet::design(slotFixtureMachine).bounds.max.z;
                walk.eye=Slot::Cabinet::toWorld(slotFixtureMachine,{0.f,1.464f,front+.75f});
                walk.velocity={};
                slotFixtureWalkEye=walk.eye;
                aimCardSeat(walk.eye,Slot::Cabinet::toWorld(slotFixtureMachine,{0.f,1.10f,front}));
            }
            const bool rawSlotE=slotNativeSmoke?slotFixtureFrame==0u:gameplayKey(GLFW_KEY_E)==GLFW_PRESS;
            const bool rawSlotSpace=gameplayKey(GLFW_KEY_SPACE)==GLFW_PRESS;
            const bool rawSlotUp=gameplayKey(GLFW_KEY_UP)==GLFW_PRESS;
            const bool rawSlotDown=gameplayKey(GLFW_KEY_DOWN)==GLFW_PRESS;
            const bool rawSlotMouse=gameplayMouse(GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS;
            const bool rawSlotMax=gameplayKey(GLFW_KEY_M)==GLFW_PRESS;
            const bool rawSlotPay=gameplayKey(GLFW_KEY_P)==GLFW_PRESS;
            const bool slotE=rawSlotE&&!slotEWas,slotSpace=rawSlotSpace&&!slotSpaceWas;
            const bool slotUp=rawSlotUp&&!slotUpWas,slotDown=rawSlotDown&&!slotDownWas;
            const bool slotClick=slotNativeSmoke?slotFixtureControl>=0:rawSlotMouse&&!slotMouseWas;
            const bool slotMax=rawSlotMax&&!slotMaxWas,slotPay=rawSlotPay&&!slotPayWas;
            slotEWas=rawSlotE;slotSpaceWas=rawSlotSpace;slotUpWas=rawSlotUp;slotDownWas=rawSlotDown;slotMouseWas=rawSlotMouse;
            slotMaxWas=rawSlotMax;slotPayWas=rawSlotPay;
            #ifdef POKER3D_SLOT_BONUS
            std::optional<unsigned> bonusChoice;
            for(unsigned i=0;i<6;++i){const bool down=glfwGetKey(native,GLFW_KEY_1+int(i))==GLFW_PRESS;
                if(down&&!priorBonusKeys[i]&&!bonusChoice&&gameplayKey(GLFW_KEY_1+int(i))==GLFW_PRESS&&glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE)bonusChoice=i;priorBonusKeys[i]=down;}
#endif
            const auto slotTime=slotNativeSmoke?1+Slot::Time(frames)*500:slotClock();
            const auto slotFeet=walk.eye-glm::vec3(0.f,1.464f,0.f);
            // Rev03 has independently ticking card-game stations; every unpaid
            // escrow must block a slot reservation, including away-clock bets.
            const auto blackjackEscrow=[](const auto& station) {
                return station.ui.clock.walletBusy(station.ui.round);
            };
            const bool localBlackjackEscrow=std::any_of(blackjackSolo.begin(),blackjackSolo.end(),blackjackEscrow);
            const bool localBaccaratEscrow=
#ifdef POKER3D_SCREEN_SPRITES
                std::any_of(baccaratSolo.begin(),baccaratSolo.end(),[](const auto& game) {
                    return game && !game->table().paid() &&
                        std::any_of(game->table().stakes().begin(),game->table().stakes().end(),[](int n){return n>0;});
                })
#else
                false
#endif
                ;
            const bool localCardEscrow=localBlackjackEscrow || localBaccaratEscrow;
            bool otherCardEscrow=localCardEscrow;
            bool blackjackWalletReserved=localBlackjackEscrow;
#ifdef POKER3D_STEAM_PLAYTEST
            if(steamRoom && cardTableRoom) {otherCardEscrow=cardTableRoom->ownWalletBusy();blackjackWalletReserved=cardTableRoom->ownBlackjackWalletBusy();}
#endif
            bool ownPokerEscrow=holdem && holdem->handActive();
#ifdef POKER3D_STEAM_PLAYTEST
            if(steamRoom) ownPokerEscrow=localPokerHand().has_value();
#endif
            // No parallel wallet exposure in this first activation. Standing or
            // unresolved Craps holds the reciprocal fence, even after walking away.
            const auto keyDown=[&](int key){
                if(crapsSoloSmoke){
                    return (key==GLFW_KEY_E && (frames==0 || frames==6 || frames==8 || frames==12 || frames==14 || frames==44)) ||
                           (key==GLFW_KEY_P && frames==2) ||
                           (key==GLFW_KEY_RIGHT && (frames==16 || frames==18 || frames==20 || frames==32 || frames==34)) ||
                           (key==GLFW_KEY_LEFT && frames==26) ||
                           (key==GLFW_KEY_B && (frames==22 || frames==28 || frames==36)) ||
                           (key==GLFW_KEY_X && frames==42) ||
                           (key==GLFW_KEY_ENTER && (frames==4 || frames==10 || frames==24 || frames==30 || frames==38 || frames==40));
                }
                return gameplayKey(key)==GLFW_PRESS;
            };
            const bool pinballOwnsModal=arcadeCaptures ||
#ifdef POKER3D_SCREEN_HUD
                pinballSavedCamera.has_value();
#else
                false;
#endif
            if(crapsSolo) {
                if(crapsSoloSmoke && frames==0){
                    walk.eye=Craps::origin+Craps::stands[0]+glm::vec3(0.f,1.464f,.12f);
                    walk.velocity={};
                    if(!walk.usable(walk.eye))throw std::runtime_error("Craps smoke stand not usable");
                    aimCardSeat(walk.eye,Craps::origin+glm::vec3(0.f,Craps::felt,0.f));
                }
                const auto feet=walk.eye-glm::vec3(0.f,1.464f,0.f);
                std::optional<unsigned> near;
                for(unsigned i=0;i<Poker3D::CrapsStandLayout::standCount;++i)
                    if(Poker3D::CrapsStandLayout::near(crapsPreview,i,feet)) {near=i;break;}
                const auto aim=Craps::origin+glm::vec3(0.f,Craps::felt,0.f)-walk.eye;
                const bool aimed=glm::length(aim)>.001f && glm::dot(camera.forward,glm::normalize(aim))>.35f;
                const bool permitted=(!bubbleMultiMode || ((!bubbleSolo || !bubbleSolo->busy())&&(!bubbleMulti||!bubbleMulti->busy()))) && !pinballOwnsModal && inside && !death.active() && !doorOwnsE && !doorLocksMovement &&
                    (!rulesCapture || (sharedCrapsRules&&crapsSolo->active())) && !menuBlocks && !inventory.active() && !cashier.active() && !prizeBooth.active() &&
                    !jukebox.active() && !seated && !pendingSeat && !rouletteWalletBusy && !ownPokerEscrow &&
                    !otherCardEscrow && rouletteSeat<0 && !blackjackSolo[blackjackTable].ui.seated &&
                    !soloBaccaratActive() && !chessOwn && !chessPending && !slotOwnSeat() &&
                    !slotClaimPending && !slotLeavePending && jump.canSit() &&
                    (crapsSoloSmoke || glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE);
                const bool wasActive=crapsSolo->active();
                crapsSolo->update({keyDown(GLFW_KEY_E),escape,keyDown(GLFW_KEY_UP),keyDown(GLFW_KEY_DOWN),
                    keyDown(GLFW_KEY_P),keyDown(GLFW_KEY_O),keyDown(GLFW_KEY_BACKSPACE),keyDown(GLFW_KEY_ENTER),
                    keyDown(GLFW_KEY_LEFT),keyDown(GLFW_KEY_RIGHT),keyDown(GLFW_KEY_B),keyDown(GLFW_KEY_X),!sharedCrapsRules&&keyDown(GLFW_KEY_R)},
                    permitted,near,aimed,0,[&]{if(crapsSoloSmoke)return (frames==30 || frames==40)?Poker3D::CrapsRound::Dice{3,3}:Poker3D::CrapsRound::Dice{2,2};
                        std::uniform_int_distribution<unsigned> d(1,6);
                        return Poker3D::CrapsRound::Dice{static_cast<std::uint8_t>(d(*crapsRandom)),
                                                       static_cast<std::uint8_t>(d(*crapsRandom))};});
                crapsBusy=crapsSolo->busy();
                crapsCapture=wasActive || crapsSolo->consumeEnter();
                boothWasOpen|=crapsCapture;
                if(crapsSoloSmoke){
                    const auto& ownRound=crapsSolo->state();
                    const auto expected=crapsFixtureChips+(frames>=42?60:frames>=40?35:frames>=38?25:frames>=36?-20:frames>=28?5:frames>=24?10:frames>=22?0:frames>=10?5:frames>=2?-5:0);
                    if(holdem->localStack()!=expected || holdem->soloPrizes().tickets()!=crapsFixtureTickets ||
                       (frames==0 && !crapsSolo->active()) ||
                       (frames==4 && ownRound.point()!=4) ||
                       (frames==6 && (crapsSolo->active() || !crapsBusy)) ||
                       (frames==8 && !crapsSolo->active()) ||
                       (frames==10 && (ownRound.point() || ownRound.lastResult().payouts[0].net!=5)) ||
                       (frames==12 && (crapsSolo->active() || crapsBusy)) ||
                       (frames==14 && !crapsSolo->active()) ||
                       (frames==22 && ownRound.amount(Poker3D::CrapsSolo::Bet::Field)!=5) ||
                       (frames==24 && ownRound.point()!=4) ||
                       (frames==30 && ownRound.come(6)!=5) ||
                       (frames==36 && ownRound.amount(Poker3D::CrapsSolo::Bet::Place4)!=25) ||
                       (frames==38 && ownRound.point()!=0) ||
                       (frames==40 && ownRound.come(6)!=0) ||
                       (frames==42 && ownRound.hasWagers()) ||
                       (frames==44 && (crapsSolo->active() || crapsBusy)))
                        throw std::runtime_error("Craps smoke missed actual stand, escrow, leave/resume or settlement");
                    if(frames==46){const auto draw=engine->getLastValidDrawnFrameForCurrentSurface();
                        if(!draw || !draw->serial || crapsDiceValues!=std::array<unsigned,2>{3,3})
                            throw std::runtime_error("Craps smoke did not present exact source dice");
                        crapsFixturePassed=true;}
                }
                const auto& round=crapsSolo->state();
                // Exact authoritative last dice, presented as nonphysical
                // geometry on the felt. No separate visual random draw.
                const auto shown=round.lastDice();
                if(!inside || !shown.valid())clearCrapsDice();
                else {
                    const std::array<unsigned,2> values{shown.first,shown.second};
                    for(unsigned i=0;i<2;++i)if(values[i]!=crapsDiceValues[i]){
                        if(crapsDiceObjects[i])crapsDiceObjects[i]->destroy();
                        crapsDiceObjects[i].emplace(engine->addObject(crapsDiceMeshes[values[i]-1]));
                        crapsDiceObjects[i]->setPosition(Craps::origin+glm::vec3(i?.09f:-.09f,
                            Craps::felt+Poker3D::CrapsDiceVisual::half+.001f,0.f));
                        crapsDiceValues[i]=values[i];
                    }
                }
                Poker3D::CrapsSoloHud::draw(roomHud,crapsSolo->active(),permitted&&near&&aimed,crapsBusy,
                    Poker3D::CrapsSoloHud::active(round,crapsSolo->amount(),crapsSolo->notice(),crapsSolo->selected(),crapsSolo->rulePage()));
            }
            if(bubbleSolo && bubbleVisual){
                namespace BP=Poker3D::BubblePreview;
                const auto feet=walk.eye-glm::vec3(0,1.464f,0);
                std::optional<unsigned> near;
                for(unsigned i=0;i<4;++i)if(BP::near(bubblePreview,i,feet)){near=i;break;}
                const auto aim=BP::origin+glm::vec3(0,.9f,0)-walk.eye;
                const bool aimed=glm::length(aim)>.001f&&glm::dot(camera.forward,glm::normalize(aim))>.35f;
                const bool permitted=(!bubbleMultiMode || ((!crapsSolo||!crapsSolo->busy())&&(!bubbleMulti||!bubbleMulti->busy()))) && !pinballOwnsModal&&!rulesCapture&&inside&&!death.active()&&!doorOwnsE&&!doorLocksMovement&&!menuBlocks&&
                    !inventory.active()&&!cashier.active()&&!prizeBooth.active()&&!jukebox.active()&&!seated&&
                    !pendingSeat&&!rouletteWalletBusy&&!ownPokerEscrow&&!otherCardEscrow&&rouletteSeat<0&&
                    !blackjackSolo[blackjackTable].ui.seated&&!soloBaccaratActive()&&!chessOwn&&!chessPending&&
                    !slotOwnSeat()&&!slotClaimPending&&!slotLeavePending&&jump.canSit()&&
                    glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE;
                const bool click=glfwGetMouseButton(native,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS;
                const bool freshClick=click&&!bubbleClickWas;bubbleClickWas=click;
                const auto picked=freshClick&&bubbleSolo->active()&&near&&glfwGetMouseButton(native,GLFW_MOUSE_BUTTON_RIGHT)!=GLFW_PRESS?
                    Poker3D::BubbleSoloVisual::pick(*near,camera.position,camera.forward):std::nullopt;
                const bool wasActive=bubbleSolo->active();
                const auto clock=std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
                bubbleSolo->update({keyDown(GLFW_KEY_E),escape,keyDown(GLFW_KEY_UP),keyDown(GLFW_KEY_DOWN),
                    keyDown(GLFW_KEY_P),keyDown(GLFW_KEY_O),keyDown(GLFW_KEY_BACKSPACE),
                    keyDown(GLFW_KEY_ENTER)||picked==Poker3D::BubbleSoloVisual::Pick::Roll,
                    keyDown(GLFW_KEY_LEFT),keyDown(GLFW_KEY_RIGHT),keyDown(GLFW_KEY_B),keyDown(GLFW_KEY_X),
                    keyDown(GLFW_KEY_R)||picked==Poker3D::BubbleSoloVisual::Pick::Help},
                    static_cast<Poker3D::BubbleSolo::Tick>(std::max<std::int64_t>(0,clock)),permitted,near,aimed,[&]{
                        std::uniform_int_distribution<unsigned> die(1,6);
                        return Poker3D::CrapsRound::Dice{static_cast<std::uint8_t>(die(*crapsRandom)),static_cast<std::uint8_t>(die(*crapsRandom))};
                    });
                bubbleViewCapture=wasActive||bubbleSolo->active();
                if(!wasActive&&bubbleSolo->active()){bubblePreviousThirdPerson=thirdPerson;thirdPerson=false;}
                if(wasActive&&!bubbleSolo->active()&&bubblePreviousThirdPerson){thirdPerson=*bubblePreviousThirdPerson;bubblePreviousThirdPerson.reset();}
                crapsBusy|=bubbleSolo->busy();crapsCapture|=wasActive||bubbleSolo->consumeEnter();boothWasOpen|=crapsCapture;
                bubbleVisual->update(bubbleSolo->view());
                if(!bubbleMultiMode||bubbleSolo->active()||bubbleSolo->busy()||(permitted&&near&&aimed)){
                    Poker3D::CrapsSoloHud::draw(roomHud,bubbleSolo->active(),permitted&&near&&aimed,crapsBusy,bubbleSolo->text());
                    roomHud.set("craps.prompt",!bubbleSolo->active()&&permitted&&near&&aimed?"E: Play Bubble Craps | Rules at table":std::string{},
                        Caldera::Engine::HudAnchor::Center,0.f,130.f);
                    roomHud.set("craps.away",!bubbleSolo->active()&&crapsBusy?"Bubble pending | Return to table":std::string{},
                        Caldera::Engine::HudAnchor::TopLeft,24.f,104.f);
                }
            }
            if(bubbleMulti&&bubbleMultiVisual){
                namespace BM=Poker3D::BubbleMultiRuntimeStation;
                namespace MF=Poker3D::BubbleMultiFocus;
                const auto feet=walk.eye-glm::vec3(0,1.464f,0);
                const auto near=BM::near(bubbleMultiPreview,feet);
                const bool aimed=near&&Poker3D::BubbleMultiPlacement::aimed(near->machine,true,near->station,feet,camera.forward);
                const bool permitted=(!bubbleMultiHudRendered||bubbleMultiHudRendered->valid)&&
                    (!bubbleMultiReleaseFence.pending()||bubbleMulti->active())&&!crapsBusy&&!crapsCapture&&!pinballOwnsModal&&!rulesCapture&&inside&&!death.active()&&!doorOwnsE&&!doorLocksMovement&&!menuBlocks&&
                    !inventory.active()&&!cashier.active()&&!prizeBooth.active()&&!jukebox.active()&&!seated&&
                    !pendingSeat&&!rouletteWalletBusy&&!ownPokerEscrow&&!otherCardEscrow&&rouletteSeat<0&&
                    !blackjackSolo[blackjackTable].ui.seated&&!soloBaccaratActive()&&!chessOwn&&!chessPending&&
                    !slotOwnSeat()&&!slotClaimPending&&!slotLeavePending&&jump.canSit();
                const bool focused=glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE;
                const Poker3D::HudViewport vp(native);const auto ratio=Poker3D::PlayView::aspect(vp.width,vp.height);
                const MF::View relaxed{Poker3D::PlayView::basis(camera),camera.fov,ratio};
                const auto inputView=bubbleMultiRendered.value_or(relaxed);
                glm::vec2 ndc{2,2}; // invalid until exact drawn focus + actual HUD layout
                auto modalAction=BM::ModalAction::None;
                if(vp.hasPointer()&&bubbleMultiRendered&&bubbleMultiHudRendered&&bubbleMultiHudRendered->matches(vp.width,vp.height)&&bubbleMultiRendered->ratio==ratio){
                    double mx=0,my=0;glfwGetCursorPos(native,&mx,&my);const auto p=vp.toFramebuffer(mx,my);
                    modalAction=bubbleMultiHudRendered->modal(p.x,p.y);
                    if(!bubbleMultiHudRendered->blocks(p.x,p.y))ndc={2.f*p.x/vp.width-1.f,1.f-2.f*p.y/vp.height};
                }
                const bool wasActive=bubbleMulti->active();
                const auto clock=static_cast<Poker3D::BubbleSolo::Tick>(std::max<std::int64_t>(0,std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count()));
                const auto rawKey=[&](int key){return glfwGetKey(native,key)==GLFW_PRESS;};
                bubbleMulti->update({{rawKey(GLFW_KEY_E),rawKey(GLFW_KEY_ESCAPE),rawKey(GLFW_KEY_UP),rawKey(GLFW_KEY_DOWN),
                    rawKey(GLFW_KEY_P),rawKey(GLFW_KEY_O),rawKey(GLFW_KEY_BACKSPACE),rawKey(GLFW_KEY_ENTER),
                    rawKey(GLFW_KEY_LEFT),rawKey(GLFW_KEY_RIGHT),rawKey(GLFW_KEY_B),rawKey(GLFW_KEY_X),rawKey(GLFW_KEY_R)},
                    focused,permitted,glfwGetMouseButton(native,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS,ndc,modalAction},
                    clock,feet,camera.forward,inputView,bubbleMultiPreview,[&](auto){
                        std::uniform_int_distribution<unsigned> die(1,6);
                        return Poker3D::CrapsRound::Dice{static_cast<std::uint8_t>(die(*crapsRandom)),static_cast<std::uint8_t>(die(*crapsRandom))};
                    });
                if(!wasActive&&bubbleMulti->active()){
                    bubbleMultiSavedCamera=camera;bubbleMultiSavedThird=thirdPerson;bubbleMultiSavedYaw=hostYaw;thirdPerson=false;setGameplayCursor(false);zoomInput.cancel();walk.velocity={};
                }
                if(wasActive&&!bubbleMulti->active()){
                    if(bubbleMultiSavedCamera)camera=*bubbleMultiSavedCamera;
                    if(bubbleMultiSavedThird)thirdPerson=*bubbleMultiSavedThird;
                    if(bubbleMultiSavedYaw)hostYaw=*bubbleMultiSavedYaw;
                    bubbleMultiSavedYaw.reset();bubbleMultiSavedCamera.reset();bubbleMultiSavedThird.reset();bubbleMultiRendered.reset();bubbleMultiHudRendered.reset();bubbleMultiHudPending.reset();bubbleMulti->takeRestored();
                    if(focused&&!menuBlocks&&!inventory.active())setGameplayCursor(true);
                    walk.velocity={};zoomInput.cancel();
                }
                const bool releasePending=bubbleMultiReleaseFence.pending();
                // Fence every relevant gameplay shortcut, not just the machine's
                // 13 controls, and suppress pointer edges until release.
                bool rawHeld=glfwGetMouseButton(native,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS||
                    glfwGetMouseButton(native,GLFW_MOUSE_BUTTON_RIGHT)==GLFW_PRESS;
                for(int k=GLFW_KEY_A;k<=GLFW_KEY_Z;++k)rawHeld|=rawKey(k);
                for(int k=GLFW_KEY_0;k<=GLFW_KEY_9;++k)rawHeld|=rawKey(k);
                for(int k=GLFW_KEY_F1;k<=GLFW_KEY_F12;++k)rawHeld|=rawKey(k);
                for(int k:{GLFW_KEY_SPACE,GLFW_KEY_ENTER,GLFW_KEY_ESCAPE,GLFW_KEY_BACKSPACE,GLFW_KEY_UP,GLFW_KEY_DOWN,GLFW_KEY_LEFT,GLFW_KEY_RIGHT,
                    GLFW_KEY_LEFT_ALT,GLFW_KEY_RIGHT_ALT,GLFW_KEY_LEFT_SHIFT,GLFW_KEY_RIGHT_SHIFT,GLFW_KEY_LEFT_CONTROL,GLFW_KEY_RIGHT_CONTROL})rawHeld|=rawKey(k);
                bubbleMultiCapture=bubbleMultiReleaseFence.update(wasActive||bubbleMulti->consumeEnter(),focused,rawHeld);
                if(releasePending&&!bubbleMultiReleaseFence.pending()&&focused&&!menuBlocks&&!inventory.active())setGameplayCursor(true);
                bubbleViewCapture|=bubbleMultiCapture;crapsBusy|=bubbleMulti->busy();crapsCapture|=bubbleMultiCapture;boothWasOpen|=bubbleMultiCapture;
                for(auto id:Poker3D::BubbleMultiRuntimeVisual::newIds)bubbleMultiVisual->update(id,*bubbleMulti->publicView(id));
                if(bubbleMulti->active()){
                    for(const auto* k:{"craps.status","craps.selection","craps.controls","craps.prompt","craps.away"})roomHud.remove(k);
                    if(auto focus=bubbleMulti->view(ratio)){
                        bubbleMultiHudPending=bubbleMultiHudCache.get(*bubbleMulti,*focus,vp.width,vp.height,roomHud.usesDecoTypography());
                        Poker3D::BubbleMultiRuntimeHud::draw(roomHud,*bubbleMultiHudPending);
                    }
                }else{
                    bubbleMultiHudPending.reset();Poker3D::BubbleMultiRuntimeHud::clear(roomHud);
                    if(bubbleMulti->busy()||(permitted&&near&&aimed)){
                        Poker3D::CrapsSoloHud::draw(roomHud,false,permitted&&near&&aimed,bubbleMulti->busy(),{});
                        roomHud.set("craps.prompt",permitted&&near&&aimed?(near->machine==BM::Id::Crown?"E: Crown Bubble":"E: Personal Bubble"):"",Caldera::Engine::HudAnchor::Center,0.f,130.f);
                        roomHud.set("craps.away",bubbleMulti->busy()?"Bubble pending | Return to its machine":"",Caldera::Engine::HudAnchor::TopLeft,24.f,104.f);
                    }
                }
            }
#ifdef POKER3D_STEAM_PLAYTEST
            if(bubbleOnline&&bubbleVisual&&steamRoom&&inRoom){
                namespace BP=Poker3D::BubblePreview;
                const auto feet=walk.eye-glm::vec3(0,1.464f,0);
                std::optional<unsigned> near;
                for(unsigned i=0;i<BR::seats;++i)if(BP::near(true,i,feet)){near=i;break;}
                const auto aim=BP::origin+glm::vec3(0,.9f,0)-walk.eye;
                const bool aimed=glm::length(aim)>.001f&&glm::dot(camera.forward,glm::normalize(aim))>.35f;
                const bool focused=glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE;
                const bool engaged=bubbleState&&bubbleState->stand!=BR::noStand;
                const bool allowed=focused&&!arcadeCaptures&&!rulesCapture&&!menuBlocks&&inside&&!death.active()&&
                    !doorOwnsE&&!doorLocksMovement&&!inventory.active()&&!cashier.active()&&!prizeBooth.active()&&
                    !jukebox.active()&&!seated&&!pendingSeat&&!slotOwnSeat()&&!localCardPending&&
                    !(cardTableRoom&&cardTableRoom->seated(localSlot))&&rouletteSeat<0&&!chessOwn&&!chessPending;
                const auto rawKey=[&](int k){return glfwGetKey(native,k)==GLFW_PRESS;};
                const bool click=glfwGetMouseButton(native,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS;
                const bool freshClick=click&&!bubbleClickWas;bubbleClickWas=click;
                const bool right=glfwGetMouseButton(native,GLFW_MOUSE_BUTTON_RIGHT)==GLFW_PRESS;
                bool rawHeld=click||right;
                for(int k=GLFW_KEY_A;k<=GLFW_KEY_Z;++k)rawHeld|=rawKey(k);
                for(int k=GLFW_KEY_0;k<=GLFW_KEY_9;++k)rawHeld|=rawKey(k);
                for(int k:{GLFW_KEY_SPACE,GLFW_KEY_ENTER,GLFW_KEY_ESCAPE,GLFW_KEY_BACKSPACE,GLFW_KEY_UP,GLFW_KEY_DOWN,GLFW_KEY_LEFT,GLFW_KEY_RIGHT,GLFW_KEY_LEFT_SHIFT,GLFW_KEY_RIGHT_SHIFT,GLFW_KEY_LEFT_CONTROL,GLFW_KEY_RIGHT_CONTROL})rawHeld|=rawKey(k);
                if(!focused)legacyBubbleNeutral=true;
                if(focused&&!rawHeld)legacyBubbleNeutral=false;
                std::optional<Poker3D::BubbleSoloVisual::Pick> picked;
                int ww=0,wh=0,fw=0,fh=0;glfwGetWindowSize(native,&ww,&wh);glfwGetFramebufferSize(native,&fw,&fh);
                double px=0,py=0;glfwGetCursorPos(native,&px,&py);
                if(allowed&&!legacyBubbleNeutral&&freshClick&&!right&&engaged&&!bubbleControls.readingRules()&&legacyBubbleRendered&&
                    legacyBubbleRendered->seat==bubbleState->stand&&legacyBubbleWidth==fw&&legacyBubbleHeight==fh&&
                    ww>0&&wh>0&&px>=ww*.27&&px<ww*.92&&py>wh*.08&&py<wh*.77){
                    const glm::vec2 ndc{float(2*px/ww-1),float(1-2*py/wh)};
                    const auto& v=*legacyBubbleRendered;
                    picked=Poker3D::BubbleSoloVisual::pick(v.seat,v.basis.eye,Poker3D::PlayView::ray(v.basis,ndc,v.lens,v.ratio),6.f);
                }
                const auto allowedClaim=allowed&&aimed&&jump.canSit()&&!legacyBubbleFence.pending();
                bubbleControls.update({rawKey(GLFW_KEY_E),rawKey(GLFW_KEY_ESCAPE),rawKey(GLFW_KEY_UP),rawKey(GLFW_KEY_DOWN),
                    rawKey(GLFW_KEY_P),rawKey(GLFW_KEY_O),rawKey(GLFW_KEY_BACKSPACE),
                    rawKey(GLFW_KEY_ENTER)||picked==Poker3D::BubbleSoloVisual::Pick::Roll,
                    rawKey(GLFW_KEY_LEFT),rawKey(GLFW_KEY_RIGHT),rawKey(GLFW_KEY_B),rawKey(GLFW_KEY_X),
                    rawKey(GLFW_KEY_R)||picked==Poker3D::BubbleSoloVisual::Pick::Help},
                    !legacyBubbleNeutral&&(engaged?allowed:allowedClaim),near,bubbleState,static_cast<BR::Tick>(netClock()),sendBubble);
                const bool owned=bubbleControls.capture(bubbleState);
                legacyBubbleCapture=legacyBubbleFence.update(owned,focused,rawHeld);
                bubbleViewCapture|=legacyBubbleCapture;
                crapsCapture|=bubbleViewCapture;boothWasOpen|=crapsCapture;
                if(engaged&&!legacyBubbleCamera){
                    legacyBubbleCamera=camera;legacyBubbleThird=thirdPerson;legacyBubbleYaw=hostYaw;
                    legacyBubbleCursor=glfwGetInputMode(native,GLFW_CURSOR)==GLFW_CURSOR_DISABLED;
                    thirdPerson=false;setGameplayCursor(false);zoomInput.cancel();walk.velocity={};
                }
                if(!engaged&&legacyBubbleCamera){
                    camera=*legacyBubbleCamera;thirdPerson=*legacyBubbleThird;hostYaw=*legacyBubbleYaw;
                    legacyBubbleDeferredCursor=legacyBubbleCursor;
                    legacyBubbleCamera.reset();legacyBubbleThird.reset();legacyBubbleYaw.reset();legacyBubbleCursor.reset();legacyBubbleRendered.reset();
                    walk.velocity={};zoomInput.cancel();
                }
                if(legacyBubbleCapture){walk.velocity={};pinballJumpRelease.suppress();}
                if(legacyBubbleDeferredCursor&&!owned&&!legacyBubbleFence.pending()&&focused&&!menuBlocks&&!inventory.active()){setGameplayCursor(*legacyBubbleDeferredCursor);legacyBubbleDeferredCursor.reset();}
                const bool liveStake=bubbleState&&BR::ClientControls::stake(*bubbleState)!=0;
                crapsBusy|=liveStake;
                if(bubbleState){
                    bubbleVisual->update(bubbleState->display,true,bubbleClock());
                    BR::drawLegacyHud(roomHud,engaged,bubbleControls.text(*bubbleState));
                    roomHud.set("craps.prompt",!engaged&&allowedClaim&&near&&bubbleState->occupants[*near]==BR::noStand?
                        "E: Join Bubble Craps":"",Caldera::Engine::HudAnchor::Center,0.f,130.f);
                    const auto nowMs=bubbleClock();
                    if(bubbleState->ownLast&&bubbleState->lastResultRound>bubbleToastRound){
                        bubbleToastRound=bubbleState->lastResultRound;bubbleToastUntil=nowMs+10000;
                    }
                    std::string away;
                    if(!engaged&&bubbleState->ownLast&&nowMs<bubbleToastUntil){
                        const auto net=bubbleState->ownLast->net;
                        away="Bubble Craps: "+std::string(net>0?"+":"")+std::to_string(net)+" chips";
                    }else if(!engaged&&liveStake)away="Bubble Craps wager in play";
                    roomHud.set("craps.away",away,Caldera::Engine::HudAnchor::TopLeft,24.f,104.f);
                }
            }
#endif
            const bool cardStakeBlocked=rouletteWalletBusy || ownPokerEscrow || crapsBusy;
            const bool slotStakeBlocked=cardStakeBlocked || otherCardEscrow;
            roomHud.set("seat.escrow",seated && (rouletteWalletBusy || otherCardEscrow) && !ownPokerEscrow?
                "Earlier wager settling":std::string{},Caldera::Engine::HudAnchor::Center,0.f,145.f);
            // Local-only score machine. All existing common card/roulette
            // settlements tick above; local cat/items/poker simulation below
            // follows the slot early-render pattern without any wager or network.
#ifdef POKER3D_STEAM_PLAYTEST
            if(pinballPreview && pinballVisual && pinballOnlineRequested && steamRoom && inRoom) {
                namespace PP=Poker3D::PinballPlacement;
                using Mount=Caldera::Engine::HudAnchor;
                using Tone=Poker3D::NeutralHud::Tone;
                const auto ms=static_cast<std::uint64_t>(netClock());
                const bool isHost=steamRoom->isHost();
                std::array<PBR::Snapshot,pinballCount> states;
                std::array<Poker3D::PinballMidnight::View,pinballCount> views;
                std::array<unsigned,pinballCount> liveScores{};
                const bool broadcast=isHost&&ms>=pinballBroadcastAt;
                if(broadcast)pinballBroadcastAt=ms+55;
                for(unsigned cabinet=0;cabinet<pinballCount;++cabinet){
                    auto& authority=pinballAuthorities[cabinet];
                    auto& port=pinballRoomPhysics[cabinet];
                    if(isHost){
                        if(!port&&(authority.queue()||authority.state().phase==PBR::Phase::Playing))
                            port=std::make_unique<Poker3D::PinballCaldera::Port>(*engine,propProxyMesh,false,cabinetOrigin(cabinet));
                        authority.tick(port.get(),double(dt),ms,[&](unsigned p){return pinballPeerPermitted(p,cabinet,false);});
                        if(broadcast)if(const auto f=authority.nextFrame()){
                            const auto wire=PBW::encodeTaggedFrame({cabinet,*f});
                            for(unsigned p=1;p<PBR::seats;++p)
                                if(!wire.empty()&&steamRoom->peerReady(p))steamRoom->sendTableState(p,wire);
                        }
                    }
                    const auto replica=pinballReplicas.frame(cabinet);
                    const auto state=isHost?authority.state():(replica?replica->state:PBR::Snapshot{});
                    auto visual=isHost?authority.nativeView():(replica?PBW::toNative(*replica):Poker3D::PinballMidnight::View{});
                    liveScores[cabinet]=visual.score;
                    if(state.phase==PBR::Phase::Playing&&state.active<PBR::seats)
                        visual.score=std::min(Poker3D::PinballMidnight::scoreCap,visual.score+state.scores[state.active]);
                    if(state.phase==PBR::Phase::Complete){
                        visual.score=std::min(Poker3D::PinballMidnight::scoreCap,*std::max_element(state.scores.begin(),state.scores.end()));
                        visual.phase=Poker3D::PinballMidnight::Phase::GameOver;visual.ballPoseValid=false;
                    }
                    states[cabinet]=state;views[cabinet]=visual;
                }
                const bool focus=glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE;
                const bool free=inside && !arcadeCaptures && !rulesCapture && !menuBlocks && !doorOwnsE && !doorLocksMovement &&
                    !seated && !pendingSeat && !localCardPending && !death.active() && !inventory.active() &&
                    !cashier.active() && !prizeBooth.active() && !jukebox.active() &&
                    !slotOwnSeat() && !slotClaimPending && !slotLeavePending && !crapsCapture &&
                    rouletteSeat<0 && !chessOwn && !chessPending && jump.canSit();
                const bool wasPlaying=pinballSavedCamera.has_value();
                const auto nearby=focus&&free?PP::onlineApproach(true,slotFeet,camera.forward):std::nullopt;
                const unsigned cabinet=pinballFocusCabinet.value_or(nearby.value_or(0));
                const auto& state=states[cabinet];
                const auto& visual=views[cabinet];
                const auto liveBallScore=liveScores[cabinet];
                const auto sendPinball=[&](PBR::Token token,PBR::Action action,unsigned controls) {
                    if(localSlot>=PBR::seats || pinballSequence==(std::numeric_limits<std::uint32_t>::max)())return false;
                    const PBW::TaggedIntent req{cabinet,{token,++pinballSequence,action,static_cast<std::uint8_t>(controls)}};
                    if(isHost)return handlePinball(localSlot,req);
                    const auto wire=PBW::encodeTaggedIntent(req);
                    return !wire.empty()&&steamRoom->sendTableIntent(wire);
                };
                if(!pinballSavedCamera && nearby && slotE && state.phase!=PBR::Phase::Playing &&
                    sendPinball({},PBR::Action::Join,0)) {
                    pinballSavedCamera=camera;pinballFocusCabinet=cabinet;pinballJoinAt=ms;pinballJoinBase=state.session;
                    pinballOnlineArmed=false;pinballOnlineExit.suppress();
                    pinballLastControls.reset();pinballInputToken.reset();setGameplayCursor(false);
                }
                const bool belongs=state.session>pinballJoinBase && PBR::maskContains(state.participants,localSlot);
                const bool admitted=belongs && PBR::maskContains(state.present,localSlot);
                const bool ownTurn=admitted && state.phase==PBR::Phase::Playing && state.active==localSlot;
                const bool exitReady=pinballOnlineExit.ready(focus,rawSlotE||escape);
                const bool timedOut=pinballJoinAt && !belongs && ms-pinballJoinAt>PBN::joinWindow+2500;
                bool ownsFrame=pinballSavedCamera.has_value();
                if(ownsFrame && (!free || timedOut || (belongs&&!admitted) ||
                    (wasPlaying && focus && exitReady && (escapeEdge || slotE)))) {
                    if(admitted && state.phase==PBR::Phase::Playing)
                        sendPinball({state.session,state.turn,static_cast<std::uint8_t>(localSlot)},PBR::Action::Leave,0);
                    else if(!belongs)sendPinball({},PBR::Action::Leave,0);
                    closePinball(free);pinballJoinAt=0;pinballInputToken.reset();pinballLastControls.reset();
                    if(!free)ownsFrame=false;
                }
                for(unsigned i=0;i<pinballCount;++i)if(pinballVisuals[i])
                    pinballVisuals[i]->update(views[i],double(dt),pinballFocusCabinet==i);
                const auto label="MIDNIGHT EXPRESS "+std::to_string(cabinet+1);
                roomHud.set("pinball.prompt",nearby&&!ownsFrame&&state.phase!=PBR::Phase::Playing
                    ?"E: Join "+label+" (free)":"",Mount::Center,0.f,130.f);
                if(ownsFrame) {
                    inventory.suspendInput(native);pinballJumpRelease.suppress();vitalsHud.clear();
#ifdef POKER3D_SCREEN_SPRITES
                    if(playerMapView)playerMapView->clear();
#endif
                    const bool playing=pinballSavedCamera.has_value();
                    if(playing) {
                        aimCardSeat(PP::viewEyeAt(cabinetOrigin(cabinet)),PP::viewTargetAt(cabinetOrigin(cabinet)));
                        if(ownTurn) {
                            const PBR::Token token{state.session,state.turn,static_cast<std::uint8_t>(localSlot)};
                            if(pinballInputToken!=token){
                                pinballInputToken=token;pinballOnlineArmed=false;pinballLastControls.reset();
                            }
                            const unsigned bits=(glfwGetKey(native,GLFW_KEY_SPACE)==GLFW_PRESS?1u:0u) |
                                (glfwGetKey(native,GLFW_KEY_LEFT_SHIFT)==GLFW_PRESS?2u:0u) |
                                (glfwGetKey(native,GLFW_KEY_RIGHT_SHIFT)==GLFW_PRESS?4u:0u);
                            if(!focus){
                                pinballOnlineArmed=false;
                                if(pinballLastControls) {
                                    sendPinball(token,PBR::Action::Neutralize,0);
                                    pinballLastControls.reset();
                                }
                            } else if(pinballOnlineArmed || !bits) {
                                pinballOnlineArmed=true;
                                if(!pinballLastControls || *pinballLastControls!=bits || ms>=pinballSendAt) {
                                    if(sendPinball(token,PBR::Action::Control,bits)){
                                        pinballLastControls=bits;pinballSendAt=ms+100;
                                    }
                                }
                            }
                        } else {
                            pinballOnlineArmed=false;pinballInputToken.reset();pinballLastControls.reset();
                        }
                        const unsigned score=localSlot<PBR::seats ? state.scores[localSlot]+(ownTurn?liveBallScore:0) : 0;
                        roomHud.set("pinball.score",label+" | SCORE "+std::to_string(score),Mount::TopLeft,24.f,24.f,Tone::Emphasis);
                        roomHud.set("pinball.progress",admitted
                            ?"BALL "+std::to_string(std::clamp(state.ballNumber(),1u,3u))+"/3"
                            :"WAITING FOR PLAYERS",Mount::TopLeft,24.f,61.f);
                        std::string board;
                        for(unsigned p=0;p<PBR::seats;++p)if(PBR::maskContains(state.participants,p))
                            board+=(board.empty()?"":"  |  ")+std::string("P")+std::to_string(p+1)+": "+std::to_string(state.scores[p]);
                        roomHud.set("pinball.bank",board,Mount::TopLeft,24.f,97.f,Tone::Muted);
                        const auto status=admitted && state.phase==PBR::Phase::Complete ? "ROUND COMPLETE" :
                            ownTurn ? (visual.phase==Poker3D::PinballMidnight::Phase::Ready&&visual.ballPoseValid&&visual.ball.s<.075&&visual.ball.s>.054&&visual.ball.x>.252&&visual.ball.x<.283?"SAME BALL RETURNED | HOLD SPACE":"YOUR TURN") : admitted ? "P"+std::to_string(state.active+1)+" UP" : std::string{};
                        roomHud.set("pinball.event",status,Mount::TopRight,-24.f,24.f,Tone::Emphasis);
                        roomHud.set("pinball.controls",ownTurn?"HOLD SPACE: LAUNCH  |  L/R SHIFT: FLIPPERS":"",Mount::BottomLeft,24.f,-29.f);
                        roomHud.set("pinball.exit","E / ESC: LEAVE",Mount::BottomRight,-24.f,-29.f,Tone::Muted);
                        walletHud.suppress(true);
                    }
                    pokerResultOverlay.clear();hideActiveGames();
                    for(const char* k:{"room.cashier","room.prize","room.jukebox","room.cat-pet","inventory.pickup","casino.cards.prompt","chess.prompt","roulette.prompt","slots.prompt"})
                        roomHud.remove(k);
                    wasSeat=rouletteWasE=cashierEWas=chessEWas=blackjackEWas=rawSlotE;
#ifdef POKER3D_SCREEN_SPRITES
                    baccaratWasE=rawSlotE;
#endif
                    cardEWas=rawSlotE;
                    // Match the regular room's one transport pump and shared
                    // host services; never take the solo modal early-out.
                    steamRoom->tick(std::clamp(dt,0.f,.1f),{slotFeet.x,slotFeet.y,slotFeet.z,hostYaw,0.f,
                        static_cast<std::uint8_t>(Poker3D::Motion::Idle),true,{},{},{},Poker3D::Net::PoseScene::Interior},
                        [&](unsigned peer){return onlineItems.publicEquipped(*steamRoom,peer);});
                    if(steamRoom->lostHost()) {toTitle("The host left or the connection was lost.");continue;}
                    if(isHost) {syncOnlineSeats();updatePokerAutoStart();}
                    publishTable();
                    serviceSeatedItems(Poker3D::InventoryMenu::Result{},false,slotFeet);
                    if(prepareNetworkCat())tickNetworkCat(false);
                    walk.velocity={};zoomInput.cancel();engine->update(false);
                    auto peers=steamRoom->poses();
                    for(auto& p:peers)if(p.scene!=Poker3D::Net::PoseScene::Interior)p.active=false;
                    drawRemoteHeldItems(&peers);
                    updatePintAvatar();avatars.advance(std::clamp(dt,0.f,.05f),false,slotFeet,hostYaw,Poker3D::Motion::Idle,0.f,0.f,localSlot,&peers);renderBarPint();
                    avatars.maskLocalBodyInFirstPerson();
                    const Poker3D::HudViewport viewport(native);roomHud.draw(viewport.width,viewport.height,true);
                    if(playing)engine->drawWithViewFieldOfView(PP::fitFov(viewport.width,viewport.height));else engine->draw();
                    ++frames;if(frameLimit && frames>=frameLimit)break;
                    paceGameplay(now);continue;
                }
            }
#endif

#if defined(POKER3D_CASINO_ARCADE) && defined(POKER3D_STEAM_PLAYTEST) && defined(POKER3D_SCREEN_HUD)
            // Online geometry is negotiated in the reciprocal room hello.
            // Arcade is locally presented free play; it does not claim a seat or wallet.
            // All preceding shared authority services run normally. This branch owns
            // exactly one transport tick, like the established online pinball modal.
            if(arcadeOnline&&arcadeCabinet&&steamRoom&&inRoom) {
                namespace CA=Poker3D::CasinoArcade;
                const bool focus=glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE;
                const auto raw=[&](int k){return glfwGetKey(native,k)==GLFW_PRESS;};
                const bool free=inside&&!rulesCapture&&!menuBlocks&&!doorOwnsE&&!doorLocksMovement&&
                    !seated&&!pendingSeat&&!localCardPending&&!(cardTableRoom&&cardTableRoom->seated(localSlot))&&!death.active()&&!inventory.active()&&
                    !cashier.active()&&!prizeBooth.active()&&!jukebox.active()&&!pinballSavedCamera&&
                    !slotOwnSeat()&&!slotClaimPending&&!slotLeavePending&&!crapsCapture&&!slotStakeBlocked&&
                    rouletteSeat<0&&!chessOwn&&!chessPending&&jump.canSit()&&!onlineItems.down(localSlot);
                const bool near=free&&!arcadeSaved&&!arcadeNeutralFence&&CA::approach(true,slotFeet,camera.forward);
                if(inside)arcadeCabinet->start();
                arcadeCabinet->poll(arcadeSaved.has_value()&&focus);
                if(!focus||(focus&&!arcadeFocused))arcadeKeys.rebase(raw);
                arcadeFocused=focus;
                const bool e=arcadeKeys.edge(GLFW_KEY_E,raw(GLFW_KEY_E));
                const bool esc=arcadeKeys.edge(GLFW_KEY_ESCAPE,raw(GLFW_KEY_ESCAPE));
                const bool enter=arcadeKeys.edge(GLFW_KEY_ENTER,raw(GLFW_KEY_ENTER));
                bool started=false;
                if(near&&focus&&arcadeCabinet->ready()&&(e||enter)){
                    arcadeSaved=camera;walk.velocity={};zoomInput.cancel();footsteps.reset();
                    setGameplayCursor(false);arcadeKeys.rebase(raw);started=true;
                }
                if(arcadeSaved&&(!free||arcadeCabinet->failed()||(focus&&esc))){
                    arcadeCabinet->leave();camera=*arcadeSaved;arcadeSaved.reset();
                    walk.velocity={};arcadeKeys.rebase(raw);arcadeNeutralFence=true;
                    if(free)setGameplayCursor(true);
                }
                roomHud.set("arcade.prompt",near&&!arcadeSaved?(arcadeCabinet->ready()?"E / ENTER: Neon Dispatch (local free play)":arcadeCabinet->failed()?"Arcade unavailable - Node.js / browser required":"Arcade starting..."):"",Caldera::Engine::HudAnchor::Center,0.f,130.f);
                // Forced death/room transition belongs to the regular game immediately;
                // gameplay keys were already masked for this frame. Never republish a
                // standing idle pose when the authoritative actor is down.
                if(!free&&!arcadeSaved){
                    arcadeHud.remove("arcade.controls");
                    if(focus&&arcadeNeutralFence){
                        bool neutral=true;for(int k=GLFW_KEY_SPACE;k<=GLFW_KEY_LAST;++k)if(raw(k)){neutral=false;break;}
                        for(int b=GLFW_MOUSE_BUTTON_1;b<=GLFW_MOUSE_BUTTON_LAST;++b)if(glfwGetMouseButton(native,b)==GLFW_PRESS)neutral=false;
                        if(neutral)arcadeNeutralFence=false;
                    }
                }
                else if(arcadeSaved||arcadeNeutralFence){
                    const bool playing=arcadeSaved.has_value();
                    inventory.suspendInput(native);vitalsHud.clear();
#ifdef POKER3D_SCREEN_SPRITES
                    if(playerMapView)playerMapView->clear();
#endif
                    if(playing){
                        camera.position=CA::view;const auto f=glm::normalize(CA::screen-camera.position);
                        camera.yaw=glm::degrees(std::atan2(f.z,f.x));camera.pitch=glm::degrees(std::asin(f.y));camera.updateVectors();
                        const auto held=[&](int k){return focus&&arcadeKeys.held(k,raw(k));};
                        const auto edge=[&](int k){return focus&&arcadeKeys.edge(k,raw(k));};
                        const auto bits=uint8_t((started||enter?1:0)|(edge(GLFW_KEY_R)?2:0)|(edge(GLFW_KEY_P)?4:0)|(edge(GLFW_KEY_SPACE)?8:0));
                        arcadeCabinet->input(focus,held(GLFW_KEY_LEFT)||held(GLFW_KEY_A),held(GLFW_KEY_RIGHT)||held(GLFW_KEY_D),bits,
                            held(GLFW_KEY_UP)||held(GLFW_KEY_W),held(GLFW_KEY_DOWN)||held(GLFW_KEY_S));
                    }else if(focus){
                        bool neutral=true;for(int k=GLFW_KEY_SPACE;k<=GLFW_KEY_LAST;++k)if(raw(k)){neutral=false;break;}
                        for(int b=GLFW_MOUSE_BUTTON_1;b<=GLFW_MOUSE_BUTTON_LAST;++b)if(glfwGetMouseButton(native,b)==GLFW_PRESS)neutral=false;
                        if(neutral)arcadeNeutralFence=false;
                    }
                    for(const char* k:{"room.cashier","room.prize","room.jukebox","room.cat-pet","inventory.pickup","casino.cards.prompt","chess.prompt","roulette.prompt","slots.prompt"})roomHud.remove(k);
                    pokerResultOverlay.clear();hideActiveGames();
                    wasSeat=rouletteWasE=cashierEWas=chessEWas=blackjackEWas=raw(GLFW_KEY_E);
#ifdef POKER3D_SCREEN_SPRITES
                    baccaratWasE=raw(GLFW_KEY_E);
#endif
                    cardEWas=raw(GLFW_KEY_E);
                    steamRoom->tick(std::clamp(dt,0.f,.1f),{slotFeet.x,slotFeet.y,slotFeet.z,hostYaw,0.f,
                        static_cast<std::uint8_t>(Poker3D::Motion::Idle),true,{},{},{},Poker3D::Net::PoseScene::Interior},
                        [&](unsigned peer){return onlineItems.publicEquipped(*steamRoom,peer);});
                    if(steamRoom->lostHost()){toTitle("The host left or the connection was lost.");continue;}
                    if(steamRoom->isHost()){syncOnlineSeats();updatePokerAutoStart();}
                    publishTable();serviceSeatedItems(Poker3D::InventoryMenu::Result{},false,slotFeet);
                    if(prepareNetworkCat())tickNetworkCat(false);
                    walk.velocity={};zoomInput.cancel();engine->update(false);
                    auto peers=steamRoom->poses();for(auto& peer:peers)if(peer.scene!=Poker3D::Net::PoseScene::Interior)peer.active=false;
                    drawRemoteHeldItems(&peers);updatePintAvatar();avatars.advance(std::clamp(dt,0.f,.05f),false,slotFeet,hostYaw,Poker3D::Motion::Idle,0.f,0.f,localSlot,&peers);renderBarPint();
                    if(playing)avatars.maskLocalBodyInFirstPerson();
                    const Poker3D::HudViewport vp(native);roomHud.draw(vp.width,vp.height,false);
                    arcadeHud.set("arcade.controls",playing?(focus?"NEON DISPATCH (LOCAL) | WASD / Arrows | Space Jam | P Pause | R Reset | Esc Leave":"PAUSED | Focus to resume"):"Release arcade controls",Caldera::Engine::HudAnchor::TopLeft,24.f,84.f);
                    arcadeHud.draw(vp.width,vp.height,true);
                    if(playing)engine->drawWithViewFieldOfView(CA::fitFov(vp.width,vp.height));else engine->draw();
                    ++frames;if(frameLimit&&frames>=frameLimit)break;paceGameplay(now);continue;
                }
                arcadeHud.remove("arcade.controls");
                const Poker3D::HudViewport vp(native);arcadeHud.draw(vp.width,vp.height,false);
            }
#endif

            if(pinballPreview && pinballVisual && !pinballOnlineRequested) {
                namespace PM=Poker3D::PinballMidnight;
                namespace PP=Poker3D::PinballPlacement;
                using Mount=Caldera::Engine::HudAnchor;
                const bool focus=glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE;
                const bool eligible=!rulesCapture && !crapsBusy && !crapsCapture && inside && soloInventory && holdem && !netMode && !titleLaunch &&
                    !doorOwnsE && !menuBlocks && !seated && !pendingSeat &&
#ifdef POKER3D_STEAM_PLAYTEST
                    !localCardPending &&
#endif
                    !death.active() && !inventory.active() && !cashier.active() && !prizeBooth.active() && !jukebox.active() &&
                    !slotOwnSeat() && !slotClaimPending && !slotLeavePending && !slotStakeBlocked &&
                    rouletteSeat<0 && !blackjackSolo[blackjackTable].ui.seated && !soloBaccaratActive() &&
                    !chessOwn && !chessPending && jump.canSit();
                const auto nearby=eligible&&focus&&!pinballSavedCamera&&!boothWasOpen?
                    PP::onlineApproach(true,slotFeet,camera.forward):std::nullopt;
                const bool candidate=nearby.has_value();
                const unsigned cabinet=pinballFocusCabinet.value_or(nearby.value_or(0));
                auto& pinballGame=soloPinballGames[cabinet];
                auto& pinballVisual=pinballVisuals[cabinet];
                const bool wasPlaying=pinballSavedCamera.has_value();
                bool ownsFrame=wasPlaying;
                if(candidate && slotE && pinballGame.open()) {
                    soloPinballPort(cabinet);
                    pinballSavedCamera=camera;pinballFocusCabinet=cabinet;setGameplayCursor(false);
                    pinballExitRelease.suppress();
                    syncPinballCabinet(cabinet);pinballKeysArmed=false;ownsFrame=true;
                    if(arcadeScores){arcadeScores->open(Poker3D::ArcadeHighScores::utcNow());arcadeScores->observe(cabinet,pinballGame,Poker3D::ArcadeHighScores::utcNow());}
                }
                const auto nearBest=arcadeScores?" | "+arcadeScores->panel(cabinet).compact:arcadeScoresRequested?" | SCORES UNAVAILABLE":"";
                roomHud.set("pinball.prompt",candidate&&!ownsFrame?"E: Play Midnight Express (free)"+nearBest:"",Mount::Center,0.f,130.f);
                if(ownsFrame) {
                    // Pinball owns these inputs until a focused release,
                    // including a close that falls through to another modal.
                    inventory.suspendInput(native);
                    vitalsHud.clear();
#ifdef POKER3D_SCREEN_SPRITES
                    if(playerMapView)playerMapView->clear();
#endif
                    pinballJumpRelease.suppress();
                    (void)crapsReplayFence.allow(true,focus,keyDown(GLFW_KEY_R));
                }
                bool scoreInputOwned=false;
                if(arcadeScores&&ownsFrame){
                    Poker3D::ArcadeHighScores::ScoreKeys keys;
                    auto pressed=[&](int key){return glfwGetKey(native,key)==GLFW_PRESS;};
                    for(unsigned i=0;i<26;++i)keys.letters[i]=pressed(GLFW_KEY_A+int(i));
                    keys.left=pressed(GLFW_KEY_LEFT);keys.right=pressed(GLFW_KEY_RIGHT);keys.up=pressed(GLFW_KEY_UP);keys.down=pressed(GLFW_KEY_DOWN);
                    keys.enter=pressed(GLFW_KEY_ENTER);keys.escape=escape;keys.board=pressed(GLFW_KEY_H);keys.focus=focus&&eligible;
                    scoreInputOwned=arcadeScores->captures(cabinet);
                    arcadeScores->update(cabinet,pinballGame,keys,Poker3D::ArcadeHighScores::utcNow());
                    scoreInputOwned|=arcadeScores->captures(cabinet);
                }
                if(!focus||scoreInputOwned)pinballExitRelease.suppress();
                const bool exitReady=pinballExitRelease.ready(focus,rawSlotE||escape);
                if(pinballSavedCamera && (!eligible || (wasPlaying && focus && !scoreInputOwned && exitReady && (escapeEdge || slotE)))) {
                    const bool restoreWalking=inside&&!menuBlocks&&!death.active()&&!inventory.active()&&!cashier.active()&&!prizeBooth.active()&&!jukebox.active();
                    closePinball(restoreWalking);
                    if(!restoreWalking)ownsFrame=false; // preserve the actual modal/death handler.
                }
                if(ownsFrame && holdem) {
                    const bool playing=pinballSavedCamera.has_value();
                    if(playing) {
                        aimCardSeat(PP::viewEyeAt(cabinetOrigin(cabinet)),PP::viewTargetAt(cabinetOrigin(cabinet)));
                        const bool launch=glfwGetKey(native,GLFW_KEY_SPACE)==GLFW_PRESS;
                        const bool left=glfwGetKey(native,GLFW_KEY_LEFT_SHIFT)==GLFW_PRESS;
                        const bool right=glfwGetKey(native,GLFW_KEY_RIGHT_SHIFT)==GLFW_PRESS;
                        const bool restart=glfwGetKey(native,GLFW_KEY_R)==GLFW_PRESS;
                        pinballGame.focus(focus&&!scoreInputOwned);
                        if(!focus||scoreInputOwned){pinballKeysArmed=false;}
                        else if(!pinballKeysArmed){
                            // Suppress actual held input until all four control
                            // keys have returned neutral, but tick lamp timers.
                            pinballGame.advanceInput(dt,{});
                            if(!launch&&!left&&!right&&!restart)pinballKeysArmed=true;
                        } else {
                            if(restart&&!pinballRestartWas&&pinballGame.view().phase==PM::Phase::GameOver)pinballGame.restart();
                            pinballGame.advanceInput(dt,{launch,left,right});
                        }
                        pinballRestartWas=restart;
                        // Port receives actuator angles, held state, normalized
                        // release and current visit/ball stamp. It alone owns
                        // physical position/velocity and sends accepted events.
                        syncPinballCabinet(cabinet,focus&&!scoreInputOwned?double(dt):0.);
                        if(arcadeScores)arcadeScores->observe(cabinet,pinballGame,Poker3D::ArcadeHighScores::utcNow());
                        const auto& v=pinballGame.view();
                        pinballVisual->update(v,focus?dt:0.f,focus);
                        using Tone=Poker3D::NeutralHud::Tone;
                        roomHud.set("pinball.score","SCORE "+std::to_string(v.score),Mount::TopLeft,24.f,24.f,Tone::Emphasis);
                        roomHud.set("pinball.progress","BALL "+std::to_string(v.ballNumber)+"/3 | "+(arcadeScores?arcadeScores->panel(cabinet).compact:"BEST "+std::to_string(v.best)),
                            Mount::TopLeft,24.f,61.f);
                        roomHud.set("pinball.bank","TARGETS "+std::to_string(std::popcount(unsigned(v.targetMask)))+"/5 | LANES "+
                            std::to_string(std::popcount(unsigned(v.laneMask)))+"/3",Mount::TopLeft,24.f,97.f,Tone::Muted);
                        const auto last=Poker3D::PinballNativeEvents::feedback(v);
                        std::string cue;
                        auto cueTone=Tone::Normal;
                        if(!focus){cue="PAUSED | FOCUS TO RESUME";cueTone=Tone::Warning;}
                        else if(v.phase==PM::Phase::Ready) {
                            cueTone=Tone::Emphasis;
                            if(v.charge>0)cue="RELEASE SPACE | "+std::to_string(unsigned(v.charge*100))+"% POWER";
                            else if(v.ballPoseValid&&v.ball.s<.075&&v.ball.s>.054&&v.ball.x>.252&&v.ball.x<.283)cue="SAME BALL RETURNED | HOLD SPACE";
                            else if(soloPinballPhysics[cabinet]->recentRecovery())cue="OUT OF PLAY | HOLD SPACE";
                            else if(last=="BALL DRAINED")cue="BALL DRAINED | HOLD SPACE";
                            else cue="HOLD SPACE TO CHARGE";
                        } else if(v.phase==PM::Phase::AwaitingLaunch)cue="LAUNCHING";
                        else if(v.phase==PM::Phase::GameOver){cue="GAME OVER | R: RESTART";cueTone=Tone::Emphasis;}
                        else if(last!="LAUNCH")cue=last;
                        roomHud.set("pinball.event",std::move(cue),Mount::TopRight,-24.f,24.f,cueTone);
                        roomHud.set("pinball.controls",arcadeScores&&(v.phase==PM::Phase::Ready||v.phase==PM::Phase::GameOver)?"L/R SHIFT: FLIPPERS | H: SCORES":"L / R SHIFT: FLIPPERS",Mount::BottomLeft,24.f,-29.f);
                        roomHud.set("pinball.exit","E / ESC: LEAVE",Mount::BottomRight,-24.f,-29.f,Tone::Muted);
                        if(arcadeScores){const auto scores=arcadeScores->panel(cabinet);const Poker3D::HudViewport av(native);
                            if(scores.capture){for(const char* k:{"pinball.score","pinball.progress","pinball.bank","pinball.event","pinball.controls","pinball.exit"})roomHud.remove(k);}
                            else if(!scores.text.empty()&&v.phase==PM::Phase::GameOver)roomHud.set("pinball.event",scores.text+" | R: RESTART",Mount::TopRight,-24.f,24.f,Tone::Emphasis);
                            Poker3D::ArcadeHighScores::drawScorePanel(roomHud,scores,av.width,av.height);
                        }
                        walletHud.suppress(true);
                    }
                    pokerResultOverlay.clear();hideActiveGames();
                    for(const char* k:{"room.cashier","room.prize","room.jukebox","room.cat-pet","inventory.pickup","casino.cards.prompt","chess.prompt","roulette.prompt","slots.prompt"})
                        roomHud.remove(k);
                    wasSeat=rouletteWasE=cashierEWas=chessEWas=blackjackEWas=rawSlotE;
#ifdef POKER3D_SCREEN_SPRITES
                    baccaratWasE=rawSlotE;
#endif
#ifdef POKER3D_STEAM_PLAYTEST
                    cardEWas=rawSlotE;
#endif
                    serviceSeatedItems(Poker3D::InventoryMenu::Result{},false,slotFeet);
                    const float step=glm::clamp(dt,0.f,.05f);
                    holdem->tick(step,[](int){return 0.f;},false,false,false);
                    if(cat) {
                        auto& npc=cat->behavior;
                        const bool hit=npc.table() && holdem->chipNear(npc.position+glm::vec3(-.15f,0.f,.04f));
                        if(holdem->takeCatLaugh())npc.laugh();
                        npc.tick(step,holdem->handActive(),hit);cat->drawPose();
                    }
                    walk.velocity={};zoomInput.cancel();engine->update(false);
                    updatePintAvatar();avatars.advance(step,false,slotFeet,hostYaw,Poker3D::Motion::Idle,0.f,0.f,localSlot,&holdem->roster());renderBarPint();
                    avatars.maskLocalBodyInFirstPerson();
                    const Poker3D::HudViewport viewport(native);roomHud.draw(viewport.width,viewport.height,true);
                    if(playing)engine->drawWithViewFieldOfView(PP::fitFov(viewport.width,viewport.height));else engine->draw();
                    ++frames;if(frameLimit && frames>=frameLimit)break;
                    paceGameplay(now);continue;
                }
            }
            const bool slotSoloAvailable=!crapsBusy && !crapsCapture && Slot::Cabinet::enabled && casinoInterior && soloInventory && holdem &&
                rouletteSeat<0 && !blackjackSolo[blackjackTable].ui.seated && !soloBaccaratActive() &&
                !chessOwn && !chessPending && !death.active();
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
#ifdef POKER3D_SLOT_BONUS
                if(slotRoom)if(const auto& b=slotRoom->bonusView(id);b&&b->revealed)slotLastReels[id]=b->reels;
#endif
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
                if((!slotSoloAvailable && action!=Slot::Action::Leave) ||
                   (slotStakeBlocked && action==Slot::Action::Spin))return false;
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
                    },[&]{
                        if(slotNativeSmoke) {
                            slotFixtureStake=static_cast<int>(stake);
                            return slotFixtureReserve?Slot::Reels{Slot::Symbol::Cherry,Slot::Symbol::Cherry,Slot::Symbol::Cherry}:
                                Slot::Reels{Slot::Symbol::Cherry,Slot::Symbol::Lemon,Slot::Symbol::Plum};
                        }
                        return Slot::draw(soloSlotRandom);
                    });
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
            const bool slotFocus=(slotNativeSmoke || glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE) && !menuBlocks && slotModalFree;
            bool onlineSlotEligible=false;
#ifdef POKER3D_STEAM_PLAYTEST
            onlineSlotEligible=slotRoom && steamRoom && onlineInventory && !death.active() &&
                rouletteSeat<0 && !pendingSeat && !localCardPending &&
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
                pokerResultOverlay.clear();
                using Mount=Caldera::Engine::HudAnchor;
                const auto viewport=Poker3D::HudViewport(native);
                const float slotFov=slotOwn?Slot::Cabinet::closeupFov(*slotOwn,Poker3D::PlayView::aspect(viewport.width,viewport.height)):55.f;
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
                if(slotNativeSmoke && slotFixtureControl>=0) {
                    if(!slotOwn || *slotOwn!=slotFixtureMachine) throw std::runtime_error("Slot fixture lost the claimed cabinet");
                    const auto& button=Slot::Cabinet::design(*slotOwn).buttons[static_cast<unsigned>(slotFixtureControl)];
                    const auto center=Slot::Cabinet::toWorld(*slotOwn,(button.box.min+button.box.max)*.5f+button.pivot);
                    hoveredControl=Slot::Cabinet::pickControl(*slotOwn,camera.position,glm::normalize(center-camera.position));
                    if(hoveredControl!=static_cast<unsigned>(slotFixtureControl))
                        throw std::runtime_error("Slot authored control ray hit the wrong physical button");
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
#ifdef POKER3D_SLOT_BONUS
                const auto bonus=active&&slotRoom?slotRoom->bonusView(*active):std::nullopt;
                const bool bonusInteractive=bonus&&bonus->own&&
                    (bonus->phase==Slot::Bonus::Phase::Preview||bonus->phase==Slot::Bonus::Phase::Choosing||bonus->phase==Slot::Bonus::Phase::Settling);
                if(bonusInteractive){slotHeldBalance.reset();slotSpinRound.reset();slotRevealRound.reset();closeSlotPaytable();}
#endif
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
                           std::int64_t(*shown)-stake+std::int64_t(stake)*
#ifdef POKER3D_SLOT_BONUS
                           (slotRoom?Slot::Bonus::maximum(*active):Slot::sampleRules.maxReturn())
#else
                           Slot::sampleRules.maxReturn()
#endif
                           <=Slot::cap;
                };
                const auto displayAdvance=Slot::advancePendingDisplay(slotTime,slotSpinUntil,view,
                    slotSpinRound,slotRevealRound,slotHeldBalance);
                if(displayAdvance==Slot::DisplayAdvance::Revealed)slotNotice.clear();
                else if(displayAdvance==Slot::DisplayAdvance::TimedOut)
                    slotNotice="Spin not confirmed; current wallet shown";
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
                }
#ifdef POKER3D_SLOT_BONUS
                else if(bonusInteractive){
                    // Existing physical CASH OUT / E / Esc remains an exit;
                    // numbered bonus choices never spend another stake.
                    if(slotOwn&&slotFocus&&!slotJustOpened&&!slotLeavePending&&bonusChoice&&bonus->phase==Slot::Bonus::Phase::Choosing&&bonus->enabled[*bonusChoice]){
                        if(!slotRoom->choose(*slotOwn,*bonusChoice))slotNotice="Choice not accepted";
                    }
                }
#endif
                else if(slotOwn && !slotLeavePending && slotFocus && action==4u && view && !slotSpinRound &&
                          view->phase!=Slot::Phase::Spinning) {
                    if(slotPaytableMachine) closeSlotPaytable();
                    else {
                        slotPaytableMachine=slotOwn;
                        #ifdef POKER3D_SLOT_BONUS
                        if(!slotRoom)
#endif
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
                        if(slotStakeBlocked)slotNotice="Earlier wager settling";
                        else if(!chips)slotNotice="Wallet syncing";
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
                    const bool canPlay=idleReady && !slotPaytableMachine && !slotSpinRound && !slotLeavePending && !slotStakeBlocked && canAfford(stake);
                    const int shownChips=slotHeldBalance.value_or(*chips);
                    Slot::Cabinet::presentControls(*slotOwn,static_cast<unsigned>(stake),
                        static_cast<unsigned>(shownChips),canPlay);
                }
                // DRINK REQUEST has no input mapping and no service/wallet action.
                if(slotStakeBlocked && slotOwn)slotNotice="Earlier wager settling";
                else if(slotNotice=="Earlier wager settling")slotNotice.clear();
                if(active)view=slotView(*active);
                if(slotNativeSmoke) {
                    if(!view) throw std::runtime_error("Slot fixture reached no authoritative view");
                    if(slotFixtureFrame<5u && holdem->localStack()!=slotFixtureBefore)
                        throw std::runtime_error("Slot preview/selector improperly moved wallet");
                    if(slotFixtureFrame==1u && slotDenomination!=1u)
                        throw std::runtime_error("Slot BET+ did not advance denomination");
                    if((slotFixtureFrame==2u || slotFixtureFrame==3u) &&
                       bool(slotPaytableMachine)!=(slotFixtureFrame==2u))
                        throw std::runtime_error("Slot paytable did not open and close");
                    if(slotFixtureFrame==4u) {
                        int expected=0;
                        for(unsigned i=0;i<count;++i)
                            if(selectedStake(i)<=slotFixtureBefore) expected=selectedStake(i);
                        if(selectedStake(slotDenomination)!=expected) throw std::runtime_error("Slot MAX BET selected the wrong stake");
                    }
                    if(slotFixtureFrame==5u) {
                        slotFixtureAfter=slotFixtureBefore+slotFixtureStake*(slotFixtureReserve?3:-1);
                        if(slotFixtureStake<=0 || view->phase!=Slot::Phase::Spinning ||
                           view->hasResult || holdem->localStack()!=slotFixtureAfter)
                            throw std::runtime_error("Slot authority did not commit exactly one masked spin");
                    }
                    if(slotFixtureFrame==9u && (view->phase!=Slot::Phase::Result || !view->hasResult ||
                       view->stake!=slotFixtureStake || view->gross!=(slotFixtureReserve?4u:0u)*static_cast<unsigned>(slotFixtureStake) ||
                       holdem->localStack()!=slotFixtureAfter))
                        throw std::runtime_error("Slot result or retained net wallet mismatch");
                    if(slotFixtureFrame==10u && (slotOwnSeat() || holdem->localStack()!=slotFixtureAfter))
                        throw std::runtime_error("Slot CASH OUT failed to release without another wallet change");
                }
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
                #ifdef POKER3D_SLOT_BONUS
                if(bonusInteractive||(bonus&&bonus->own&&bonus->phase==Slot::Bonus::Phase::Result&&!bonus->description.empty())){
                    const auto display=Slot::Bonus::screen(*bonus);resultStatus=bonusInteractive?display.sub+" | "+display.clock:display.result;
                    roomHud.set("slots.bonus.title",display.detail,Mount::TopLeft,24.f,96.f);
                    for(unsigned i=0;i<6;++i){
                        const auto text=display.buttons[i].empty()?std::string{}:std::to_string(i+1)+" | "+display.buttons[i]+(display.enabled[i]?"":" (read only)");
                        roomHud.set("slots.bonus."+std::to_string(i),text,Mount::TopLeft,24.f,132.f+float(i)*28.f);
                    }
                } else if(slotRoom&&slotPaytableMachine&&active){
                    const auto& spec=Slot::Bonus::spec(*active);const auto profile=Slot::Bonus::adjusted(*active);
                    roomHud.set("slots.bonus.title",std::string(spec.name)+" | No extra stake | 4 of 216 ordered trigger lines",Mount::TopLeft,24.f,96.f);
                    roomHud.set("slots.bonus.0",spec.feature,Mount::TopLeft,24.f,132.f);
                    roomHud.set("slots.bonus.1",std::string(profile.special)+" | "+profile.detail,Mount::TopLeft,24.f,160.f);
                    std::string triple="Triples: ";for(auto n:profile.triple)triple+=std::to_string(n)+"x ";
                    roomHud.set("slots.bonus.2",triple,Mount::TopLeft,24.f,188.f);
                    for(unsigned i=0;i<2;++i){std::string lines="Trigger: ";for(unsigned j=0;j<2;++j){if(j)lines+=" | ";for(auto r:spec.trigger[i*2+j])lines+=Slot::Bonus::symbol(r)+" ";}roomHud.set("slots.bonus."+std::to_string(i+3),lines,Mount::TopLeft,24.f,216.f+float(i)*28.f);}
                    roomHud.remove("slots.bonus.5");
                } else {roomHud.remove("slots.bonus.title");for(unsigned i=0;i<6;++i)roomHud.remove("slots.bonus."+std::to_string(i));}
#endif
                roomHud.set("slots.reels",resultStatus,Mount::BottomLeft,24.f,-90.f);
                roomHud.set("slots.stake","Stake: "+std::to_string(stake)+" chips",Mount::BottomLeft,24.f,-45.f);
                constexpr std::array<const char*,6> slotControlNames{{"BET -","BET +","SPIN","MAX BET","PAYTABLE","CASH OUT / LEAVE"}};
                std::string slotHint="UP/DOWN stake | SPACE spin | M max | P paytable | E/ESC leave";
                if(hoveredControl && *hoveredControl<slotControlNames.size())
                    slotHint=std::string("Click: ")+slotControlNames[*hoveredControl]+" | E/ESC leave";
                #ifdef POKER3D_SLOT_BONUS
                if(bonusInteractive)slotHint="1-6 choose | E/ESC leave";
#endif
                roomHud.set("slots.controls",slotHint,Mount::BottomRight,-24.f,-45.f);
                roomHud.set("slots.notice",slotNotice,Mount::BottomRight,-24.f,-90.f);
                for(const char* k:{"room.cashier","room.prize","room.jukebox","room.cat-pet","inventory.pickup","casino.cards.prompt","chess.prompt","roulette.prompt"})roomHud.remove(k);
                walletHud.suppress(false);
                walletHud.refreshBalances(money,slotHeldBalance?slotHeldBalance:chips,tickets,true);
                wasSeat=rouletteWasE=cashierEWas=chessEWas=blackjackEWas=rawSlotE;
#ifdef POKER3D_SCREEN_SPRITES
                baccaratWasE=rawSlotE;
#endif
#ifdef POKER3D_STEAM_PLAYTEST
                cardEWas=rawSlotE;
                if(slotRoom && steamRoom) {
                    steamRoom->tick(std::clamp(dt,0.f,.1f),{slotFeet.x,slotFeet.y,slotFeet.z,hostYaw,0.f,
                        static_cast<std::uint8_t>(Poker3D::Motion::Idle),true,{},{},{},Poker3D::Net::PoseScene::Interior},
                        [&](unsigned peer){return onlineItems.publicEquipped(*steamRoom,peer);});
                    if(steamRoom->lostHost()) {toTitle("The host left or the connection was lost.");continue;}
                    slotRoom->update();
                    if(steamRoom->isHost()) {
                        syncOnlineSeats();updatePokerAutoStart();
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
                updatePintAvatar();avatars.advance(std::clamp(dt,0.f,.05f),false,slotFeet,hostYaw,
                    Poker3D::Motion::Idle,0.f,0.f,localSlot,visualPoses);renderBarPint();
                // The slot early-return does not receive all five-game
                // recipient updates below. Never show a stale timer or hand.
#ifdef POKER3D_SCREEN_HUD
                hideActiveGames();
#endif
                roomHud.draw(viewport.width,viewport.height,!rulesOpen);
                drawRules();
                avatars.maskLocalBodyInFirstPerson();
                if(slotOwn)engine->drawWithViewFieldOfView(slotFov);else engine->draw();
                if(slotNativeSmoke) {
                    const auto visible=engine->getLastValidDrawnFrameForCurrentSurface();
                    if(!visible || !visible->serial || visible->serial<=slotFixtureSerial)
                        throw std::runtime_error("Slot fixture did not present a fresh Vulkan frame");
                    slotFixtureSerial=visible->serial;
                }
                ++frames;if(frameLimit && frames>=frameLimit)break;
                paceGameplay(now);continue;
            }
            for(const char* k:{"slots.title","slots.reels","slots.stake","slots.controls","slots.notice","slots.bonus.title","slots.bonus.0","slots.bonus.1","slots.bonus.2","slots.bonus.3","slots.bonus.4","slots.bonus.5"})roomHud.remove(k);
            slotHeldBalance.reset();slotSpinRound.reset();slotRevealRound.reset();
            if(slotNativeSmoke) {
                if(slotFixtureFrame!=11u || slotSavedCamera || slotOwnSeat() ||
                   glm::distance(camera.position,slotFixtureWalkEye)>.005f || holdem->localStack()!=slotFixtureAfter)
                    throw std::runtime_error("Slot fixture missed gameplay frame or did not restore walk view");
                ++slotFixtureCompleted;
                if(slotFixtureCompleted==2u) {
                    std::cout<<"Native slot PASS: House/Reserve, inspected physical control rays, paytable and MAX, one real wallet settle each, CASH OUT and fresh hidden frames.\n";
                    break;
                }
                ++frames;continue;
            }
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
                    fixtureCardClock+=frames%24==12?15001:(key.game==CW::Game::Blackjack && frames%24==13?CR::blackjackRevealLeadMs:16);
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
                gameplayKey(GLFW_KEY_E)==GLFW_PRESS;

#ifdef POKER3D_SCREEN_HUD
            const double activeHudNow=std::chrono::duration<double>(now.time_since_epoch()).count();
            const auto trackerFocus=[&]() -> Poker3D::GameTrackerLayout::Focus {
                if(!inside)return {};
                if(chessOwn && !chessPending)return {true,ActiveGames::Chess};
#ifdef POKER3D_STEAM_PLAYTEST
                if(cardTableRoom && !localCardPending)if(const auto own=cardSeatFor(localSlot))
                    return {true,static_cast<ActiveGames::Slot>((own->first.game==CW::Game::Blackjack?
                        ActiveGames::Blackjack1:ActiveGames::Baccarat1)+own->first.table)};
                if(bubbleOnline&&bubbleControls.capture(bubbleState))return {true,ActiveGames::Count};
#endif
                if(blackjackSolo[blackjackTable].ui.seated)
                    return {true,static_cast<ActiveGames::Slot>(ActiveGames::Blackjack1+blackjackTable)};
#ifdef POKER3D_SCREEN_SPRITES
                if(soloBaccaratActive())return {true,static_cast<ActiveGames::Slot>(ActiveGames::Baccarat1+baccaratTable)};
#endif
                if(rouletteSeat>=0)return {true,static_cast<ActiveGames::Slot>(ActiveGames::Roulette1+rouletteTable)};
                if(seated&&!pendingSeat){
#ifdef POKER3D_STEAM_PLAYTEST
                    return {true,static_cast<ActiveGames::Slot>(ActiveGames::Poker1+occupiedTable)};
#else
                    return {true,ActiveGames::Poker1};
#endif
                }
                if((crapsSolo&&crapsSolo->active())||(bubbleSolo&&bubbleSolo->active()))return {true,ActiveGames::Count};
                return {};
            };
            const auto refreshActiveGames=[&]{
                drawActiveGames(activeHudNow,!menuBlocks&&!inventory.active()&&!inventory.statsVisible(),trackerFocus());
            };
            for(unsigned t=0;t<Roulette::tableCount;++t) {
                auto phase=rouletteAllViews[t].phase;
                auto round=rouletteAllViews[t].roundId;
                auto stake=rouletteAllViews[t].staked[0];
                auto award=rouletteAllViews[t].awards[0];
                Poker3D::RouletteFeedback::Details details;
                details.remainingMs=rouletteAllViews[t].remainingMs;
                details.pocket=rouletteAllViews[t].pocket;
                for(unsigned zone=0;zone<details.own.size();++zone)
                    details.own[zone]=rouletteSolo[t].round.zoneStaked(0,zone);
#ifdef POKER3D_STEAM_PLAYTEST
                if(onlineRoulette) {
                    const auto& net=rouletteNet[t].state;
                    phase=net.phase;round=net.round;award=net.award;stake=0;
                    details.remainingMs=net.ms;details.pocket=net.pocket;details.own=net.own;
                    for(const auto chips:net.own) stake+=chips;
                }
#endif
                const bool winCue=Poker3D::RouletteFeedback::observe(activeGames,t,round,phase,stake,award,activeHudNow,&details);
                if(winCue) Poker3D::playEffect("win");
                if(rouletteAwaySmoke && rouletteSeat<0 && phase==Round::Phase::Result && stake) {
                    const auto slot=t==0?ActiveGames::Roulette1:ActiveGames::Roulette2;
                    rouletteAwayResultSeen|=activeGames.entries[slot].resultId==round &&
                        activeGames.text(slot,activeHudNow).starts_with("Roulette "+std::to_string(t+1)+": ");
                    rouletteAwayNetWin|=award.chips>stake;
                    rouletteAwayWinCues+=winCue;
                }
            }
            for(unsigned t=0;t<2;++t) {
                const auto slot=static_cast<ActiveGames::Slot>(ActiveGames::Poker1+t);
                const auto title="Poker "+std::to_string(t+1)+": ";
                if(holdem && t==0) {
                    CardHud::poker(activeGames,slot,title,holdem->hudSnapshot(),0,cardHudMemory[slot],activeHudNow);
#ifdef POKER3D_STEAM_PLAYTEST
                } else if(!holdem && steamRoom && onlineSnapshots[t]) {
                    std::optional<std::array<std::string,4>> names;
                    if(t==npcPokerTable&&onlineMixedView)names=Mixed::participantLabels(*onlineMixedView);
                    if(onlineViews[t])if(const auto receipt=onlineViews[t]->takeSkippedReceipt())
                        CardHud::poker(activeGames,slot,title,*receipt,receipt->recipient,cardHudMemory[slot],activeHudNow,names?&*names:nullptr);
                    if(seated && occupiedTable==t){
                        if(onlineViews[t]){const auto shown=onlineViews[t]->presentationFor(*onlineSnapshots[t]);
                            CardHud::poker(activeGames,slot,title,shown,shown.recipient,cardHudMemory[slot],activeHudNow,names?&*names:nullptr);}
                        else activeGames.live(slot,0,{});
                    }else CardHud::poker(activeGames,slot,title,*onlineSnapshots[t],onlineSnapshots[t]->recipient,cardHudMemory[slot],activeHudNow,names?&*names:nullptr);
#endif
                } else activeGames.live(slot,0,{});
            }
            for(unsigned t=0;t<cardTableCopies;++t) {
                const auto bac=static_cast<ActiveGames::Slot>(ActiveGames::Baccarat1+t);
                const auto bj=static_cast<ActiveGames::Slot>(ActiveGames::Blackjack1+t);
                const auto bacTitle="Baccarat "+std::to_string(t+1)+": ";
                const auto bjTitle="Blackjack "+std::to_string(t+1)+": ";
#ifdef POKER3D_STEAM_PLAYTEST
                if(cardTableRoom && steamRoom) {
                    const auto index=static_cast<std::uint16_t>(t);
                    const auto project=[&](auto slot,const auto& title,Poker3D::CasinoTable::Game game) {
                        if(const auto& state=cardTableRoom->view({game,index})) {
#ifdef POKER3D_SCREEN_SPRITES
                            if(game==Poker3D::CasinoTable::Game::Baccarat&&state->phase==CW::Phase::Resolved&&
                               CW::chairFor(*state,localSlot)&&baccaratOnlineVisuals[t]&&!baccaratOnlineVisuals[t]->onlineResultReady(state->round)) {
                                const auto bet=state->ownStakes[0]+state->ownStakes[1]+state->ownStakes[2];
                                if(bet)activeGames.live(slot,state->round,title+"Dealing cards");
                                else activeGames.live(slot,0,{});
                                return;
                            }
#endif
                            const bool isBj=game==Poker3D::CasinoTable::Game::Blackjack;
                            const bool ready=!isBj || !state->ownSeat || blackjackOnlineCards[t].onlineReady(*state);
                            if(isBj)if(const auto receipt=blackjackTrackerReceipt[t].poll(*state,!ready))
                                CardHud::casino(activeGames,slot,title,*receipt,localSlot,cardHudMemory[slot],activeHudNow);
                            const auto shown=Poker3D::BlackjackPresentation::display(*state,ready);
                            CardHud::casino(activeGames,slot,title,shown,localSlot,cardHudMemory[slot],activeHudNow);
                        } else activeGames.live(slot,0,{});
                    };
                    project(bac,bacTitle,Poker3D::CasinoTable::Game::Baccarat);
                    project(bj,bjTitle,Poker3D::CasinoTable::Game::Blackjack);
                    continue;
                }
#endif
#ifdef POKER3D_SCREEN_SPRITES
                if(holdem && baccaratSolo[t]) {
                    const auto& table=baccaratSolo[t]->table();
                    const bool bet=table.stage()==Poker3D::Baccarat::Stage::Betting && table.wagered()>0;
                    if(bet && !soloBacBet[t]) ++soloBacId[t];
                    soloBacBet[t]=bet;
                    if(table.wagered()&&table.paid()&&!baccaratSmoke&&baccaratSolo[t]->active()&&!baccaratSolo[t]->cardsReady()) {
                        activeGames.live(bac,soloBacId[t],bacTitle+"Dealing cards");
                    } else if(table.wagered() && table.paid()) {
                        using Choice=Poker3D::Baccarat::Choice;
                        const auto winner=table.result().winner;
                        const auto result=winner==Choice::Player?"Player wins":winner==Choice::Banker?"Banker wins":"Tie";
                        activeGames.finish(bac,soloBacId[t],bacTitle+result+" | "+CardHud::returned(table.returned())+" | "+CardHud::net(table.returned(),table.wagered()),activeHudNow);
                    }
                    else if(table.wagered()>0 && !table.paid()) {
                        std::string line=bacTitle+"Bet "+std::to_string(table.wagered())+" accepted"+
                            (bet?CardHud::timing("Closes in",static_cast<unsigned>(table.seconds(baccaratNow))):" | Result pending");
                        constexpr std::array choices{Poker3D::Baccarat::Choice::Player,Poker3D::Baccarat::Choice::Banker,Poker3D::Baccarat::Choice::Tie};
                        constexpr std::array names{"Player","Banker","Tie"};
                        bool first=true;
                        for(unsigned i=0;i<choices.size();++i) {
                            const auto amount=table.stakes()[Poker3D::Baccarat::idx(choices[i])];
                            if(amount<=0) continue;
                            line+=(first?"\n":" | ")+std::string(names[i])+" "+std::to_string(amount);
                            first=false;
                        }
                        activeGames.live(bac,soloBacId[t],std::move(line));
                    } else activeGames.live(bac,0,{});
                } else activeGames.live(bac,0,{});
#endif
                if(holdem && !netMode) {
                    const auto& ui=blackjackSolo[t].ui;
                    const auto& hand=ui.round;
                    using BJ=Poker3D::BlackjackRound;
                    const bool inProgress=ui.clock.pending() || hand.phase()==BJ::Phase::Playing;
                    const bool newWager=ui.clock.pending()>0 && !soloBjBet[t];
                    if(newWager || (inProgress && !soloBjId[t])) ++soloBjId[t];
                    soloBjBet[t]=ui.clock.pending()>0;
                    std::int64_t totalStake=0;
                    for(int h=0;h<hand.handCount();++h)totalStake+=hand.hand(h).stake;
                    std::string line=bjTitle;
                    if(ui.clock.pending()) line+="Bet "+std::to_string(ui.clock.pending())+" accepted"+
                        CardHud::timing("Deal in",static_cast<unsigned>(ui.clock.seconds(blackjackNow)));
                    else if(hand.phase()==BJ::Phase::Playing) {
                        if(const auto away=ui.clock.awaySeconds(blackjackNow))
                            line+="Auto-stand in "+std::to_string(*away)+"s";
                        else line+="Your turn";
                        line+=" | Stake "+std::to_string(totalStake);
                    }
                    const bool result=hand.phase()==BJ::Phase::Result;
                    const bool revealing=ui.seated && blackjackSolo[t].showCards && (inProgress||result) && !ui.clock.pending() && !blackjackSolo[t].cards.settled();
                    if(revealing) {activeGames.live(bj,soloBjId[t],bjTitle+"Revealing cards | Stake "+std::to_string(totalStake));continue;}
                    if(result) {
                        std::int64_t paid=0;
                        for(int h=0;h<hand.handCount();++h) paid+=hand.hand(h).returned;
                        line+=CardHud::returned(paid)+" | "+CardHud::net(paid,totalStake);
                    }
                    if(!ui.clock.pending() && (inProgress || result)) {
                        for(int h=0;h<hand.handCount();++h) {
                            line+=h?" /":"\nYou";
                            const auto& row=hand.hand(h);
                            for(int i=0;i<row.size;++i) line+=" "+CardHud::label(row.cards[i].rank,row.cards[i].suit);
                        }
                        if(hand.dealerCardCount()) {
                            line+="\nDealer";
                            for(int i=0;i<hand.dealerCardCount();++i) {
                                const auto c=hand.dealerCard(i);
                                line+=" "+CardHud::label(c.rank,c.suit);
                            }
                            if(!result) line+=" + ?";
                        }
                    }
                    if(result) activeGames.finish(bj,soloBjId[t],std::move(line),activeHudNow);
                    else if(inProgress) activeGames.live(bj,soloBjId[t],std::move(line));
                    else activeGames.live(bj,0,{});
                } else activeGames.live(bj,0,{});
            }
            // Existing hidden fixtures drive actual bets/deals through the main loop.
            if(holdemSmoke) {
                const auto& row=activeGames.entries[ActiveGames::Poker1];
                if(row.live.find("\nYou ")!=std::string::npos && row.live.find("\nBoard ")!=std::string::npos)
                    activeCardHudChecks|=1u;
                if(row.resultId && !row.result.empty()) activeCardHudChecks|=2u;
            }
            if(blackjackSmoke) for(unsigned t=0;t<2;++t) {
                const auto& row=activeGames.entries[ActiveGames::Blackjack1+t];
                if(row.live.find(" accepted")!=std::string::npos) activeCardHudChecks|=1u<<t;
                if(row.live.find("\nYou ")!=std::string::npos && row.live.ends_with(" + ?")) activeCardHudChecks|=4u<<t;
                if(row.resultId && row.result.find("\nDealer ")!=std::string::npos && !row.result.ends_with(" + ?"))
                    activeCardHudChecks|=16u<<t;
            }
            if(baccaratSmoke) for(unsigned t=0;t<2;++t) {
                const auto& row=activeGames.entries[ActiveGames::Baccarat1+t];
                if(row.live.find(" accepted")!=std::string::npos) activeCardHudChecks|=1u<<t;
                if(row.resultId && row.result.find(" chips returned")!=std::string::npos) activeCardHudChecks|=4u<<t;
            }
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
                const bool mouse=gameplayMouse(GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS;
                const bool mouseEdge=mouse && !chessMouseWas;
                chessMouseWas=mouse;
                const bool viewKey=chessSmoke ? (frames==4 || frames==12) : gameplayKey(GLFW_KEY_B)==GLFW_PRESS;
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
                bool chessSpriteReady=false;
#ifdef POKER3D_SCREEN_SPRITES
                chessSpriteReady=trackerChessBoard.ready();
#endif
                const auto chessDetail=[&](std::string line) {
                    auto text=Poker3D::PersistentGameDetails::chess(state,std::move(line),bool(participant),!chessSpriteReady);
                    if(!text.empty()&&chessSpriteReady)text+=(*participant==1?"\nBoard h1-a8: Black near":"\nBoard a8-h1: White near");
                    return text;
                };
                const bool chessFinished=!alert.empty() && state.phase==chess::Phase::Finished;
                if(chessFinished)
                    activeGames.finish(ActiveGames::Chess,state.match,chessDetail(alert),activeHudNow);
                else activeGames.live(ActiveGames::Chess,participant && state.phase==chess::Phase::Playing?state.match:0,
                    chessDetail(myTurn?alert:"Chess: Opponent's move"));
                if(participant && (chessFinished || state.phase==chess::Phase::Playing))
                    activeGames.chessBoard(state.match,{state.board,state.plyCount?state.lastMove.from:-1,state.plyCount?state.lastMove.to:-1,*participant==1},chessFinished);
                if(chessSmoke && frames==9 && !current && rouletteSeat<0 &&
                   activeGames.text(ActiveGames::Roulette1,activeHudNow).starts_with("Roulette 1: Bet accepted") &&
                   activeGames.text(ActiveGames::Chess,activeHudNow).starts_with("Chess: Your move when you return"))
                    chessSmokeChecks|=512u;
                if(chessSmoke && frames==14 && rouletteSeat<0 &&
                   !activeGames.entries[ActiveGames::Roulette1].result.empty() &&
                   activeGames.text(ActiveGames::Roulette1,activeHudNow)==activeGames.entries[ActiveGames::Roulette1].result &&
                   !activeGames.entries[ActiveGames::Chess].live.empty())
                    chessSmokeChecks|=1024u;
                if(inside) chessVisual.update(state.board,current?chessSelected:-1,
                    current && chessSelected>=0 && myTurn?state.legal[chessSelected]:0,
                    state.lastMove.from,state.lastMove.to,state.checkSquare,
                    state.phase==chess::Phase::Finished &&
                        (state.outcome==chess::Outcome::WhiteWins || state.outcome==chess::Outcome::BlackWins));
                const bool exportKey=chessSmoke?frames==23:gameplayKey(GLFW_KEY_F8)==GLFW_PRESS;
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
                const auto chessAllowed=!crapsBusy && !crapsCapture && inside && snapshot && !doorOwnsE && !doorLocksMovement &&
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
                    const bool controls=!rulesCapture && chessAllowed && !wasInventory && !inventory.active() && !inv.consumeGameplay;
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
                       gameplayKey(GLFW_KEY_R)==GLFW_PRESS && !(state.rematchMask&(1u<<*current))) {
#ifdef POKER3D_STEAM_PLAYTEST
                        if(netChess) netChess->rematch(); else
#endif
                        if(soloChess) {
                            localChess.rematch(1,state.match);
                            localChess.rematch(2,state.match);
                        }
                    }
                    const bool chessPovKey=chessSmoke ? (frames==3 || frames==5 || frames==11) :
                        gameplayKey(GLFW_KEY_V)==GLFW_PRESS;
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
                    if(current && !chessBoardView) camera.position=root+glm::vec3(0,1.23f,0);
                    // Relax uses the same lens as walking; Camera::fov may still
                    // contain a previous seat or scripted view's narrower value.
                    constexpr float chessRelaxFov=Caldera::Engine::Engine::defaultViewFieldOfView;
                    const bool chessCanZoom=current && remembered && controls && !chessBoardView &&
                        !release && !toggleView;
                    float chessFov=aimingFov(chessCanZoom && !frameLimit,chessRelaxFov);
                    if(current && chessBoardView) {
                        const auto viewport=Poker3D::HudViewport(native);
                        chessFov=Poker3D::TableFocus::apply(camera,Poker3D::TableFocus::fit(
                            Poker3D::TableFocus::Game::Chess,chessOrigin,root,Poker3D::PlayView::aspect(viewport.width,viewport.height)));
                    }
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
                        if(mouseEdge) picked=chessVisual.pick(native,camera,chessFov);
                        if(chessSmoke) {
                            constexpr std::array<std::pair<unsigned,int>,8> clicks{{
                                {5,12},{6,28},{13,3},{14,39},{16,5},{17,26},{19,39},{20,53}}};
                            for(const auto [f,s]:clicks) if(f==frames) {
                                auto aiming=camera;
                                aimCardSeat(camera.position,chessVisual.squareCenter(s));
                                picked=chessVisual.pickAt(camera,chessFov,1280,720,640,360);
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
                                if(gameplayKey(keys[i])==GLFW_PRESS) {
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
                            syncOnlineSeats();updatePokerAutoStart();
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
                    updatePintAvatar();avatars.advance(std::clamp(dt,0.f,.05f),false,root,heading,
                        current?Poker3D::Motion::Sit:Poker3D::Motion::Idle,0.f,0.f,localSlot,visualPoses,0.f,{},chessEyeZoom);renderBarPint();
                    if(current && !chessBoardView && thirdPerson) {
                        const auto pivot=avatars.hostEyePivot()-glm::vec3(0,.18f,0);
                        camera.position=pivot;
                        for(float distance=.10f;distance<=1.60f;distance+=.10f) {
                            const auto candidate=pivot-camera.forward*distance;
                            if(!CasinoLayout::permitsFeet(candidate) || candidate.y<.18f ||
                               candidate.y>CasinoLayout::maxCeiling-.14f ||
                               stationBlocksCamera(candidate,.14f)) break;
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
                    pokerResultOverlay.clear();
#ifdef POKER3D_SCREEN_HUD
                    refreshActiveGames();
#endif
                    if(rulesOpen || menuBlocks || inventory.statsVisible())clearTrackerArt();
                roomHud.draw(viewport.width,viewport.height,!rulesOpen && !menuBlocks && !inventory.statsVisible());
                drawRules();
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
                   activeGames.text(ActiveGames::Chess,activeHudNow).starts_with("Chess: Your move when you return")) chessSmokeChecks|=8u;
                if(chessSmoke && frames==23 && !current && activeGames.text(ActiveGames::Chess,activeHudNow).starts_with("Chess: White wins by checkmate") &&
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
                    if(!visual) visual.emplace(*engine,roomHud,CasinoLayout::cardTableOrigin(0,t),true,
                        Poker3D::CardDecks::forStation(Poker3D::CardDecks::Game::Baccarat,t));
                    if(const auto& s=cardTableRoom->view({CW::Game::Baccarat,static_cast<std::uint16_t>(t)}))
                        visual->observeOnlineCards(*s,s->phase==CW::Phase::Resolved,
                            CW::chairFor(*s,localSlot).value_or(CW::maxChairs));
                    visual->tickCards(dt);
                } else if(visual) visual->clearCards();
            }
#endif
            if(cardTableRoom && steamRoom && inRoom && inside) {
                for(unsigned t=0;t<blackjackOnlineCards.size();++t) {
                    const auto at=CasinoLayout::cardTableOrigin(1,t);
                    if(const auto& snapshot=cardTableRoom->view({CW::Game::Blackjack,static_cast<std::uint16_t>(t)})) {
                        blackjackOnlineCards[t].syncOnline(*engine,at,*snapshot,dt);
                        if(cardGuestSmoke)for(int i=0;i<12;++i)blackjackOnlineCards[t].advanceOnline(*engine,at,.25f);
                        const bool wait=snapshot->phase==CW::Phase::Resolved && snapshot->ownSeat && !blackjackOnlineCards[t].onlineReady(*snapshot);
                        if(const auto receipt=blackjackWagerReceipt[t].poll(*snapshot,wait))blackjackOnlineWagers[t].observeOnline(*receipt,localSlot);
                        if(!wait)blackjackOnlineWagers[t].observeOnline(*snapshot,localSlot);
                    } else {
                        blackjackOnlineCards[t].advanceOnline(*engine,at,dt);
                    }
                    blackjackOnlineWagers[t].draw(*engine,at,dt);
                }
            } else {
                for(auto& visual:blackjackOnlineCards) visual.clear();
                for(auto& visual:blackjackOnlineWagers) visual.clear();
                for(auto& cue:blackjackOnlineCue)cue.clear();
                for(auto& receipt:blackjackTrackerReceipt)receipt.clear();
                for(auto& receipt:blackjackWagerReceipt)receipt.clear();
            }
            if(cardTableRoom && steamRoom && inRoom) {
                const bool edge=tableE && !cardEWas;
                cardEWas=tableE;
                auto own=cardSeatFor(localSlot);
                const bool cardB=cardGuestSmoke ? (frames%24==13 || frames%24==15) :
                    gameplayKey(GLFW_KEY_B)==GLFW_PRESS;
                const bool cardBEdge=cardB && !cardBWas;
                cardBWas=cardB;
                if(!own || !cardWasSeated) cardOnlineEngaged=false;
                if(!own || !cardWasSeated)blackjackOnlineWager=Poker3D::BlackjackStake::defaultBet;
                if(own || (localCardPending && netClock()>=cardPendingUntil)) localCardPending.reset();
                if(!own) pendingCardBet.reset();
                constexpr std::array<int,8> keys{
                    GLFW_KEY_7,GLFW_KEY_8,GLFW_KEY_9,GLFW_KEY_0,
                    GLFW_KEY_H,GLFW_KEY_S,GLFW_KEY_D,GLFW_KEY_P};
                std::array<bool,8> edges{};
                for(unsigned i=0;i<keys.size();++i) {
                    const bool down=cardGuestSmoke ?
                        ((i==0 && frames%24==9) || (i==5 && frames%24==14)) :
                        gameplayKey(keys[i])==GLFW_PRESS;
                    edges[i]=down && !cardKeysWas[i]; cardKeysWas[i]=down;
                }
                constexpr auto baccaratAmounts=Poker3D::BaccaratPresentation::amounts;
                constexpr std::array<int,2> baccaratStakeKeys{{GLFW_KEY_LEFT,GLFW_KEY_RIGHT}};
                std::array<bool,2> stakeEdges{};
                for(unsigned j=0;j<stakeEdges.size();++j) {
                    const bool down=gameplayKey(baccaratStakeKeys[j])==GLFW_PRESS;
                    stakeEdges[j]=down && !baccaratStakeWas[j];
                    baccaratStakeWas[j]=down;
                }
                constexpr std::array<int,3> blackjackStakeKeys{GLFW_KEY_UP,GLFW_KEY_DOWN,GLFW_KEY_END};
                std::array<bool,3> blackjackStakeEdges{};
                for(unsigned j=0;j<blackjackStakeEdges.size();++j){const bool down=gameplayKey(blackjackStakeKeys[j])==GLFW_PRESS;blackjackStakeEdges[j]=down&&!blackjackStakeWas[j];blackjackStakeWas[j]=down;}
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
                            const auto dist=glm::distance(glm::vec2(walk.eye.x,walk.eye.z),glm::vec2(anchor->x,anchor->z));
                            if(dist>=nearest || !CardLook::canApproach(camera.position,camera.forward,
                                walk.eye-glm::vec3(0.f,1.464f,0.f),*anchor)) continue;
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
                        cardWasSeated && !cardBEdge,inventoryFixture) : Poker3D::InventoryMenu::Result{};
                    const bool tableInput=!rulesCapture && Poker3D::RouletteInventoryInput::ownsTableInput(
                        inventoryWasOpen,inventory.active(),cardInventory.consumeGameplay);
                    const bool cardModeChanged=own && cardWasSeated && tableInput && cardFocused && !menuBlocks && cardBEdge;
                    if(cardModeChanged) cardOnlineEngaged=!cardOnlineEngaged;
                    const bool cardGameInput=tableInput && cardFocused && !menuBlocks && !cardModeChanged;
                    const bool cardSeatItems=tableInput && cardWasSeated && cardFocused && !menuBlocks &&
                        !cardBEdge;
                    if(cardGuestSmoke && own && frames%24<16) {
                        auto& mask=cardModeChecks[cardFixtureStep];
                        if(!cardWasSeated && !cardOnlineEngaged) mask|=1u;
                        if(frames%24==9 && cardGameInput && !cardOnlineEngaged) mask|=2u;
                        if(frames%24==15 && !cardGameInput && !cardOnlineEngaged) mask|=4u;
                        if(frames%24==14 && cardGameInput && cardOnlineEngaged) mask|=8u;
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
                    bool baccaratRevealing=false;
#ifdef POKER3D_SCREEN_HUD
                    std::optional<Poker3D::NeutralHud::Panel> cardStatusPanel,cardControlsPanel,cardUtilityPanel;
                    using BacHud=Poker3D::NeutralHud;
#endif
                    if(own && seatAt) {
                        const auto towards=centerFor(own->first)-root;
                        heading=std::atan2(towards.x,towards.z);
                        if(!cardWasSeated) {
                            pendingSeat.reset(); seatWait=0.f; seatNoticeTime=0.f;
                            roomHud.remove("room.seat-notice");
                            cardRoomSavedCamera=camera;
                            footsteps.reset(); Poker3D::playEffect("sit",true);
                        }
                        if(cardWasSeated && ((tableInput && cardFocused && !menuBlocks && (edge || escapeEdge)) || !inside))
                            cardTableRoom->request(own->first,CW::Action::Leave);
                        else if(const auto& rawState=cardTableRoom->view(own->first)) {
                            const bool isBj=own->first.game==CW::Game::Blackjack;
                            const bool ready=!isBj || blackjackOnlineCards[own->first.table].onlineReady(*rawState);
                            const auto displayed=Poker3D::BlackjackPresentation::display(*rawState,ready);
                            const auto* state=&displayed;
                            if(isBj && blackjackOnlineCue[own->first.table].observe(displayed,!menuBlocks && cardFocused) && !cardGuestSmoke)Poker3D::playEffect("turn");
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
                            const bool newCardStakeBlocked=cardStakeBlocked || cardTableRoom->ownCardBetBlocked(own->first);
                            const auto placeCardBet=[&](unsigned choice,unsigned amount) {
                                if(newCardStakeBlocked || pendingCardBet || !cardTableRoom->request(own->first,CW::Action::Bet,choice,amount)) return;
                                pendingCardBet=PendingCardBet{own->first,state->round,choice,amount,
                                    state->ownStakes[choice],netClock()+1500};
                            };
                            for(unsigned n=0;n<state->ownStakes.size();++n) if(state->ownStakes[n]) {
                                betStatus+=betStatus.empty()?"Bet: ":" | ";
                                betStatus+=bj?(n==0?"Hand 1 ":"Hand 2 "):std::string(bacLabels[n])+" ";
                                betStatus+=std::to_string(state->ownStakes[n]);
                            }
                            title=bj?"Blackjack":"Baccarat";
                            if(CW::hasCardPatron(*state))title+=" | NPC Patron";
                            const auto seconds=std::to_string((state->ms+999)/1000)+"s";
                            if(cardStakeBlocked) title+=" | Earlier wager settling";
                            else if(state->phase==CW::Phase::Waiting) title+=" | Ready to bet";
                            else if(state->phase==CW::Phase::Betting) title+=" | Bets close in "+seconds;
                            else if(state->phase==CW::Phase::Playing) {
                                title+=state->turnSlot==localSlot && state->turn ? " | Your turn: " :
                                    state->turnSlot==CW::noTurn ? (state->ms?" | Waiting for away player: ":" | Dealing cards") : state->turnSlot==CW::npcOccupant ? " | NPC turn: " : " | Waiting for player: ";
                                if(state->ms)title+=seconds;
                            }
                            title+=cardOnlineEngaged?" | B: Seat view":" | B: Focus";
                            title+=" | I: Inventory | E: Leave seat";
                            if(bj) {
                                // Online selection is local presentation; the host validates the actual submitted amount.
                                const auto bjWallet=steamRoom->isHost()?hostTable.cashierState(0):onlineWallet;
                                const int bjCap=bjWallet?Poker3D::BlackjackRound::maxInitialStake(bjWallet->chips):0;
                                if(bjWallet&&!pendingCardBet&&!state->ownStakes[0]&&(state->phase==CW::Phase::Waiting||state->phase==CW::Phase::Betting))
                                    blackjackOnlineWager=Poker3D::BlackjackStake::clamp(blackjackOnlineWager,bjWallet->chips);
                                bool bjCanBet=bjWallet && Poker3D::BlackjackStake::canSelect(bjWallet->chips,blackjackOnlineWager);
                                const auto bjBetBlocked=!bjWallet?"Wallet syncing":bjWallet->chips<Poker3D::BlackjackStake::defaultBet?"Not enough chips":"Chip balance limit";
                                if(state->dealerUp) details="Dealer "+label(state->dealerUp)+cards(state->revealedDealerTail);
                                const auto& playerCards=state->blackjack[own->second];
                                if(playerCards[0].size) details+=" | You"+cards(playerCards[0]);
                                if(playerCards[1].size) details+=" /"+cards(playerCards[1]);
                                if(details.empty() && state->ownStakes[0]) details="Bet accepted. Waiting for the deal.";
                                else if(state->phase==CW::Phase::Playing && !playerCards[0].size)
                                    details+=" | Joining next hand";
                                const bool bjPlaying=state->turnSlot==localSlot&&state->turn;
                                const bool bjOpen=(state->phase==CW::Phase::Waiting||state->phase==CW::Phase::Betting)&&!state->ownStakes[0]&&!newCardStakeBlocked&&!pendingCardBet&&bjWallet.has_value();
                                bjCurrentState={bjPlaying,bjOpen,cardStakeBlocked?state->legalMask&3u:state->legalMask,blackjackOnlineWager,bjCap,(std::uint64_t(state->round)<<16)|(std::uint64_t(state->activeHand)<<8)|playerCards[std::min<unsigned>(state->activeHand,1)].size};
                                const auto bjClickLegal=[&](BJB::Action a){return bjClick&&*bjClick==a&&bjCurrentState.matches(a,bjClickedState)&&cardFocused&&cardWasSeated&&!menuBlocks&&!inventory.active()&&!cardModeChanged;};
                                if((state->phase==CW::Phase::Waiting || state->phase==CW::Phase::Betting) &&
                                   !state->ownStakes[0]) {
                                    if(bjWallet&&!newCardStakeBlocked&&!pendingCardBet&&(cardGameInput||bjClick)&&cardWasSeated){
                                        const bool up= (cardGameInput&&bjKeyReady&&blackjackStakeEdges[0])||bjClickLegal(BJB::Action::Raise);
                                        const bool down=(cardGameInput&&bjKeyReady&&blackjackStakeEdges[1])||bjClickLegal(BJB::Action::Lower);
                                        const bool max=(cardGameInput&&bjKeyReady&&blackjackStakeEdges[2])||bjClickLegal(BJB::Action::Max);
                                        const int direct=bjClick&&bjClickLegal(*bjClick)?BJB::presetAmount(*bjClick):0;
                                        const bool adjust=up||down||max||direct;
                                        if(direct)blackjackOnlineWager=direct;
                                        else if(adjust)blackjackOnlineWager=Poker3D::BlackjackStake::adjust(blackjackOnlineWager,bjWallet->chips,
                                            up?1:down?-1:0,false,max);
                                        bjCanBet=Poker3D::BlackjackStake::canSelect(bjWallet->chips,blackjackOnlineWager);
                                        if(!adjust&&bjCanBet&&((cardGameInput&&((bjKeyReady&&edges[6])||(cardGuestSmoke&&edges[0])))||bjClickLegal(BJB::Action::Deal)))placeCardBet(0,unsigned(blackjackOnlineWager));
                                        bjCurrentState.stake=blackjackOnlineWager;if(pendingCardBet)bjCurrentState.betting=false;
                                    }
                                    if(!newCardStakeBlocked) details+=BJB::fallbackBetText(bjCanBet,blackjackOnlineWager,bjBetBlocked);
                                }
                                if(state->turnSlot==localSlot && state->turn) {
                                    details+=" | Hand "+std::to_string(unsigned(state->activeHand)+1);
                                    constexpr std::array<CW::Action,4> moves{CW::Action::Hit,CW::Action::StandHand,CW::Action::Double,CW::Action::Split};
                                    constexpr std::array labels{" H:Hit"," S:Stand"," D:Double"," P:Split"};
                                    for(unsigned i=0;i<moves.size();++i) if((state->legalMask&(1u<<i)) && (i<2 || !cardStakeBlocked)) {
                                        details+=labels[i];
                                        if(cardWasSeated && ((cardGameInput&&(bjKeyReady||cardGuestSmoke)&&edges[4+i])||bjClickLegal(static_cast<BJB::Action>(unsigned(BJB::Action::Hit)+i)))) {
                                            const bool sent=cardTableRoom->request(own->first,moves[i]);
                                            if(cardGuestSmoke && i==1 && sent) cardBlackjackStand=true;
                                            break;
                                        }
                                    }
                                }
#ifdef POKER3D_SCREEN_HUD
                                {
                                    namespace BJHud=Poker3D::BlackjackHud;
                                    using Tone=Poker3D::NeutralHud::Tone;
                                    std::vector<BacHud::PanelItem> summary,controls,utilities;
                                    const auto stake=std::int64_t(state->ownStakes[0])+state->ownStakes[1];
                                    const auto returned=std::int64_t(state->ownReturns[0])+state->ownReturns[1];
                                    const bool resolved=state->phase==CW::Phase::Resolved;
                                    const bool open=state->phase==CW::Phase::Waiting || state->phase==CW::Phase::Betting;
                                    const bool turn=state->turnSlot==localSlot && state->turn;
                                    const auto decode=[](CW::CardCode code) -> Poker3D::Card {
                                        return code && code<=52?Poker3D::Card{2u+(code-1u)%13u,(code-1u)/13u}:Poker3D::Card{};
                                    };
                                    const auto addCards=[&](Poker3D::BlackjackRound::Hand& hand,const CW::Cards& row) {
                                        for(unsigned k=0;k<row.size && k<row.value.size();++k) {
                                            const auto c=decode(row.value[k]);
                                            if(c.rank) hand.add(c);
                                        }
                                    };
                                    std::string headline;
                                    if(resolved) headline=stake?BJHud::settlement(stake,returned,playerCards[1].size!=0):"Hand complete";
                                    else if(turn) headline="Your turn | "+seconds;
                                    else if(open && pendingCardBet) headline="Sending bet "+std::to_string(pendingCardBet->amount);
                                    else if(open && stake) headline="Bet accepted | "+seconds;
                                    else if(open && !bjCanBet && !newCardStakeBlocked) headline=bjBetBlocked;
                                    else if(open) headline=state->phase==CW::Phase::Betting?"Bets close in "+seconds:"Ready to bet";
                                    else if(!stake) headline="Next hand";
                                    else if(!playerCards[0].size) headline="Dealing cards";
                                    else if(state->turnSlot==CW::noTurn) headline=state->ms?"Waiting | "+seconds:"Dealing cards";
                                    else headline="Waiting for player | "+seconds;
                                    if((cardStakeBlocked || (open && !stake && newCardStakeBlocked)) && !turn) headline="Earlier wager settling";
                                    summary.push_back(BJHud::line(std::move(headline),{},Tone::Emphasis,1.25f));
                                    if(stake) summary.push_back(BJHud::line("Total bet "+std::to_string(stake)));
                                    if(const auto up=decode(state->dealerUp);up.rank) {
                                        if(resolved) {
                                            Poker3D::BlackjackRound::Hand d;d.add(up);addCards(d,state->revealedDealerTail);
                                            const auto points=d.score().value;
                                            summary.push_back(BJHud::line(BJHud::dealerResult(points,d.size)));
                                        } else {summary.push_back(BJHud::line(BJHud::dealerUp(up)));summary.push_back(BJHud::line("Hole card hidden",{},Tone::Muted));}
                                    }
                                    for(unsigned h=0;h<playerCards.size();++h)if(playerCards[h].size) {
                                        Poker3D::BlackjackRound::Hand hand;addCards(hand,playerCards[h]);
                                        const auto score=hand.score();
                                        auto line=(playerCards[1].size?"Hand "+std::to_string(h+1):"You")+" "+std::to_string(score.value);
                                        if(score.soft && !resolved) line+=" soft";
                                        const auto result=BJHud::outcome(state->ownStakes[h],state->ownReturns[h],score.value,resolved);
                                        if(!result.empty()) line+=" | "+result;
                                        if(state->ownStakes[h] && playerCards[1].size) line+=" | Bet "+std::to_string(state->ownStakes[h]);
                                        summary.push_back(BJHud::line(line,{},turn && h==state->activeHand?Tone::Emphasis:Tone::Normal));
                                    }
                                    {
                                        if(turn&&!bjButtonsReady) BJHud::actions(controls,cardStakeBlocked?state->legalMask&3u:state->legalMask);
                                        else if(open && !stake && !pendingCardBet && !newCardStakeBlocked) {
                                            if(bjCanBet&&!bjButtonsReady)BJHud::stakeControls(controls,blackjackOnlineWager,bjCap,"D",true);
                                            else if(!bjCanBet&&!bjButtonsReady)controls.push_back(BJHud::line(bjBetBlocked));
                                        }
                                    }
                                    BJHud::seatControls(utilities,cardOnlineEngaged,playerCards[0].size!=0,state->dealerUp!=0);
                                    cardUtilityPanel=BJHud::utilities(std::move(utilities));
                                    cardStatusPanel=BJHud::status(std::move(summary));
                                    cardControlsPanel=BJHud::controls(std::move(controls));
                                }
#endif
                            } else {
                                const bool open=state->phase==CW::Phase::Waiting || state->phase==CW::Phase::Betting;
                                bool baccaratVisibleResult=true;
#ifdef POKER3D_SCREEN_SPRITES
                                if(!open && own->first.table<baccaratOnlineVisuals.size() && baccaratOnlineVisuals[own->first.table])
                                    baccaratVisibleResult=baccaratOnlineVisuals[own->first.table]->onlineResultReady(state->round);
#endif
                                baccaratRevealing=!open&&!baccaratVisibleResult;
                                if(baccaratVisibleResult&&(state->baccarat[0].size || state->baccarat[1].size))
                                    details="Player"+cards(state->baccarat[0])+" | Banker"+cards(state->baccarat[1]);
                                if(open && cardGameInput && cardWasSeated) {
                                    if(stakeEdges[0] && baccaratStakeIndex>0) --baccaratStakeIndex;
                                    if(stakeEdges[1] && baccaratStakeIndex+1<baccaratAmounts.size()) ++baccaratStakeIndex;
                                    for(unsigned i=0;i<3;++i) if(edges[i]) {placeCardBet(i,baccaratAmounts[baccaratStakeIndex]);break;}
                                    if(edges[3] && !pendingCardBet)
                                        cardTableRoom->request(own->first,CW::Action::Clear);
                                }
#ifdef POKER3D_SCREEN_HUD
                                const auto total=[](const CW::Cards& h) {
                                    unsigned n=0;
                                    for(unsigned i=0;i<h.size && h.value[i];++i) {
                                        const unsigned rank=2+(h.value[i]-1)%13;
                                        n+=rank==14?1:rank>=10?0:rank;
                                    }
                                    return n%10;
                                };
                                const auto stakeTotal=state->ownStakes[0]+state->ownStakes[1]+state->ownStakes[2];
                                const auto returned=state->ownReturns[0]+state->ownReturns[1]+state->ownReturns[2];
                                std::vector<BacHud::PanelItem> result;
                                if(!open&&!baccaratVisibleResult) result.push_back({"Dealing cards",{},BacHud::Tone::Emphasis,1.4f});
                                else if(!open && state->baccarat[0].size && state->baccarat[1].size) {
                                    const auto player=total(state->baccarat[0]),banker=total(state->baccarat[1]);
                                    result.push_back({player==banker?"Tie":player>banker?"Player wins":"Banker wins",
                                        {},BacHud::Tone::Emphasis,1.4f});
                                    result.push_back({"Player "+std::to_string(player)+"  |  Banker "+std::to_string(banker),{}});
                                    if(stakeTotal) result.push_back({returned?"Returned "+std::to_string(returned):"No payout",{}});
                                    result.push_back({"Next round in "+seconds,{},BacHud::Tone::Muted});
                                } else {
                                    result.push_back({newCardStakeBlocked?"Earlier wager settling":state->phase==CW::Phase::Betting?"Closes in "+seconds:"Place a bet",
                                        {},BacHud::Tone::Emphasis,1.4f});
                                    result.push_back({"Total bet "+std::to_string(stakeTotal),{}});
                                    if(pendingCardBet) result.push_back({"Pending "+std::to_string(pendingCardBet->amount),
                                        {},BacHud::Tone::Muted});
                                }
                                cardStatusPanel=BacHud::Panel{BacHud::PanelAnchor::TopLeft,"BACCARAT",std::move(result),280.f,true};
                                std::vector<BacHud::PanelItem> controls;
                                if(open && !newCardStakeBlocked){
                                    for(unsigned i=0;i<3;++i)
                                        controls.push_back({std::string(bacLabels[i])+" "+std::to_string(state->ownStakes[i]),
                                            std::to_string(i+7),BacHud::Tone::Normal});
                                    controls.push_back({"Stake "+std::to_string(baccaratAmounts[baccaratStakeIndex])+" (20-step)",
                                        "LEFT/RIGHT",BacHud::Tone::Emphasis});
                                    if(stakeTotal) controls.push_back({"Clear","0",BacHud::Tone::Muted});
                                }
                                controls.push_back({cardOnlineEngaged?"Seat view":"Focus","B",BacHud::Tone::Muted});
                                controls.push_back({"Stand","E",BacHud::Tone::Muted});
                                cardControlsPanel=BacHud::Panel{BacHud::PanelAnchor::BottomRight,{},std::move(controls),200.f};
#endif
                            }
                            if(pendingCardBet) {
                                if(!betStatus.empty()) betStatus+=" | ";
                                betStatus+="Pending "+std::to_string(pendingCardBet->amount);
                                if(!bj) betStatus+=" "+std::string(bacLabels[pendingCardBet->choice]);
                            }
                            if(baccaratRevealing) title="Baccarat | Dealing cards";
                            else if(state->phase==CW::Phase::Resolved) {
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
                        updatePokerAutoStart();
                    }
                    publishTable();
                    engine->update(bool(seatAt) && tableInput && !cardOnlineEngaged && !cardModeChanged && cardFocused && !menuBlocks);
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
                    updatePintAvatar();avatars.advance(std::clamp(dt,0.f,.05f),false,root,heading,
                        seatAt?Poker3D::Motion::Sit:Poker3D::Motion::Idle,0.f,0.f,localSlot,&poses);renderBarPint();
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
#ifdef POKER3D_SCREEN_HUD
                    if(cardStatusPanel && cardControlsPanel) {
                        roomHud.setPanel("casino.cards.status",std::move(*cardStatusPanel));
                        roomHud.setPanel("casino.cards.details",std::move(*cardControlsPanel));
                        if(cardUtilityPanel)roomHud.setPanel("casino.cards.utilities",std::move(*cardUtilityPanel));
                        else roomHud.remove("casino.cards.utilities");
                        roomHud.remove("casino.cards.stakes");
                    } else
#endif
                    {
                        roomHud.remove("casino.cards.utilities");
                        roomHud.set("casino.cards.status",title,Caldera::Engine::HudAnchor::TopLeft,18.f,100.f);
                        roomHud.set("casino.cards.details",details,Caldera::Engine::HudAnchor::Center,0.f,-110.f);
                        roomHud.set("casino.cards.stakes",betStatus,Caldera::Engine::HudAnchor::TopLeft,18.f,145.f);
                    }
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
                        roomHud.remove("casino.cards.details");roomHud.remove("casino.cards.utilities");
                        roomHud.remove("casino.cards.stakes");
                    }
                    const auto relaxFov=aimingFov(bool(seatAt) && cardSeatItems && !cardOnlineEngaged &&
                                                 !inventory.active() && !edge && !escapeEdge && !frameLimit,ordinaryCardFov);
                    const bool bjSeat=own && own->first.game==CW::Game::Blackjack;
                    const auto peek=onlineCardPeeks.sample(bjSeat && bool(seatAt) && cardGameInput && cardWasSeated,
                        cardGuestSmoke?frames%24==13:gameplayKey(GLFW_KEY_J)==GLFW_PRESS,
                        cardGuestSmoke?frames%24==14:gameplayKey(GLFW_KEY_K)==GLFW_PRESS);
                    const auto seatCamera=camera;
                    float playFov=relaxFov;
                    if(own && seatAt) {
                        const auto origin=centerFor(own->first);
                        if(peek!=CardLook::Peek::None) {
                            if(const auto& state=cardTableRoom->view(own->first); state && state->dealerUp) {
                                const auto& hands=state->blackjack[own->second];
                                if(peek==CardLook::Peek::Dealer || hands[0].size) {
                                    const unsigned hand=state->activeHand<2?state->activeHand:0u;
                                    CardLook::obliquePeek(camera,peekPoint(origin,peek,own->second,hand,hands[1].size!=0),root,Poker3D::BlackjackCards::peekHeight);
                                }
                            }
                        } else if(cardOnlineEngaged) {
                            if(bjSeat)playFov=Poker3D::TableFocus::apply(camera,Poker3D::TableFocus::fit(
                                Poker3D::TableFocus::Game::Blackjack,origin,root,Poker3D::PlayView::aspect(viewport.width,viewport.height)));
                            else {
                                bool readResult=false;
                                if(const auto& state=cardTableRoom->view(own->first);state&&state->phase==CW::Phase::Resolved) {
#ifdef POKER3D_SCREEN_SPRITES
                                    if(own->first.table<baccaratOnlineVisuals.size()&&baccaratOnlineVisuals[own->first.table])
                                        readResult=baccaratOnlineVisuals[own->first.table]->onlineResultReady(state->round);
#else
                                    readResult=true;
#endif
                                }
                                const auto ratio=Poker3D::PlayView::aspect(viewport.width,viewport.height);
                                playFov=readResult?Poker3D::BaccaratPresentation::resultFocus(camera,origin,own->second,ratio):
                                    Poker3D::BaccaratPresentation::focus(camera,origin,own->second,ratio);
                            }
                        }
                    }
                    if(cardOnlineSmoke && seatAt && relaxFov!=ordinaryCardFov)
                        throw std::runtime_error("Online seat or camera focus overrode walking FOV");
                    pokerResultOverlay.clear();
#ifdef POKER3D_SCREEN_HUD
                    refreshActiveGames();
#endif
                    if(rulesOpen || menuBlocks || inventory.statsVisible())clearTrackerArt();
                roomHud.draw(viewport.width,viewport.height,!rulesOpen && !menuBlocks && !inventory.statsVisible());
                drawRules();
                    if(!cardOnlineEngaged && peek==CardLook::Peek::None) avatars.maskLocalBodyInFirstPerson();
                    drawCardRoom(playFov);
                    camera=seatCamera;
                    if(cardOnlineSmoke && own && seatAt && cardFixtureStep<cardFixtureCount) {
                        const auto rendered=engine->getLastValidDrawnFrameForCurrentSurface();
                        cardFixtureRendered[cardFixtureStep]|=rendered && (!cardGuestSmoke || rendered->serial>cardBeforeFrame);
                    }
                    ++frames;
                    if(frameLimit && frames>=frameLimit) break;
                    paceGameplay(now);
                    continue;
                }
                onlineCardPeeks.sample(false,gameplayKey(GLFW_KEY_J)==GLFW_PRESS,gameplayKey(GLFW_KEY_K)==GLFW_PRESS);
                roomHud.remove("casino.cards.status"); roomHud.remove("casino.cards.details");roomHud.remove("casino.cards.utilities"); roomHud.remove("casino.cards.stakes");
                if(cardOnlineSmoke && cardFixtureStep<cardFixtureCount && frames%24==23) {
                    if(!cardFixtureIncoming[cardFixtureStep] || !cardFixtureLeft[cardFixtureStep] ||
                       !cardFixtureRendered[cardFixtureStep] || own || localCardPending ||
                       (cardGuestSmoke && (!cardFixturePending[cardFixtureStep] || !cardFixtureRemote[cardFixtureStep] ||
                           !cardRoundDone[cardFixtureStep] || (cardFixtureStep%2==1 && !cardBlackjackStand) || !independentSeen[cardFixtureStep] || cardInventoryMask[cardFixtureStep]!=3u || cardModeChecks[cardFixtureStep]!=15u || cardWalletChecks[cardFixtureStep]!=7u)))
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
#endif
            {
            // Solo-only blackjack. The four player positions are authored v005 local
            // anchors; the existing table instance owns their world transform.
            const auto& blackjackFeet=blackjackChairFeet;
            constexpr std::array<glm::vec3,4> blackjackFelt{{
                {.74259f,.796f,-.02617f},{.28699f,.796f,.34088f},
                {-.28699f,.796f,.34088f},{-.74259f,.796f,-.02617f}}};
            const Poker3D::HudViewport blackjackViewport(native);
            const int hudWidth=blackjackViewport.width,hudHeight=blackjackViewport.height;
            for(unsigned t=0;t<blackjackSolo.size();++t) {
                auto& wagers=blackjackSolo[t].wagers;
                if(inside && holdem && !netMode)
                    wagers.draw(*engine,CasinoLayout::cardTableOrigin(1,t),blackjackSmoke?.125f:dt);
                else wagers.clear();
            }
            if((blackjackNative && frames==0) || (blackjackSmoke && frames==16)) {
                if(!holdem || glfwGetWindowAttrib(native,GLFW_VISIBLE))
                    throw std::runtime_error("Blackjack hidden fixture unavailable");
                if(frames==0) blackjackSmokeStart=holdem->localStack();
                const auto blackjackOrigin=CasinoLayout::cardTableOrigin(1,frames==0?0u:1u);
                walk.eye=blackjackOrigin+blackjackFeet[1]+glm::vec3(0.f,1.464f,.52f);
                camera.position=walk.eye;
                const auto dir=glm::normalize(blackjackOrigin+blackjackFelt[1]-camera.position);
                camera.yaw=glm::degrees(std::atan2(dir.z,dir.x));
                camera.pitch=glm::degrees(std::asin(dir.y));camera.updateVectors();
                const auto prior=engine->getLastValidDrawnFrameForCurrentSurface();
                if(prior) blackjackSmokeDraw=prior->serial;
            }
            const bool blackjackFocus=blackjackNative || glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE;
            const bool blackjackE=blackjackEscrowSmoke?frames==0:blackjackSmoke?(frames==0 || frames==14 || frames==16 || frames==22):
                gameplayKey(GLFW_KEY_E)==GLFW_PRESS;
            const bool blackjackPress=blackjackE && !blackjackEWas && blackjackFocus;
            blackjackEWas=blackjackE;
            for(auto& station:blackjackSolo) station.ui.poll([&](int key){
                if(blackjackEscrowSmoke) return key==GLFW_KEY_D && (frames==2 || frames==6);
                if(!blackjackSmoke) return bjKeyReady&&gameplayKey(key)==GLFW_PRESS;
                return (key==GLFW_KEY_D && (frames==2 || frames==6 || frames==18)) ||
                       (key==GLFW_KEY_D && (frames==4 || frames==20)) || (key==GLFW_KEY_P && frames==8) ||
                       (key==GLFW_KEY_S && (frames==10 || frames==12));
            });
            const bool blackjackEligible=!crapsBusy && !crapsCapture && casinoInterior && inside && soloInventory && !menuBlocks &&
                !seated && !soloBaccaratActive() && rouletteSeat<0 && !doorOwnsE &&
                (!frameLimit||blackjackNative) && !assetPreview && blackjackFocus;
            int blackjackNearest=-1;
            unsigned blackjackCandidate=blackjackTable;
            if(blackjackEligible && !boothWasOpen && jump.canSit() && holdem) {
                float distance=1.2501f;
                for(unsigned t=0;t<blackjackSolo.size();++t) for(unsigned i=0;i<blackjackFeet.size();++i) {
                    const auto blackjackOrigin=CasinoLayout::cardTableOrigin(1,t);
                    const auto p=blackjackOrigin+blackjackFeet[i];
                    const float d=glm::distance(glm::vec2(p.x,p.z),glm::vec2(walk.eye.x,walk.eye.z));
                    if(d<distance && CardLook::canApproach(camera.position,camera.forward,
                        walk.eye-glm::vec3(0.f,1.464f,0.f),p)) {
                        distance=d;blackjackNearest=static_cast<int>(i);blackjackCandidate=t;
                    }
                }
            }
            const bool blackjackB=blackjackSmoke ? (frames==3 || frames==19) : gameplayKey(GLFW_KEY_B)==GLFW_PRESS;
            const bool blackjackBEdge=blackjackB && !blackjackBWas;
            blackjackBWas=blackjackB;
            const bool joinBlackjack=!blackjackSolo[blackjackTable].ui.seated && blackjackNearest>=0 && blackjackPress;
            if(blackjackSmoke && (frames==0 || frames==16) &&
               (!joinBlackjack || blackjackCandidate!=(frames==0?0u:1u) || blackjackNearest!=1))
                throw std::runtime_error("Blackjack fixture could not activate the actual chair on its intended table");
            if(joinBlackjack) blackjackTable=blackjackCandidate;
            auto& blackjackStation=blackjackSolo[blackjackTable];
            auto& blackjack=blackjackStation.ui;
            auto& blackjackCards=blackjackStation.cards;
            auto& blackjackWagers=blackjackStation.wagers;
            auto& blackjackShowCards=blackjackStation.showCards;
            const auto blackjackOrigin=CasinoLayout::cardTableOrigin(1,blackjackTable);
            if(joinBlackjack) {
                blackjack.seated=true;blackjack.seat=blackjackNearest;blackjackSavedCamera=camera;blackjackEngaged=false;
                blackjack.clock.seated(blackjackNow,blackjack.round);
                blackjackShowCards=blackjack.round.dealerCardCount()>0;
                footsteps.reset();
                Poker3D::playEffect("sit",true);
            }
            if(blackjack.seated && holdem) {
                wasSeat=rouletteWasE=cashierEWas=tableE;
                const bool inventoryWasOpen=inventory.active();
                const auto cardInventory=tickInventory(blackjackFocus && !menuBlocks,
                    !joinBlackjack && !blackjackBEdge);
                const bool tableInput=!rulesCapture && Poker3D::RouletteInventoryInput::ownsTableInput(
                    inventoryWasOpen,inventory.active(),cardInventory.consumeGameplay);
                const bool blackjackModeChanged=!joinBlackjack && tableInput && blackjackFocus && !menuBlocks && blackjackBEdge;
                if(blackjackModeChanged) blackjackEngaged=!blackjackEngaged;
                const bool blackjackSeatItems=tableInput && blackjackFocus && !menuBlocks &&
                    !joinBlackjack && !blackjackBEdge;
                engine->update(tableInput && !blackjackEngaged && !blackjackModeChanged && blackjackFocus && !menuBlocks);
                // Start from the live wallet after this frame's roulette tick; apply
                // only a confirmed local action's change back to that same stack.
                bool blackjackAction=false;
                const bool blackjackPlaying=blackjack.round.phase()==Poker3D::BlackjackRound::Phase::Playing;
                const int oldChips=holdem->localStack();
                int chips=oldChips;
                const int tickets=holdem->soloPrizes().tickets();
                const bool leave=(!joinBlackjack && tableInput && (blackjackPress||escapeEdge) && blackjackFocus) ||
                                 !inside || !soloInventory;
                if(leave) {
                    blackjack.clock.left(blackjackNow);
                    blackjack.seated=false;blackjackEngaged=false;camera=blackjackSavedCamera;footsteps.reset();
                    roomHud.remove("casino.blackjack.mode");
                    if(blackjackStation.resultWagersPending){blackjackWagers.observeSolo(unsigned(blackjack.seat),blackjack.round,false);blackjackStation.resultWagersPending=false;}
                    blackjackShowCards=false;blackjackCards.clear();
                    Poker3D::playEffect("stand",true);
                } else if(!joinBlackjack && blackjackEligible && (tableInput||bjClick) && !blackjackModeChanged && !inventory.active()) {
                    const bool otherBlackjack=std::any_of(blackjackSolo.begin(),blackjackSolo.end(),[&](const auto& station){return &station.ui!=&blackjack && blackjackEscrow(station);});
                    const bool ready=blackjack.round.phase()==Poker3D::BlackjackRound::Phase::Ready ||
                        (blackjack.round.phase()==Poker3D::BlackjackRound::Phase::Result && !blackjackShowCards) || blackjackCards.settled();
                    const bool mayWager=!cardStakeBlocked&&!localBaccaratEscrow&&!otherBlackjack;
                    const auto state=blackjack.buttonState(chips,mayWager,ready);
                    const auto actualClick=bjClick&&state.matches(*bjClick,bjClickedState)?bjClick:std::nullopt;
                    const bool accepted=blackjack.act(chips,blackjackNow,mayWager,actualClick,!tableInput,ready);
#ifdef POKER3D_SCREEN_HUD
                    if(accepted && !blackjackPlaying && blackjack.clock.pending()>0) {
                        const auto t=blackjackTable;
                        const auto slot=static_cast<ActiveGames::Slot>(ActiveGames::Blackjack1+t);
                        ++soloBjId[t];
                        soloBjBet[t]=true;
                        activeGames.live(slot,soloBjId[t],"Blackjack "+std::to_string(t+1)+": Bet "+
                            std::to_string(blackjack.clock.pending())+" accepted"+
                            CardHud::timing("Deal in",static_cast<unsigned>(blackjack.clock.seconds(blackjackNow))));
                        if(blackjackSmoke && activeGames.entries[slot].live.find(" accepted")!=std::string::npos)
                            activeCardHudChecks|=1u<<t;
                    }
#endif
                    blackjackAction=accepted && blackjackPlaying;
                    blackjackShowCards=blackjackShowCards||blackjackAction;
                    if(accepted && !blackjackPlaying){
                        blackjackCards.clear();
                        blackjackShowCards=false;
                        blackjackWagers.observeSoloPending(unsigned(blackjack.seat),unsigned(blackjack.clock.pending()));
                    } else if(blackjackAction) {
                        ++blackjackStation.actionEpoch;
                        blackjackStation.resultWagersPending=blackjack.round.phase()==Poker3D::BlackjackRound::Phase::Result;
                        if(!blackjackStation.resultWagersPending)blackjackWagers.observeSolo(unsigned(blackjack.seat),blackjack.round,false);
                    }
                }
                if(chips!=oldChips) holdem->applyRouletteBalance(chips,tickets);
                if(blackjackSmoke) {
                    if(((frames==2 || frames==18) && blackjackEngaged) || ((frames==3 || frames==19) && !blackjackEngaged))
                        throw std::runtime_error("Blackjack did not seat relaxed and engage with B");
                    using BJ=Poker3D::BlackjackRound;
                    const bool debitAndMask=holdem->localStack()==blackjackSmokeStart-10 &&
                        blackjack.round.phase()==BJ::Phase::Playing && blackjack.round.dealerCardCount()==1 &&
                        blackjack.round.dealerCard(1).rank==0;
                    if(frames==2 && (holdem->localStack()!=blackjackSmokeStart-10 ||
                        blackjack.clock.pending()!=10 || blackjack.round.dealerCardCount() ||
                        blackjack.clock.seconds(blackjackNow)!=15))
                        throw std::runtime_error("Blackjack initial wager acknowledgement/escrow or 15s countdown failed");
                    if(frames==3 && !debitAndMask)
                        throw std::runtime_error("Blackjack fixture first deal or dealer mask failed");
                    if(frames==4 && (blackjack.round.phase()!=BJ::Phase::Result ||
                        blackjack.round.hand(0).stake!=20 || holdem->localStack()!=blackjackSmokeStart+20))
                        throw std::runtime_error("Blackjack fixture double settlement failed");
                    if(frames==8 && (blackjack.round.handCount()!=2 || holdem->localStack()!=blackjackSmokeStart))
                        throw std::runtime_error("Blackjack fixture split debit failed");
                    if(frames==12 && (blackjack.round.hand(0).outcome!=BJ::Outcome::Won ||
                        blackjack.round.hand(1).outcome!=BJ::Outcome::Push ||
                        holdem->localStack()!=blackjackSmokeStart+30 || blackjack.round.dealerCardCount()!=2))
                        throw std::runtime_error("Blackjack fixture split settlement failed");
                    if(frames==19 && (blackjack.round.phase()!=BJ::Phase::Playing ||
                        holdem->localStack()!=blackjackSmokeStart+20 || blackjack.round.dealerCardCount()!=1 ||
                        blackjackSolo[0].ui.round.handCount()!=2))
                        throw std::runtime_error("Second blackjack table did not keep its own hand and wallet debit");
                    if(frames==20 && (blackjack.round.phase()!=BJ::Phase::Result ||
                        holdem->localStack()!=blackjackSmokeStart+50))
                        throw std::runtime_error("Second blackjack table paid an incorrect wallet result");
                }
                if(blackjack.seated) {
                    if(blackjackShowCards) blackjackCards.sync(*engine,blackjackOrigin,unsigned(blackjack.seat),blackjack.round,
                        blackjackAction,false,blackjackSmoke?.125f:std::clamp(dt,0.f,.25f));
                    if(blackjackSmoke && blackjackShowCards)for(int i=0;i<12;++i)blackjackCards.advanceOnline(*engine,blackjackOrigin,.25f);
                    if(blackjackStation.resultWagersPending && blackjackCards.settled()){
                        blackjackWagers.observeSolo(unsigned(blackjack.seat),blackjack.round,false);blackjackStation.resultWagersPending=false;
                    }
                    if(!menuBlocks && blackjackFocus && blackjackCards.settled() && blackjack.round.phase()==Poker3D::BlackjackRound::Phase::Playing &&
                       blackjackStation.actionEpoch!=blackjackStation.cueEpoch){
                        blackjackStation.cueEpoch=blackjackStation.actionEpoch;
                        if(!blackjackSmoke)Poker3D::playEffect("turn");
                    }
                    camera.position=blackjackOrigin+blackjackFeet[blackjack.seat]+glm::vec3(0.f,1.23f,0.f);

                    const auto feet=blackjackOrigin+blackjackFeet[blackjack.seat];
                    serviceSeatedItems(cardInventory,blackjackSeatItems && inside,feet);
                    const auto towards=blackjackOrigin-feet;
                    avatars.setItemHeld(0,holdem->soloPrizes().inventory().held(Poker3D::SoloPrizes::localPlayer)!=nullptr);
                    updatePintAvatar();avatars.advance(std::clamp(dt,0.f,.05f),false,feet,std::atan2(towards.x,towards.z),
                        Poker3D::Motion::Sit,0.f,0.f);renderBarPint();
                    drawHeldInventory(soloInventory);
                }
                // Wallet writes may refresh the poker renderer independently.
                // This seated branch owns the frame and skips poker's usual cleanup.
                Poker3D::clearPokerTableHud(roomHud,"holdem");
                Poker3D::clearPokerTableHud(roomHud,"online");
                const bool blackjackCardsReady=blackjack.round.phase()==Poker3D::BlackjackRound::Phase::Ready ||
                    (blackjack.round.phase()==Poker3D::BlackjackRound::Phase::Result && !blackjackShowCards) || blackjackCards.settled();
                const bool blackjackMayWager=!cardStakeBlocked && !localBaccaratEscrow && !std::any_of(blackjackSolo.begin(),blackjackSolo.end(),[&](const auto& station){return &station.ui!=&blackjack && blackjackEscrow(station);});
                bjCurrentState=blackjack.buttonState(chips,blackjackMayWager,blackjackCardsReady);
                blackjack.hud(roomHud,false,chips,blackjackEngaged,blackjackNow,blackjackMayWager,bjButtonsReady,blackjackCardsReady);
                walletHud.refresh(0,chips,static_cast<unsigned>(tickets),true);
                vitalsHud.draw(hudWidth,hudHeight,vitals,!rulesOpen && !menuBlocks && !inventory.statsVisible());
                const auto relaxFov=aimingFov(blackjack.seated && blackjackSeatItems && !blackjackEngaged &&
                                             !inventory.active() && !escapeEdge && !frameLimit,ordinaryCardFov);
                const auto peek=blackjackPeeks.sample(blackjack.seated && blackjackSeatItems,
                    blackjackSmoke?frames==9:gameplayKey(GLFW_KEY_J)==GLFW_PRESS,
                    blackjackSmoke?frames==11:gameplayKey(GLFW_KEY_K)==GLFW_PRESS);
                const auto seatCamera=camera;
                float playFov=relaxFov;
                if(blackjack.seated) {
                    const auto foot=blackjackOrigin+blackjackFeet[blackjack.seat];
                    if(peek!=CardLook::Peek::None && blackjack.round.dealerCardCount()) {
                        const auto hand=unsigned(std::max(0,blackjack.round.active()));
                        CardLook::obliquePeek(camera,peekPoint(blackjackOrigin,peek,unsigned(blackjack.seat),hand,blackjack.round.handCount()==2),foot,Poker3D::BlackjackCards::peekHeight);
                    } else if(blackjackEngaged) {
                        playFov=Poker3D::TableFocus::apply(camera,Poker3D::TableFocus::fit(
                            Poker3D::TableFocus::Game::Blackjack,blackjackOrigin,foot,Poker3D::PlayView::aspect(hudWidth,hudHeight)));
                    }
                }
                if(blackjackSmoke && relaxFov!=ordinaryCardFov)
                    throw std::runtime_error("Blackjack seat or camera focus overrode walking FOV");
                pokerResultOverlay.clear();
#ifdef POKER3D_SCREEN_HUD
                refreshActiveGames();
#endif
                if(rulesOpen || menuBlocks || inventory.statsVisible())clearTrackerArt();
                roomHud.draw(hudWidth,hudHeight,!rulesOpen && !menuBlocks && !inventory.statsVisible());
                drawRules();
                if(blackjack.seated && !blackjackEngaged && peek==CardLook::Peek::None) avatars.maskLocalBodyInFirstPerson();
                drawCardRoom(playFov);
                camera=seatCamera;
                if(blackjackEscrowSmoke) {
                    const auto drawn=engine->getLastValidDrawnFrameForCurrentSurface();
                    if(frames==0 && joinBlackjack && drawn && rouletteWalletBusy) blackjackEscrowChecks|=1u;
                    if(frames==2 && cardStakeBlocked && !blackjack.clock.pending() &&
                       holdem->localStack()==blackjackEscrowStart-5) blackjackEscrowChecks|=2u;
                    if(frames==4 && !cardStakeBlocked && holdem->localStack()==blackjackEscrowStart+175)
                        blackjackEscrowChecks|=4u;
                    if(frames==6 && blackjack.clock.pending()==10 &&
                       holdem->localStack()==blackjackEscrowStart+165) blackjackEscrowChecks|=8u;
                    if(frames==6 && !(blackjackEscrowChecks&8u)) std::cerr<<"Blackjack escrow probe: blocked="<<cardStakeBlocked<<" pending="<<blackjack.clock.pending()<<" chips="<<holdem->localStack()<<" expected="<<(blackjackEscrowStart+165)<<" tableInput="<<tableInput<<"\n";
                }
                if(blackjackSmoke && (frames==14 || frames==22)) {
                    const auto rendered=engine->getLastValidDrawnFrameForCurrentSurface();
                    const int expected=frames==14?30:50;
                    if(!rendered || rendered->serial<=blackjackSmokeDraw || blackjack.seated ||
                        holdem->localStack()!=blackjackSmokeStart+expected)
                        throw std::runtime_error("Blackjack fixture close or real draw failed");
                    if(frames==22) blackjackSmokePassed=true;
                }
                if(++frames==1) std::cout<<"Poker3D first draw completed.\n"<<std::flush;
                if(frameLimit && frames>=frameLimit) break;
                paceGameplay(now);
                continue;
            }
            blackjackPeeks.sample(false,gameplayKey(GLFW_KEY_J)==GLFW_PRESS,gameplayKey(GLFW_KEY_K)==GLFW_PRESS);
            blackjack.hud(roomHud,blackjackNearest>=0,holdem?holdem->localStack():0);
            }
#ifdef POKER3D_SCREEN_SPRITES
            if(baccaratSolo[baccaratTable] && holdem) {
                const bool focused=baccaratSmoke||glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE;
                const bool eligible=!crapsBusy && !crapsCapture && inside && focused && !menuBlocks && !doorOwnsE && !boothWasOpen && !seated &&
                    rouletteSeat<0 && !blackjackSolo[blackjackTable].ui.seated && jump.canSit();
                const bool fixtureEnter=baccaratSmoke&&(frames==2 || frames==10 || frames==21);
                const unsigned fixtureTable=frames==10?1u:0u;
                if(fixtureEnter) {
                    const auto origin=CasinoLayout::cardTableOrigin(0,fixtureTable);
                    walk.eye=origin+Poker3D::BaccaratGame::seats[1]+glm::vec3(0.f,1.464f,.54f);
                    aimCardSeat(walk.eye,origin+glm::vec3(0.f,.78f,.20f));
                }
                int candidate=-1;
                unsigned candidateTable=baccaratTable;
                if((eligible || fixtureEnter) && !soloBaccaratActive()) {
                    const auto feet=walk.eye-glm::vec3(0,1.464f,0);
                    float nearest=std::numeric_limits<float>::max();
                    for(unsigned t=0;t<baccaratSolo.size();++t) {
                        if(!baccaratSolo[t]) continue;
                        const int seat=baccaratSolo[t]->eligibleSeat(camera.position,camera.forward,feet);
                        if(seat<0) continue;
                        const auto anchor=CasinoLayout::cardTableOrigin(0,t)+Poker3D::BaccaratGame::seats[unsigned(seat)];
                        const auto d=feet-anchor;
                        const auto d2=d.x*d.x+d.z*d.z;
                        if(d2<nearest) {nearest=d2;candidate=seat;candidateTable=t;}
                    }
                }
                if(fixtureEnter && (candidate!=1 || candidateTable!=fixtureTable))
                    throw std::runtime_error("Baccarat fixture could not select actual target chair on its intended table");
                const bool enteredBaccarat=!soloBaccaratActive() && candidate>=0 && (baccaratEEdge||fixtureEnter);
                if(enteredBaccarat) baccaratTable=candidateTable;
                auto& baccaratGame=baccaratSolo[baccaratTable];
                baccaratGame->prompt(candidate);
                if(enteredBaccarat) {
                    if(baccaratSmoke&&frames==2) baccaratInitial=holdem->localStack();
                    if(baccaratSmoke&&frames==10) baccaratSecondInitial=holdem->localStack();
                    baccaratSavedCamera=camera;
                    baccaratGame->enter(candidate,native,baccaratNow);
                    baccaratMenu=baccaratPointer=false;
                    baccaratBWas=gameplayKey(GLFW_KEY_B)==GLFW_PRESS;
                    baccaratMWas=gameplayKey(GLFW_KEY_M)==GLFW_PRESS;
                    setGameplayCursor(true);
                    footsteps.reset();
                }
                if(baccaratSmoke&&frames==5&&holdem->localStack()==baccaratInitial-20 &&
                    baccaratGame->table().stage()==Poker3D::Baccarat::Stage::Betting) baccaratChecks|=1u;
                if(baccaratSmoke&&frames==20&&!soloBaccaratActive()&&baccaratSolo[0]->table().paid() &&
                    baccaratSolo[0]->table().returned()>0 &&
                    baccaratSolo[1]->table().stage()==Poker3D::Baccarat::Stage::Betting &&
                    std::int64_t(holdem->localStack())==baccaratInitial-40+baccaratSolo[0]->table().returned()) baccaratChecks|=2u;
                if(baccaratSmoke&&frames==13&&holdem->localStack()==baccaratSecondInitial-20 &&
                    baccaratSolo[0]->table().wagered()==20 && baccaratSolo[1]->table().wagered()==20) baccaratChecks|=8u;
                if(baccaratSmoke&&frames==28&&!soloBaccaratActive()&&baccaratSolo[1]->table().paid() &&
                    baccaratSolo[1]->table().returned()>0 &&
                    std::int64_t(holdem->localStack())==baccaratInitial-40+
                      baccaratSolo[0]->table().returned()+baccaratSolo[1]->table().returned()) baccaratChecks|=16u;
                if(baccaratGame->active()) {
                    wasSeat=rouletteWasE=cashierEWas=tableE;
                    const bool inventoryWasOpen=inventory.active();
                    const bool b=baccaratSmoke ? (frames==6 || frames==11) : gameplayKey(GLFW_KEY_B)==GLFW_PRESS;
                    const bool bEdge=b&&!baccaratBWas;
                    baccaratBWas=b;
                    const bool m=gameplayKey(GLFW_KEY_M)==GLFW_PRESS;
                    const bool mEdge=m && !baccaratMWas;baccaratMWas=m;
                    const auto cardInventory=tickInventory(focused && !menuBlocks,
                        !enteredBaccarat && !baccaratPointer && !bEdge && !mEdge);
                    const bool tableInput=!rulesCapture && Poker3D::RouletteInventoryInput::ownsTableInput(
                        inventoryWasOpen,inventory.active(),cardInventory.consumeGameplay);
                    bool closedPanel=false;
                    if(tableInput && focused && !menuBlocks && !enteredBaccarat) {
                        if(bEdge) {baccaratMenu=!baccaratMenu;closedPanel=true;}
                        if(mEdge || (baccaratPointer && escapeEdge)) {
                            baccaratPointer=!baccaratPointer;
                            setGameplayCursor(!baccaratPointer);
                            closedPanel=true;
                        }
                    }
                    if(baccaratSmoke && ((frames==4 && baccaratMenu) || ((frames==6 || frames==11) && !baccaratMenu)))
                        throw std::runtime_error("Baccarat relaxed wager or optional focus fixture failed");
                    const bool panelInput=tableInput && focused && !menuBlocks && !closedPanel;
                    if(!panelInput) baccaratGame->suspendPanel(native);
                    const bool baccaratSeatItems=panelInput && !enteredBaccarat && !baccaratPointer;
                    engine->update(baccaratSeatItems && !baccaratMenu);
                    camera.position=baccaratGame->position()+glm::vec3(0.f,1.23f,0.f);
                    const auto lookCamera=camera;
                    const auto relaxFov=aimingFov(baccaratSeatItems && !baccaratMenu && !inventory.active() &&
                                                 !escapeEdge && !frameLimit,ordinaryCardFov);
                    float playFov=relaxFov;
                    if(baccaratMenu) {
                        const auto viewport=Poker3D::HudViewport(native);
                        playFov=baccaratGame->focus(camera,Poker3D::PlayView::aspect(viewport.width,viewport.height));
                    }
                    camera.fov=playFov; // Picking uses the exact rendered projection.
                    if(baccaratSmoke && relaxFov!=ordinaryCardFov)
                        throw std::runtime_error("Baccarat seat or camera focus overrode walking FOV");
                    const bool stand=!inside || (tableInput && !closedPanel &&
                        (escapeEdge || baccaratEEdge) && !enteredBaccarat) || (baccaratSmoke&&(frames==7 || frames==14 || frames==24));
                    std::optional<unsigned> selected;
                    if(baccaratSmoke&&(frames==4 || frames==12)) {
                        // Test only: each deterministic test shoe is still fresh. Ensure
                        // we actually credit the wallet from both tables while away.
                        Poker3D::Baccarat::Shoe fixtureShoe(0xBACCAu);
                        selected=Poker3D::Baccarat::idx(fixtureShoe.next().winner);
                    }
                    const bool clickedStand=!stand&&panelInput&&
                        baccaratGame->panel(native,camera,baccaratNow,holdem->localStack(),baccaratWallet,selected,baccaratPointer,baccaratMenu,!cardStakeBlocked && !localBlackjackEscrow);
                    walletHud.refresh(0,holdem->localStack(),
                        static_cast<unsigned>(holdem->soloPrizes().tickets()),true);
                    if(stand || clickedStand) {
                        baccaratGame->leave(native);
                        setGameplayCursor(true);
                        footsteps.reset();
                        camera=baccaratSavedCamera;
                        baccaratMenu=baccaratPointer=false;
                    } else {
                        serviceSeatedItems(cardInventory,baccaratSeatItems && inside,baccaratGame->position());
                        avatars.setItemHeld(0,holdem->soloPrizes().inventory().held(Poker3D::SoloPrizes::localPlayer)!=nullptr);
                        updatePintAvatar();avatars.advance(std::clamp(dt,0.f,.05f),false,baccaratGame->position(),
                            baccaratGame->heading(),Poker3D::Motion::Sit,0.f,0.f);renderBarPint();
                        drawHeldInventory(soloInventory);
                        const Poker3D::HudViewport bacViewport(native);
                        Poker3D::clearPokerTableHud(roomHud,"holdem");
                        Poker3D::clearPokerTableHud(roomHud,"online");
                        pokerResultOverlay.clear();
#ifdef POKER3D_SCREEN_HUD
                        refreshActiveGames();
#endif
                        if(rulesOpen || menuBlocks || inventory.active())clearTrackerArt();
                roomHud.draw(bacViewport.width,bacViewport.height,!rulesOpen && !menuBlocks && !inventory.active());
                drawRules();
                        if(!baccaratMenu) avatars.maskLocalBodyInFirstPerson();
                        drawCardRoom(playFov);
                        camera=lookCamera;
                        if(++frames==1) std::cout<<"Poker3D first draw completed.\n"<<std::flush;
                        if(baccaratSmoke&&frames>=22&&baccaratTable==0&&baccaratGame->table().stage()==Poker3D::Baccarat::Stage::Result)
                            baccaratChecks|=4u;
                        if(frameLimit && frames>=frameLimit) break;
                        paceGameplay(now);
                        continue;
                    }
                    pokerResultOverlay.clear();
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
                    gameplayKey(GLFW_KEY_E)==GLFW_PRESS;
                const bool b=rouletteSmoke?(frames==2||(!rouletteSecondSmoke && frames==(rouletteAwaySmoke?100u:rouletteRoundSmoke?388u:14u))):
                    gameplayKey(GLFW_KEY_B)==GLFW_PRESS;
                const bool next=gameplayKey(GLFW_KEY_N)==GLFW_PRESS;
                const bool restartRound=next && !rouletteWasNext;
                rouletteWasNext=next;
                const bool left=rouletteSmoke?(frames==8||frames==10||(rouletteRoundSmoke && frames==15)):gameplayMouse(GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS;
                const bool plus=rouletteSmoke?frames==9:gameplayKey(GLFW_KEY_UP)==GLFW_PRESS;
                const bool minus=rouletteRoundSmoke?frames==14:gameplayKey(GLFW_KEY_DOWN)==GLFW_PRESS;
                const bool undo=rouletteSmoke?(frames==11||(rouletteRoundSmoke && frames==13)):gameplayKey(GLFW_KEY_BACKSPACE)==GLFW_PRESS;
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
                int nearest=static_cast<int>(Poker3D::RouletteSeatPose::nearest(local));
                const auto seatPoint=R::localToWorld(rouletteSeats[nearest],t);
                bool near=glm::length(glm::vec2(walk.eye.x-seatPoint.x,walk.eye.z-seatPoint.z))<.90f && std::abs(walk.eye.y-1.464f)<.40f;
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
                    if(soloInventory) {
                        soloRouletteCushionSeat=Cushion::Key{Cushion::Game::Roulette,t,unsigned(seat)};
                        worldItems.observeCushion(*soloRouletteCushionSeat,true,[&](auto,glm::vec3 at){playCushionCue(at);});
                    }
                    walk.eye=R::localToWorld(rouletteSeats[seat],t)+glm::vec3(0,1.464f,0);walk.velocity={};
                    rouletteBets={};rouletteMenu=false;rouletteBlend=0.f;rouletteCinematic={};rouletteJustSat=true;
                    rouletteCues.reset();
                    camera.yaw=Poker3D::RouletteSeatPose::cameraYaw(static_cast<unsigned>(seat));camera.pitch=-18.f;camera.updateVectors();
                    wasView=gameplayKey(GLFW_KEY_V)==GLFW_PRESS;
                };
                auto leave=[&] {
                    if(soloRouletteCushionSeat) {
                        worldItems.observeCushion(*soloRouletteCushionSeat,false,[](auto,auto){});
                        soloRouletteCushionSeat.reset();
                    }
                    const auto exit=walk.chairEgress(walk.eye,rouletteStand,rouletteSeat==static_cast<int>(Poker3D::RouletteSeatPose::endSeat));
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
                    // Leave E to the normal world-item pickup path when the ray
                    // actually hits an unoccupied cushion on a roulette stool.
                    bool cushionAimed=false;
                    const auto hand=walk.eye-glm::vec3(0,.22f,0);
                    if(soloInventory) {
                        if(const auto hit=worldItems.aim(camera.position,camera.forward,hand,currentItemScene())) {
                            const auto& e=worldItems.items()[*hit];
                            cushionAimed=e && e->chair && e->chair->key.game==Cushion::Game::Roulette;
                        }
                    }
#ifdef POKER3D_STEAM_PLAYTEST
                    if(onlineInventory) {
                        if(const auto hit=onlineItems.aim(camera.position,camera.forward,hand,currentItemScene(),itemVisibilityBoxes,casinoInterior&&!tableLab);
                           hit && Poker3D::PrizeCatalog::isCushion(hit->kind)) {
                            onlineItems.visitWorld([&](const auto& at) {
                                if(at.item!=*hit) return;
                                for(unsigned key=rouletteCushionBase;key<Cushion::capacity;++key)
                                    if(auto chair=cushionSeat(key);chair &&
                                       glm::distance(chair->top,glm::vec3(at.x,at.y,at.z))<.02f) cushionAimed=true;
                            });
                        }
                    }
#endif
                    const bool soloOtherGameBusy=crapsBusy || crapsCapture || soloBaccaratActive() || blackjackSolo[blackjackTable].ui.seated ||
                        slotOwn || slotClaimPending || slotLeavePending;
                    const bool canSit=focused && !menuBlocks && !boothWasOpen && !seated && !soloOtherGameBusy && jump.canSit() && near && aimed && !cushionAimed;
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
                    const bool inputReady=!rulesCapture && focused && !menuBlocks;
                    const auto rouletteInventory=tickInventory(inputReady,
                        acceptsSeatActions(inputReady,true,rouletteMenu,rouletteBlend,changingMode));
                    const bool rouletteOwnsInput=!rulesCapture && Poker3D::RouletteInventoryInput::ownsTableInput(
                        inventoryWasOpen,inventory.active(),rouletteInventory.consumeGameplay);
                    // Click only the exact strip that was visible on the previous
                    // frame, and only while the table genuinely owns pointer input.
                    // Always consume the strip before 3D felt/denomination picking.
                    using RHControl=Poker3D::RouletteHud::Control;
                    Poker3D::RouletteHud::ControlHit hudAction{};
                    if(!rouletteSmoke && mouseEdge && rouletteMenu && inputReady && rouletteOwnsInput &&
                       !changingMode && hudViewport.hasPointer()) {
                        double mx=0,my=0;glfwGetCursorPos(native,&mx,&my);
                        const auto px=hudViewport.toFramebuffer(mx,my);
                        auto pointerRound=rouletteRound.snapshot(roundClock).roundId;
#ifdef POKER3D_STEAM_PLAYTEST
                        if(onlineRoulette)pointerRound=localRoulette.round;
#endif
                        hudAction=rouletteHud.pickControl(hudViewport,px.x,px.y,t,pointerRound);
                    }
                    const bool leaveControl=eEdge || hudAction.action==RHControl::Leave;
                    const bool relaxControl=bEdge || hudAction.action==RHControl::Relax;
                    if(onlineRoulette && focused && !menuBlocks && rouletteOwnsInput && leaveControl && !rouletteJustSat) {
#ifdef POKER3D_STEAM_PLAYTEST
                        sendRoulette(t,RW::Action::Stand);
                        rouletteMenu=false;setGameplayCursor(true);
#endif
                    } else if(rouletteMenu && (!focused || (rouletteOwnsInput && (escapeEdge || relaxControl)))) {
                        rouletteMenu=false;setGameplayCursor(true);
                    } else if(!rouletteMenu && rouletteOwnsInput && focused && !menuBlocks && bEdge) {
                        rouletteMenu=true;setGameplayCursor(false);
                        if(!onlineRoulette && actualRound && rouletteRound.snapshot(roundClock).phase==Round::Phase::Idle)
                            rouletteRound.open(roundClock);
                    } else if(!onlineRoulette && rouletteOwnsInput && !menuBlocks && focused && leaveControl &&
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
                        if(rouletteSecondSmoke && frames>=180 && frames<=184) {
                            // The reseat frame intentionally disarms held input; leave frame 181 released.
                            if(frames==183) rouletteSmokeZoom.scroll(true,2.0);
                            rouletteFov=rouletteSmokeZoom.update(zoomAllowed,frames==182 || frames==183,ordinaryFov);
                        }
                        const float rouletteEyeZoom=Poker3D::HoldZoom::intensity(rouletteFov,ordinaryFov);
                        const bool viewKey=gameplayKey(GLFW_KEY_V)==GLFW_PRESS;
                        if(playerControls && !rouletteInventory.consumeGameplay && viewKey && !wasView)
                            thirdPerson=!thirdPerson;
                        wasView=viewKey;

                        engine->update(playerControls && !rouletteInventory.consumeGameplay);
                        auto rouletteBaseCamera=camera;
                        const float seatHeading=Poker3D::RouletteSeatPose::heading(static_cast<unsigned>(rouletteSeat));
                        const auto rouletteGaze=Poker3D::SeatedGaze::fromView(
                            rouletteBaseCamera.yaw,rouletteBaseCamera.pitch,seatHeading);
                        if(!onlineRoulette && actualRound && rouletteMenu && inputReady && rouletteOwnsInput && !changingMode &&
                           (restartRound || (hudAction.action==RHControl::Next &&
                              rouletteRound.snapshot(roundClock).phase==Round::Phase::Result))) {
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
                                updatePokerAutoStart();
                            }
                            publishTable();
                            if(const auto hand=localPokerHand()) {
                                const auto& state=onlineSnapshots[*hand];
                                drawTurnNotice(!menuBlocks && state && state->actor==state->recipient,hudHeight,true);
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
                                        R::localToWorld(rouletteSeats[seat->second],seat->first),seat->second);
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
                        updatePintAvatar();avatars.advance(std::clamp(dt,0.f,.05f),false,Poker3D::RouletteSeatPose::visualRoot(spot),
                                       seatHeading,Poker3D::Motion::Sit,
                                       0.f,0.f,localSlot,roulettePoses,0.f,rouletteGaze,rouletteEyeZoom);renderBarPint();
                        drawPlayerColliders(physicsDebug);
                        rouletteBaseCamera.fov=rouletteFov;
                        rouletteBaseCamera.position=avatars.hostEyePivot()+Poker3D::RouletteSeatPose::firstPersonOffset(static_cast<unsigned>(rouletteSeat));
                        if(thirdPerson) {
                            const auto pivot=avatars.hostEyePivot()-glm::vec3(0,.18f,0);
                            rouletteBaseCamera.position=pivot;
                            for(float d=.10f;d<=1.60f;d+=.10f) {
                                const auto candidate=pivot-rouletteBaseCamera.forward*d;
                                if(!CasinoLayout::permitsFeet(candidate) || candidate.y<.18f ||
                                   candidate.y>CasinoLayout::maxCeiling-.14f ||
                                   stationBlocksCamera(candidate,.14f)) break;
                                rouletteBaseCamera.position=candidate;
                            }
                        }
                        const auto visEye=rouletteBaseCamera.position;
                        namespace Cine=Poker3D::RouletteCinematic;
                        const bool wheelView=view.phase==Round::Phase::Spinning;
                        rouletteCinematic.update(rouletteSmoke?.05f:dt, rouletteMenu, wheelView);
                        rouletteBlend=rouletteCinematic.modalBlend();
                        const Cine::Pose seatView{visEye,rouletteBaseCamera.yaw,rouletteBaseCamera.pitch,rouletteBaseCamera.fov};
                        const auto fitted=Poker3D::TableFocus::roulette(R::originAt(t),spot,hudWidth,hudHeight);
                        const auto casinoView=rouletteCinematic.composeFitted(seatView,
                            {fitted.basis.eye,fitted.yaw,fitted.pitch,fitted.fov},R::localToWorld(R::wheelMount,t));
                        camera.position=casinoView.position;
                        camera.yaw=casinoView.yaw;camera.pitch=casinoView.pitch;
                        camera.fov=casinoView.fov;camera.updateVectors();
                        if(rouletteSecondSmoke && frames>=180 && frames<=184) {
                            const float expected=frames==182?.65f:frames==183?.55f:1.f;
                            if(std::abs(camera.fov-ordinaryFov*expected)>.02f ||
                               ((rouletteEyeZoom>0.f)!=(expected<1.f)))
                                throw std::runtime_error("Roulette seated zoom failed hold, scroll or release");
                            ++rouletteZoomSmokeSteps;
                        }
                        if(rouletteRoundSmoke && !rouletteAwaySmoke && frames==185 &&
                           (!wheelView || rouletteCinematic.canPick(wheelView) ||
                            glm::distance(camera.position,R::localToWorld(R::wheelMount+glm::vec3(0,1.05f,0),t))>1.f))
                            throw std::runtime_error("Roulette B camera failed to transition to the spinning wheel");
                        namespace Selector=Poker3D::RouletteSelector;
                        const auto spendable=[&]()->std::optional<unsigned> {
#ifdef POKER3D_STEAM_PLAYTEST
                            if(onlineRoulette) {
                                if(steamRoom->isHost()) return netWallet(0).chips;
                                if(localRoulette.serial && localRoulette.wallet.chips>Round::chipLimit)
                                    return localRoulette.wallet.chips; // observation only; no new wager admitted
                                if(onlineWallet) {
                                    const auto live=static_cast<unsigned>(std::max(0,onlineWallet->chips));
                                    // The station receipt may lead the shared wallet feed. Use the
                                    // conservative lower balance, never overwrite the shared wallet.
                                    return localRoulette.serial?std::min(live,localRoulette.wallet.chips):live;
                                }
                                return {};
                            }
#endif
                            const auto chips=getWallet().chips;
                            return actualRound?chips:(chips>=rouletteBets.total?chips-rouletteBets.total:0u);
                        };
                        const auto awaiting=[&] {
#ifdef POKER3D_STEAM_PLAYTEST
                            if(onlineRoulette && !steamRoom->isHost())
                                return std::any_of(rouletteNet.begin(),rouletteNet.end(),[](const auto& station){
                                    return station.sequence!=station.state.acknowledged;});
#endif
                            return false;
                        };
                        const auto phaseOpen=[&] {return !actualRound || (Selector::open(view.phase) &&
                            (view.phase!=Round::Phase::Betting || view.remainingMs>0));};
                        std::string detail;
                        const bool feltReady=rouletteCinematic.canPick(wheelView) &&
                            rouletteCinematic.matchesDrawn(t,unsigned(rouletteSeat),
                                {hudViewport.logicalWidth,hudViewport.logicalHeight},{hudWidth,hudHeight},casinoView);
                        if(acceptsWagers(inputReady,rouletteOwnsInput,feltReady,changingMode) && hudViewport.hasPointer()) {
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
                                            const auto projected=hudViewport.toFramebuffer(p.x,p.y);
                                            const auto selectorBounds=Selector::Layout::make(hudWidth,hudHeight);
                                            if(projected.y>=selectorBounds.band.y)
                                                throw std::runtime_error("Native betting polygon overlaps selector");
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
                            const auto pointerPx=hudViewport.toFramebuffer(pointer.x,pointer.y);
                            const auto selector=Selector::Layout::make(hudWidth,hudHeight);
                            // Every click over the selector is consumed, including gaps and disabled cells.
                            // Never interpret a chip selection as a click on the 3D betting felt.
                            const bool refinedChooser=rouletteHud.selectorReady();
                            const bool overChooser=!rouletteSmoke && refinedChooser &&
                                selector.band.contains(pointerPx.x,pointerPx.y);
                            const auto balanceNow=spendable();
                            const bool openNow=phaseOpen(),pendingNow=awaiting();
                            // Also fence the current strip on resize or phase change;
                            // the previous visual must never become a bet beneath it.
                            const auto currentStrip=Poker3D::RouletteHud::controlDisplay(hudWidth,hudHeight,
                                rouletteMenu,wheelView,inventory.active(),view.phase==Round::Phase::Result,
                                onlineRoulette,openNow,pendingNow,Selector::affordable(0,balanceNow));
                            const bool overStrip=!rouletteSmoke && refinedChooser &&
                                (hudAction.consumed || Poker3D::RouletteHud::controlHit(currentStrip,pointerPx.x,pointerPx.y).consumed);
                            if(openNow && !pendingNow) {
                                const bool up=plusEdge || hudAction.action==RHControl::SizeUp;
                                const bool down=minusEdge || hudAction.action==RHControl::SizeDown;
                                if(up!=down) rouletteBets.pick=Selector::cycleAffordable(rouletteBets.pick,up?1:-1,balanceNow);
                                if(hudAction.action==RHControl::MaxChip)
                                    rouletteBets.pick=Selector::maximumAffordable(rouletteBets.pick,balanceNow);
                                if(mouseEdge && overChooser && !overStrip && refinedChooser) if(auto chosen=selector.pick(pointerPx.x,pointerPx.y))
                                    if(Selector::affordable(*chosen,balanceNow)) rouletteBets.pick=*chosen;
                            }
                            const int index=(overChooser||overStrip)?-1:pickFelt(pointer,logical,framebuffer);
                            const bool undoRequested=undoEdge || hudAction.action==RHControl::Undo;
                            const bool canPlace=mouseEdge && !undoRequested && !overChooser && !overStrip && openNow && !pendingNow && !otherCardEscrow &&
                                Selector::affordable(rouletteBets.pick,balanceNow);
                            const bool canUndo=undoRequested && openNow && !pendingNow;
#ifdef POKER3D_STEAM_PLAYTEST
                            if(onlineRoulette) {
                                if(canUndo) sendRoulette(t,RW::Action::Undo);
                                if(canPlace && index>=0) {
                                    const auto amount=Poker3D::RoulettePreview::Bets::denominations[rouletteBets.pick];
                                    const auto it=std::find(RW::denominations.begin(),RW::denominations.end(),amount);
                                    if(it!=RW::denominations.end()) sendRoulette(t,RW::Action::Place,RW::noSeat,index,
                                        static_cast<unsigned>(it-RW::denominations.begin()));
                                }
                            } else
#endif
                            if(actualRound) {
                                auto w=getWallet();
                                if(canUndo && rouletteRound.undo(roundClock,0,w)) applyWallet(w);
                                Round::Exposure other{};
                                for(unsigned i=0;i<rouletteSolo.size();++i)
                                    if(i!=t) other+=rouletteSolo[i].round.exposure(0);
                                other.chips+=holdem->pendingPokerChipCeiling();
                                if(holdem->handActive()) other.tickets+=3;
                                const auto amount=Round::chipAmounts[rouletteBets.pick];
                                if(canPlace && index>=0 && w.chips>=amount &&
                                   holdem->rouletteDebitAllowed(static_cast<int>(w.chips-amount)) &&
                                   rouletteRound.place(roundClock,0,static_cast<size_t>(index),amount,w,other)) applyWallet(w);
                            } else {
                                if(canUndo) rouletteBets.undo();
                                if(canPlace) rouletteBets.place(index,static_cast<unsigned>(std::max(0,holdem->localStack())));
                                if(rouletteSmoke && frames==12)
                                    rouletteUiVerified=rouletteBets.total==1 && rouletteBets.totals[0]==1 && rouletteBets.totals[1]==0;
                            }
                            if(index>=0) {
                                auto total=actualRound?rouletteRound.zoneStaked(0,static_cast<size_t>(index)):rouletteBets.totals[index];
#ifdef POKER3D_STEAM_PLAYTEST
                                if(onlineRoulette) total=localRoulette.own[index];
#endif
                                detail=std::string(Poker3D::RoulettePreview::zones[index].label)+": "+std::to_string(total)+" chips";
                                const auto amount=Round::chipAmounts[rouletteBets.pick];
                                if(actualRound && openNow && balanceNow && *balanceNow>=amount) {
                                    bool fits=true;
#ifdef POKER3D_STEAM_PLAYTEST
                                    if(onlineRoulette) {
                                        Round::Exposure reserved{};
                                        for(const auto& station:rouletteNet) reserved+=RW::exposure(station.state);
                                        const auto own=RW::exposure(localRoulette);
                                        const auto tickets=steamRoom->isHost()?netWallet(localSlot).tickets:
                                            onlineItems.syncedTickets().value_or(0);
                                        fits=Round::fits({*balanceNow,tickets},reserved,index,amount,own.chips?0:3);
                                    } else
#endif
                                    {
                                        Round::Exposure other{};
                                        for(unsigned i=0;i<rouletteSolo.size();++i)
                                            if(i!=t) other+=rouletteSolo[i].round.exposure(0);
                                        other.chips+=holdem->pendingPokerChipCeiling();
                                        if(holdem->handActive()) other.tickets+=3;
                                        fits=holdem->rouletteDebitAllowed(static_cast<int>(*balanceNow-amount)) &&
                                            rouletteRound.fitsBalance(0,index,amount,getWallet(),other);
                                    }
                                    if(!fits) detail=*balanceNow>Round::chipLimit?"Balance exceeds limit":"Balance limit: smaller bet";
                                }
                            }
                        }
                        roomHud.remove("roulette.enter");
                        if(otherCardEscrow) detail="Earlier wager settling";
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
                                    rouletteStakes[peer][z]=rouletteGate.creditAllowed(peer)?netRound.zoneChipStack(peer,z):Round::ChipStack{};
                        } else {
                            // The ordinary shared feed owns the displayed balance. An inherited
                            // over-cap value cannot be represented by CashierWire: display the
                            // exact current station observation here only, without replacing the
                            // shared ledger or allowing a wager.
                            const bool overCap=localRoulette.serial && localRoulette.wallet.chips>Round::chipLimit;
                            confirmedBalance=onlineWallet.has_value() || overCap;
                            if(overCap) balance.chips=localRoulette.wallet.chips;
                            else if(onlineWallet) balance.chips=static_cast<unsigned>(std::max(0,onlineWallet->chips));
                            balance.tickets=onlineItems.syncedTickets().value_or(0);
                        }
#endif
                        rouletteChips.update(*engine,rouletteStakes,t,roulettePlayerLooks);
                        rouletteWinner.update(*engine,view.phase,view.pocket,t);
                        if(rouletteRoundSmoke && view.phase==Round::Phase::Result &&
                           rouletteWinner.shownZone()!=Poker3D::RouletteWinner::zoneFor(view.phase,view.pocket))
                            throw std::runtime_error("Roulette winner not outlined on the felt.");
                        const auto stake=actualRound?view.staked[viewPeer]:rouletteBets.total;
                        if(actualRound)
                            rouletteCues.update(view.phase,view.roundId,stake,view.awards[viewPeer].chips,
                                [](const char* clip){Poker3D::playEffect(clip);});
                        auto phase=Presentation::phaseText(view.phase,view.remainingMs,onlineRoulette);
                        auto lastResult=rouletteSolo[t].history.outcome();
                        auto lastPocket=rouletteSolo[t].history.pockets()[0];
#ifdef POKER3D_STEAM_PLAYTEST
                        if(onlineRoulette) {lastResult=localRoulette.outcome;lastPocket=localRoulette.history[0];}
#endif
                        const auto winnerLabel=view.phase==Round::Phase::Result?
                            Poker3D::RouletteWinner::label(view.pocket):std::string_view{};
                        const auto hudEvent=std::to_string(t)+"/"+std::to_string(view.roundId)+"/"+
                            std::to_string(static_cast<unsigned>(view.phase))+"/"+std::to_string(stake)+"/"+
                            std::to_string(view.pocket)+"/"+std::to_string(view.awards[viewPeer].chips)+"/"+
                            std::to_string(view.awards[viewPeer].tickets)+"/"+
                            std::to_string(rouletteMenu)+"/"+std::to_string(wheelView);
                        roomHud.remove("roulette.winner"); // persistent result panel replaces transient center toast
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
                                confirmedBalance?std::optional<long long>{balance.chips}:std::nullopt,tickets};
                        }
#endif
                        refined.betsOpen=phaseOpen();refined.pending=awaiting();refined.spendable=spendable();
                        refined.lastResult=lastResult;refined.lastPocket=lastPocket;refined.viewer=viewPeer;
                        refined.controlRound=view.roundId;refined.controlTable=t;
                        const bool refinedRoulette=!rulesOpen && rouletteHud.draw(hudViewport,refined);
                        if(rulesOpen)rouletteHud.clear();
                        if(refinedRoulette) Poker3D::RouletteHud::clear(roomHud);
                        else Poker3D::RouletteHud::update(roomHud,actualRound?phase:"ROULETTE / PREVIEW ONLY",
                            confirmedBalance?std::to_string(balance.chips):"...",stake,hudEvent,
                            view.phase==Round::Phase::Betting || view.phase==Round::Phase::Waiting || !actualRound,
                            rouletteMenu,wheelView,inventory.active(),view.phase==Round::Phase::Result,
                            onlineRoulette,Poker3D::RoulettePreview::Bets::denominations[rouletteBets.pick],detail,
                            refined.betsOpen,refined.pending,refined.spendable,lastResult,lastPocket,viewPeer);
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
                                confirmedBalance?std::optional{static_cast<int>(balance.chips)}:std::nullopt,
                                steamRoom->isHost()?std::optional{balance.tickets}:onlineItems.syncedTickets(),true);
                        } else
#endif
                        walletHud.refresh(0,static_cast<int>(balance.chips),balance.tickets,true);
                        }
                        vitalsHud.draw(hudViewport.width,hudViewport.height,vitals,!rulesOpen && !rouletteMenu && !inventory.statsVisible());
                        // The shared wallet can refresh Poker's HUD while applying a
                        // Roulette debit. Show only the seated game's presentation.
                        Poker3D::clearPokerTableHud(roomHud,"holdem");
                        Poker3D::clearPokerTableHud(roomHud,"online");
                        Poker3D::setPokerCountdown(roomHud,{});
                        pokerResultOverlay.clear();
#ifdef POKER3D_SCREEN_HUD
                        refreshActiveGames();
#endif
                        if(rulesOpen || inventory.statsVisible())clearTrackerArt();
                roomHud.draw(hudViewport.width,hudViewport.height,!rulesOpen && !inventory.statsVisible());
                drawRules();
                        // Focused felt/wheel cameras are local viewing modes; a
                        // local seated body must never obscure the betting cells.
                        if(!thirdPerson || rouletteBlend>.001f) avatars.maskLocalBodyInFirstPerson();
                        drawHeldInventory(soloInventory || onlineInventory);
#ifdef POKER3D_STEAM_PLAYTEST
                        drawRemoteHeldItems(roulettePoses);
#endif
                        engine->drawWithViewFieldOfView(camera.fov);
                        rouletteCinematic.noteDrawn(rouletteCinematic.canPick(wheelView),t,unsigned(rouletteSeat),
                            {hudViewport.logicalWidth,hudViewport.logicalHeight},{hudWidth,hudHeight},casinoView);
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
            const bool cashierE=!doorOwnsE && gameplayKey(GLFW_KEY_E)==GLFW_PRESS;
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
#if defined(POKER3D_SCREEN_HUD) && defined(POKER3D_SCREEN_SPRITES)
            // Recovery is a distinct physical clipboard at the perpendicular exterior side nearest the main bar.
            // The same public-side reach is used by solo and authenticated host.
            const auto recoveryEye=glm::vec3(walk.eye.x,1.4f,walk.eye.z);
            const bool recoveryAtDesk=recoveryClipboardReady&&recoveryQuizHud.rulesPointerReady()&&inside&&!tableLab&&!frameLimit&&!death.active()&&!doorOwnsE&&!menuBlocks&&
                !inventory.active()&&!cashier.active()&&!prizeBooth.active()&&!jukebox.active()&&!tableRules.open()&&!seated&&!pendingSeat&&!slotOwnSeat()&&!slotClaimPending&&!slotLeavePending&&
                !crapsBusy&&!crapsCapture&&!pinballOwnsModal&&!chessOwn&&!chessPending&&!rouletteWalletBusy&&!ownPokerEscrow&&!otherCardEscrow&&
                rouletteSeat<0&&!blackjackSolo[blackjackTable].ui.seated&&!soloBaccaratActive()&&
                jump.canSit()&&std::abs(walk.eye.y-1.464f)<.35f&&Poker3D::RecoveryClipboard::publicReach(casinoInterior,recoveryEye)&&(soloInventory||onlineCashier);
            const bool recoveryAimed=recoveryAtDesk&&Poker3D::RecoveryClipboard::aimed(casinoInterior,recoveryEye,viewOrigin,camera.forward);
            const bool recoveryEligible=recoveryAimed&&std::int64_t(cashierMoney)+cashierChips<RQ::threshold;
            const bool recoveryFocused=glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE;
            auto raw=[&](int key){return glfwGetKey(native,key)==GLFW_PRESS;};
            const bool leftDown=glfwGetMouseButton(native,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS;
            const bool rightDown=glfwGetMouseButton(native,GLFW_MOUSE_BUTTON_RIGHT)==GLFW_PRESS;
            bool recoveryNeutral=!leftDown&&!rightDown&&glfwGetMouseButton(native,GLFW_MOUSE_BUTTON_MIDDLE)!=GLFW_PRESS;
            bool recoveryOpenNeutral=recoveryNeutral;
            for(int k=GLFW_KEY_SPACE;k<=GLFW_KEY_LAST;++k)if(raw(k)){if(k!=GLFW_KEY_E)recoveryOpenNeutral=false;if(recoveryUi.capture())recoveryNeutral=false;}
            const Poker3D::HudViewport rv(native);double rx=0,ry=0;glfwGetCursorPos(native,&rx,&ry);auto rp=rv.toFramebuffer(rx,ry);
            auto rl=RQ::layout(rv.width,rv.height,recoveryQuizHud.usesDecoTypography(),recoveryUi.view(),recoveryUi.waiting(),recoveryUi.notesPage());int rh=-1;
            for(unsigned k=0;k<rl.boxes.size();++k)if(rv.hasPointer()&&!rl.labels[k].empty()&&rl.boxes[k].contains(rp.x,rp.y))rh=int(k);
            RI::NativeModal::Result impossibleResult;
#ifdef POKER3D_STEAM_PLAYTEST
            impossibleResult=impossibleUi.update(native,recoveryAtDesk&&onlineCashier&&steamRoom&&!recoveryUi.capture(),recoveryAimed,recoveryFocused,RI::Clock::now());
            if(impossibleResult.capture)setGameplayCursor(*impossibleResult.capture);
            if(impossibleResult.openSharedNotes)impossibleNotesHandoff=true;
            if(impossibleResult.request&&steamRoom&&onlineCashier){
                if(steamRoom->isHost()){if(auto v=impossibleHost(0,*impossibleResult.request))impossibleUi.receive(*v,0,RI::Clock::now());publishTable();}
                else if(!steamRoom->sendTableIntent(RIW::encode(*impossibleResult.request))){setGameplayCursor(impossibleUi.savedCaptured());impossibleUi.sendFailed();}
            }
#endif
            rulesCapture|=impossibleResult.consume;rulesOpen|=impossibleUi.open();boothWasOpen|=impossibleResult.consume;
            if(impossibleResult.consume){walk.velocity={};zoomInput.cancel();}
            impossibleUi.draw(impossibleHud,rv,RI::Clock::now());
            if(recoveryAimed&&onlineCashier&&!recoveryUi.capture()&&!impossibleUi.capture())roomHud.set("impossible.hint","U: IMPOSSIBLE",Caldera::Engine::HudAnchor::BottomLeft,24.f,-183.f);else roomHud.remove("impossible.hint");
            auto recoveryResult=recoveryUi.update({recoveryAtDesk&&!impossibleUi.capture(),recoveryFocused,recoveryOpenEdge,raw(GLFW_KEY_ESCAPE),raw(GLFW_KEY_G),glfwGetInputMode(native,GLFW_CURSOR)==GLFW_CURSOR_NORMAL,recoveryNeutral,leftDown,
                {raw(GLFW_KEY_1),raw(GLFW_KEY_2),raw(GLFW_KEY_3),raw(GLFW_KEY_4)},rh,recoveryClock(),recoveryAimed&&recoveryOpenNeutral&&!impossibleUi.capture(),raw(GLFW_KEY_N),raw(GLFW_KEY_LEFT),raw(GLFW_KEY_RIGHT)});
            if(impossibleNotesHandoff){
                if(!recoveryFocused||!recoveryAtDesk||!onlineCashier)impossibleNotesHandoff=false;
                else if(!impossibleUi.capture()&&!impossibleResult.consume&&recoveryOpenNeutral&&recoveryNeutral&&!recoveryUi.capture()){
                    if(auto handoff=recoveryUi.beginNotesHandoff(impossibleUi.savedCaptured())){recoveryResult=std::move(*handoff);impossibleNotesHandoff=false;}
                }
            }
            if(recoveryResult.capture)setGameplayCursor(*recoveryResult.capture);
            if(recoveryResult.intent){
#ifdef POKER3D_STEAM_PLAYTEST
                if(onlineCashier&&steamRoom){
                    if(steamRoom->isHost()){if(auto v=recoveryHost(0,*recoveryResult.intent))recoveryUi.receive(std::move(*v),recoveryClock());publishTable();}
                    else if(!steamRoom->sendTableIntent(RQW::encode(*recoveryResult.intent))){setGameplayCursor(recoveryUi.savedCaptured());recoveryUi.reset();}
                }else
#endif
                if(soloInventory){
                    provisionRecoveryHost();
                    const RQ::Balance b{wallet.cash(0),holdem->localStack(),recoveryAtDesk?0:1,recoveryAtDesk};
                    if(auto reply=recoverySessions.dispatch(recoveryAuthority,0,1,*recoveryResult.intent,b,recoveryClock(),[&](int credit,bool chips){return recoveryAtDesk&&(chips?holdem->creditRecoveryChips(credit):wallet.creditRecovery(0,credit));}))recoveryUi.receive(std::move(*reply),recoveryClock(),0);
                }
            }
            rulesCapture|=recoveryResult.consume;rulesOpen|=recoveryUi.open();boothWasOpen|=recoveryResult.consume;
            if(recoveryResult.consume){walk.velocity={};zoomInput.cancel();}
#if defined(POKER3D_RECOVERY_V006_RUNTIME)
            if(recoveryAimed&&!recoveryUi.capture()&&!impossibleUi.capture())roomHud.set("recovery.hint",recoveryEligible?"E: BROKE? LOST? / Notes":"E: Study notes",Caldera::Engine::HudAnchor::BottomLeft,24.f,-145.f);else roomHud.remove("recovery.hint");
#else
            if(recoveryEligible&&!recoveryUi.capture())roomHud.set("recovery.hint","E: BROKE? LOST?",Caldera::Engine::HudAnchor::BottomLeft,24.f,-145.f);else roomHud.remove("recovery.hint");
#endif // isolated Recovery V006
            RQ::draw(recoveryQuizHud,recoveryUi,rv,recoveryAtDesk||recoveryUi.capture());
#endif
            const bool cashierEligibleBase=!rulesCapture && !blackjackWalletReserved && !crapsBusy && !crapsCapture && !tableLab && !rouletteWalletBusy && (cashierSmoke || (inside && !doorOwnsE && (soloInventory || onlineCashier) && !seated && !menuBlocks &&
                                       !prizeBooth.active() && !jukebox.active() && !inventory.active()));
            const auto cashierEye=glm::vec3(walk.eye.x,1.4f,walk.eye.z);
            const bool stationFloor=std::abs(walk.eye.y-1.464f)<.40f;
            namespace CashAccess=Poker3D::CashierAccess;
            const auto cashierSite=jump.canSit()?CashAccess::reachable(casinoInterior,walk.eye):std::nullopt;
            const auto cashierAimSite=jump.canSit()?CashAccess::aim(casinoInterior,viewOrigin,camera.forward,walk.eye):std::nullopt;
            const bool cashierEligible=cashierEligibleBase&&(!cashier.active()||
                (cashierSite&&cashierSite==cashierOpenSite));
            const bool cashierPhysicalAim=cashierEligible && cashierAimSite.has_value();
            const bool reserveCashierMenu=(cashier.active()?cashierOpenSite:cashierAimSite)==CashAccess::Site::Reserve;
            if(!cashier.active())cashierOpenSite=cashierAimSite;
            if(cashierSmoke && frames==0 && (!cashierPhysicalAim || !holdem || holdem->handActive()))
                throw std::runtime_error("Fresh cashier fixture has no real aim or has a phantom poker hand");
            const bool cashierAimed=cashierSmoke || cashierPhysicalAim;
            const auto cashierBeforeCamera=camera.position;
            const float cashierBeforeYaw=camera.yaw,cashierBeforePitch=camera.pitch;
            const bool cashierHeld=cashier.tick(native,cashierEligible,cashierAimed,
                cashierSmoke ? (frames==0 || frames==16) : cashierE&&!cashierEWas,
                cashierMoney,cashierChips,CashAccess::displayRules(wallet.cashierRules(),reserveCashierMenu),
                [&](Poker3D::CashierRequest request) -> Poker3D::CashierBalances {
                    const auto wireRequest=CashAccess::toWire(request,reserveCashierMenu);
                    if(!wireRequest||!CashAccess::permits(cashierSite,*wireRequest))
                        return {Poker3D::ExchangeResult::Unavailable,cashierMoney,cashierChips};
                    request=*wireRequest;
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
                                !slotHeld(0) && !bubbleReserved(0) && !seated && jump.canSit() && rouletteFree(0,netClock()) &&
                                !(cardTableRoom && cardTableRoom->blackjackWalletBusy(0)) &&
                                CashAccess::permits(cashierSite,request));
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
                },cashierSmoke?&cashierInput:nullptr,holdem && holdem->handActive(),reserveCashierMenu);
            if(!cashier.active())cashierOpenSite.reset();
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
                roomHud.set("room.cashier",reserveCashierMenu?"E: Reserve cashier":"E: Cashier",Caldera::Engine::HudAnchor::BottomLeft,24.f,-105.f);
            else roomHud.remove("room.cashier");
            const bool prizeEligible=!rulesCapture && !crapsCapture && !tableLab && inside && !doorOwnsE && (soloInventory || onlineInventory) && !seated && !menuBlocks && !cashierHeld && !jukebox.active() && !inventory.active() &&
                (!prizeBooth.active()||(stationFloor&&Stations::reachable(casinoInterior,Stations::Prize,cashierEye)));
            const bool prizeAimed=prizeEligible && stationFloor && !cashierAimed &&
                Stations::aim(casinoInterior,Stations::Prize,viewOrigin,camera.forward,cashierEye).has_value();
            const bool prizeHeld=
#ifdef POKER3D_STEAM_PLAYTEST
                onlineInventory ? prizeBooth.tick(native,&onlineItems,prizeEligible,prizeAimed,cashierE&&!cashierEWas) :
#endif
                prizeBooth.tick(native,holdem ? &holdem->soloPrizes() : nullptr,
                    prizeEligible,prizeAimed,cashierE&&!cashierEWas,nullptr,{},[&](auto transfer) {
                        if(!stationFloor || !Stations::reachable(casinoInterior,Stations::Prize,cashierEye)) return false;
                        ensureItemMesh();
                        return worldItems.dropPurchased(transfer,Stations::nearest(casinoInterior,Stations::Prize,cashierEye),itemMesh);
                    });
            if(prizeAimed && !prizeHeld)
                roomHud.set("room.prize","E: Prize booth",Caldera::Engine::HudAnchor::BottomLeft,24.f,-105.f);
            else roomHud.remove("room.prize");
            const bool jukeboxEligible=!rulesCapture && !crapsCapture && !tableLab && inside && !doorOwnsE && (soloInventory || onlineInventory) && !seated && jump.canSit() && !menuBlocks &&
                !cashierHeld && !prizeHeld && !inventory.active() &&
                JukeStations::reachable(jukeboxStations,walk.eye);
            const auto jukeboxTarget=jukeboxEligible && !cashierAimed && !prizeAimed ?
                JukeStations::aim(jukeboxStations,viewOrigin,camera.forward,walk.eye) : std::nullopt;
            const bool jukeboxAimed=jukeboxTarget.has_value();
            const bool jukeboxHeld=jukebox.tick(native,jukeboxEligible,jukeboxAimed,cashierE&&!cashierEWas,jukeboxTarget.value_or(0));
            if(jukeboxAimed && !jukeboxHeld)
                roomHud.set("room.jukebox","E: Jukebox / "+std::string(jukeboxStations[*jukeboxTarget].name),
                    Caldera::Engine::HudAnchor::BottomLeft,24.f,-105.f);
            else roomHud.remove("room.jukebox");
            const bool interactEdge=!crapsCapture && cashierE&&!cashierEWas;
            cashierEWas=cashierE;
            const bool inventoryAllowed=!crapsCapture && !menuBlocks && !cashierHeld && !prizeHeld && !jukeboxHeld;
            const auto inventoryFrame=tickInventory(inventoryAllowed,!(bubbleMultiCapture||legacyBubbleCapture),{},inside && seated);
            if(bubbleMultiCapture||legacyBubbleCapture)inventory.suspendInput(native);
            menuBlocks |= cashierHeld || prizeHeld || jukeboxHeld || inventoryFrame.consumeGameplay;
            constexpr float baseFov=Caldera::Engine::Engine::defaultViewFieldOfView;
            const auto gameplayZoomFov=[&](bool cardView) {
                return aimingFov(!menuBlocks && !cardView && !frameLimit && !assetPreview,baseFov);
            };
            const auto drawWithGameplayZoom=[&](float renderedFov) {
                // Bubble's physical HELP/ROLL buttons are aimed from the normal
                // guest camera. A held overview is draw-only and fences clicks;
                // all posted keyboard actions and host timer continue as before.
                std::optional<unsigned> bubbleFocusSeat;
                if(renderedFov<baseFov&&!menuBlocks&&!rulesCapture){
                    if(bubbleSolo&&bubbleSolo->active())bubbleFocusSeat=bubbleSolo->seat();
#ifdef POKER3D_STEAM_PLAYTEST
                    // Live legacy Bubble uses its own exact focus projection below.
#endif
                }
                if(crapsSolo && crapsSolo->active() && crapsSolo->stand() && renderedFov<baseFov && !menuBlocks && !rulesCapture){
                    const auto relaxed=camera;
                    const auto foot=Craps::origin+Craps::stands[*crapsSolo->stand()];
                    const float tableFov=Poker3D::TableFocus::apply(camera,Poker3D::TableFocus::fit(
                        Poker3D::TableFocus::Game::Craps,Craps::origin,foot,Poker3D::PlayView::aspect(hudWidth,hudHeight)));
                    engine->drawWithViewFieldOfView(tableFov);camera=relaxed;
                } else if(bubbleFocusSeat){
                    const auto relaxed=camera;namespace BP=Poker3D::BubblePreview;
                    const float tableFov=Poker3D::TableFocus::apply(camera,Poker3D::TableFocus::fit(
                        Poker3D::TableFocus::Game::Bubble,BP::origin,BP::origin+BP::seat[*bubbleFocusSeat],Poker3D::PlayView::aspect(hudWidth,hudHeight)));
                    engine->drawWithViewFieldOfView(tableFov);camera=relaxed;
                } else if(renderedFov==baseFov) engine->draw();
                else engine->drawWithViewFieldOfView(renderedFov);
            };
            if(!cashierE) pickupEConsumed=false;
            // Pickup owns E when both the item and cat aim tests succeed.
            // Publish only the winning hint; both center panels would overlap.
            bool pickupPrompt=false;
            if(soloInventory) {

                if(!crapsCapture && !rulesCapture && !doorOwnsE && !menuBlocks && glfwGetWindowAttrib(native,GLFW_FOCUSED)) {
                    constexpr auto player=Poker3D::SoloPrizes::localPlayer;
                    auto& items=holdem->soloPrizes().itemAuthority();
                    const auto anchor=holdem->hostPosition();
                    const glm::vec3 hands=seated ? glm::vec3(anchor.x,1.10f,anchor.z) :
                        walk.eye+glm::vec3(0.f,-.22f,0.f);
                    if(throwEdge) throwItem(seated);
                    if(const auto target=worldItems.aim(camera.position,camera.forward,hands,currentItemScene())) {
                        pickupPrompt=true;
                        const auto& item=*worldItems.items()[*target];
                        const bool air=Poker3D::BallPickup::catchCue(Poker3D::PrizeCatalog::kind(item.transfer.sku),item.motion.inFlight);
                        auto text=std::string(air?"E: Catch ":"E: Pick up ")+std::string(item.transfer.sku);
                        if(interactEdge) {
                            pickupEConsumed=true;
                            const auto result=worldItems.pickup(*target,items,player);
                            text=result==Poker3D::SoloWorldItems::Pickup::Applied?"Picked up":"Backpack full";
                        }
                        roomHud.set("inventory.pickup",std::move(text),Caldera::Engine::HudAnchor::Center,0.f,75.f);
                    } else if(!seated && inside && !death.active() &&
                              !cashierHeld && !prizeHeld && !jukeboxHeld) {
                        const auto feet=walk.eye-glm::vec3(0,Door::eyeHeight,0);
                        const auto loot=holdem->practicePatrons().aimLoot(items,feet,camera.position,camera.forward,
                            [&](unsigned slot){return avatars.floorFallTorso(slot);},
                            [&](glm::vec3 eye,glm::vec3 point){return Poker3D::BallPickup::clear(eye,point,currentItemScene(),itemVisibilityBoxes);});
                        if(loot) {
                            pickupPrompt=true;
                            auto text=std::string("E: Loot ")+std::string(loot->item.sku);
                            if(interactEdge) {
                                pickupEConsumed=true;
                                text=holdem->lootPatron(loot->id,loot->generation,feet,loot->at,loot->item.id,loot->item.revision)
                                    ?"Looted":"Backpack full";
                            }
                            roomHud.set("inventory.pickup",std::move(text),Caldera::Engine::HudAnchor::Center,0.f,75.f);
                        } else roomHud.remove("inventory.pickup");
                    } else roomHud.remove("inventory.pickup");
                } else roomHud.remove("inventory.pickup");

            }
#ifdef POKER3D_STEAM_PLAYTEST
            if(onlineInventory) {
                if(steamRoom->isHost()) ensureItemMesh();
                if(!rulesCapture && !doorOwnsE && !menuBlocks && glfwGetWindowAttrib(native,GLFW_FOCUSED)) {
                    const glm::vec3 hands=walk.eye+glm::vec3(0.f,-.22f,0.f);
                    if(throwEdge) throwItem(seated);
                    if(const auto hit=onlineItems.aim(camera.position,camera.forward,hands,currentItemScene(),itemVisibilityBoxes,casinoInterior&&!tableLab)) {
                        pickupPrompt=true;
                        if(interactEdge) { pickupEConsumed=true; onlineItems.pickup(*hit); }
                        roomHud.set("inventory.pickup",std::string(onlineItems.catchCue(*hit)?"E: Catch ":"E: Pick up ")+
                            std::string(Poker3D::RoomItemWire::sku(hit->kind)),
                            Caldera::Engine::HudAnchor::Center,0.f,75.f);
                    } else if(!seated&&inside&&!death.active()&&patronAvatar&&steamRoom->mixedEnabled()){
                        auto offer=steamRoom->isHost()&&onlinePatronLife?std::optional<ONL::LootOffer>(onlinePatronLife->offer()):guestPatronLoot;
                        auto torso=patronAvatar->floorFallTorso(0);
                        const auto feet=walk.eye-glm::vec3(0,Door::eyeHeight,0);
                        const auto aimed=[&](const std::optional<ONL::LootOffer>& token,const std::optional<glm::vec3>& center){
                            return token&&token->item&&center&&glm::distance(feet,*center)<1.25f&&
                                Poker3D::InteractionBounds{*center,{.34f,.22f,.34f}}.hit(camera.position,camera.forward,3.f)&&
                                Poker3D::BallPickup::clear(camera.position,*center,currentItemScene(),itemVisibilityBoxes);
                        };
                        if(!aimed(offer,torso))for(unsigned i=0;i<populationAvatars.size();++i){
                            if(!populationAvatars[i]||!populationVisualLife[i]||!populationVisualDead[i])continue;
                            std::optional<ONL::LootOffer> next;
                            if(steamRoom->isHost())next=livePopulation.offer(*populationVisualLife[i]);
                            else if(auto found=remotePopulation.offers().find(populationVisualLife[i]->id);found!=remotePopulation.offers().end())next=found->second;
                            const auto center=populationAvatars[i]->floorFallTorso(0);
                            if(aimed(next,center)){offer=next;torso=center;break;}
                        }
                        if(aimed(offer,torso)){
                            pickupPrompt=true;
                            const auto* def=Poker3D::PrizeCatalog::get(offer->kind);
                            auto text=std::string("E: Loot ")+(def?std::string(def->sku):"Item");
                            if(interactEdge){
                                pickupEConsumed=true;
                                const ONL::LootIntent intent{++patronLootSequence,offer->corpse,offer->at,offer->item,offer->itemRevision,offer->room};
                                const auto generation=steamRoom->mixedGeneration(localSlot);
                                if(steamRoom->isHost())text=acceptPatronLoot(localSlot,generation,intent)?"Looted":"Loot unavailable";
                                else if(steamRoom->sendNpcLoot({generation,intent}))text="Loot requested";
                            }
                            roomHud.set("inventory.pickup",std::move(text),Caldera::Engine::HudAnchor::Center,0.f,75.f);
                        } else roomHud.remove("inventory.pickup");
                    } else roomHud.remove("inventory.pickup");
                } else roomHud.remove("inventory.pickup");
                onlineItems.tick(*steamRoom,worldItems,dt,halfWidth,halfDepth,itemMesh,
                                 Stations::nearest(casinoInterior,Stations::Prize,walk.eye),onlineItemCue);
                drawReplicatedItems(!steamRoom->isHost());
            }
#endif
            if(crossedDoor) {} // already drained inputs and advanced the engine this frame
            else if(bubbleMultiCapture || legacyBubbleCapture || rulesCapture || doorLocksMovement || cashierHeld || prizeHeld || jukeboxHeld || inventoryFrame.consumeGameplay) engine->update(false);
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
            advanceSoloSeatItems(inventoryFrame,!(bubbleMultiCapture||legacyBubbleCapture)&&!menuBlocks&&!rulesCapture,walk.eye,seated);
            const auto pressed = [native,menuBlocks,bubbleMultiCapture,legacyBubbleCapture,&gameplayKey](int key) {
                return !(bubbleMultiCapture||legacyBubbleCapture) && !menuBlocks && glfwGetWindowAttrib(native,GLFW_FOCUSED) &&
                       gameplayKey(key) == GLFW_PRESS ? 1.f : 0.f;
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
                const bool showStationBounds=soloInventory||onlineInventory;
                for(unsigned i=0;i<Stations::count(casinoInterior,Stations::Cashier);++i){
                    setWire(cashierWires[i],cashierWireMesh,showStationBounds?std::optional{Stations::bounds(casinoInterior,Stations::Cashier,i).center}:std::nullopt);
                    if(casinoInterior&&cashierWires[i])cashierWires[i]->setRotation({0.f,Poker3D::GroundCashier::yaw,0.f});
                }
                for(unsigned i=0;i<Stations::count(casinoInterior,Stations::Prize);++i)
                    setWire(prizeWires[i],prizeWireMesh,showStationBounds?std::optional{Stations::bounds(casinoInterior,Stations::Prize,i).center}:std::nullopt);
                for(unsigned i=0;i<jukeboxStations.size();++i) {
                    const auto half=Poker3D::Jukebox::bounds.half;
                    const auto b=JukeStations::bounds(jukeboxStations[i]);
                    setWire(jukeboxWires[i],jukeboxWireMesh,(soloInventory||onlineInventory)?std::optional{b.center}:std::nullopt);
                    if(jukeboxWires[i]) jukeboxWires[i]->setScale(b.half/half);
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
                pokerEntryLook=glm::vec2(camera.yaw,camera.pitch);
                const auto origin=tableOrigin(table);
                const auto aim=Poker3D::PlayView::pokerAim(origin,seat,
                    origin+Poker3D::HoldemTable::cardAnchors[stool],origin+Poker3D::HoldemTable::boardPoint);
                aimCardSeat(seat+glm::vec3(0,1.23f,0),aim);
                handYaw={camera.yaw,camera.yaw};handPitch={camera.pitch,camera.pitch};
                const auto local=seat-tableOrigin(table);
                seatYaw=std::atan2(-local.x,-local.z);
                walk.eye.x=seat.x; walk.eye.z=seat.z;
                seated=true;
                if(soloInventory) {
                    soloCushionSeat=table*unsigned(seats.size())+stool;
                    worldItems.observeCushion({Cushion::Game::Poker,table,stool},true,[&](auto,glm::vec3 at){playCushionCue(at);});
                }
                footsteps.reset();
                Poker3D::playEffect("sit",true);
            };
            const auto standUp = [&] {
                if(soloCushionSeat) {
                    if(auto seat=cushionSeat(*soloCushionSeat)) worldItems.observeCushion(seat->key,false,[](auto,auto){});
                    soloCushionSeat.reset();
                }
                seated=false;
                if(holdem && (peekMix.x+peekMix.y>0.f || peekTo.x+peekTo.y>0.f)) {
                    camera.yaw=savedYaw; camera.pitch=savedPitch;
                }
                if(pokerEntryLook){camera.yaw=pokerEntryLook->x;camera.pitch=pokerEntryLook->y;pokerEntryLook.reset();}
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
            const bool pokerLeaveKey=gameplayKey(GLFW_KEY_L)==GLFW_PRESS;
            const bool pokerLeavePressed=pokerLeaveKey && !pokerLeaveKeyWasDown && !menuBlocks &&
                glfwGetWindowAttrib(native,GLFW_FOCUSED) && !holdemSmoke;
            pokerLeaveKeyWasDown=pokerLeaveKey;
            const bool seatPressed = !crapsBusy && !crapsCapture && inside && !doorOwnsE && pressed(GLFW_KEY_E) != 0.f && !pickupEConsumed;
            bool petCat=false;
            std::optional<glm::vec3> petBoundsCenter;
            const bool localCat=static_cast<bool>(cat)
#ifdef POKER3D_STEAM_PLAYTEST
                && !steamRoom
#endif
                ;
            // A grounded player can pet at any movement speed; other E targets
            // still take priority and only a fresh press reaches the cat.
            const bool petInput=!crapsCapture && !rulesCapture && !menuBlocks && !pickupPrompt && !pickupEConsumed &&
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
                else if(Poker3D::selectSeat(seats,{walk.eye.x,0,walk.eye.z},viewOrigin,camera.forward)==0u)
                    sitAt(0);
            }
            if(holdem) {
                if(!seated) pokerLeaveQueued=false;
                if(seated && holdem->handActive() && pokerLeavePressed) pokerLeaveQueued=!pokerLeaveQueued;
                if(seated && pokerLeaveQueued && !holdem->handActive()) {standUp(); pokerLeaveQueued=false;}
                Poker3D::setPokerLeave(roomHud,seated && holdem->handActive(),pokerLeaveQueued);
                wasSeat=seatPressed;
                const float step = holdemSmoke ? 1.f/60.f : glm::clamp(dt,0.f,.05f);
                if(npcLifeDev && holdem->practicePatrons().enabled()) {
                    const bool chord=pressed(GLFW_KEY_LEFT_CONTROL)&&pressed(GLFW_KEY_LEFT_SHIFT);
                    for(unsigned i=0;i<3;++i) {
                        const bool down=chord&&pressed(GLFW_KEY_1+static_cast<int>(i));
                        if(down&&!npcLifeEdges[i])if(const auto* p=holdem->practicePatrons().find({101+i}))
                            receiveActorHealth({{Poker3D::ActorHealth::Domain::PracticePatron,p->id.value,p->generation},
                                                p->healthRevision+1,0.f});
                        npcLifeEdges[i]=down;
                    }
                    const bool loot=chord&&pressed(GLFW_KEY_L);
                    if(loot&&!npcLifeEdges[3])for(const auto& p:holdem->practicePatrons().patrons()) {
                        if(p.alive())continue;
                        const auto& inventory=holdem->soloPrizes().inventory();
                        for(std::size_t i=0;i<Poker3D::PrizeSession::slotCount;++i) {
                            const Poker3D::PrizeSession::Location at{Poker3D::PrizeSession::Region::Hotbar,i};
                            if(const auto item=inventory.describe(p.id.value,at))
                                if(holdem->lootPatron(p.id,p.generation,walk.eye-glm::vec3(0,Door::eyeHeight,0),at,item->id,item->revision))break;
                        }
                    }
                    npcLifeEdges[3]=loot;
                }
                holdem->tick(holdemSmoke?.125f:step,pressed,seated && !menuBlocks && !rulesCapture,seated,!rouletteWalletBusy && !otherCardEscrow && !crapsBusy);
                if(holdem->practicePatrons().enabled())refreshActorRegistry(seated);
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
                    gameplayKey(GLFW_KEY_H)==GLFW_PRESS,
                    gameplayKey(GLFW_KEY_K)==GLFW_PRESS);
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
                updatePintAvatar();avatars.advance(step,false,holdem->hostPosition(),holdem->hostYaw(),
                                Poker3D::Motion::Sit,0.f,0.f,0,&roster,0.f,gaze,
                                Poker3D::HoldZoom::intensity(renderedFov,baseFov));renderBarPint();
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
                                       Poker3D::CardPeek::boardOffset(aspect,Poker3D::HoldemTable::boardPoint,seats[0].anchor)*peekMix.y)/amount;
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
                vitalsHud.draw(hudWidth,hudHeight,vitals,!rulesOpen && !menuBlocks && !inventory.statsVisible() && !inventory.compactStatsVisible());
#ifdef POKER3D_SCREEN_HUD
                refreshActiveGames();
#endif
                if(rulesOpen || menuBlocks || inventory.statsVisible())clearTrackerArt();
                roomHud.draw(hudWidth,hudHeight,!rulesOpen && !menuBlocks && !inventory.statsVisible());
                drawRules();
                if(const auto context=pokerContext())pokerResultOverlay.drawPokerResult(Poker3D::HudViewport(native),*context,seated&&!menuBlocks&&!inventory.active()&&!rulesOpen);
                else pokerResultOverlay.clear();
                if(!handOrbit) avatars.maskLocalBodyInFirstPerson();
                drawHeldInventory(soloInventory);
                const bool cardView=amount>.001f || ownPeek || boardPeek;
                if(soloInventory) tickPainting(!rulesCapture && !cardView && !menuBlocks && glfwGetWindowAttrib(native,GLFW_FOCUSED),dt);
                if(Poker3D::TableFocus::pokerOverview(!rulesCapture,cardView,handOrbit,renderedFov,baseFov)) {
                    const auto relaxed=camera;
                    const float tableFov=Poker3D::TableFocus::apply(camera,Poker3D::TableFocus::fit(
                        Poker3D::TableFocus::Game::Poker,tableOrigin(0),holdem->hostPosition(),Poker3D::PlayView::aspect(hudWidth,hudHeight)));
                    drawWithGameplayZoom(tableFov);camera=relaxed;
                } else drawWithGameplayZoom(cardView ? baseFov : renderedFov);
                if(++frames==1) std::cout << "Poker3D first draw completed.\n" << std::flush;
                if(frameLimit && frames>=frameLimit) break;
                paceGameplay(now);
                continue;
            }
            const bool viewPressed = (bubbleSolo||bubbleMulti||legacyBubbleCapture) ? bubbleViewFence.allow(bubbleViewCapture,
                glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE,glfwGetKey(native,GLFW_KEY_V)==GLFW_PRESS)
                && pressed(GLFW_KEY_V)!=0.f : pressed(GLFW_KEY_V)!=0.f;
            if (viewPressed && !wasView && !bubbleViewCapture) thirdPerson = !thirdPerson;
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
                } else {
                    if(seated) standUp();
                    pokerLeaveQueued=false;
                }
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
                        } else if(target<Poker3D::TableSeatWire::noSeat) {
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
            const bool jumpReady=pinballJumpRelease.ready(glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE,
                glfwGetKey(native,GLFW_KEY_SPACE)==GLFW_PRESS);
            jump.step(simDt,(jumpReady && !doorLocksMovement && !ctrl && pressed(GLFW_KEY_SPACE)!=0.f) || (jumpTest && frames==30),seated||legacyBubbleCapture);
            const float crouched=crouch.step(simDt,ctrl,jump.canSit(),seated||legacyBubbleCapture);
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
            if (!(bubbleMultiCapture||legacyBubbleCapture) && !seated && !doorLocksMovement) walk.step(simDt,camera.yaw,forwardInput,lateralInput,(ctrl || crouched>.02f) ? Poker3D::Crouch::speed : CasinoLayout::movementSpeed(casinoInterior,fast),
                                   airborne || (jump.phase() == JumpPhase::Land && priorPhase == JumpPhase::Fall));
            else walk.velocity = glm::vec3(0.f);
#ifdef POKER3D_STEAM_PLAYTEST
            // Consume once even if seat/room changed between receipt and this frame.
            if(steamRoom && !legacyBubbleCapture && !seated && steamRoom->seatTagFor(localSlot)>=Poker3D::TableSeatWire::noSeat)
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
            // Opt-in offline only. Keep the actual approach eye unchanged for
            // authenticated input/clear egress but render the real local Sit
            // avatar at the measured chair, not Idle behind its backrest.
            const auto bubbleMultiSeatPose=bubbleMulti&&bubbleMulti->seat()?
                Poker3D::BubbleMultiSeatPose::visual(*bubbleMulti->seat()):std::nullopt;
            std::optional<Poker3D::BubbleLegacySeat::Pose> legacySeat;
#ifdef POKER3D_STEAM_PLAYTEST
            if(bubbleOnline&&bubbleState&&bubbleState->stand<BR::seats)legacySeat=Poker3D::BubbleLegacySeat::visual(bubbleState->stand);
#endif
            const auto avatarRoot=legacySeat?legacySeat->root:bubbleMultiSeatPose?bubbleMultiSeatPose->root:root;
            const auto avatarYaw=legacySeat?legacySeat->yaw:bubbleMultiSeatPose?bubbleMultiSeatPose->yaw:hostYaw;
            const auto avatarMotion=(legacySeat||bubbleMultiSeatPose)?Poker3D::Motion::Sit:motion;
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
                                      legacyBubbleCapture?0.f:(!seated && jump.canSit()) ? crouched : jump.progress(),
                                      static_cast<std::uint8_t>(legacyBubbleCapture?Poker3D::Motion::Idle:motion),true,gaze.encode(),{},Poker3D::Net::packEyeZoom(eyeZoom),scene},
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
                        Poker3D::RouletteSeatPose::useVisualSeat(p,a,rr->second);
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
                    } else if(!outdoor&&bubbleOnline&&bubbleState&&Poker3D::BubbleLegacySeat::occupied(*bubbleState,peer)){
                        const auto v=Poker3D::BubbleLegacySeat::visual(*Poker3D::BubbleLegacySeat::occupied(*bubbleState,peer));
                        p.x=v->root.x;p.y=v->root.y;p.z=v->root.z;p.yaw=v->yaw;p.gaze={};p.phase=0.f;p.motion=static_cast<std::uint8_t>(Poker3D::Motion::Sit);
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
            if(barPintGlass&&localItemHeld&&pintHolder()==localSlot) {
                BP::Actor incompatible;
#ifdef POKER3D_STEAM_PLAYTEST
                if(steamRoom&&steamRoom->isHost()&&barPintHost){barPintHost->reconcile(0,incompatible);updateBarPintHost();}
                else if(!steamRoom)
#endif
                barPintRoom.reconcile(0,incompatible);
                roomHud.remove("bar.pint");
            }
            avatars.setItemHeld(localSlot,localItemHeld);
            updatePintAvatar();avatars.advance(simDt,crapsReplayFence.allow(crapsCapture,glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE,glfwGetKey(native,GLFW_KEY_R)==GLFW_PRESS) && pressed(GLFW_KEY_R)!=0.f,avatarRoot,avatarYaw,avatarMotion,(bubbleMultiSeatPose||legacySeat)?0.f:jump.progress(),
                            (bubbleMultiSeatPose||legacySeat)?0.f:groundSpeed,localSlot,displayPoses,(bubbleMultiSeatPose||legacySeat)?0.f:crouched,gaze,eyeZoom);renderBarPint();
            drawPlayerColliders(physicsDebug);
            // Follow the gameplay jump height immediately, but damp the
            // skeletal bob relative to the root so the camera doesn't lurch.
            auto desiredOffset = avatars.hostEyePivot()-avatarRoot;
            if (thirdPerson && !seated) desiredOffset = {0,1.464f-Poker3D::Crouch::drop*crouched,0};
            // Focus temporarily uses its exact independent projection. Do not
            // blend the saved walking camera offset toward seated skeleton.
            if(!bubbleMultiSeatPose&&!legacySeat)cameraOffset = glm::mix(cameraOffset,desiredOffset,1.f-std::exp(-15.f*glm::clamp(simDt,0.f,.05f)));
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
                    if (stationBlocksCamera(next,.14f)) break;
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
                    updatePokerAutoStart();
                }
                publishTable();
                std::optional<unsigned> activeLocal;
                std::string notice;
                for(unsigned table=0;table<tableCount;++table) {
                    const auto& state=onlineSnapshots[table];
                    if(!state) continue;
                    if(state->street>=Poker3D::Street::Preflop && state->street<=Poker3D::Street::River &&
                       Poker3D::Phase2::validPeer(state->recipient) && state->players[state->recipient].inHand) activeLocal=table;
                    const auto countdown=Poker3D::Phase2::countdownNotice(*state);
                    if(notice.empty() && !countdown.empty())
                        notice=twoPokerTables ? "Table "+std::to_string(table+1)+": "+countdown : countdown;
                }
                const unsigned selected=seated ? occupiedTable : activeLocal.value_or(0);
                const bool canQueue=seated && !pendingSeat && activeLocal==selected;
                if(canQueue && pokerLeavePressed && steamRoom->leavePokerAfterHand(!pokerLeaveQueued))
                    pokerLeaveQueued=!pokerLeaveQueued;
                Poker3D::setPokerLeave(roomHud,canQueue || (seated && pokerLeaveQueued),pokerLeaveQueued);
                if(seated && selected<onlineSnapshots.size() && onlineSnapshots[selected]) {
                    const auto& table=*onlineSnapshots[selected];
                    if(table.countdownSeconds)
                        notice=(table.street==Poker3D::Street::Complete?std::string("Next hand in "):std::string("First hand in "))+
                            std::to_string(table.countdownSeconds)+(table.countdownSeconds==1?" second":" seconds");
                }
                Poker3D::setPokerCountdown(roomHud,(activeLocal||seated)?std::string{}:notice);
                if(onlineView && focusedTable!=selected) onlineView->setPresentationFocused(false);
                focusedTable=selected;
                for(unsigned table=0;table<tableCount;++table) {
                    auto& view=onlineViews[table];
                    const bool focus=table==focusedTable;
                    if(!view) view=std::make_unique<Poker3D::OnlineTableView>(
                        *engine,seats,roomHud,Poker3D::TableVisualAnchor{tableOrigin(table),regularV007,table},false);
                    view->setPresentationFocused(focus);
                    auto appearances=onlineItems.publicChipLooks();
                    if(table==npcPokerTable&&onlineMixedView){
                        const auto humanLooks=appearances;appearances=Poker3D::ChipLooks::houseLooks;
                        for(unsigned i=0;i<appearances.size();++i){const auto actor=onlineMixedView->participants[i];
                            if(actor.kind==Mixed::Kind::Human)appearances[i]=humanLooks[actor.id];}
                    }
                    if(table==npcPokerTable&&onlineMixedView)view->setParticipantNames(Mixed::participantLabels(*onlineMixedView));
                    if(onlineSnapshots[table] && (renderedRevision[table]!=onlineSnapshots[table]->revision ||
                        renderedChipLooks[table]!=appearances)) {
                        view->apply(table==npcPokerTable&&onlineMixedView?Mixed::cardPresentation(*onlineMixedView):*onlineSnapshots[table],appearances);
                        renderedChipLooks[table]=appearances;
                        renderedRevision[table]=onlineSnapshots[table]->revision;
                    }
                    const bool tableSeated=focus && seated && occupiedTable==table;
                    const bool controls=tableSeated && !pendingSeat && !menuBlocks && !rulesCapture;
                    auto voteForView=Poker3D::NextHand::forPresentation(onlineNextHand[table],pokerLeaveQueued);
                    if(table==npcPokerTable&&onlineMixedView&&voteForView){
                        const int r=onlineMixedView->poker.recipient;
                        if(r<0)voteForView.reset();else voteForView->recipient=unsigned(r);
                    }
                    view->setNextHandStatus(voteForView);
                    if(controls && nextHandPressed && !pokerLeaveQueued && !inventory.active() &&
                       onlineNextHand[table] && onlineSnapshots[table]) {
                        const auto& vote=*onlineNextHand[table];
                        const auto& state=*onlineSnapshots[table];
                        if(vote.open && !vote.voted && vote.localEligible && vote.hand==state.handId &&
                           state.street==Poker3D::Street::Complete && vote.recipient==localSlot && view->resultReady(state.handId)) {
                            const Poker3D::NextHand::Request request{table,vote.hand,vote.epoch};
                            if(steamRoom->isHost()) {
                                if(hostTable.submitReady(0,request)) publishTable();
                            } else steamRoom->sendTableIntent(Poker3D::NextHand::encode(request));
                        }
                    }
                    if(const auto action=view->tick(glm::clamp(dt,0.f,.05f),pressed,controls,tableSeated,inside)) {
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
            if(onlineInventory) {
                walletHud.refreshBalances(onlineWallet ? std::optional{onlineWallet->money}:std::nullopt,
                    onlineWallet ? std::optional{onlineWallet->chips}:sharedStack,onlineItems.syncedTickets(),true);
            }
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
            vitalsHud.draw(hudWidth,hudHeight,vitals,!rulesOpen && !menuBlocks && !inventory.statsVisible() && !inventory.compactStatsVisible());
            bool drawWaypoints=false;
#if defined(POKER3D_SCREEN_HUD) && defined(POKER3D_SCREEN_SPRITES)
            if(waypointSmoke) {
                // Genuinely project and draw the authored first table in the
                // hidden room; discard only this fixture's regular walk camera.
                const auto approach=CasinoLayout::pokerOrigins[0]+glm::vec3(0.f,0.f,3.f);
                walk.eye=approach+glm::vec3(0.f,1.464f+(frames==7?5.44f:0.f),0.f);
                camera.position=walk.eye;camera.yaw=frames==8?90.f:-90.f;camera.pitch=0.f;
                camera.updateVectors();
                if(frames==4 && !showWaypoints) waypointChecks|=2u;
            }
            drawWaypoints=!(bubbleMultiCapture||legacyBubbleCapture) && showWaypoints && casinoInterior && !tableLab && inside && !seated && !menuBlocks &&
                !inventory.active() && !cashier.active() && !prizeBooth.active() && !jukebox.active() &&
                hudWidth>0 && hudHeight>0;
            namespace Way=Poker3D::TableWaypoints;
            if(drawWaypoints) {
                const Way::View view{camera.position,camera.forward,camera.right,camera.up,
                    renderedFov,float(hudWidth)/hudHeight};
                const auto feet=walk.eye-glm::vec3(0.f,1.464f,0.f);
                // Use public station state only. ActiveGamesHud's per-recipient
                // cards, stakes and awards are never copied into a walking label.
                const auto stationStatus=[&](unsigned i)->std::string {
                    using Poker3D::WorldGameLabels::status;
                    if(i<2) {
#ifdef POKER3D_STEAM_PLAYTEST
                        if(steamRoom && onlineSnapshots[i]) {
                            const auto& s=*onlineSnapshots[i];
                            const bool active=s.street>=Poker3D::Street::Preflop&&s.street<=Poker3D::Street::River;
                            if(active)return status(true);
                            const auto used=i==npcPokerTable&&onlineMixedView?
                                std::count_if(onlineMixedView->physicalStools.begin(),onlineMixedView->physicalStools.end(),[](int stool){return stool>=0;}):
                                std::count_if(s.players.begin(),s.players.end(),[](const auto& p){return p.connected&&p.stool>=0&&p.stool<4;});
                            return status(false,unsigned(4-used));
                        }
#endif
                        return i==0&&holdem&&holdem->handActive()?status(true):std::string{};
                    }
                    if(i<4) {
                        const auto t=i-2;
#ifdef POKER3D_STEAM_PLAYTEST
                        if(onlineRoulette && rouletteNet[t].state.serial) {
                            const auto& s=rouletteNet[t].state;
                            const auto used=std::count_if(s.seat.begin(),s.seat.end(),[](auto seat){return seat<RW::seats;});
                            return status(s.phase==Round::Phase::Betting||s.phase==Round::Phase::Spinning,unsigned(RW::seats-used));
                        }
#endif
                        if(holdem){const auto p=rouletteAllViews[t].phase;return status(p==Round::Phase::Betting||p==Round::Phase::Spinning);}
                        return {};
                    }
                    if(i<8) {
                        const bool blackjack=i>=6;const unsigned t=blackjack?i-6:i-4;
#ifdef POKER3D_STEAM_PLAYTEST
                        if(cardTableRoom)if(const auto& s=cardTableRoom->view({blackjack?CW::Game::Blackjack:CW::Game::Baccarat,static_cast<std::uint16_t>(t)})){
                            const auto used=std::count_if(s->occupant.begin(),s->occupant.end(),[](auto peer){return peer<Poker3D::Net::capacity;});
                            return status(s->phase==CW::Phase::Playing||s->phase==CW::Phase::Betting,unsigned(4-used));
                        }
#endif
                        if(holdem&&blackjack && t<blackjackSolo.size()) {
                            const auto& ui=blackjackSolo[t].ui;
                            return status(ui.clock.pending()>0 || ui.round.phase()==Poker3D::BlackjackRound::Phase::Playing);
                        }
#ifdef POKER3D_SCREEN_SPRITES
                        if(holdem&&!blackjack&&t<baccaratSolo.size()&&baccaratSolo[t]){
                            const auto& table=baccaratSolo[t]->table();return status(!table.paid()&&table.wagered()>0);
                        }
#endif
                        return {};
                    }
                    const chess::RoomState* state=holdem?&localChess.state():nullptr;
#ifdef POKER3D_STEAM_PLAYTEST
                    if(chessRoom)state=&chessRoom->state();
#endif
                    return state?Poker3D::WorldGameLabels::chessStatus(*state,bool(holdem)):std::string{};
                };
                std::array<std::optional<Way::Marker>,Way::stations.size()> marks;
                for(unsigned i=0;i<marks.size();++i) {
                    if(i+1==marks.size() && !hasChess) continue;
                    marks[i]=Way::locate(view,feet,Way::stations[i]);
                    // Preserve F9 geometry/occlusion and only suppress a displayed
                    // label when its actual HUD bounds intersect the minimap.
                    if(minimapVisible && marks[i]) {
                        const auto& mark=*marks[i];
                        const auto label=Poker3D::WorldGameLabels::label(Way::stations[i].label,stationStatus(i),mark.distance);
                        const auto base=Poker3D::HudStyleLayout::box(label,Caldera::Engine::HudAnchor::Center,0.f,0.f,
                            hudWidth,hudHeight,0.f,roomHud.usesDecoTypography());
                        const auto snap=[](float v){return std::round(v*480.f)/480.f;};
                        const auto fitted=Poker3D::HudStyleLayout::waypointBox(base,snap(mark.x),snap(mark.y),
                            std::round(mark.scale*20.f)/20.f,hudWidth,hudHeight);
                        if(!fitted || Poker3D::PlayerMapV004::intersects({fitted->x,fitted->y,fitted->w,fitted->h},Poker3D::PlayerMapV004::miniBounds(hudWidth,hudHeight)))
                            marks[i].reset();
                    }
                }
                if(waypointSmoke) {
                    if(frames==1 && marks[0] && marks[0]->coverage==4) waypointChecks|=1u;
                    if(frames==6 && marks[0]) waypointChecks|=4u;
                    if(frames==7 && !marks[0]) waypointChecks|=8u;
                    if(frames==8 && !marks[0]) waypointChecks|=16u;
                }
                // Nearest three, with a conservative text separation on the
                // projected screen so adjacent stations never pile labels up.
                std::array<unsigned,Way::stations.size()> order{};
                for(unsigned i=0;i<order.size();++i) order[i]=i;
                std::stable_sort(order.begin(),order.end(),[&](unsigned a,unsigned b){
                    return (marks[a]?marks[a]->distance:Way::range)<(marks[b]?marks[b]->distance:Way::range);
                });
                std::array<unsigned,3> picked{};unsigned count=0;
                for(unsigned i:order) {
                    if(!marks[i] || count==picked.size()) break;
                    const auto& m=*marks[i];
                    bool overlaps=false;
                    for(unsigned j=0;j<count;++j){
                        const auto& other=*marks[picked[j]];
                        overlaps|=std::abs(other.x-m.x)<.30f && std::abs(other.y-m.y)<.13f;
                    }
                    if(!overlaps) picked[count++]=i;
                }
                for(unsigned i=0;i<marks.size();++i) {
                    const auto& station=Way::stations[i];
                    const bool shown=std::find(picked.begin(),picked.begin()+count,i)!=picked.begin()+count;
                    if(!shown) {roomHud.remove(station.key);continue;}
                    const auto& m=*marks[i];
                    // Quantize movement to two design pixels to avoid needless
                    // sprite churn when a camera is almost stationary.
                    const auto snap=[](float v){return std::round(v*480.f)/480.f;};
                    roomHud.setWaypoint(station.key,Poker3D::WorldGameLabels::label(station.label,stationStatus(i),m.distance),{snap(m.x),snap(m.y),
                        std::round(m.scale*20.f)/20.f,m.coverage},
                        m.coverage==4?Poker3D::NeutralHud::Tone::Emphasis:Poker3D::NeutralHud::Tone::Normal);
                }
            }
#endif
#ifdef POKER3D_SCREEN_HUD
            refreshActiveGames();
#endif
            if(rulesOpen || menuBlocks || inventory.statsVisible() || bubbleMultiCapture || legacyBubbleCapture)clearTrackerArt();
#ifdef POKER3D_SCREEN_HUD
            if(bubbleMultiCapture||legacyBubbleCapture)for(const auto* key:activeGameKeys)for(unsigned p=0;p<4;++p)
                roomHud.remove(std::string(key)+(p?".continuation"+std::to_string(p):""));
#endif
            roomHud.draw(hudWidth,hudHeight,!rulesOpen && !menuBlocks && !inventory.statsVisible(),drawWaypoints);
                drawRules();
#ifdef POKER3D_SCREEN_HUD
            // Independent spectator hook on the existing walking render path:
            // no dependency on the separate Scout floating-label UI.
            if(!(bubbleMultiCapture||legacyBubbleCapture) && casinoInterior && inside && !seated && rouletteSeat<0 && !menuBlocks &&
               !inventory.active() && !cashier.active() && !prizeBooth.active() && !jukebox.active() && !tableLab && !assetPreview && walk.eye.y<2.3f &&
               hudViewport.valid() && glfwGetWindowAttrib(native,GLFW_FOCUSED)) {
                auto projection=glm::perspective(glm::radians(renderedFov),float(hudWidth)/hudHeight,.1f,500.f);
                projection[1][1]*=-1.f;
                const auto view=projection*camera.view();
                Poker3D::RouletteOutcome::Last visible{};
                unsigned visiblePocket=Round::noPocket,visibleTable=0;float nearest=6.f;
                for(unsigned t=0;t<Roulette::tableCount;++t) {
                    const auto target=Roulette::originAt(t)+glm::vec3(0,2.4f,0),delta=target-camera.position;
                    const float distance=glm::length(delta);
                    if(!std::isfinite(distance)||distance<.15f||distance>=nearest)continue;
                    const auto clip=view*glm::vec4(target,1.f);
                    if(clip.w<=0.f)continue;
                    const auto ndc=glm::vec3(clip)/clip.w;
                    if(ndc.z<0.f||ndc.z>1.f||std::abs(ndc.x)>1.f||std::abs(ndc.y)>1.f)continue;
                    bool occluded=false;
                    for(float d=.26f;d<distance-.26f;d+=.09f) {
                        const auto point=camera.position+delta*(d/distance);
                        const auto shell=point-CasinoLayout::shellOrigin;
                        if(!Poker3D::EntrancePreview::walkable(Poker3D::EntrancePreview::Scene::Interior,shell)||
                           InteriorStairs::wallBlocks(shell,InteriorStairs::lowerWalls,"roulette spectator ray",nullptr)||
                           std::any_of(stationProps.begin(),stationProps.end(),[&](const auto& p){return p.blocksCamera(point,.035f);})) {
                            occluded=true;break;
                        }
                    }
                    if(occluded)continue;
                    auto outcome=rouletteSolo[t].history.outcome();
                    auto pocket=rouletteSolo[t].history.pockets()[0];
#ifdef POKER3D_STEAM_PLAYTEST
                    if(onlineRoulette) {outcome=rouletteNet[t].state.outcome;pocket=rouletteNet[t].state.history[0];}
#endif
                    if(pocket<=37) {visible=outcome;visiblePocket=pocket;visibleTable=t+1;nearest=distance;}
                }
                if(visibleTable)rouletteHud.drawPublic(hudViewport,visible,visiblePocket,visibleTable);
            }
#endif
            if(const auto context=pokerContext())pokerResultOverlay.drawPokerResult(Poker3D::HudViewport(native),*context,seated&&!menuBlocks&&!inventory.active()&&!rulesOpen);
            else pokerResultOverlay.clear();
            if(!thirdPerson) avatars.maskLocalBodyInFirstPerson();
            drawHeldInventory(!(bubbleMultiCapture||legacyBubbleCapture)&&(soloInventory || onlineInventory));
            if(soloInventory) tickPainting(!(bubbleMultiCapture||legacyBubbleCapture) && !rulesCapture && !menuBlocks && glfwGetWindowAttrib(native,GLFW_FOCUSED),dt);
#ifdef POKER3D_STEAM_PLAYTEST
            drawRemoteHeldItems(steamRoom ? displayPoses : nullptr);
            if(steamRoom && onlineView) {
                const bool controls=seated && occupiedTable==focusedTable && !pendingSeat && !rulesCapture;
                const auto [ownKey,boardKey]=peekKeys(controls && !menuBlocks && glfwGetWindowAttrib(native,GLFW_FOCUSED));
                if(!controls) onlinePeek=0.f;
                const bool own=ownKey && onlineView->hasOwnCards();
                const bool board=boardKey && onlineView->hasBoardCards();
                if(own || board) {
                    onlinePeekPoint=own ? onlineView->ownCardsPoint() : onlineView->boardCardsPoint();
                    const float aspect=Poker3D::CardPeek::aspect(hudWidth,hudHeight);
                    onlinePeekOffset=Poker3D::CardPeek::boardOffset(aspect,onlinePeekPoint,tableLayouts[focusedTable].seat(Poker3D::TableSeatWire::stool(steamRoom->seatTagFor(localSlot))).anchor);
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
                } else if(Poker3D::TableFocus::pokerOverview(controls,targetPeek>0.f,thirdPerson,renderedFov,baseFov)) {
                    const auto relaxed=camera;
                    const auto stool=Poker3D::TableSeatWire::stool(steamRoom->seatTagFor(localSlot));
                    const auto origin=tableOrigin(focusedTable);
                    const auto foot=tableLayouts[focusedTable].seat(stool).anchor;
                    const float tableFov=Poker3D::TableFocus::apply(camera,Poker3D::TableFocus::fit(
                        Poker3D::TableFocus::Game::Poker,origin,foot,Poker3D::PlayView::aspect(hudWidth,hudHeight)));
                    drawWithGameplayZoom(tableFov);camera=relaxed;
                } else drawWithGameplayZoom(targetPeek>0.f ? baseFov : renderedFov);
            } else
#endif
            if(legacySeat){
                const auto focus=Poker3D::BubbleLegacySeat::focus(
#ifdef POKER3D_STEAM_PLAYTEST
                    bubbleState->stand,
#else
                    0,
#endif
                    Poker3D::PlayView::aspect(hudWidth,hudHeight));
                if(focus){camera.position=focus->basis.eye;camera.yaw=glm::degrees(std::atan2(focus->basis.forward.z,focus->basis.forward.x));
                    camera.pitch=glm::degrees(std::asin(focus->basis.forward.y));camera.fov=focus->lens;camera.updateVectors();
                    drawWithGameplayZoom(focus->lens);legacyBubbleRendered=focus;legacyBubbleWidth=hudWidth;legacyBubbleHeight=hudHeight;
                }else {legacyBubbleRendered.reset();drawWithGameplayZoom(renderedFov);}
            }else if(bubbleMulti&&bubbleMulti->active()){
                const auto focus=bubbleMulti->view(Poker3D::PlayView::aspect(hudWidth,hudHeight));
                if(focus){
                    camera.position=focus->basis.eye;camera.yaw=glm::degrees(std::atan2(focus->basis.forward.z,focus->basis.forward.x));
                    camera.pitch=glm::degrees(std::asin(focus->basis.forward.y));camera.fov=focus->lens;camera.updateVectors();
                    drawWithGameplayZoom(focus->lens);if(hudWidth>0&&hudHeight>0)bubbleMultiRendered=*focus;else bubbleMultiRendered.reset();
#ifdef POKER3D_SCREEN_HUD
                    bubbleMultiHudRendered=bubbleMultiHudPending;
#endif
                }else {bubbleMultiRendered.reset();drawWithGameplayZoom(renderedFov);}
            }else drawWithGameplayZoom(renderedFov);
            if (++frames == 1) std::cout << "Poker3D first draw completed.\n" << std::flush;
            if (frameLimit && frames >= frameLimit) break;
            paceGameplay(now);
        }
#ifdef POKER3D_STEAM_PLAYTEST
        for(auto& view:onlineViews) view.reset();
        for(auto& avatar:populationAvatars)avatar.reset();
        patronAvatar.reset();baccaratPatronAvatar.reset();blackjackPatronAvatar.reset();
        migratingPatron.reset(); slotRoom.reset(); chessRoom.reset(); cardTableRoom.reset(); cardGuest.close(); steamRoom.reset(); fixtureCardBinding.reset(); fixtureCardHost.reset();
        if(cardOnlineSmoke && cardFixtureStep!=cardFixtureCount) throw std::runtime_error("Hidden online card app timed out.");
#endif
        if(lightSmoke) {
            if(!liveLight || liveLight->applied()!=3) throw std::runtime_error("Live lighting acceptance missed an edit");
            std::cout<<"Live light PASS: add, move/aim/retune, reject invalid edit, off, same process.\n";
        }
#ifdef POKER3D_SCREEN_HUD
        if(pinballSavedCamera)closePinball(false);
        for(auto& port:soloPinballPhysics)port.reset();
#ifdef POKER3D_STEAM_PLAYTEST
        for(auto& port:pinballRoomPhysics)port.reset();
#endif
#endif
        clearWires();
        clearSceneCollision();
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
            if(rouletteAwaySmoke && (!rouletteAwayResultSeen || rouletteAwayWinCues!=unsigned(rouletteAwayNetWin)))
                throw std::runtime_error("Roulette away personal feedback missed or duplicated accepted settlement");
            if(rouletteSecondSmoke) {
                if(rouletteWireSmokeSteps!=3) throw std::runtime_error("F2 roulette chair smoke skipped a toggle");
                if(!rouletteReseatSmokeVerified) throw std::runtime_error("Roulette mid-spin return with active bet was not verified");
                if(rouletteZoomSmokeSteps!=5) throw std::runtime_error("Roulette seated zoom smoke path was not verified");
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
            if(rouletteStackSmoke) {
                namespace RP=Poker3D::RoulettePresentation;
                std::array<RP::Chips,2> views;
                std::array<RP::Stakes,2> stakes{};
                constexpr unsigned zone=6, chipCount=static_cast<unsigned>(Round::MaxActions);
                constexpr std::size_t peers=Round::SeatCount;
                const auto before=engine->getSceneObjectCount();
                for(unsigned t=0;t<views.size();++t) {
                    for(unsigned peer=0;peer<peers;++peer)
                        for(unsigned i=0;i<chipCount;++i)
                            if(!stakes[t][peer][zone].push(1+(i+peer+t)%Round::chipAmounts.size()))
                                throw std::runtime_error("Stack fixture could not add a chip.");
                    views[t].update(*engine,stakes[t],t);
                    for(unsigned peer=0;peer<peers;++peer)
                        if(views[t].height(peer,zone)!=chipCount ||
                           views[t].denomination(peer,zone,chipCount-1)!=Round::chipAmounts[(chipCount-1+peer+t)%Round::chipAmounts.size()])
                            throw std::runtime_error("Missing top chip or denomination.");
                }
                if(engine->getSceneObjectCount()!=before+2*views.size()*peers*chipCount)
                    throw std::runtime_error("Stack fixture did not allocate a face and edge for every chip.");
                const auto previous=engine->getLastValidDrawnFrameForCurrentSurface();
                engine->draw();
                const auto rendered=engine->getLastValidDrawnFrameForCurrentSurface();
                if(!rendered || (previous && rendered->serial<=previous->serial))
                    throw std::runtime_error("Full roulette stacks were not drawn.");
                for(unsigned t=0;t<views.size();++t) {
                    const auto saved=stakes[t][0][zone];
                    stakes[t][0][zone]={};
                    for(unsigned i=0;i+1<chipCount;++i) stakes[t][0][zone].push(Round::chipAt(saved,i));
                    views[t].update(*engine,stakes[t],t);
                    if(views[t].height(0,zone)!=chipCount-1 || views[t].count()!=peers*chipCount-1)
                        throw std::runtime_error("Full roulette stack undo changed more than the top chip.");
                    views[t].update(*engine,RP::Stakes{},t);
                    if(views[t].count()) throw std::runtime_error("Roulette clear retained visible chips.");
                }
                if(engine->getSceneObjectCount()!=before) throw std::runtime_error("Full roulette stacks retained scene objects.");
                std::cout<<"Roulette stack PASS: 128 layers per player on each of two tables; mixed denominations, native draw, top-only undo, clean removal.\n";
            }
            if(rouletteRoundSmoke) {
                const auto& f=wheelSoundTrace[rouletteSecondSmoke?1u:0u].state();
                if(f.speed!=0.f || f.events[static_cast<unsigned>(WheelSound::Cue::Release)]!=1 ||
                   f.events[static_cast<unsigned>(WheelSound::Cue::Pocket)]!=1 ||
                   !f.events[static_cast<unsigned>(WheelSound::Cue::Contact)])
                    throw std::runtime_error("Roulette wheel Foley did not follow release, contact and settled pocket exactly once.");
                std::cout<<"Roulette full round PASS: timed play-chip bets, physical landing, wheel Foley and ticket settlement.\n";
            }
            std::cout<<"Roulette UI PASS: 50 zones at 3 viewport scales, mixed chip stack, undo, close and stand; 30 hidden draws.\n";
        }
        if(casinoTravelSmoke) {
            if(sceneCollisionSmoke) {
                if(sceneCollisionChecks!=31u)
                    throw std::runtime_error("Scene collision overlay checks: "+std::to_string(sceneCollisionChecks));
                std::cout<<"F5 scene collision PASS: hold, entry, hall, exit, disable and cached re-enable; F1/F2 unchanged.\n";
            }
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
            if(smokeAmbienceMask!=7u)
                throw std::runtime_error("Ambience missed actual exterior entry or door crossfade.");
            std::cout<<"Ambience lifecycle PASS: night bed and two actual gameplay door crossfades.\n";
            std::cout<<"Casino travel PASS: two actual gameplay door crossings, stable window and room."<<std::endl;
        }
        if(partyFxSmoke) {
            if(!fxPass) throw std::runtime_error("Particle smoke did not release scene objects");
            std::cout<<"Party particles PASS: 54 particles across muzzle/flash/smoke/detonation, presented frame, expiry and scene release.\n";
        }
#if defined(POKER3D_SCREEN_HUD) && defined(POKER3D_SCREEN_SPRITES)
        if(waypointSmoke) {
            const auto drawn=engine->getLastValidDrawnFrameForCurrentSurface();
            if(waypointChecks!=31u || frames!=9 || !drawn || !drawn->serial)
                throw std::runtime_error("Table waypoints hidden fixture mask "+std::to_string(waypointChecks)+"/31.");
            std::cout<<"Table waypoints PASS: authored table, F9 toggle, upper-floor and behind-view suppression, native Vulkan draws.\n";
        }
#endif
        if(chessSmoke) {
            if(chessSmokeChecks!=2047u || frames!=frameLimit) throw std::runtime_error("Chess fixture coverage mask "+std::to_string(chessSmokeChecks)+"/2047, frames "+std::to_string(frames));
            std::cout<<"Chess PASS: v005 station, board picking, legal e2-e4, leave/reseat, away checkmate HUD and drawn Vulkan frames. Active Games PASS: concurrent away roulette and chess; confirmed roulette result preserves live chess.\n";
        }
        if(chessWalkSmoke) {
            const auto dist=glm::distance(glm::vec2(walk.eye.x,walk.eye.z),
                glm::vec2(CasinoLayout::lobbySpawn.x,CasinoLayout::lobbySpawn.z));
            if(frames!=frameLimit || dist<2.f || !chessWalkFirstCount)
                throw std::runtime_error("Chess solo lobby walking fixture: unexpected travel "+std::to_string(dist));
            std::cout<<"Chess startup walk PASS: traveled "<<dist<<" m, stable collider ownership and scene objects over "<<frames<<" draws.\n";
        }
        const bool pokerLabDrew=labOption && engine->getLastValidDrawnFrameForCurrentSurface().has_value() && !glfwGetWindowAttrib(native,GLFW_VISIBLE);
        exteriorLook.hide();
        for(auto& station:blackjackSolo) {station.cards.clear();station.wagers.clear();}
#ifdef POKER3D_STEAM_PLAYTEST
        for(auto& visual:blackjackOnlineCards) visual.clear();
        for(auto& visual:blackjackOnlineWagers) visual.clear();
#endif
        worldItems.clear();
        capturedLook.detach();
        zoomInput.detach();
        partyFx.release();
#ifdef POKER3D_SCREEN_SPRITES
#ifdef POKER3D_STEAM_PLAYTEST
        for(auto& visual:baccaratOnlineVisuals) if(visual) visual->shutdown();
#endif
        if(baccaratSmoke) {
#ifdef POKER3D_SCREEN_HUD
            if(activeCardHudChecks!=15u) throw std::runtime_error("Active Card HUD fixture mask "+std::to_string(activeCardHudChecks)+"/15.");
            std::cout<<"Active Card HUD PASS (baccaratSmoke).\n";
#endif
            if(baccaratChecks!=31u||frames!=frameLimit)
                throw std::runtime_error("Baccarat two-table fixture missed independent debit, away payout or result draw; mask="+
                    std::to_string(baccaratChecks));
            std::cout<<"Baccarat solo PASS: both authored tables, independent bets, away payouts and result draw.\n";
        }
        for(auto& game:baccaratSolo) if(game) game->shutdown();
#endif
#ifdef POKER3D_CASINO_ARCADE
        if(arcadeCabinet)arcadeCabinet->release(*engine);
#endif
        engine->destroy();
        window.destroy();
        if(manualReset) {
            std::cout<<"Table lab: reset requested, old room released after "<<frames<<" draws.\n";
            return labReset;
        }
        if(labOption && (!pokerLabDrew || titleLaunch || netMode))
            throw std::runtime_error("Table lab must render from an isolated hidden room.");
        if(labResetSmoke) {
            if(resets!=1) throw std::runtime_error("Table lab reset fixture expected exactly one reset.");
            std::cout<<"Table lab: fresh room after reset; "<<frames<<" hidden draws.\n";
        }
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
#ifdef POKER3D_SCREEN_HUD
            if(activeCardHudChecks!=3u) throw std::runtime_error("Active Card HUD fixture mask "+std::to_string(activeCardHudChecks)+"/3.");
            std::cout<<"Active Card HUD PASS (holdemSmoke).\n";
#endif
            if(!holdem || !holdem->smokePassed() || peekChecks!=7) return 6;
            std::cout << "Hold'em smoke: four dealt players, fold, all streets, payout and both card peeks rendered.\n";
            if(pokerLabSmoke) {
                if(tableCount!=1 || casinoInterior || titleLaunch || netMode || !pokerLabDrew)
                    throw std::runtime_error("Standalone poker lab fixture did not draw an isolated offline stage.");
                std::cout<<"Standalone table lab PASS: one table, four dealt players, fold, full hand, payout and card peeks; hidden Vulkan draws.\n";
            }
            if(chipLooksSmoke) std::cout<<"Chip looks PASS: four distinct installed families, House default & free equip, Reserve unavailable without debit, native dealt/payout draw.\n";
        }
        if (jumpTest) {
            if (jumpPhases != 15u || maxJumpHeight < .69f || jump.phase() != JumpPhase::Grounded || !sawLanding || launchSpeed < 1.9f || std::abs(landingSpeed-launchSpeed) > .02f)
                return 5;
            std::cout << "Jump smoke: takeoff, fall, land, grounded; height " << maxJumpHeight << " m; launch/landing speed " << launchSpeed << "/" << landingSpeed << " m/s.\n";
        }
        if(blackjackEscrowSmoke) {
            if(blackjackEscrowChecks!=15u)
                throw std::runtime_error("Blackjack roulette escrow fixture checks="+std::to_string(blackjackEscrowChecks));
            std::cout<<"Blackjack roulette escrow PASS: actual chair and Vulkan draw, no second debit, roulette credits once while seated, fresh bet accepted after settlement.\n";
        }
        if(blackjackSmoke) {
#ifdef POKER3D_SCREEN_HUD
            if(activeCardHudChecks!=63u) throw std::runtime_error("Active Card HUD fixture mask "+std::to_string(activeCardHudChecks)+"/63.");
            std::cout<<"Active Card HUD PASS (blackjackSmoke).\n";
#endif
            if(!blackjackSmokePassed || frames!=frameLimit) throw std::runtime_error("Blackjack fixture incomplete");
            std::cout<<"Blackjack native PASS: both authored tables, separate hands, masked dealer, three wallet settlements and view restored.\n";
        }
#ifdef POKER3D_STEAM_PLAYTEST
        if(cardOnlineSmoke && cardFixtureStep==cardFixtureCount) return 0;
#endif
#ifdef POKER3D_SCREEN_HUD
        if(crapsSoloSmoke){
            if(crapsFixturePassed)std::cout<<"Craps native PASS: real regular table, four stand controller, exact point and dice, away then resume, field, traveled come, place profit and take-down, +60 fictional chips, unchanged tickets, fresh draw.\n";
            return crapsFixturePassed?0:4;
        }
        if(slotNativeSmoke) return slotFixtureCompleted==2u ? 0 : 4;
#endif
        return frames && (!frameLimit || frames == frameLimit) ? 0 : 4;
    } catch (const std::exception& e) {
        std::cerr << "Poker3D: " << e.what() << '\n';
        return 1;
    }
}

int main(int argc,char** argv) {
    std::cout << "POKER3D_BPLUS_MAIN_BAR_V004 POKER3D_BPLUS_MAIN_BAR_END_RETURN_V007" << std::endl;
#if defined(POKER3D_SCREEN_HUD) && defined(POKER3D_SCREEN_SPRITES)
    std::cout << "POKER3D_MAP_V004" << std::endl;
#endif
    unsigned resets=0;
    for(;;) {
        const auto result=runRoom(argc,argv,resets);
        if(result!=labReset) return result;
        ++resets;
    }
}
