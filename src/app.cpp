#include "renderer.hpp"
#include "simulation.hpp"
#include "upgrade_fit.hpp"
#include "multiplayer.hpp"
#include "rooms.hpp"
#include "camera.hpp"
#include "save.hpp"
#include "borrowed_time.hpp"
#include "performance.hpp"
#include "font.hpp"
#include "language.hpp"
#include "audio.hpp"
#include <atomic>
#include <sstream>
#include <cstdint>
#include <cstring>

static const char* exportPhoto();
static int checkerTileAt(vec2 point);
static void drawSelfieScene(float age,int pose);
static void resetHit();
#ifndef __EMSCRIPTEN__
static void requestQuit();
#endif
void audioWake();
#include "effect_mix.hpp"
static void setSoundtrack(int track,bool playing);
static bool lineMusicAvailable();
static void chooseLineMusic();
#include "soundtrack.hpp"
void savePrefs(bool syncCloud=true);
enum VolumeChannel {MasterVolume,MusicVolume,EffectsVolume,VolumeCount};
static std::atomic<int> volumeLevels[VolumeCount]={{100},{100},{100}};
static int volumePercent(int channel){return volumeLevels[channel].load(std::memory_order_relaxed);}
static void loadVolume(int channel,int percent){volumeLevels[channel].store(std::clamp(percent,0,100),std::memory_order_relaxed);}
static bool storyLaunch=false,blackSunActive=false,storyPreview=false;
static std::atomic<float> storyGain{1.f};
static float channelGain(VolumeChannel channel){return storyGain.load(std::memory_order_relaxed)*volumePercent(MasterVolume)*volumePercent(channel)*.0001f;}
#ifdef __EMSCRIPTEN__
static void applyWebVolumes();
#endif
static void animateRoomGuest(float elapsed);
static void updateRoomView(float elapsed);
static void requestRoomCastle();
static void toggleRoomSettings();
static void restoreRoomWorkshop();
static bool trailerActionAllowed(int id);
static bool debugTouchInput(int phase,vec2 point);
static void debugConsolePointer(int phase,vec2 point);
static constexpr int tauntAction=76,tauntKey=23,whiteAction=83,boothAction=85,chestAction=73,curseAction=72,overtimeAction=71;
static constexpr int blackTalk=2,whiteLeave=3,blackIdentity=4,blackMate=5,blackSpeech=6;
struct WhiteOption {WhiteDeal deal;const char* name;const char* boon;const char* cost;};
constexpr WhiteOption whiteOptions[]={
  {WhiteDeal::ThreeHearts,"THREE HEARTS","TRIPLE WEAPON DAMAGE","3 MAX HP"},
  {WhiteDeal::BloodCastle,"BLOOD CASTLE","CAPTURES RECHARGE CASTLE","EMPTY CASTLE COSTS 1 HP"},
  {WhiteDeal::FirstClaim,"FIRST CLAIM","DOUBLE DAMAGE ON UNTOUCHED FOES","HALF DAMAGE AFTER THE FIRST HIT"},
  {WhiteDeal::OpenSeason,"OPEN SEASON","MELEE, CARDS, YO-YO, RIVET RECHARGE +50%","GUARD DISABLED"},
  {WhiteDeal::RedLedger,"RED LEDGER","+1 HP PER 12 CAPTURES","REPAIR PACKS STOP DROPPING"},
  {WhiteDeal::BorrowedTime,"BORROWED TIME","LETHAL HIT REWINDS 5 S / ONCE PER FLOOR","-1 MAX HP PER REWIND / STOPS AT 1"}
};
// Keep the same pair on re-entry and resume without consuming combat RNG.
static std::array<int,2> blackDeals(uint32_t floorSeed){
 constexpr int count=std::size(whiteOptions);
 const uint32_t roll=whiteMix(floorSeed^0x7ea12d39u);
 const int skip=whiteDeal==WhiteDeal::None?count:int(whiteDeal)-1;
 const int pool=count-int(skip<count);
 const int first=roll%pool,other=(roll/pool)%(pool-1);
 const int second=other+int(other>=first);
 return {first+int(first>=skip),second+int(second>=skip)};
}
static constexpr float tauntLength=.97f,tauntHold=.42f;
static constexpr float danceBeat=60.f/110.f,danceTauntLength=3600.f;
static std::array<float,2> tauntTime{},danceTime{};
static constexpr float tauntHoldTriggered=-2.f;
static float tauntKeyAge=-1.f,tauntPointerAge=-1.f;
static bool danceLatched=false;
static std::chrono::steady_clock::time_point lastTauntTap;
#ifndef __EMSCRIPTEN__
static void nativeCloudChanged();
#endif
extern "C" unsigned runSeed();
enum class Screen{Title,Play,Settings,Upgrade,Paused,Over,Promotion,Replace,Workshop,Selfie,Puzzle,Awards,Victory,Loadout,RunLog,Difficulty,Intro,Counter,Index,Skins,Sandbox,Multiplayer,Duel,CheckerBattle,Rooms,Cloud,Accessibility,BalanceData,SaveProfiles,WhiteOffer,DungeonMap,Downloads,Social,Surf,Evolution,Decision,Roster,RunSetup};
namespace balance {static void transition(Screen next);}
#ifdef __EMSCRIPTEN__
static constexpr int titleButtons=4;
#else
static constexpr int titleButtons=5;
#endif
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)
static constexpr int settingsBack=12;
static bool frameSync=true,borderless=true;
#elif defined(__EMSCRIPTEN__)
static constexpr int settingsBack=10;
#else
static constexpr int settingsBack=10;
#endif
#ifdef ROOK_EMBED_NOTICES
#include "third_party_notices.hpp"
#endif
#ifndef ROOKFALL_VERSION
#define ROOKFALL_VERSION "development"
#endif
#ifdef __EMSCRIPTEN__
static void downloadNative(int);
#endif
static constexpr int mapKey=24,mapAction=84;
static Screen mapParent=Screen::Play;
static unsigned waypointGeneration=0;
static int waypointCell=-1,mapCursor=-1;
static bool mapPointerHeld=false;
static bool hasWaypoint(){return waypointCell>=0&&waypointGeneration==dungeon.generation&&!debt.active;}
static void renderDungeonMap();
static bool dungeonMapPointer(int phase,vec2 point,bool finger);
static void dungeonMapKey(int key,bool repeat);
static constexpr int titleIndex=titleButtons,titleDifficulty=titleIndex+1,titleSandbox=titleDifficulty+1,titleMultiplayer=titleSandbox+1,titleIncidents=titleMultiplayer+1,titleDownloads=titleIncidents+1;
#ifdef __EMSCRIPTEN__
static constexpr int titlePiece=titleDownloads+1,titleRoster=titlePiece+1,titleFocusCount=titleRoster+1;
#else
static constexpr int titlePiece=titleIncidents+1,titleRoster=titlePiece+1,titleFocusCount=titleRoster+1;
#endif
static Screen screen=Screen::Title,settingsParent=Screen::Title,indexParent=Screen::Title;
static int indexTab=0,indexPage=0;
static constexpr int indexRows=4;
struct FieldNote {const char* name;const char* detail;};
static constexpr FieldNote fieldNotes[]={
 {"ZŁOTY","CAPTURES, DROPPED SEALS AND CROWNS PAY ZŁOTY."},
 {"RELIC COUNTER","AFTER EVERY FOURTH FLOOR, SPEND ZŁOTY ON RELICS, KUKIRIN OR KIKO™."},
 {"BRASS","EARN WORKSHOP BRASS FROM MINTS, STASHES AND YOUR FINAL WIN."},
 {"SEALS","COLLECT THE FLOOR QUOTA TO SUMMON ITS BOSS."},
 {"CROWNS","DEFEAT THE BOSS, TAKE ITS CROWN AND CHOOSE A ROYAL RELIC."},
 {"CASTLE","AIM WITH MOVEMENT. LEFT SHIFT OR THE CASTLE BUTTON DASHES IMMEDIATELY."},
 {"CHECK","DASH INTO A NON-BOSS TO STUN IT AND HALVE RECHARGE. HOLD A DIRECTION AS ROOK TO BOUNCE THROUGH THREE."},
 {"BISHOP","BLINK FARTHER DIAGONALLY. PRESS AGAIN WITHIN 2.6 S TO CUT BACK TO THE MARK."},
 {"PAWN","PARRY A HIT TO STRIKE BACK AND BECOME A QUEEN WITH DOUBLE WEAPON DAMAGE FOR 5 S."},
 {"QUEEN","MOVE TO WIDEN YOUR ORBIT. STOP TO PULL IT IN. PRESS AGAIN TO RECALL ALL THREE PIECES."},
 {"ASCENSION","WIN AT YOUR HIGHEST TIER TO UNLOCK THE NEXT DIFFICULTY."},
 {"LEVELS","MINOR LEVELS TUNE YOUR EQUIPMENT AS YOU PLAY. THE HUD SHOWS YOUR NEXT MAJOR DRAFT."},
 {"MAJOR DRAFT","TAKE A NEW WEAPON OR SPECIALIZE AT A MILESTONE. A LOCKED FORK CLOSES THE OTHER PATH."},
 {"ACCESSIBILITY","REDUCED EFFECTS SOFTEN DITHER, STEADY THE CAMERA AND STILL MENU MOTION."}
};
static int indexPages();
static int settingsList=-1;
static constexpr int cloudSetting=supportsRooms?settingsBack-1:-1;
static constexpr int balanceSetting=settingsBack-1-int(supportsRooms),mouseLookSetting=balanceSetting-1,darkSetting=mouseLookSetting-1,accessibilitySetting=darkSetting-1;
static constexpr int replaySetupSetting=72,saveProfilesSetting=73,volumeSetting=80,fovSetting=volumeSetting+VolumeCount;
static constexpr int lightingSetting=85,barePiecesSetting=86;
static bool barePiecesMode=false;
static constexpr const char* lightingNames[]={"AMBIENT OCCLUSION","NORMAL MAPS","ROUGHNESS","SPECULAR HIGHLIGHTS","PARALLAX","MINT ECHO","BACK"};
enum Lighting { Occlusion=1,Normals=2,Roughness=4,Specular=8,Parallax=16,MintEcho=32,AllLighting=63 };
static_assert((1<<(std::size(lightingNames)-1))-1==AllLighting);
static int lightingFlags=AllLighting;
static void loadLighting(int flags){if(flags>=0&&flags<=AllLighting)lightingFlags=flags;}
static bool sliderRow(int id){return id==fovSetting||(id>=volumeSetting&&id<volumeSetting+VolumeCount);}
struct SliderRange {
 int value,low,high,step;
 float position(int v)const{return float(v-low)/(high-low);}
 int at(float t)const{return low+int(std::round(std::clamp(t,0.f,1.f)*(high-low)));}
};
static SliderRange settingRange(int id){
 if(id==fovSetting)return {cameraFov.offset,CameraFov::minimum,CameraFov::maximum,1};
 return {volumePercent(id-volumeSetting),0,100,5};
}
static constexpr int saveProfileCount=3;
static int saveProfile=0;
static bool saveProfileError=false,setupBackupError=false;
static void loadSaveProfile();
static bool selectSaveProfile(int index);
static bool saveSetupBackup();
struct SettingsTab {const char* title;std::initializer_list<int> rows;};
static constexpr SettingsTab settingsTabs[]={
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)
 {"VIDEO",{6,5,0,2,darkSetting,fovSetting,lightingSetting,3}},
#else
 {"VIDEO",{0,2,darkSetting,fovSetting,lightingSetting,3}},
#endif
 {"AUDIO",{1,4,volumeSetting+MasterVolume,volumeSetting+MusicVolume,volumeSetting+EffectsVolume}},
 {"CONTROLS",{mouseLookSetting,accessibilitySetting,flagFirst}},
 {"ONLINE",{cloudSetting,balanceSetting,saveProfilesSetting,replaySetupSetting}},
};
static constexpr int settingsTabButton=64,settingsTabCount=std::size(settingsTabs),settingsStep=settingsTabs[0].rows.size()>7?21:25;
static int settingsTab=0;
static constexpr int setupNext=68,setupEffects=69,setupChess=70,setupTelemetry=71;
static constexpr SettingsTab setupPages[]={
 {"APPEARANCE",{darkSetting,0,1,4}},
 {"ACCESSIBILITY",{mouseLookSetting,setupEffects,setupChess}},
 {"CLOUD & PRIVACY",{cloudSetting,setupTelemetry}},
};
static int setupStep=-1;
static bool videoSettings(){return setupStep<0&&settingsTab==0;}
static bool setupReplay=false;
static void saveSetupState(bool complete);
static std::initializer_list<int> visibleSettings(){
 return setupStep>=0?setupPages[setupStep].rows:settingsTabs[settingsTab].rows;
}
static bool settingAvailable(int id){return id>=0&&((id!=replaySetupSetting&&id!=saveProfilesSetting)||settingsParent==Screen::Title);}
static int firstSetting(){
 for(int row:visibleSettings())if(settingAvailable(row))return row;
 return settingsBack;
}
extern "C" void cloudAction(int action);
static int cloudStatus=0,cloudConfirm=0,cloudForm=0,cloudField=0;
static bool cloudLinked=false,cloudBackup=false,cloudLegacy=false;
static std::array<std::string,3> cloudFields;
static bool cloudNameChar(char ch){return (ch>='a'&&ch<='z')||(ch>='0'&&ch<='9')||ch=='_';}
static bool accessibilityMode=false,darkMode=false,mouseLook=false,dumbassMode=false;
static int accessibilityFlags(){return int(accessibilityMode)|(int(dumbassMode)<<1);}
static void loadAccessibilityFlags(int flags){accessibilityMode=(flags&1)!=0;dumbassMode=(flags&2)!=0;}
static constexpr std::array<int,12> roomKeypad={11,12,13,14,15,16,17,18,19,20,10,21};
static vec2 mouseAim{};
static float paperClear(){return darkMode?.075f:1.f;}
static bool sandboxRun=false;
#include "tutorial.hpp"
static constexpr int settingsItem=32,settingsDismiss=63;
static constexpr int counterExitAction=10,counterNextFloorAction=12,counterBuyAction=80;
static constexpr int counterNextFloorKey=26;
static constexpr int counterDisplayCount=2*counterStockSize;
static constexpr vec2 counterEntrance(-1.04f,4.0f);
static constexpr vec2 counterRoomMin(-4.75f,-3.85f),counterRoomMax(4.75f,6.6f);
static constexpr vec2 counterDeskCenter(-1.07f,-.91f),counterDeskHalfSize(2.24f,.42f);
static constexpr vec2 counterDisplayHalfSize(.495f,.38f);
static constexpr vec3 counterClerk(-.85f,.66f,-1.47f);
static vec2 counterWalker=counterEntrance,counterWalkVelocity{};
static float counterWalkerHeading=Pi;
static unsigned counterTalkVisits=0;
static bool counterTalkNear=false;
static vec2 counterDisplayPosition(int display){
 const int column=display%counterStockSize;
 return {(column-2)*1.58f-(column<2?.50f:0.f),display<counterStockSize?(column==0?.71f:1.05f):(column==0?3.37f:3.03f)};
}
// The outer half of each striped landing belongs to the lift. The aisle
// side is shared with the corner shelves, which take precedence there.
static constexpr vec2 counterLanding(4.02f,2.44f);
static constexpr float counterLandingWidth=1.07f;
static bool onCounterLanding(){
 return fabsf(counterWalker.x)>counterLanding.x-counterLandingWidth*.5f&&fabsf(counterWalker.y-counterLanding.y)<.9f;
}
static int nearbyCounterDisplay(){
 if(onlineSeat!=1&&onCounterLanding()&&fabsf(counterWalker.x)>=counterLanding.x)return -1;
 if(glm::distance(counterWalker,vec2(counterClerk.x,counterClerk.z))<1.6f)return -1;
 float nearest=.94f*.94f;
 int selected=-1;
 for(int display=0;display<counterDisplayCount;++display){
  const vec2 gap=counterDisplayPosition(display)-counterWalker;
  const float distance=glm::dot(gap,gap);
  if(distance<nearest){nearest=distance;selected=display;}
 }
 return selected;
}
static bool byShopExit(){
 return onCounterLanding()&&nearbyCounterDisplay()<0;
}
static void moveInCounter(float& x,float& z,float dx,float dz,float radius){
 const auto fits=[&](vec2 p){
  if(p!=glm::clamp(p,counterRoomMin+vec2(radius),counterRoomMax-vec2(radius)))return false;
  const auto overlaps=[&](vec2 center,vec2 half){
   const vec2 gap=p-glm::clamp(p,center-half,center+half);
   return glm::dot(gap,gap)<radius*radius;
  };
  if(overlaps(counterDeskCenter,counterDeskHalfSize)||overlaps({counterClerk.x,-1.55f},{.38f,.30f}))return false;
  for(float rack:{-3.10f,2.42f})if(overlaps({rack,-3.45f},{1.07f,.45f}))return false;
  for(int display=0;display<counterDisplayCount;++display)
   if(overlaps(counterDisplayPosition(display),counterDisplayHalfSize))return false;
  return true;
 };
 if(dx!=0&&fits({x+dx,z}))x+=dx;
 if(dz!=0&&fits({x,z+dz}))z+=dz;
}
static Screen selfieParent=Screen::Play;
static int selfiePose=0;
static vec3 selfieEntryEye{},selfieEntryTarget{};
static const char* photoStatus=nullptr;
static float shutterAge=5.f,checkAge=5.f;
static CastleImpact lastCheck;
static int checkSeat=0;
static bool checkReady=false;
static int selectedDifficulty=0,previewDifficulty=0;
static RunPreset selectedPreset=RunPreset::Classic,previewPreset=RunPreset::Classic;
static Screen setupParent=Screen::Title;
static int starting=0,accent=0,best=0,focused=1;
static bool sound=true,touch=false,previewSoundtrack=false;
static int soundtrack=defaultSoundtrack;
static bool lineMusicActive=false;
static float screenAge=0,brassPulse=0,shopPulse=0;
static constexpr float draftImpact=.055f,draftTravel=.13f;
static constexpr float draftEntry(int slot){return .012f+slot*.045f;}
static bool competitive(Screen at){return at==Screen::Duel||at==Screen::CheckerBattle;}
static bool pairedControls(){return competitive(screen)||(screen==Screen::Play&&coopActive);}
static bool roomDraftControl=false,roomDraftDeferred=false;
static bool roomSettingsControl=false,roomSettingsLeave=false;
static Screen roomSettingsView=Screen::Play;
static int roomSettingsFocus=0,roomSettingsList=-1,roomSettingsTab=0;
static bool roomSettingsOpen(){return onlineMatch()&&roomSettingsView!=Screen::Play;}

static int displayedDraftRevision=-1;
static float roomDraftAge=0;
static bool roomDraftPending(){
 return onlineMatch()&&networkCoop&&screen==Screen::Play&&onlineDrafts[onlineSeat].pending&&
  (onlineSeat==0?g.hp:guestRook.hp)>0;
}
static bool roomDraftVisible(){return roomDraftPending()&&!roomDraftDeferred;}
static bool draftScreen(){return screen==Screen::Upgrade||screen==Screen::Promotion;}
// Block the start of a press, too. Releasing a jump over a newly dealt
// card must never confirm it, even if the player holds past the delay.
static constexpr float knightDraftDelay=.40f;
static bool knightDraftLocked(){
 if(!draftScreen()||applyingOnlineFrame)return false;
 const int seat=networkCoop?onlineSeat:coopActive?coopDraftSeat:0;
 if(seat<0||roles[seat]!=PieceRole::Knight)return false;
 return (roomDraftControl?roomDraftAge:screenAge)<knightDraftDelay;
}
static float pickedPulse=0,castleReadyPulse=0;
struct MinorReceipt {
 int rank=0;
 unsigned seen=0;
 int upgrade=-1;
 float left=0;
};
static std::array<MinorReceipt,2> minorReceipts{};
static constexpr float minorHold=2.75f;
static const char* pickedName=nullptr;
static int pickedEvolution=-1,pickedPath=0;
static int evolutionSlot=0,evolutionSeat=0,decisionIndex=-1;
static bool choosing(){return screen==Screen::Evolution||screen==Screen::Decision;}
static constexpr float choiceDelay=.32f;
static constexpr float evolutionHold=2.15f;
static int pickedIcon=0;
static float cardCueWait=0,captureCueWait=0,brassPartyAge=-1;
static unsigned brassPartySerial=0;
static constexpr float victoryLanding=1.04f,victoryResultsAt=2.60f,victoryCelebrationTime=3.16f;
static bool victoryFanfarePending=false;
static constexpr uint32_t brassPartySeen=1u<<31,introSeen=1u<<30;
static int runLogTab=0;
static int introPage=0;
static int receipt=-1,brassGained=0,workshopPage=0,awardPage=0;
static constexpr int shopSkinsButton=8,shopCodeButton=9;
static bool codeOpen=false;
static constexpr int awardsPerPage=7;
static float bossIntro=0,redrawPulse=0;
static bool redrawSuccess=false,selectBanish=false;
static float bankNotice=0;
static float hpPulse=0,xpPulse=0,sealPulse=0;
static int hpGain=0,xpGain=0;
static bool runIris=false;
static int ditherIndex=1;static constexpr int ditherCells[]={1,2,3,4,6,8};
struct Accent {unsigned rgb;const char* name;};
static constexpr Accent accents[]={
 {0xbc3545,"CARMINE"},{0x337382,"PETROL"},{0x957026,"OCHRE"},{0x67509c,"VIOLET"},
 {0x477546,"MOSS"},{0xba531f,"VERMILION"},{0x365fa8,"COBALT"},{0x983764,"MULBERRY"},
 {0x147f64,"JADE"},{0x626e80,"SLATE"}
};
static constexpr int accentCount=sizeof accents/sizeof accents[0];
static constexpr const char* names[]={"PNEUMATIC HAMMER","STEEL CHAIR","THROWING CARDS","STEEL YO-YO","RIVET GUN","ARC LANCE","BOMB"};
static int fw=960,fh=540;
static float bottomInsetPx=0;
static float uw=480,uh=270,accumulator=0,flashAge=10,landWait=0,menuTime=0;
static float guestFlashAge=10;
static bool keys[4]{},partnerKeys[4]{};
static bool dragging=false;
static vec2 stick{},anchor{};
static std::array<vec2,2> padTravel{};
static vec2 playMovement();
static CeilingRig rig,counterRig;
static Mesh mapMesh,actorsMesh,actorSprites,ui,rookOutline,bombSmoke;
static std::vector<uint32_t> uiIndices;
static size_t uiIndexedThrough=0;
static unsigned drawnGeneration=0,drawnDamageRevision=0;
static constexpr int smokeBuffer=6,architectureBuffer=7,worldBuffers=8;
static GLuint prog,mapProgram,dungeonProgram,buffers[worldBuffers],vertexArrays[worldBuffers],uiElements[2];
static bool graphUploadNeeded=true,renderRequested=true,worldUploadNeeded=true;
static void clearCloudForm(){
 for(auto& text:cloudFields){std::fill(text.begin(),text.end(),'\0');text.clear();}
 cloudForm=cloudField=0;
}
static void setCloudStatus(int status,int link,bool backup){
 cloudStatus=std::clamp(status,0,15);cloudLinked=link!=0;cloudLegacy=link==2;cloudBackup=backup;
 if((cloudStatus==2||cloudStatus==4)&&cloudLinked&&!cloudLegacy&&cloudForm){
  clearCloudForm();focused=cloudStatus==4?4:3;
 }
 renderRequested=true;
}
static void submitCloudForm(){
 if(cloudStatus==1||!cloudForm)return;
 if(cloudFields[0].size()<3){cloudStatus=10;cloudField=0;}
 else if(cloudFields[1].size()<4){cloudStatus=14;cloudField=1;}
 else if(cloudForm==1&&cloudFields[1]!=cloudFields[2]){cloudStatus=15;cloudField=2;}
 else cloudStatus=0;
 if(cloudStatus){renderRequested=true;return;}
 cloudAction(cloudForm);
 if(cloudForm)cloudField=1;
 for(auto at:{1,2}){std::fill(cloudFields[at].begin(),cloudFields[at].end(),'\0');cloudFields[at].clear();}
}
static bool cloudFormKey(char key,bool down,bool repeat){
 if(screen!=Screen::Cloud||!cloudForm)return false;
 if(!down||cloudStatus==1)return true;
 const int size=cloudForm==1?3:2;
 if(key==27){clearCloudForm();cloudStatus=0;focused=0;}
 else if(key=='\t')cloudField=(cloudField+1)%size;
 else if(key=='\r'&&!repeat){
  if(cloudField+1<size)++cloudField;
  else submitCloudForm();
 }else if(key=='\b'){
  if(!cloudFields[cloudField].empty())cloudFields[cloudField].pop_back();
 }else if(!repeat){
  const bool valid=cloudField==0?cloudNameChar(key):key>='0'&&key<='9';
  auto& value=cloudFields[cloudField];
  if(valid&&value.size()<(cloudField==0?20u:12u))value+=key;
 }
 renderRequested=true;
 return true;
}
static int displayedTheme=-1;
static GLint sceneThemeEye,mapThemeEye,dungeonThemeEye;
static vec3 currentThemeEye(0);
static int activeLighting=-1,activeAccent=-1,activeDither=-1,activeAccessibility=-1,activeDark=-1;
static GLint uEye,uVP,uAccent,uDither,uDark,uSelfieDepthMode,mapDark,dungeonDark;
static GLint mapWave,dungeonWave;
static GLint mapVP,mapAccent,mapDither,dungeonVP,dungeonAccent,dungeonDither,dungeonAccessibility,cardInstanced;
static GLuint cardVao[4],cardVertices,cardData[4];
static std::array<glm::vec4,P> cardOffsets[4];
static std::array<int,4> activeCards{};
static void initCards();
static void drawCards(bool upload);
static void toggleGraph(){
 perf.enabled=!perf.enabled;
 perf.count=perf.next=0;
 perf.refresh=0;
 graphUploadNeeded=true;
}
struct Button{float x,y,w,h;int id;};
static constexpr float sliderMargin=6.f;
static std::vector<Button> buttons;
static int hovered=-1, pointerPress=-1, keyPress=-1;
// The window only changes the meaning of a second press. Never queue a dash.
enum class DashTap { Dash, Throw };
struct BombDashTap {
 float remaining=0;
 DashTap press(bool bombReady){
  if(remaining>0&&bombReady){remaining=0;return DashTap::Throw;}
  remaining=bombReady?.30f:0.f;
  return DashTap::Dash;
 }
 void advance(float dt){remaining=std::max(0.f,remaining-dt);}
};
static BombDashTap bombDashTap,partnerBombDashTap;
// The end of the double-tap window overlaps the first buffered jump frames.
static bool hopQueueOpen(bool guest){
 const auto& hop=networkCoop&&roomPartnerVisualReady?roomLocalHop:guest?guestBuild.hop:knightHop;
 return roles[guest]==PieceRole::Knight&&hop.air>0&&hop.air<=KnightHop::early;
}
static float lastBombTap=-10;
static vec2 lastBombTapAt{};
static float touchBombWindow=0,touchTauntWait=0;
static vec2 titleRookCenter{},titleRookRadius{};
static bool multiTouchTap=false;
static bool sliderChanged=false;
static void finishSliderDrag(){
 if(sliderChanged){savePrefs(false);sliderChanged=false;}
}

static void stopHeldDance();
static void clearInput(bool keepDance=false){
 if(!keepDance){
  if(!applyingOnlineFrame&&(danceLatched||danceTime[onlineSeat==1?1:0]>0))stopHeldDance();
  danceLatched=false;
 }
 tauntKeyAge=tauntPointerAge=-1;lastTauntTap={};finishSliderDrag();lastBombTap=-10;bombDashTap=partnerBombDashTap={};touchBombWindow=touchTauntWait=0;multiTouchTap=false;renderRequested=true;hovered=pointerPress=keyPress=-1;std::fill(keys,keys+4,false);std::fill(partnerKeys,partnerKeys+4,false);partnerMove=partnerStick={};partnerDash=false;matchInputs={};padTravel={};stick={};mouseAim={};dragging=false;roomLocalTouch={};roomLocalDirections={};}
#include "adaptive_music.hpp"
static void refreshSoundtrack(bool focusedWindow=true){
 if(screen==Screen::Play&&(danceTime[0]>0||danceTime[1]>0)){
  setSoundtrack(danceTrack,focusedWindow&&sound);
  return;
 }
 if(brassPartyAge>=0){
  setSoundtrack(brassPartyTrack,focusedWindow&&sound&&soundtrack>0);
  return;
 }
 if(debt.active&&(screen==Screen::Play||screen==Screen::Paused)){
  const auto& boss=units[kingSlot];
  setSoundtrack(kwietekTrack,focusedWindow&&sound&&soundtrack>0&&screen==Screen::Play&&boss.wait<=0&&boss.hp>0);
  return;
 }
 bool playing=blackSunActive||(screen==Screen::WhiteOffer&&freezeMusic)||screen==Screen::Play||screen==Screen::Puzzle||screen==Screen::Upgrade||
              screen==Screen::Promotion||(screen==Screen::Settings&&previewSoundtrack);
 bool lineScreen=screen==Screen::Play||screen==Screen::Paused;
 bool shop=soundtrack>0&&(screen==Screen::Counter||screen==Screen::Workshop||screen==Screen::Skins||
     screen==Screen::Awards||screen==Screen::RunLog);
 playing|=shop;
 int track=shop?shopTrack:lineScreen&&lineMusicActive&&lineMusicAvailable()?lineTrack:soundtrack;
 setSoundtrack(track,focusedWindow&&sound&&playing&&track>0);
}
static bool adjustSlider(int id,int value){
 if(id==fovSetting){
  const int previous=cameraFov.offset;
  cameraFov.set(value);
  if(previous==cameraFov.offset)return false;
  resetHit();
  worldUploadNeeded=renderRequested=true;
  return true;
 }
 const int channel=id-volumeSetting;
 const int percent=std::clamp(value,0,100);
 if(volumePercent(channel)==percent)return false;
 loadVolume(channel,percent);
#ifdef __EMSCRIPTEN__
 applyWebVolumes();
#endif
 if(channel!=EffectsVolume&&!previewSoundtrack&&sound&&soundtrack>0){
  previewSoundtrack=true;
  refreshSoundtrack();
 }
 renderRequested=true;
 return true;
}
struct RoomSettingsScope {
 Screen actual=screen,parent=settingsParent;
 int previousFocus=focused,previousList=settingsList,previousTab=settingsTab;
 RoomSettingsScope(){
  roomSettingsControl=true;screen=roomSettingsView;settingsParent=Screen::Play;
  focused=roomSettingsFocus;settingsList=roomSettingsList;settingsTab=roomSettingsTab;
 }
 ~RoomSettingsScope(){
  roomSettingsView=screen;roomSettingsFocus=focused;roomSettingsList=settingsList;roomSettingsTab=settingsTab;
  roomSettingsControl=false;screen=actual;settingsParent=parent;
  focused=previousFocus;settingsList=previousList;settingsTab=previousTab;
  if(roomSettingsLeave){roomSettingsLeave=false;closeRoom();}
  else if(roomSettingsView==Screen::Play)refreshSoundtrack();
 }
};
#include "team_trade.hpp"
// Relics are filtered by each fighter's inventory. Keep both hands stable
// while the other player chooses, including the waiting player's preview.
static std::array<std::array<int,3>,2> royalHands{};
static int royalSeat(){return networkCoop?onlineSeat:coopDraftSeat;}
static void dealRoyalHands(){
 coopDraftSeat=0;onlineRoyalPicked=0;
 for(int seat=0;seat<(coopActive?2:1);++seat){
  GuestFighter fighter(seat==1);
  for(int slot=0;slot<3;++slot)royalHands[seat][slot]=relicOffer(court.seed,slot);
 }
 openTeamTrade();
}
static void prepareUnlockReview();
static void show(Screen next,int focus=0){
 codeOpen=false;
 if(next==Screen::Title)std::fill_n(encounters,balance::EnemyStatCount,Encounter{});
 if(next==Screen::Settings&&focus==0)focus=firstSetting();
 if(roomSettingsControl){
  screen=next;focused=focus;settingsList=-1;previewSoundtrack=false;
  hovered=pointerPress=keyPress=-1;renderRequested=true;return;
 }
 balance::transition(next);
 if((next==Screen::Over||next==Screen::Victory)&&screen!=Screen::Index)prepareUnlockReview();
 if(next==Screen::Promotion)dealRoyalHands();
 if(next==Screen::Counter&&screen!=Screen::Counter&&screen!=Screen::Surf){
  counterWalker=counterEntrance;counterTalkVisits=0;counterTalkNear=false;
  counterWalkVelocity={};counterWalkerHeading=Pi;focus=-1;
  counterRig={};counterRig.body=counterWalker+vec2(0,2.38f);
  counterRig.aim={counterWalker.x,.65f,counterWalker.y-.9f};
 }
 const auto photoScreen=[](Screen view){return view==Screen::Play||view==Screen::Paused||view==Screen::Selfie||view==Screen::DungeonMap;};
 const bool keepDance=danceLatched&&!onlineMatch()&&photoScreen(screen)&&photoScreen(next);
 if(!keepDance)danceTime={};
 tauntTime={};worldUploadNeeded=true;screen=next;selectBanish=false;screenAge=0;shopPulse=redrawPulse=0;focused=focus;
 settingsList=-1;previewSoundtrack=false;buttons.clear();clearInput(keepDance);accumulator=0;
 if(next==Screen::Play){
  const auto* objective=overdueObjective();
  lineMusicActive=hasWaypoint()||(objective&&guideClock(objective->age)>=guideLineDelay);
 }else if(next!=Screen::Paused)lineMusicActive=false;
 refreshSoundtrack();
}
static void startSetup(bool replay=false){
 setupStep=0;setupReplay=replay;
 if(!replay)saveSetupState(false);
 show(Screen::Settings,setupNext);
}
static Bytes savedRun;
static float saveClock=0;
static bool saveError=false;
#include "social.hpp"

static bool cloudCanApply(){
 return !saveError&&!setupReplay&&(screen==Screen::Title||(screen==Screen::Cloud&&settingsParent==Screen::Title));
}
static bool cloudChecking=false;
static std::chrono::steady_clock::time_point cloudPlayUntil{};
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__) && !defined(ROOK_BENCH)
static FILE* frameLog=nullptr;
static FrameCost frameCost{};
static float saveDelay=0;
#endif
#include "profile.hpp"
#include "balance_client.hpp"
#include "achievements.hpp"
#include "roster.hpp"
#include "black_dialogue.hpp"
#include "skins.hpp"
#include "sandbox.hpp"
#include "incident.hpp"
static int cardFirst[weaponStyleCount*6],cardCount[weaponStyleCount*6];
static Bytes readSlot();
static bool writeSlot(const Bytes&,const Bytes&);
#ifdef _WIN32
static bool submitSave(const Bytes& expected,Bytes data);
#endif
static Bytes loadedRecord;
static void loadSlot(){
 resetFieldNotes();
 loadedRecord=readSlot();
 decodeProfile(loadedRecord,profile,savedRun);
 if(!pieceUnlocked(profile,chosenRole))chosenRole=PieceRole::Rook;
 spoolUnlocked=ownedStock(YoYoStock);
}
static bool storeProfile(Profile next,const Bytes& run){
 Bytes record=encodeProfile(next,run);
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__) && !defined(ROOK_BENCH)
 auto started=frameLog?std::chrono::steady_clock::now():std::chrono::steady_clock::time_point{};
#endif
 saveError=!writeSlot(loadedRecord,record);
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__) && !defined(ROOK_BENCH)
 if(frameLog)saveDelay+=std::chrono::duration<float,std::milli>(std::chrono::steady_clock::now()-started).count();
#endif
 if(saveError)return false;
 loadedRecord=std::move(record);profile=next;
#ifndef __EMSCRIPTEN__
 nativeCloudChanged();
#endif
 spoolUnlocked=ownedStock(YoYoStock);
 return true;
}
static bool buyStock(int id){
 if(id<0||id>=StockCount||ownedStock(id)||profile.brass<stockItems[id].cost)return false;
 Profile next=profile;next.brass-=stockItems[id].cost;next.stock|=1<<id;
 if(isKit(id))next.kit=id;
 return storeProfile(next,savedRun);
}
// A transient storage failure keeps the current run and its earned brass
// together in memory. The next checkpoint, purchase, or restart can flush it.
static void recordProgress(Profile next,Bytes run,bool immediate=false){
#ifdef _WIN32
 if(!immediate&&submitSave(loadedRecord,encodeProfile(next,run))){
  profile=next;savedRun=std::move(run);return;
 }
#endif
 if(!storeProfile(next,run))profile=next;
 savedRun=std::move(run);
}
static void finishIncident(bool won){
 Profile next=profile;
 if(challengeRules){
  if(challengeSettled)return;
  challengeSettled=true;
  if(!won)return;
  challengePaid=std::min(brassLimit-next.brass,challengePrize(challengeRules));
  next.brass+=challengePaid;
 }else scoreIncident(next.journal,won);
 // Keep the campaign checkpoint and its already-claimed brass intact.
 recordProgress(next,savedRun,true);
 spoolUnlocked=currentIncident().slot==SpoolSlot;
}
static void saveProgress(Bytes run,bool immediate=false){
 Profile next=bankBrass(profile,runBrass());
 creditRunProgress(next.lifetime,runProgress(g,court.floor,runWon));
 if(run.empty())finishLifetimeRun(next.lifetime);
 bankEncounters(next);
 recordProgress(next,std::move(run),immediate);
 clearEncounters();
}
static bool buyRedraw(){
 if(screen!=Screen::Upgrade)return false;
 if(inIncident())return false;
 if(sandboxRun||coopActive){draft();return true;}
 Profile next=bankBrass(profile,runBrass());
 if(next.brass<redrawBrass)return false;
 std::array<int,3> oldHand,oldPrevious;
 std::copy_n(offers,3,oldHand.begin());std::copy_n(previousOffers,3,oldPrevious.begin());
 unsigned oldRng=rng;
 draft();
 bool changed=!std::is_permutation(offers,offers+3,oldHand.begin());
 if(changed){
  next.brass-=redrawBrass;
  creditRunProgress(next.lifetime,runProgress(g,court.floor,runWon));
  Bytes run=captureRun();
  bankEncounters(next);
  if(storeProfile(next,run)){clearEncounters();savedRun=std::move(run);return true;}
 }
 rng=oldRng;std::copy(oldHand.begin(),oldHand.end(),offers);
 std::copy(oldPrevious.begin(),oldPrevious.end(),previousOffers);
 return false;
}
static void checkpoint(bool immediate=false){
 if(sandboxRun||coopActive||g.hp<=0||!(screen==Screen::Play||screen==Screen::Paused||screen==Screen::Loadout||screen==Screen::Selfie||screen==Screen::DungeonMap||screen==Screen::Promotion||screen==Screen::Victory||screen==Screen::Upgrade||screen==Screen::Puzzle||screen==Screen::Counter||(screen==Screen::Surf&&g.mode==counterMode)||screen==Screen::WhiteOffer||choosing()||(screen==Screen::Index&&indexParent==Screen::Paused)||(screen==Screen::Settings&&settingsParent==Screen::Paused)))return;
 saveProgress(captureRun(),immediate);saveClock=0;
}
static void checkBlackMention(){
 const auto mention=blackDialogue::exchange.page().mention;
 bool changed=false;
 if(mention==blackDialogue::White||mention==blackDialogue::Albino)
  changed=unlockAward(mention==blackDialogue::White?ComplexFeelings:PainfulMemories);
 if(night.campaign){
  auto& clues=profile.black.clues;
  const auto before=clues;
  if(mention==blackDialogue::White)clues|=Witness;
  if(mention==blackDialogue::Identity)clues|=Named;
  if(mention==blackDialogue::Message)clues|=Transmission;
  changed|=before!=clues;
 }
 if(changed)checkpoint(true);
}
static void restoreStoryMilestones(){
 auto& clues=profile.black.clues;
 if(unlockedAward(ComplexFeelings))clues|=Witness;
 if(unlockedAward(PuzzleMate))clues|=Judgement;
 if(unlockedAward(RegisterEnding)||unlockedAward(ShiftEnding))clues|=RegisterFound;
 if(unlockedAward(LiftEnding)||unlockedAward(ShiftEnding))clues|=PowerFound;
 if(whiteDeal!=WhiteDeal::None)clues|=Proved|Signed;
}
// White answers through a cell intercom. The reply is carried back to Black
// on a later visit. Missing pieces appear as faults on the camera readout.
static constexpr unsigned operatorKeys=Named|Signed|Judgement|RegisterFound|PowerFound|Transmission;
static const char* cellMessage(){
 const auto clues=profile.black.clues;
 if(!night.campaign||!(clues&Witness))return "IT FOLLOWS THE LENS";
 if(night.transmitted)return "CAM 00 / RECORDING";
 if(boothOpen())return "CAM 00 / SERVICE DOOR OPEN";
 if(!(clues&Transmission))return "WHITE / TELL BLACK I SAID HI.";
 if(!(clues&Named))return "VOICE ID / ASK HIM WHO HE IS";
 if(!(clues&Signed))return "CONTRACT / SIGNATURE MISSING";
 if(!(clues&Judgement))return "ARBITER / CHECKMATE REQUIRED";
 if(!(clues&RegisterFound))return "ARCHIVE / REGISTER INCOMPLETE";
 if(!(clues&PowerFound))return "SUBBASEMENT / NO RESERVE POWER";
 return "CAM 00 / SIGNAL LOST";
}
static bool blackMateAvailable(){
 const auto& talk=blackDialogue::exchange;
 return barePiecesMode&&!talk.locked&&!talk.closing;
}
static bool blackCanAsk(int id){
 auto& talk=blackDialogue::exchange;
 if(!talk.available())return false;
 if(id==blackIdentity)return !(night.talks.heard&IdentityTopic);
 return id==blackTalk&&!talk.locked;
}
static void speakToBlack(){
 auto& talk=blackDialogue::exchange;
 talk={};
 if(sandboxRun&&night.refused&&!court.defeated){
  talk.locked=true;talk.say(RefusalTopic,blackDialogue::refusal);
 }else if(night.campaign){
  auto& record=profile.black;
  if(court.defeated)record.clues|=Proved;
  talk.locked=!(record.clues&Proved);
  if(talk.locked){
   talk.say(RefusalTopic,blackDialogue::refusal);
   night.refused=1;
  }else if(night.refused){
   night.refused=0;
  }else if((record.clues&WhiteHeard)&&!(record.clues&Transmission))talk.say(ReplyTopic,blackDialogue::reply);
  else if(!night.met&&record.lastDeal&&record.result&&night.talks.take(HistoryTopic)){
   talk.welcome={whiteOptions[record.lastDeal-1].name,
    record.result==2?"YOU WON. I REMEMBER.":"THAT DIDN'T END WELL, DID IT?",3.2f};
  }
  if(!night.met&&record.visits<255)++record.visits;
  night.met=1;
 }
 freezeMusic=sound&&soundtrack&&!lineMusicActive&&danceTime[0]<=0&&danceTime[1]<=0;
 show(Screen::WhiteOffer,talk.locked?whiteLeave:0);
 if(sound)playClip(WhiteFreezeCue,.98f);
 if(night.campaign)checkpoint(true);
}
static void irisCut(void (*cut)(),float duration);
static void leaveCoop();
static void leaveSandbox();
#include "arbiter.hpp"
#include "ending.hpp"
static bool crowning(){
 return screen==Screen::Victory&&!accessibilityMode&&victoryClock()>=0&&victoryClock()<victoryResultsAt;
}
#include "unlock_review.hpp"
static void resumeRun(){
 if(!unpack(savedRun,true))return;
 selectedPreset=runPreset;selectedDifficulty=runDifficulty;
 if(!profile.rosterAtStart){
  if(!pieceUnlocked(profile,roles[0]))profile.legacyRole=uint8_t(roles[0]);
  profile.rosterAtStart=pieceMask(profile);
 }
 chosenRole=roles[0];
 if(night.campaign)restoreStoryMilestones();
 checkAge=5;
 resetFieldNotes();
 if(g.mode!=7)balance::startRun(true,runWon);
 resetEnemyDoors();
 dodgeLesson={};upgradeFit=guestUpgradeFit={};rig.reset();flashAge=10;landWait=saveClock=0;
 minorReceipts={};hpPulse=xpPulse=sealPulse=captureCueWait=0;
 if(g.mode==6)openArbiter();
 else if(g.mode==7)show(Screen::Victory,1);
 else if(g.mode==counterMode){show(Screen::Counter);}
 else {runIris=g.mode==1;show(g.mode==2?Screen::Upgrade:g.mode==5?Screen::Promotion:Screen::Play);}
}
static void startDuel(){duel={};matchAccumulator=0;show(Screen::Duel);}
static void startCheckerBattle(){checkerBattle={};matchAccumulator=0;show(Screen::CheckerBattle);}
static float irisElapsed=0,irisDuration=0;
static void (*irisMidpoint)()=nullptr;
static void irisCut(void (*cut)(),float duration=.22f){
 irisMidpoint=cut;irisElapsed=0;irisDuration=duration;renderRequested=true;clearInput();
 if(sound&&duration>=.20f)playClip(IrisSlide,.63f);
}
static void enterRoomMenu(){
 roomStatus=RoomIdle;roomCode=0;hostCode=-1;joinCode=joinDigits=0;enteringCode=editingHostCode=false;show(Screen::Rooms);
}
static void beginRun(){
 if(!sandboxRun&&!coopActive&&!pieceUnlocked(profile,chosenRole)){openRoster();return;}
 balance::close(sandboxRun?"suspend":"leave");
 if(!sandboxRun&&!coopActive&&!(profile.awards&introSeen)){
  introPage=0;show(Screen::Intro);
  if(sound)playClip(Reel,.46f);
  return;
 }
 checkAge=5;cardCueWait=pickedPulse=castleReadyPulse=0;
 dodgeLesson={};upgradeFit=guestUpgradeFit={};
 if(inPractice())startPractice();
 else if(inIncident())startIncident();
 else{
  start(starting,onlineMatch()?onlineSeed:runSeed(),selectedDifficulty,
        sandboxRun||onlineMatch()?RunPreset::Classic:selectedPreset);
  if(!onlineMatch())roles={localRole(),localRole()};
 }
 if(!onlineMatch()&&!inIncident()&&!inPractice()){
  applyStartingStock();
  if(coopActive){GuestFighter fighter;applyStartingStock();}
  else if(!sandboxRun&&runPreset!=RunPreset::Brutal)applyHeirloom(profile);
 }
 if(networkCoop)restoreRoomWorkshop();
 resetFieldNotes();
 balance::startRun(false);
 if(coopActive&&!onlineMatch())coopSkins={equippedRook(),1};
 if(!sandboxRun&&!coopActive){
  runUnlocks={};
  restoreStoryMilestones();
  night.campaign=1;night.tape=profile.black.lost;
  if(profile.black.clues&Witness){night.cellFlags=Signal;placeLandmarks();}
  Profile next=profile;next.claimed=0;
  next.rosterAtStart=pieceMask(next);
  startLifetimeRun(next.lifetime);
  recordProgress(next,captureRun());
 }
 minorReceipts={};hpPulse=xpPulse=sealPulse=captureCueWait=0;
 flashAge=guestFlashAge=10;landWait=saveClock=0;runIris=true;rig.reset();show(Screen::Play);
}
static void openRunSetup(){
 if(screen!=Screen::Multiplayer&&!pieceUnlocked(profile,chosenRole)){openRoster();return;}
 setupParent=screen;previewPreset=selectedPreset;
 show(Screen::RunSetup,3);
}
static void leaveCoop(){
 if(onlineMatch()){closeRoom();return;}
 coopActive=false;show(Screen::Multiplayer);
}
static void leaveSandbox(){
 if(inIncident())spoolUnlocked=ownedStock(YoYoStock);
 clearEncounters();
 const int lesson=practicePage;
 editingChallenge=false;challengeRules=0;
 incidentPage=practicePage=-1;featuredKind=0;sandboxRun=false;sandboxInvincible=false;
 if(lesson>=0){
  debt={};indexParent=Screen::Title;indexTab=3;indexPage=lesson;tapePlayer={};
  show(Screen::Index,5);
 }else show(Screen::Title,1);
}
static int trailerTake=0;
static void pauseRun(){if(screen==Screen::Play&&!trailerTake){pauseGame();show(Screen::Paused);if(sound)playClip(MenuOpenCue,.55f);checkpoint();}}
static bool canOpenDungeonMap(){
 return !onlineMatch()&&!debt.active&&!trailerTake&&(screen==Screen::Play||screen==Screen::Paused);
}
static void openDungeonMap(){
 if(!canOpenDungeonMap())return;
 mapParent=screen;mapPointerHeld=false;
 dungeon.updateFlow(g.x,g.z);
 mapCursor=hasWaypoint()?waypointCell:dungeon.source;
 if(screen==Screen::Play)pauseGame();
 show(Screen::DungeonMap,-1);
 if(sound)playClip(Fan,.39f);
}
static void closeDungeonMap(){
 if(mapParent==Screen::Play)pauseGame();
 show(mapParent);
}
static void openSelfie(){
 selfieParent=screen;
 selfieEntryEye=rig.lens();
 selfieEntryTarget=rig.lookTarget(float(fw)/fh,rig.lookPull);
 if(screen==Screen::Play)pauseRun();
 photoStatus=nullptr;shutterAge=5;show(Screen::Selfie);
 if(sound)playClip(Reel,.28f);
}
static void leaveSelfie(){
 if(selfieParent==Screen::Play){pauseGame();show(Screen::Play);}
 else show(Screen::Paused,3);
}
static void takeSelfie(){
 screenAge=std::max(screenAge,1.3f);
 drawSelfieScene(screenAge,selfiePose);
 photoStatus=exportPhoto();shutterAge=0;
 if(sound)playClip(Shutter,.74f);
}
static void cycleStarter(int direction,int& choice=starting){
 do{choice=(choice+weaponKinds+direction)%weaponKinds;}
 while(choice==SpoolSlot&&!spoolUnlocked);
}
static void castle(vec2 direction){
 if(debt.active&&units[kingSlot].wait>0)return;
 if(!launchCastle(direction))return;
 worldUploadNeeded=true;
 if(activeRole()==PieceRole::Rook){
  emitBurst(BurstKind::Dust,g.x,.08f,g.z,-castleDirection);
  if(sound)playClip(CastleCue,.75f);
 }
 if(unlockAward(FirstCastle))checkpoint();
}
static int settingsChoices(int id){
 if(id==lightingSetting)return std::size(lightingNames);
 if(id==0)return accentCount;
 if(id==2)return std::size(ditherCells);
 if(id==4)return soundtrackCount+1;
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)
 if(id==5||id==6)return 2;
#endif
 return 0;
}
static int settingsValue(int id){
 if(id==0)return accent;
 if(id==2)return ditherIndex;
 if(id==4)return soundtrack;
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)
 if(id==5)return !frameSync;
 if(id==6)return !borderless;
#endif
 return 0;
}
static void openSettingsList(int id){
 settingsList=id;
 clearInput();focused=settingsItem+settingsValue(id);
}
static void closeSettingsList(){
 focused=settingsList;settingsList=-1;clearInput();
}
static void chooseSettingsValue(int choice){
 int id=settingsList;
 if(choice<0||choice>=settingsChoices(id))return;
 if(id==lightingSetting){
  if(choice==settingsChoices(id)-1){closeSettingsList();return;}
  lightingFlags^=1<<choice;
  focused=settingsItem+choice;
  resetHit();worldUploadNeeded=renderRequested=true;
  savePrefs(false);
  return;
 }
 bool changed=choice!=settingsValue(id);
 closeSettingsList();
 if(id==4){
  if(choice==soundtrackCount){chooseLineMusic();return;}
  soundtrack=choice;previewSoundtrack=true;refreshSoundtrack();
  if(changed)savePrefs();
  return;
 }
 if(!changed)return;
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)
 if(id==5)frameSync=choice==0;
 if(id==6){borderless=choice==0;return;}
#endif
 if(id==0){accent=choice;resetHit();}
 if(id==2){ditherIndex=choice;resetHit();}
 savePrefs();
}
static bool coopChoiceScreen(){return coopActive&&(screen==Screen::Upgrade||screen==Screen::Promotion);}
static void buyCoopCounterItem(int seat,int item,int shelf){
 GuestFighter fighter(seat==1);
 if(buyCounterItem(item,shelf)&&sound)playClip(MintCashCue,.68f);
 renderRequested=worldUploadNeeded=true;
}
static bool onlineRoyalReady(){
 return networkCoop&&onlineSeat>=0&&(onlineRoyalPicked&(1u<<onlineSeat))==0;
}
static void chooseOnlineDraft(int seat,int code,int revision){
 if(!networkCoop||screen!=Screen::Play||seat<0||seat>1)return;
 auto& current=onlineDrafts[seat];
 if(!current.pending||current.revision!=revision)return;
 GuestFighter fighter(seat==1);
 if(g.hp<=0)return;
 if(code==3){balance::decision(1,-1);draft();balance::offer(false);++current.revision;return;}
 if(code>=4&&code<=6){
  const int slot=code-4;
  if(offers[slot]<0||offers[slot]==Recovery||banishesLeft()==0)return;
  balance::decision(2,offers[slot]);banishedUpgrades.set(offers[slot]);draft(slot);balance::offer(false);++current.revision;return;
 }
 if(code<0||code>=3||offers[code]<0)return;
 const bool hadBankShot=bankShotUnlocked();
 const int chosen=offers[code];
 g.mode=2;pick(code);
 if(g.mode==1){
  balance::decision(0,offers[code]);current.pending=false;
  if(onlineSeat==seat){
   pickedName=catalog[chosen].title;pickedIcon=chosen;pickedEvolution=-1;pickedPulse=1.02f;
   if(!hadBankShot&&bankShotUnlocked())bankNotice=1.6f;
   if(sound)playClip(DraftLockCue,.80f);
  }
 }else g.mode=1;
}
static void chooseOnlineRoyal(int seat,int id){
 if(!networkCoop||screen!=Screen::Promotion||id<0||id>=3||(onlineRoyalPicked&(1u<<seat)))return;
 {
  GuestFighter fighter(seat==1);
  int relic=royalHands[seat][id];balance::decision(0,128+relic);applyRoyalRelic(relic);
  if(seat==onlineSeat){pickedName=relics[relic].name;pickedIcon=UpgradeCount+relic;pickedEvolution=-1;pickedPulse=1.02f;}
 }
 if(teamTrade.open()){
  // A relic locks both inventories. Discard approvals and any input still
  // pressed on the disappearing offer before the other seat can confirm.
  teamTrade.accepted=0;
  if(focused>=3)focused=0;
  if(hovered>=3)hovered=-1;
  if(pointerPress>=3)pointerPress=-1;
  if(keyPress>=3)keyPress=-1;
 }
 onlineRoyalPicked|=1u<<seat;renderRequested=true;
 if(sound&&onlineSeat==seat)playClip(DraftLockCue,.80f);
 if(onlineRoyalPicked==3)irisCut([]{
  leaveRoyalDraft();
  if(g.mode==counterMode){show(Screen::Counter);}
  else{castleReadyPulse=0;rig.reset();flashAge=10;runIris=false;show(Screen::Play);}
 });
}
static bool startTaunt(int seat,bool alive,bool dance){
 auto& remaining=tauntTime[seat];
 if(!alive||danceTime[seat]>0)return false;
 if(dance){
  remaining=0;danceTime[seat]=danceTauntLength;
  worldUploadNeeded=renderRequested=true;
  refreshSoundtrack();
  return true;
 }
 if(remaining>0)return false;
 remaining=tauntLength;
 worldUploadNeeded=renderRequested=true;
 if(sound){
  const vec2 at=seat&&!guestFighterActive?partnerPosition():vec2(g.x,g.z);
  playClip(ClownHornCue,.65f/(1.f+.09f*glm::distance(at,cameraRook())));
 }
 return true;
}
static void departCounter(Route destination){
 advanceFloor(destination);
 if(court.floor>=6)unlockAward(DeepCourt);
 if(runWon&&court.floor>=15)unlockAward(EndlessWatch);
 castleReadyPulse=0;rig.reset();flashAge=10;runIris=false;show(Screen::Play);checkpoint(true);
}
#include "surf.hpp"
static spillway::Run surfRun;
static Screen surfParent=Screen::Title;
// A scale model lives on the free end of the shop counter. Its action
// must stay outside the stock range, including the second row.
static constexpr int surfAction=counterBuyAction+counterDisplayCount;
static constexpr vec2 surfModel(-2.41f,-.89f);
static bool nearSurf(){
 return screen==Screen::Counter&&!coopActive&&activeRole()==PieceRole::Knight&&
        nearbyCounterDisplay()<0&&glm::distance(counterWalker,surfModel)<1.12f;
}
static void enterSurf(){
 surfParent=screen;
 if(screen==Screen::Play||screen==Screen::Counter)checkpoint(true);
 counterWalkVelocity={};
 surfRun.reset();show(Screen::Surf,-1);
 if(sound)playClip(DoorLift,.46f);
}
static void paySpillway(){
 // The console course is practice. Only the shop miniature pays out.
 if(surfParent!=Screen::Counter||g.mode!=counterMode||(discoveries.opened&spillwayPaid))return;
 const int before=marks;
 earnMarks(50);
 surfRun.reward=marks-before;
 discoveries.opened|=spillwayPaid;
 checkpoint(true);
}
static constexpr int evolutionAction=150;
static void selectForm(int path){
 if(path<1||path>2)return;
 const int slot=evolutionSlot;
 {
  GuestFighter fighter(evolutionSeat==1);
  if(!mastery.ready(slot)||!rankOf(weaponUpgradeIds[slot]))return;
  mastery.form[slot]=uint8_t(path);
  pickedIcon=weaponUpgradeIds[slot];pickedName=formName(slot,path);
  pickedEvolution=slot;pickedPath=path;pickedPulse=1.6f;
  emitBurst(BurstKind::Check,g.x,.61f,g.z);
 }
 if(sound)playClip(EvolveCue,.72f);
 show(Screen::Play);checkpoint(true);
}
static bool offerEvolution(){
 if((g.hp<=0&&(!coopActive||guestRook.hp<=0))||g.mode!=1||trailerTake||court.arrival>0||bossIntro>0||debt.active||inIncident())return false;
 // A local, deferred draft is not shared state. Both peers must pause on the same frame.
 if(networkCoop&&((onlineDrafts[0].pending&&g.hp>0)||(onlineDrafts[1].pending&&guestRook.hp>0)))return false;
 for(int seat=0;seat<=int(coopActive);seat++){
  int slot=0;
  {
   GuestFighter fighter(seat==1);
   if(g.hp<=0)continue;
   while(slot<weaponKinds&&(!mastery.ready(slot)||!rankOf(weaponUpgradeIds[slot])))++slot;
  }
  if(slot==weaponKinds)continue;
  evolutionSlot=slot;evolutionSeat=seat;
  show(Screen::Evolution);checkpoint(true);
  if(sound)playClip(Reel,.55f);
  return true;
 }
 return false;
}
static void resolveDecision(int id){
 const int i=decisionIndex;
 if(id==2||i<0||landmarkAt(1.48f)!=i||landmarkUsed(i)||g.hp<=0){show(Screen::Play);return;}
 if(id<0||id>1)return;
 if(landmarks[i].kind==FoundrySwitch){
  consequences.power=id?PowerMode::Overdrive:PowerMode::Cut;
  consequences.changedAt=g.clock;
 }else if(landmarks[i].kind==LostRecording&&!night.played&&night.tape.floor){
  if(!id){
   if(!startRecordingFight(landmarks[i].center)){show(Screen::Play);return;}
  }else{
   night.played=1;night.weapon=night.tape.primary;
   consequences.ally=1;consequences.at=vec2(g.x,g.z);
  }
 }else return;
 usedLandmarks|=1u<<i;finishLesson(FindLesson);
 emitBurst(BurstKind::Check,g.x,.4f,g.z);
 if(sound){
  const int cue=landmarks[i].kind==FoundrySwitch?(id?PowerUpCue:PowerDownCue):(id?SealPickup:BoardMate);
  playClip(cue,.65f);
 }
 show(Screen::Play);checkpoint(true);
}
static bool soloDefeat(){
 return screen==Screen::Over&&!coopActive&&!sandboxRun&&!inPractice()&&!inIncident();
}
static bool offerNextPiece(){return soloDefeat()&&(pieceMask(profile)&~pieceBit(roles[0]));}
static PieceRole nextPiece(){
 const unsigned options=pieceMask(profile)&~pieceBit(roles[0]);
 const unsigned fresh=options&~profile.rosterAtStart;
 for(int i=1;i<roleCount;++i){
  auto role=PieceRole((int(roles[0])+i)%roleCount);
  if((fresh?fresh:options)&pieceBit(role))return role;
 }
 return PieceRole::Rook;
}
static int nextPieceButton(){return 2+int(tape.available());}
#include "crossing.hpp"

static constexpr int titleSlipstream=titleFocusCount;
static bool flightUnlocked(){return profile.lifetime.victories>0;}
static void invoke(int id,bool dance=false){
 if(screen==Screen::Workshop&&(codeOpen||id==shopCodeButton)){codeAction(id);return;}
 if(choosing()){
  if(screenAge<choiceDelay)return;
  if(screen==Screen::Decision)resolveDecision(id);
  else if(id==0||id==1){
   if(!onlineMatch())selectForm(1+id);
   else if(!applyingOnlineFrame&&onlineSeat==evolutionSeat)sendRoomInput(2,evolutionAction+2*evolutionSlot+id,0);
  }
  return;
 }
 if(screen==Screen::Surf){
  if(id==0){show(surfParent);if(sound)playClip(MenuOpenCue,.43f);}
  if(id==1){surfRun.retry();clearInput();focused=-1;}
  return;
 }
 if(screen==Screen::Counter){
  if(irisDuration>0)return;
  if(id==surfAction){if(nearSurf())enterSurf();return;}
  if(id>=counterBuyAction&&id<counterBuyAction+counterDisplayCount&&
     id-counterBuyAction!=nearbyCounterDisplay())return;
  if(id==counterExitAction||id==counterExitAction+1){if(!byShopExit())return;id=counterWalker.x<0?(id==counterExitAction?13:14):(id==counterExitAction?6:8);}
 }
 if(roomDraftPending()&&id==79){roomDraftDeferred=false;renderRequested=true;return;}
 if(id>=0&&id<=4&&knightDraftLocked())return;
 if(roomDraftControl){
  if(id==78){roomDraftDeferred=true;selectBanish=false;renderRequested=true;return;}
  if(id==4){selectBanish=!selectBanish;renderRequested=true;return;}
  if(id>=0&&id<4&&(!selectBanish||id<3)){
   sendRoomInput(9,selectBanish?id+4:id,onlineDrafts[onlineSeat].revision);
   selectBanish=false;
  }
  return;
 }
 if(trailerTake&&!trailerActionAllowed(id))return;
 if(roomSettingsControl){
  if(screen==Screen::Settings&&id==cloudSetting){roomSettingsLeave=true;return;}
 }
 if(onlineMatch()&&!applyingOnlineFrame&&!roomSettingsControl){
  if(screen==Screen::Play&&id==0){toggleRoomSettings();return;}
  if(coopChoiceScreen()){
   if(onlineRoyalReady()&&id>=0&&id<3)sendRoomInput(2,id,0);
   if(teamTrade.open()&&(id==3||id==4))sendRoomInput(11,id-3,teamTrade.revision);
   return;
  }
  if(coopActive&&screen==Screen::Counter&&id>=counterBuyAction&&id<counterBuyAction+counterDisplayCount){
   sendRoomInput(2,id,0);
   return;
  }
  if(onlineSeat==1&&screen==Screen::Play&&id==tauntAction){
   audioWake();
   if(startTaunt(1,guestRook.hp>0,dance))sendRoomInput(2,dance?77:id,0);
   return;
  }
  if(networkCoop&&screen==Screen::Play&&id==75){sendRoomInput(2,id,0);return;}
  if(onlineSeat==1&&screen==Screen::Play&&((id>=2&&id<=4)||id==chestAction||id==curseAction||id==overtimeAction)){sendRoomInput(2,id,0);return;}
  if(networkCoop&&screen==Screen::Play&&id==1){requestRoomCastle();return;}
  if(onlineSeat==1&&screen==Screen::Play&&id==1){
   sendRoomInput(1,17,1);sendRoomInput(1,17,0);return;
  }
  if((screen==Screen::Paused&&id==2)||(screen==Screen::Counter&&id==7)||
     (competitive(screen)&&id==0)){closeRoom();return;}
  if(screen==Screen::Duel&&id>=30&&id<=31){
   int action=id==30?(onlineSeat==0?4:17):duel.running?(onlineSeat==0?18:19):(onlineSeat==0?12:20);
   sendRoomInput(1,action,1);sendRoomInput(1,action,0);return;
  }
  if(screen==Screen::CheckerBattle&&id>=10){
   bool second=(id>=14&&id<18)||id>=100+boardWidth*boardHeight;
   if(second!=(onlineSeat==1))return;
  }
  if(onlineSeat==0||screen==Screen::CheckerBattle)sendRoomInput(2,id==tauntAction&&dance?77:id,0);
  return;
 }
 audioWake();
 if(saveError&&(screen==Screen::Over||screen==Screen::Title))storeProfile(profile,savedRun);
 if(crowning()){
  screenAge=endingDuration()+victoryCelebrationTime;
  renderRequested=worldUploadNeeded=true;
  return;
 }
 if(unlockReviewPending()){
  if(id==0||id==1)acknowledgeUnlocks(id==1);
  return;
 }
 if(sound&&!draftScreen()&&screen!=Screen::Play&&screen!=Screen::Workshop&&screen!=Screen::Selfie)playClip(DraftCardCue,.34f);
 switch(screen){
 case Screen::Evolution:case Screen::Decision:case Screen::Surf:break; // Handled above.
 case Screen::Intro:
  if(id==0&&introPage==0){++introPage;screenAge=0;if(sound)playClip(Reel,.46f);break;}
  profile.awards|=introSeen;
  beginRun();
  break;
 case Screen::Puzzle:arbiterPress(id);break;
 case Screen::Selfie:
  if(id==0)takeSelfie();
  else if(id==1){selfiePose=(selfiePose+1)%3;if(sound)playClip(Wood,.2f);}
  else leaveSelfie();
  break;
 case Screen::Sandbox:
  if(id==5){show(Screen::Paused,6);break;}
  if(id==4){sandboxGrant();break;}
  sandboxFeedback=nullptr;
  if(id<2){sandboxCategory=(sandboxCategory+(id==0?2:1))%3;sandboxSelection=0;}
  else sandboxSelection=(sandboxSelection+sandboxOptions()+(id==2?-1:1))%sandboxOptions();
  break;
 case Screen::Skins:
  if(id==0||id==1){
   skinCategory=(skinCategory+(id==0?skinCategoryCount-1:1))%skinCategoryCount;
   skinPreview=equippedPreview();
  }
  if(id==6){
   skinCategory=skinCategory==themeCategory?0:themeCategory;
   skinPreview=equippedPreview();
  }
  if(id==2||id==3)skinPreview=(skinPreview+previewCount()+(id==2?-1:1))%previewCount();
  if(id==4&&equipPreview()){
   if(skinCategory==themeCategory){
    resetHit();
    worldUploadNeeded=true;
    savePrefs(false);
   }else savePrefs();
   if(sound)playClip(DraftLockCue,.56f);
  }
  if(id==5)show(Screen::Workshop,shopSkinsButton);
  renderRequested=true;
  break;
 case Screen::Workshop:
  if(id==shopSkinsButton){skinCategory=0;skinPreview=equippedRook();show(Screen::Skins,3);break;}
  if(id==shopBackButton){show(Screen::Title,3);break;}
  if(id==shopAwardsButton){awardPage=0;show(Screen::Awards);break;}
  if(id==shopLogButton){runLogTab=0;show(Screen::RunLog);break;}
  if(id==shopPageButton){
   workshopPage=(workshopPage+1)%shopPageCount;
   if(focused<shopPageSize)focused=std::min(focused,workshopRows(workshopPage)-1);
   shopPulse=0;clearInput();break;
  }
  if(id>=0&&id<workshopRows(workshopPage)){
   int item=workshopPage*shopPageSize+id;
   receipt=item;shopPulse=1.5f;
   if(isKit(item)&&ownedStock(item)){
    Profile next=profile;next.kit=next.kit==item?0:item;
    storeProfile(next,savedRun);
   }else if(buyStock(item)){
    if(item==YoYoStock)starting=SpoolSlot;
    bool newAward=unlockAward(WorkshopFit);
    if(profile.stock==(1<<StockCount)-1)newAward|=unlockAward(FullWorkshop);
    if(newAward)recordProgress(profile,savedRun,true);
    else if(sound)playClip(FirstNote+8,.42f);
   }else if(sound)playClip(Wood,.24f);
  }
  break;
 case Screen::Awards:if(id==1)awardPage=(awardPage+1)%awardPages();else show(Screen::Workshop,shopAwardsButton);break;
 case Screen::Multiplayer:
  if(id==0)openRunSetup();
  if(id==1)startDuel();
  if(id==2)startCheckerBattle();
  if(id==3)show(Screen::Title,titleMultiplayer);
  if(id==4&&supportsRooms)enterRoomMenu();
  if(id==5&&supportsRooms)showSocial(Screen::Multiplayer);
  break;
 case Screen::Social:socialInvoke(id);break;
 case Screen::Rooms:
  if(id==5&&socialCanInviteRoom()){showSocial(Screen::Rooms);break;}
  if(id==4){
   if(enteringCode&&roomStatus!=RoomConnecting){
    enteringCode=false;roomStatus=RoomIdle;focused=editingHostCode?8:3;break;
   }
   closeRoom();show(Screen::Multiplayer,4);break;
  }
  if(roomStatus==RoomLobby){
   if(id==6){lobbyConfirmed=true;focused=6;}
   if(id==7&&!lobbyConfirmed&&!lobbyMode)cycleStarter(1,lobbyStarter);
   break;
  }
  if(roomStatus==RoomOpening||roomStatus==RoomWaiting||roomStatus==RoomConnecting)break;
  if(id>=0&&id<3&&!enteringCode){roomStatus=RoomOpening;createRoom(id+(dumbassMode?3:0),hostCode);break;}
  if(id==3||id==8){
   enteringCode=true;editingHostCode=id==8;
   joinDigits=joinCode=0;roomStatus=RoomIdle;focused=roomKeypad[0];break;
  }
  if(!enteringCode)break;
  if(id>=10&&id<=20)roomStatus=RoomIdle;
  if(id>=10&&id<=19&&joinDigits<6){joinCode=10*joinCode+(id-10);++joinDigits;}
  if(id==20&&joinDigits>0){joinCode/=10;--joinDigits;}
  if(id==21&&editingHostCode){
   if(joinDigits==6||!joinDigits){
    hostCode=joinDigits?joinCode:-1;roomStatus=RoomIdle;enteringCode=editingHostCode=false;focused=0;
   }
  }else if(id==21&&joinDigits==6){roomStatus=RoomConnecting;joinRoom(joinCode);}
  break;
 case Screen::Duel:
  if(id==0)show(Screen::Multiplayer,1);
  else if(id==1&&duel.winner>=0)startDuel();
  else if(!onlineMatch()&&id>=30&&id<=31){
   int action=id==30?MatchPrimary:duel.running?MatchSecondary:MatchChange;
   matchInputs[0].key(action,true);matchInputs[0].key(action,false);
  }
  break;
 case Screen::CheckerBattle:
  if(id==0)show(Screen::Multiplayer,2);
  else if(id==1&&checkerBattle.winner>=0)startCheckerBattle();
  else if(checkerBattle.winner<0){
   if(id>=100&&id<100+2*boardWidth*boardHeight){
    int cell=id-100;auto& board=checkerBattle.lane[cell/(boardWidth*boardHeight)];
    cell%=boardWidth*boardHeight;board.x=cell%boardWidth;board.y=cell/boardWidth;
   }else if(id>=10&&id<18){
    int side=(id-10)/4;auto& board=checkerBattle.lane[side];
    switch((id-10)%4){
    case 0:board.style=(board.style+1)%std::size(towers);break;
    case 1:board.build();break;
    case 2:board.trySend(checkerBattle.lane[1-side]);break;
    case 3:board.send=(board.send+1)%std::size(checkers);break;
    }
   }
  }
  break;
 case Screen::DungeonMap:
  if(id==0)closeDungeonMap();
  else if(id==1){waypointCell=-1;renderRequested=true;}
  break;
 case Screen::Downloads:
  if(id==3)show(Screen::Title,titleDownloads);
#ifdef __EMSCRIPTEN__
  else if(id>=0&&id<3)downloadNative(id);
#endif
  break;
 case Screen::Roster:
  if(id>=0&&id<roleCount){rosterRole=PieceRole(id);focused=id;renderRequested=true;}
  else if(id==rosterSelect&&pieceUnlocked(profile,rosterRole)){
   chosenRole=rosterRole;show(Screen::Title,1);
  }else if(id==rosterEquip&&pieceUnlocked(profile,rosterRole)&&(profile.crowns&pieceBit(rosterRole))){
   Profile next=profile;
   next.heirloom=next.heirloom==int(rosterRole)+1?0:int(rosterRole)+1;
   storeProfile(next,savedRun);renderRequested=true;
  }else if(id==rosterBack){
   if(!pieceUnlocked(profile,chosenRole))chosenRole=PieceRole::Rook;
   show(Screen::Title,titleRoster);
  }
  break;
 case Screen::Title:
  if(id==titleSlipstream){
   if(flightUnlocked())storyLaunch=true;
   break;
  }
  if(id==titleRoster){openRoster();break;}
  if(id==titlePiece){chosenRole=PieceRole((int(chosenRole)+1)%roleCount);renderRequested=true;break;}
#ifdef __EMSCRIPTEN__
  if(id==titleDownloads){show(Screen::Downloads);break;}
#endif
  if(id==titleMultiplayer){show(Screen::Multiplayer,supportsRooms?4:0);break;}
  if(id==titleSandbox&&sandboxAvailable()){
   sandboxRun=true;sandboxInvincible=false;sandboxCategory=sandboxSelection=0;sandboxFeedback=nullptr;
   beginRun();break;
  }
  if(id==titleIncidents){indexParent=screen;indexTab=5;indexPage=0;show(Screen::Index,5);break;}
  if(id==titleIndex){indexParent=screen;indexTab=3;indexPage=0;show(Screen::Index,5);break;}
  if(id==titleDifficulty&&savedRun.empty()){previewDifficulty=selectedDifficulty;show(Screen::Difficulty,3);}
  if(id==0){
   if(savedRun.empty())cycleStarter(1);
   else if(!pieceUnlocked(profile,chosenRole))openRoster();
   else show(Screen::Replace,1);
  }
  if(id==1){
   if(cloudChecking){
    if(cloudPlayUntil==std::chrono::steady_clock::time_point{})
     cloudPlayUntil=std::chrono::steady_clock::now()+std::chrono::seconds(2);
    renderRequested=true;break;
   }
   if(savedRun.empty())openRunSetup();else resumeRun();
  }
  if(id==2){settingsParent=screen;show(Screen::Settings);}
  if(id==3)show(Screen::Workshop);
#ifndef __EMSCRIPTEN__
  if(id==4)requestQuit();
#endif
  break;
 case Screen::RunSetup:
  if(id>=0&&id<3){previewPreset=RunPreset(id);focused=3;renderRequested=true;}
  else if(id==3){
   selectedPreset=previewPreset;coopActive=setupParent==Screen::Multiplayer;
   beginRun();
  }else if(id==4)show(setupParent,setupParent==Screen::Multiplayer?0:1);
  break;
 case Screen::Replace:if(id==0)openRunSetup();else if(id==1)show(Screen::Title,1);else cycleStarter(1);break;
 case Screen::Cloud:
  if(cloudStatus==1)break;
  if(cloudForm){
   if(id==5)cloudFormKey(27,true,false);
   else if(id==8)submitCloudForm();
   else if(id>=10&&id<10+(cloudForm==1?3:2))cloudField=id-10;
   else if(id==13)cloudFormKey('\b',true,false);
   else if(id>=100&&id<228)cloudFormKey(char(id-100),true,false);
   break;
  }
  if(id==5){
   cloudConfirm=0;
   if(cloudFromSocial){cloudFromSocial=false;showSocial(socialParent);}
   else show(Screen::Settings,cloudSetting);
   break;
  }
  if(id==4||id==7){
   if(cloudConfirm!=id){cloudConfirm=id;focused=id;break;}
   cloudConfirm=0;cloudAction(id==4?5:7);break;
  }
  cloudConfirm=0;
  if(id==0||id==1){
   clearCloudForm();cloudForm=id+1;focused=10;cloudStatus=0;
  }
  if(id==3)cloudAction(4);
  if(id==6)cloudAction(6);
  break;
 case Screen::BalanceData:
  if(id==0&&!applyingOnlineFrame)balance::setConsent(!balance::consent);
  if(id==1)show(Screen::Settings,balanceSetting);
  break;
 case Screen::SaveProfiles:
  if(id==saveProfileCount){show(Screen::Settings,saveProfilesSetting);break;}
  if(id>=0&&id<saveProfileCount){
   if(id==saveProfile){show(Screen::Title,1);break;}
   if(selectSaveProfile(id))show(Screen::Title,1);
   else{saveProfileError=true;renderRequested=true;}
  }
  break;
 case Screen::Accessibility:
  if(id==0){accessibilityMode=!accessibilityMode;resetHit();worldUploadNeeded=true;savePrefs();}
  if(id==1){dumbassMode=!dumbassMode;savePrefs();}
  if(id==2)show(Screen::Settings,accessibilitySetting);
  break;
 case Screen::Settings:
  if(settingsList>=0){
   if(id==settingsDismiss)closeSettingsList();
   else chooseSettingsValue(id-settingsItem);
   break;
  }
  if(id>=flagFirst&&id<flagFirst+4){
   language=setupStep==0?id-flagFirst:(language+1)%4;
   savePrefs(false);renderRequested=true;break;
  }
  if(setupStep>=0){
   if(id==setupNext){
    if(++setupStep==int(std::size(setupPages))){
     setupStep=-1;savePrefs();setupReplay=false;saveSetupState(true);show(Screen::Title,1);
    }else show(Screen::Settings,setupNext);
    break;
   }
   if(id==settingsBack){
    if(setupStep>0){--setupStep;show(Screen::Settings,setupNext);}
    break;
   }
   if(id==setupEffects){accessibilityMode=!accessibilityMode;resetHit();worldUploadNeeded=true;savePrefs();break;}
   if(id==setupChess){dumbassMode=!dumbassMode;savePrefs();break;}
   if(id==setupTelemetry){balance::setConsent(!balance::consent);break;}
  }
  if(id>=settingsTabButton&&id<settingsTabButton+settingsTabCount){
   settingsTab=id-settingsTabButton;
   focused=firstSetting();hovered=pointerPress=keyPress=-1;renderRequested=true;
   break;
  }
  if(id==balanceSetting){balance::settingsError=false;show(Screen::BalanceData,1);break;}
  if(id==replaySetupSetting&&settingAvailable(id)){
   setupBackupError=!saveSetupBackup();
   if(!setupBackupError)startSetup(true);
   else renderRequested=true;
   break;
  }
  if(id==saveProfilesSetting&&settingAvailable(id)){saveProfileError=false;show(Screen::SaveProfiles,saveProfile);break;}
  if(id==accessibilitySetting){show(Screen::Accessibility);break;}
  if(id==cloudSetting){clearCloudForm();cloudConfirm=0;show(Screen::Cloud);cloudAction(0);break;}
  if(id==fovSetting){if(adjustSlider(id,0))savePrefs(false);break;}
  if(id==barePiecesSetting&&videoSettings()){
   barePiecesMode=!barePiecesMode;
   worldUploadNeeded=renderRequested=true;savePrefs(false);break;
  }
  if(sliderRow(id))break;
  if(settingsChoices(id)){openSettingsList(id);break;}
  if(id==darkSetting){darkMode=!darkMode;resetHit();}
  if(id==mouseLookSetting){mouseLook=!mouseLook;mouseAim={};rig.lookPull={};}
  if(id==1){sound=!sound;refreshSoundtrack();}
  if(id==3)toggleGraph();
  if(id==settingsBack){show(settingsParent,settingsParent==Screen::Title?1:0);break;}
  savePrefs();break;
 case Screen::Loadout:
  if(id==0)show(Screen::Paused,4);
  else if((id==1||id==2)&&toggleLoadout(id==1?Kukirin:Pomeranian)){
   castleReadyPulse=0;
   renderRequested=worldUploadNeeded=true;
   checkpoint(true);
  }
  break;
 case Screen::RunLog:
  if(id==2)show(Screen::Workshop,shopLogButton);
  else if(id>=0&&id<2){runLogTab=id;focused=id;renderRequested=true;}
  break;
 case Screen::Difficulty:
  if(id==0||id==1)previewDifficulty=std::clamp(previewDifficulty+(id==0?-1:1),0,profile.highestDifficulty);
  else{
   if(id==3)selectedDifficulty=previewDifficulty;
   show(Screen::Title,titleDifficulty);
  }
  break;
 case Screen::Paused:
  if(id==6&&sandboxRun&&!inIncident()&&!inPractice()){show(Screen::Sandbox,4);break;}
  if(id==4)show(Screen::Loadout);
  if(id==5){indexParent=screen;indexTab=3;indexPage=0;show(Screen::Index,1);}
  if(id==3&&!onlineMatch())openSelfie();
  if(id==0){pauseGame();runIris=false;show(Screen::Play);}
  if(id==1&&!onlineMatch()){settingsParent=screen;show(Screen::Settings);}
  if(id==2){if(coopActive)leaveCoop();else if(sandboxRun)leaveSandbox();else{checkpoint(true);if(!saveError)show(Screen::Title,1);}}
  break;
 case Screen::Promotion:{
  if(networkCoop)return; // Only chooseOnlineRoyal may commit a room's relic.
  if(id==3||id==4){applyTrade(0,id-3,teamTrade.revision);return;}
  if(id<0||id>=3)return;
  if(balance::active){
   GuestFighter seat(coopActive&&coopDraftSeat==1);
   balance::decision(0,128+royalHands[coopDraftSeat][id]);
  }
  if(coopActive&&coopDraftSeat==0){
   applyRoyalRelic(royalHands[0][id]);
   coopDraftSeat=1;screenAge=0;focused=0;clearInput();
   if(balance::active){GuestFighter seat;balance::offer(true);}
   if(sound)playClip(DraftLockCue,.80f);
   return;
  }
  static int choice;choice=id;
  irisCut([]{
   const int id=royalHands[coopDraftSeat][choice];
   if(coopActive){
    {GuestFighter fighter;applyRoyalRelic(id);}
    leaveRoyalDraft();
   }else promote(choice);
   if(g.mode==counterMode){
    show(Screen::Counter);checkpoint(true);return;
   }
   if(court.floor>=6)unlockAward(DeepCourt);
   if(runWon&&court.floor>=15)unlockAward(EndlessWatch);
   pickedName=relics[id].name;pickedIcon=UpgradeCount+id;pickedEvolution=-1;pickedPulse=1.02f;
   emitBurst(BurstKind::Royal,g.x,.34f,g.z);
   if(sound)playClip(DraftLockCue,.80f);
   castleReadyPulse=0;rig.reset();flashAge=10;runIris=false;show(Screen::Play);checkpoint();
  });
  break;}
 case Screen::Index:
  if(indexTab==5&&indexParent==Screen::Title){
   if(!editingChallenge&&id==6){
    editingChallenge=true;if(!indexPage)indexPage=1;focused=0;renderRequested=true;break;
   }
   if(editingChallenge){
    if(id==0)indexPage=1+indexPage%int(std::size(incidents));
    else if(id==4){editingChallenge=false;focused=6;}
    else if(id==5){
     if(!selectedRules)break;
     incidentPage=indexPage;sandboxRun=true;sandboxInvincible=false;beginRun();break;
    }else if((id>=1&&id<=3)||id==6)selectedRules^=1u<<(id==6?3:id-1);
    renderRequested=true;break;
   }
  }
  if(indexTab==6&&id==7&&replayLesson()>=0){
   indexPage=replayLesson();indexTab=3;tapePlayer.reading=true;focused=4;screenAge=0;
   renderRequested=true;break;
  }
  if(id==4&&indexTab==3&&tapePlayer.reading){
   tapePlayer.reading=false;indexTab=6;indexPage=0;focused=7;renderRequested=true;break;
  }
  if(id==5&&indexTab==3&&indexParent==Screen::Title){
   practicePage=indexPage;sandboxRun=true;sandboxInvincible=false;beginRun();break;
  }
  if(id==5&&indexTab==5&&indexParent==Screen::Title){
   incidentPage=indexPage;incidentDay=todayUTC();sandboxRun=true;sandboxInvincible=false;beginRun();break;
  }
  if(id==0||id==1){
   indexTab=(indexTab+(id==0?6:1))%7;indexPage=0;screenAge=0;focused=id;
   tapePlayer={};
  }else if(id==4){
   const bool result=indexParent==Screen::Over||indexParent==Screen::Victory;
   show(indexParent,indexParent==Screen::Title?(indexTab==5?titleIncidents:titleIndex):result?2:5);
   if(indexParent==Screen::Victory){screenAge=endingDuration()+victoryCelebrationTime;victoryFanfarePending=false;}
  }else if(indexTab==6&&tape.available()){
   if(id==2)tapePlayer.paused=!tapePlayer.paused;
   if(id==3)tapePlayer.half=!tapePlayer.half;
   if(id==5){tapePlayer.cursor=0;tapePlayer.paused=false;}
   if(id==6&&tape.lastHit()>=0)tapePlayer.seek(tape.lastHit());
  }else if(id==2||id==3){
   indexPage=(indexPage+indexPages()+(id==2?-1:1))%indexPages();screenAge=0;
  }
  renderRequested=true;
  break;
 case Screen::Counter:
  if(id>=counterBuyAction&&id<counterBuyAction+counterDisplayCount){
   const int display=id-counterBuyAction;
   if(buyCounterItem(display%counterStockSize,display/counterStockSize,true)){
    if(sound)playClip(MintCashCue,.68f);
    checkpoint(true);
   }else if(sound)playClip(MenuOpenCue,.30f);
   renderRequested=true;
  }
  if(!onlineMatch()||applyingOnlineFrame){
   if(id==counterNextFloorAction)irisCut([]{departCounter(Route::Regular);});
   if(id==6)irisCut([]{departCounter(Route::Foundry);});
   if(id==8)irisCut([]{departCounter(Route::Treasury);});
   if(id==13)irisCut([]{departCounter(Route::Archive);});
   if(id==14)irisCut([]{departCounter(Route::Subbasement);});
  }
  if(id==7){if(coopActive)leaveCoop();else if(sandboxRun)leaveSandbox();else{checkpoint(true);if(!saveError)show(Screen::Title,1);}}
  break;
 case Screen::Upgrade:{
  const bool guestDraft=coopActive&&coopDraftSeat==1;
  {
  GuestFighter fighter(guestDraft);
  if(id==4){
   if(banishesLeft()>0&&std::any_of(offers,offers+3,[](int card){return card>=0&&card!=Recovery;}))
    selectBanish=!selectBanish;
   return;
  }
  if(selectBanish&&id>=0&&id<3){
   int upgrade=offers[id];
   if(upgrade<0||upgrade==Recovery)return;
   balance::decision(2,upgrade);banishedUpgrades.set(upgrade);draft(id);balance::offer(false);checkpoint(true);
   selectBanish=false;focused=0;screenAge=0;
   if(offers[0]<0)focused=offers[1]>=0?1:2;
   return;
  }
  if(id==3){if(selectBanish||inIncident())return;redrawSuccess=buyRedraw();redrawPulse=1.2f;if(redrawSuccess){balance::decision(1,-1);balance::offer(false);screenAge=0;focused=0;}break;}
  if(id<0||id>=3||offers[id]<0)break;
  int chosen=offers[id];
  bool owned=bankShotUnlocked();
  pick(id);if(g.mode==1){
   balance::decision(0,chosen);
   pickedName=catalog[chosen].title;pickedIcon=chosen;pickedEvolution=-1;pickedPulse=1.02f;
   emitBurst(catalog[chosen].rarity==Rarity::Royal?BurstKind::Royal:BurstKind::Repair,g.x,.32f,g.z);
   if(sound)playClip(DraftLockCue,.80f);
   if(std::count_if(std::begin(weaponUpgradeIds),std::end(weaponUpgradeIds),[](int weapon){return rankOf(weapon)>0;})==weaponSlotLimit)unlockAward(FullArsenal);
   if(!owned&&bankShotUnlocked())bankNotice=1.6f;
   runIris=false;show(Screen::Play);checkpoint();
  }
  }
  if(guestDraft&&screen==Screen::Play)g.mode=1;
  break;}
 case Screen::Victory:
  if(!accessibilityMode&&victoryClock()<victoryResultsAt)break;
  if(id==2&&tape.available()){indexParent=screen;indexTab=6;indexPage=0;tapePlayer={};show(Screen::Index,2);break;}
  if(id==0&&inIncident()){beginRun();break;}
  if(id==0){balance::startRun(false,true);g.mode=5;show(Screen::Promotion);checkpoint(true);}
  else if(id==1){if(coopActive)leaveCoop();else if(sandboxRun)leaveSandbox();else{saveProgress({},true);selectedDifficulty=profile.highestDifficulty;show(Screen::Title,1);}}
  break;
 case Screen::Over:
  if(offerNextPiece()&&id==nextPieceButton()){chosenRole=nextPiece();beginRun();break;}
  if(id==2&&tape.available()){indexParent=screen;indexTab=6;indexPage=0;tapePlayer={};show(Screen::Index,2);}
  else if(id==0)beginRun();
  else if(coopActive)leaveCoop();
  else if(sandboxRun)leaveSandbox();
  else show(Screen::Title,1);
  break;
 case Screen::WhiteOffer:
  if(blackDialogue::exchange.closing){
   if(id==whiteLeave||id==blackSpeech)show(Screen::Play);
   break;
  }
  if(id==blackSpeech){
   auto& dialogue=blackDialogue::exchange;
   if(dialogue.more()){dialogue.advance();checkBlackMention();renderRequested=true;}
   if(!dialogue.more()&&focused==blackSpeech)focused=whiteLeave;
   break;
  }
  if(id==whiteLeave){show(Screen::Play);if(sound)playClip(Brush,.40f);break;}
  if(id==blackIdentity||id==blackTalk){
   if(!blackCanAsk(id))break;
   auto& dialogue=blackDialogue::exchange;
   if(id==blackIdentity)dialogue.say(IdentityTopic,blackDialogue::identity);
   else dialogue.smallTalk();
   focused=blackSpeech;renderRequested=true;checkpoint(true);break;
  }
  if(blackDialogue::exchange.locked)break;
  if(id==blackMate){
   if(!blackMateAvailable())break;
   if(night.mateSolved){night.bare=!night.bare;checkpoint(true);renderRequested=true;}
   else foldBoard(BoardCut::Enter,openBlackPuzzle);
   break;
  }
  if(id<0||id>=2)break;
  if(acceptWhiteDeal(whiteOptions[blackDeals(court.seed)[id]].deal)){
   if(sound)playClip(GlassCut,.59f);
   // Commit immediately. The farewell is cosmetic and cannot be used to
   // buy a second deal, even with a shortcut on the very next frame.
   if(night.campaign){
    profile.black.clues|=Signed;
    profile.black.lastDeal=uint8_t(whiteDeal);profile.black.result=runWon?2:0;
   }
   auto& talk=blackDialogue::exchange;
   talk.closing=talk.available()&&talk.say(BusinessTopic,blackDialogue::business);
   if(talk.closing){focused=whiteLeave;buttons.clear();clearInput();}
   else show(Screen::Play);
   checkpoint(true);
  }
  break;
 case Screen::Play:
  if(id==mapAction)openDungeonMap();
  else if(id==0)pauseRun();
  else if(id==1)castle(stick);
  else if(id==boothAction&&nearBooth()){
   night.transmitted=1;
   if(sound){playClip(Reel,.62f);playClip(Stamp,.42f);}
   emitBurst(BurstKind::Check,boothCenter.x,1.f,boothCenter.y);
   worldUploadNeeded=true;checkpoint(true);
  }
  else if(id==whiteAction&&nearWhite()){
   speakToBlack();
  }
  else if(id==tauntAction)startTaunt(guestFighterActive?1:0,g.hp>0,dance);
  else if(id==75){
   vec2 aim=guestFighterActive?partnerMove:playMovement();
   if(throwBomb(aim)&&sound)playClip(BombThrow,.55f);
  }
  else if(id==2&&beginTrial()){if(sound)playClip(Bass,.55f);checkpoint();}
  else if(id==3){
   int health=int(g.hp),xp=int(g.xp);
   const int site=landmarkAt(1.48f);
   if(site>=0&&!landmarkUsed(site)&&!coopActive&&!debt.active&&
      (landmarks[site].kind==LostRecording||landmarks[site].kind==FoundrySwitch)){
    decisionIndex=site;show(Screen::Decision);
    if(sound)playClip(MenuOpenCue,.54f);
    return;
   }
   int room=useLandmark();
   if(room<0)break;
   finishLesson(FindLesson);
   auto kind=landmarks[room].kind;
   if(night.campaign){
    auto& clues=profile.black.clues;
    if(kind==ArchiveReader&&usedLandmarks==landmarkMask)clues|=RegisterFound;
    if(kind==ObservationCell&&(clues&Witness)){
     clues|=WhiteHeard;
     if(!night.transmitted&&(clues&operatorKeys)==operatorKeys&&openBooth()&&sound)playClip(DoorLift,.76f);
    }
   }
   if(g.hp>health){hpGain=int(g.hp)-health;hpPulse=.68f;}
   if(g.xp>xp){xpGain=int(g.xp)-xp;xpPulse=.32f;}
   if(sound){
    int cue=kind==GreedAltar?MintCashCue:kind==CircuitBreaker?Wood:kind==ArchiveReader?MintCashCue:kind==KnockBell?FirstNote+3:kind==RepairBench?RepairPickup:RoomFindCue;
    playClip(cue,.53f);
   }
   emitBurst(kind==RepairBench?BurstKind::Repair:BurstKind::Check,g.x,.28f,g.z);
   worldUploadNeeded=true;checkpoint();
  }else if(id==curseAction||id==overtimeAction){
   if(id==curseAction?signContract():startOvertime()){
    if(sound)playClip(BossArriveCue,.62f);
    worldUploadNeeded=true;checkpoint(true);
   }
  }else if(id==chestAction){
   if(buyChest()){
    if(sound)playClip(Wood,.62f);
    worldUploadNeeded=true;checkpoint(true);
   }
  }else if(id==4){
   const int beforeBrass=runBrass();
   auto reward=claimDiscovery();
   if(reward==DiscoveryReward::None)break;
   finishLesson(FindLesson);
   if(reward==DiscoveryReward::Brass){brassGained=runBrass()-beforeBrass;brassPulse=.85f;}
   else if(reward==DiscoveryReward::Health){hpGain=1;hpPulse=.68f;}
   else {xpGain=2;xpPulse=.32f;}
   emitBurst(reward==DiscoveryReward::Health?BurstKind::Repair:BurstKind::Royal,g.x,.32f,g.z);
   if(sound)playClip(reward==DiscoveryReward::Health?RepairPickup:MintCashCue,.68f);
   checkpoint(true);
  }
  break;
 }
}
static void startBrassParty();
static void endBrassParty(){
 brassPartyAge=-1;clearInput();refreshSoundtrack();
}
#include "black_sun.hpp"
#include "debug_console.hpp"
static void tickTouchActions(float dt){
 if(touchTauntWait>0){
  touchTauntWait-=dt;
  if(touchTauntWait<=0)invoke(tauntAction);
 }
 touchBombWindow=std::max(0.f,touchBombWindow-dt);
}
static void stopHeldDance(){
 danceLatched=false;lastTauntTap={};
 const int seat=onlineSeat==1?1:0;
 if(onlineMatch())sendRoomInput(2,78,0);
 danceTime[seat]=0;worldUploadNeeded=renderRequested=true;refreshSoundtrack();
}
static void tapTaunt(){
 using Clock=std::chrono::steady_clock;
 if(danceLatched){stopHeldDance();return;}
 const auto now=Clock::now();
 if(lastTauntTap!=Clock::time_point{}&&now-lastTauntTap<=std::chrono::milliseconds(320)){
  lastTauntTap={};
  invoke(tauntAction,true);
  // The host queues local actions and sees the result on a later relay frame.
  danceLatched=(onlineMatch()&&onlineSeat==0&&g.hp>0)||danceTime[onlineSeat==1?1:0]>0;
 }else{
  lastTauntTap=now;
  invoke(tauntAction);
 }
}
static void releaseTaunt(float& press,bool tap){
 const float age=press;
 press=-1;
 if(age==tauntHoldTriggered)stopHeldDance();
 else if(age>=0&&tap)tapTaunt();
}
static void tauntKeyInput(bool down,bool repeat){
 if(repeat)return;
 if(down){audioWake();tauntKeyAge=0;return;}
 releaseTaunt(tauntKeyAge,true);
}

static void advanceTaunt(float elapsed){
 const bool selfieDance=screen==Screen::Selfie&&danceLatched;
 if((screen!=Screen::Play&&!selfieDance)||debugConsoleOpen||roomSettingsOpen()||roomDraftVisible()||irisDuration>0||brassPartyAge>=0){
  tauntKeyAge=tauntPointerAge=-1;lastTauntTap={};
  return;
 }
 const float dt=std::clamp(elapsed,0.f,.1f);
 for(auto& remaining:danceTime){
  if(remaining<=0)continue;
  remaining-=dt;
  if(remaining<=danceBeat)remaining+=danceTauntLength-danceBeat;
  worldUploadNeeded=true;
 }
 if(tauntPointerAge>=0&&(pointerPress!=tauntAction||hovered!=tauntAction))tauntPointerAge=-1;
 if(danceLatched)return;
 for(float* press:{&tauntKeyAge,&tauntPointerAge}){
  if(*press<0)continue;
  *press+=dt;
  if(*press>=tauntHold){
   lastTauntTap={};
   if(danceTime[onlineSeat==1?1:0]<=0){
    *press=tauntHoldTriggered;
    invoke(tauntAction,true);
   }else *press=-1;
  }
 }
}

static vec2 playMovement(){
 return stick+(networkCoop&&screen!=Screen::Counter?vec2(0):padTravel[0])+vec2(float(keys[1])-keys[0],float(keys[3])-keys[2]);
}
#include "menu_navigation.hpp"
static void keyReleased(int id);
static void inputKey(int k,bool down,bool repeat){
 if(blackSunActive){
  if(k>=0&&k<4)keys[k]=down;
  if(down&&!repeat&&(k==4||k==5))blackSun::advance(k==5);
  return;
 }
 if(debugConsoleOpen)return;
 if(trailerTake){
  if(k==5&&down&&!repeat){finishTrailer("CAPTURE CANCELED");return;}
  if(trailerCountdown>0||(k==10&&screen!=Screen::Selfie))return;
 }
 if(irisDuration>0)return;
 if(brassPartyAge>=0){
  if(down&&!repeat&&k==5)endBrassParty();
  return;
 }
 if(!repeat)renderRequested=true;
 if(down&&!repeat&&menuNavigation(k)){
  if(screen==Screen::Roster&&focused>=0&&focused<roleCount)rosterRole=PieceRole(focused);
  return;
 }
 if(screen==Screen::Surf){
  if(k>=0&&k<4)keys[k]=down;
  if(down&&!repeat){
   if(k==5)invoke(0);
   if(k==4)invoke(surfRun.won?0:1);
  }
  return;
 }
 if(screen==Screen::Social){
  if(k==5&&down&&!repeat){socialInvoke(0);return;}
  if(buttons.empty())return;
  auto current=std::find_if(buttons.begin(),buttons.end(),[](const auto& button){return button.id==focused;});
  if(k==4&&!repeat){
   if(down){keyPress=current!=buttons.end()?current->id:buttons.front().id;}
   else if(keyPress>=0){const int id=keyPress;keyPress=-1;socialInvoke(id);}
  }else if(down&&(k>=0&&k<=3)){
   const auto count=buttons.size();
   const auto index=current==buttons.end()?0:static_cast<size_t>(current-buttons.begin());
   focused=buttons[(index+count+(k==0||k==2?count-1:1))%count].id;
   hovered=keyPress=-1;
  }
  return;
 }
 if(screen==Screen::WhiteOffer){
  if(k==12){if(down&&!repeat)invoke(blackSpeech);return;}
  if(blackDialogue::exchange.closing){
   if(down&&!repeat&&(k==4||k==5))invoke(whiteLeave);
   return;
  }
 }
 if(screen==Screen::DungeonMap){if(down)dungeonMapKey(k,repeat);return;}
 if(k==mapKey&&down&&!repeat){openDungeonMap();return;}
 if(screen==Screen::Puzzle){
  if(down&&(!repeat||k<4)){audioWake();renderRequested=true;arbiterKey(k);}
  return;
 }
 if(k==10&&down&&!repeat&&!onlineMatch()&&!trailerTake){
  audioWake();
  if(screen==Screen::Selfie)leaveSelfie();
  else if(screen==Screen::Play||screen==Screen::Paused)openSelfie();
  return;
 }
 if(k==9){if(down&&!repeat){toggleGraph();savePrefs();}return;}
 if(down)audioWake();
 if(competitive(screen)){
  if(k==5&&down&&!repeat){invoke(0);return;}
  if(k<4)matchInputs[0].key(k,down);
  if(k>=13&&k<=16)matchInputs[1].key(k-13,down);
  if(k==4)matchInputs[0].key(MatchPrimary,down);
  if(k==17)matchInputs[1].key(MatchPrimary,down);
  if(k==18)matchInputs[0].key(MatchSecondary,down);
  if(k==19)matchInputs[1].key(MatchSecondary,down);
  if(k==12)matchInputs[0].key(MatchChange,down);
  if(k==20)matchInputs[1].key(MatchChange,down);
  if(k==21)matchInputs[0].key(MatchExtra,down);
  if(k==22)matchInputs[1].key(MatchExtra,down);
  return;
 }
 if(screen==Screen::Play){
  if(k<4)keys[k]=down;
  if(coopActive&&k>=13&&k<=16)partnerKeys[k-13]=down;
  if(k==25&&down&&!repeat){bombDashTap={};castle(playMovement());return;}
  if(coopActive&&k==17&&down&&!repeat){
   const auto action=networkCoop?DashTap::Dash:partnerBombDashTap.press(!hopQueueOpen(true)&&guestBuild.ranks[Bomb]&&guestBuild.bomb.cooldown<=0);
   if(action==DashTap::Throw){
    GuestFighter fighter;
    if(throwBomb(partnerMove)&&sound)playClip(BombThrow,.55f);
   }else if(action==DashTap::Dash)partnerDash=true;
  }
  if(k==4&&down&&!repeat){
   const auto action=networkCoop?DashTap::Dash:bombDashTap.press(!hopQueueOpen(false)&&ranks[Bomb]&&bomb.cooldown<=0);
   if(action==DashTap::Throw)invoke(75);
   else if(action==DashTap::Dash)castle(playMovement());
  }
  if(k==5&&down&&!repeat)pauseRun();
  if(k==18&&down&&!repeat){if(!networkCoop)bombDashTap={};invoke(75);}
  if(k==tauntKey)tauntKeyInput(down,repeat);
  if(k==12&&down&&!repeat&&g.hp>0)invoke(nearWhite()?whiteAction:nearBooth()?boothAction:nearTrial()?2:nearChest()?chestAction:nearDiscovery()>=0?4:nearContract()?curseAction:nearOvertime()?overtimeAction:3);
  return;
 }
 if(screen==Screen::Counter){
  if(k>=0&&k<4){keys[k]=down;focused=-1;renderRequested=true;return;}
  if(k==counterNextFloorKey){
   if(down&&!repeat&&onlineSeat!=1)invoke(counterNextFloorAction);
   return;
  }
  if(down&&!repeat&&(k==4||k==12)){
   const int display=nearbyCounterDisplay();
   if(focused==7&&k==4)invoke(7);
   else if(nearSurf())invoke(surfAction);
   else if(k==4&&display>=0)invoke(counterBuyAction+display);
   else if(byShopExit())invoke(counterExitAction+int(k==4));
  }
  if(down&&!repeat&&k==5){
   focused=focused==7?-1:7;
   renderRequested=true;
  }
  return;
 }
 if(choosing()&&k==4&&down&&screenAge<choiceDelay){keyPress=-1;return;}
 if(k==4){
  if(repeat)return;
  hovered=-1;
  if(down){pointerPress=-1;keyPress=knightDraftLocked()?-1:focused;}
  else {
   const int id=keyPress;keyPress=-1;
   if(id>=0&&id==focused){keyReleased(id);invoke(id);}
  }
  return;
 }
 if(screen==Screen::Settings&&settingsList>=0){
  if(down&&(k==2||k==3)){
   int count=settingsChoices(settingsList),delta=k==2?-1:1;
   focused=settingsItem+(focused-settingsItem+count+delta)%count;
   hovered=pointerPress=keyPress=-1;renderRequested=true;
  }
  if(down&&!repeat&&(k==5||k==0))closeSettingsList();
  return;
 }
 if(screen==Screen::Settings&&setupStep<0&&sliderRow(focused)&&down&&(k==0||k==1)){
  const auto range=settingRange(focused);
  if(adjustSlider(focused,range.value+(k==0?-range.step:range.step))){
   savePrefs(false);
   if(sound&&focused!=volumeSetting+MusicVolume)playClip(MenuDetentCue,.55f);
  }
  return;
 }
 if(!down||repeat)return;
 hovered=pointerPress=keyPress=-1;
 if(choosing()){
  const int count=screen==Screen::Evolution?2:3;
  if(k>=0&&k<=3)focused=(focused+count+((k==0||k==2)?-1:1))%count;
  else if(k==5&&count==3)invoke(2);
  else if(k==6||k==7)invoke(k-6);
  return;
 }
 if(k==5&&codeOpen){codeAction(codeBack);return;}
 if(screen==Screen::RunSetup){
  if(k==5)invoke(4);
  else if(k>=6&&k<9)invoke(k-6);
  else if(k>=0&&k<=3)focused=(focused+(k%2?1:4))%5;
  return;
 }
 if(k==5&&screen==Screen::Roster){invoke(rosterBack);return;}
 if(k==5&&unlockReviewPending()){acknowledgeUnlocks(true);return;}
 if(k==5){if(screen==Screen::Downloads){invoke(3);return;}if(screen==Screen::WhiteOffer){invoke(whiteLeave);return;}if(screen==Screen::SaveProfiles){invoke(saveProfileCount);return;}if(screen==Screen::Multiplayer){invoke(3);return;}if(screen==Screen::Rooms){invoke(4);return;}if(screen==Screen::BalanceData){invoke(1);return;}if(screen==Screen::Cloud){invoke(5);return;}if(screen==Screen::Accessibility){invoke(2);return;}if(screen==Screen::Sandbox){invoke(5);return;}if(screen==Screen::Skins){invoke(5);return;}if(screen==Screen::Index){invoke(4);return;}if(screen==Screen::Intro){invoke(1);return;}if(screen==Screen::Difficulty){invoke(2);return;}if(screen==Screen::Upgrade&&selectBanish){selectBanish=false;return;}if(screen==Screen::Selfie){leaveSelfie();return;}if(screen==Screen::Workshop){show(Screen::Title,3);return;}if(screen==Screen::RunLog){invoke(2);return;}if(screen==Screen::Awards||screen==Screen::Loadout){invoke(0);return;}if(screen==Screen::Replace){show(Screen::Title,1);return;}if(screen==Screen::Paused)invoke(0);else if(screen==Screen::Settings)invoke(settingsBack);return;}
 if(k>=6&&k<9){if(draftScreen()||(screen==Screen::WhiteOffer&&k<8))invoke(k-6);else if(screen==Screen::Title)starting=k-6;return;}
 if(screen==Screen::Settings){
  if(setupStep==0&&(k==0||k==1)){
   focused=flagFirst+(language+(k==0?3:1))%4;invoke(focused);return;
  }
  if(setupStep<0&&(k==0||k==1))invoke(settingsTabButton+(settingsTab+settingsTabCount+(k==0?-1:1))%settingsTabCount);
  if(k==2||k==3){
   std::array<int,12> visible{};
   int count=0;
   if(setupStep==0)for(int i=0;i<4;i++)visible[count++]=flagFirst+i;
   for(int id:visibleSettings())if(settingAvailable(id))visible[count++]=id;
   if(videoSettings())visible[count++]=barePiecesSetting;
   if(setupStep!=0)visible[count++]=settingsBack;
   if(setupStep>=0)visible[count++]=setupNext;
   int index=int(std::find(visible.begin(),visible.begin()+count,focused)-visible.begin());
   focused=index==count?visible[0]:visible[(index+count+(k==2?-1:1))%count];
  }
  return;
 }
 int count=screen==Screen::Title?titleFocusCount+int(flightUnlocked()):(screen==Screen::Over||screen==Screen::Victory)?2+int(tape.available()):3;
 if(offerNextPiece())++count;
 if(teamTrade.open())count=5;
 if(unlockReviewVisible()&&unlockCard+1==unlockCards.size())count=1;
 const bool guestDraft=coopActive&&screen==Screen::Upgrade&&coopDraftSeat==1;
 const int* inputOffers=guestDraft?guestBuild.offers:offers;
 if(screen==Screen::Upgrade)count=(guestDraft?int(guestBuild.banished.count())<banishesPerRun:banishesLeft()>0)?5:4;
 if(screen==Screen::Multiplayer)count=supportsRooms?6:4;
 if(screen==Screen::Cloud){
  if(cloudForm){
   if(k==0||k==1||k==2||k==3)cloudFormKey('\t',true,false);
   if(k==4)cloudFormKey('\r',true,false);
   return;
  }
  count=8;
 }
 if(screen==Screen::BalanceData)count=2;
 if(screen==Screen::SaveProfiles)count=saveProfileCount+1;
 if(screen==Screen::Rooms){
  if(roomStatus==RoomLobby){
   if(!lobbyConfirmed&&!lobbyMode){
    if(k==0||k==1)cycleStarter(k==0?-1:1,lobbyStarter);
    if(k==2)focused=focused==6?7:focused==7?4:6;
    if(k==3)focused=focused==6?4:focused==4?7:6;
   }else if(k>=0&&k<=3)focused=focused==4?6:4;
   return;
  }
  if(socialCanInviteRoom()){
   if(k>=0&&k<=3)focused=focused==4?5:4;
   return;
  }
  if(roomStatus==RoomOpening||roomStatus==RoomWaiting||roomStatus==RoomConnecting){focused=4;return;}
  if(enteringCode){
   auto key=std::find(roomKeypad.begin(),roomKeypad.end(),focused);
   int pos=key==roomKeypad.end()?0:int(key-roomKeypad.begin());
   if(k==0||k==1)pos=pos/3*3+(pos%3+(k==0?2:1))%3;
   if(k==2||k==3)pos=(pos+(k==2?9:3))%12;
   focused=roomKeypad[pos];
   return;
  }
  if(k>=0&&k<=3){
   constexpr int order[]={0,1,2,3,8,4};
   int pos=int(std::find(std::begin(order),std::end(order),focused)-order);
   focused=order[(pos+(k==0||k==2?5:1))%6];
  }
  return;
 }
 if(screen==Screen::WhiteOffer){
  if(blackDialogue::exchange.locked&&k>=0&&k<=3){
   focused=focused==whiteLeave&&blackCanAsk(blackIdentity)?blackIdentity:whiteLeave;renderRequested=true;return;
  }
  count=blackMateAvailable()?blackMate+1:blackMate;
  if(focused>=count)focused=whiteLeave;
  if(k==0||k==1)k=k==0?2:3;
 }
 if(screen==Screen::Paused)count=6+int(sandboxRun&&!inIncident()&&!inPractice());
 if(screen==Screen::Sandbox){
  count=6;
  if(k==0||k==1){invoke(k==0?2:3);return;}
 }
 if(screen==Screen::Index){
  count=5+int(indexTab==3&&indexParent==Screen::Title);
  if(indexTab==5&&indexParent==Screen::Title){
   count=7;
   if(editingChallenge&&(k==0||k==1)){
    indexPage=1+(indexPage-1+int(std::size(incidents))+(k?1:-1))%int(std::size(incidents));
    renderRequested=true;return;
   }
   if(k==2||k==3){
    constexpr int editor[]={0,1,2,3,6,5,4},list[]={0,1,5,6,2,3,4};
    const int* order=editingChallenge?editor:list;
    int pos=0;while(pos<6&&order[pos]!=focused)++pos;
    do{pos=(pos+(k==2?6:1))%7;}while(editingChallenge&&!selectedRules&&order[pos]==5);focused=order[pos];renderRequested=true;return;
   }
  }
  if(indexTab==3&&indexParent==Screen::Title&&(k==2||k==3)){
   constexpr int next[]={1,2,3,5,0,4},previous[]={4,0,1,2,5,3};
   focused=focused<0||focused>=count?0:(k==2?previous[focused]:next[focused]);renderRequested=true;return;
  }
  if(indexTab==6&&tape.available()){
   const bool hasGuide=replayLesson()>=0;
   count=hasGuide?8:6+int(tape.lastHit()>=0);
   if(k==2||k==3){
    // Visit playback controls in their visual order, including optional actions.
    const int order[]={0,1,7,2,3,5,6,4};
    int pos=0;
    while(pos<7&&order[pos]!=focused)++pos;
    do{pos=(pos+(k==2?7:1))%8;}
    while(order[pos]>=count||(hasGuide&&order[pos]<=1));
    focused=order[pos];renderRequested=true;return;
   }
   if((k==0||k==1)&&(hasGuide||(tapePlayer.paused&&focused>=2))){
    tapePlayer.seek(tapePlayer.frame()+(k==0?-1:1));renderRequested=true;return;
   }
  }
  if(k==0||k==1){invoke(k);return;}
 }
 if(screen==Screen::Skins){
  count=7;
  if(k==0||k==1){invoke(k==0?2:3);return;}
 }
 if(screen==Screen::Loadout)count=3;
 if(screen==Screen::RunLog){
  count=3;
  if(k==0||k==1){invoke(k);return;}
 }
 if(screen==Screen::Downloads)count=4;
 if(screen==Screen::Intro)count=2;
 if(screen==Screen::Difficulty){
  count=4;
  if(k==0||k==1){invoke(k);return;}
 }
 if(screen==Screen::Workshop){
  if(codeOpen)return;
  count=shopCodeButton+1;
  if(k==0||k==1){invoke(shopPageButton);return;}
 }
 if(screen==Screen::Awards)count=2;
 if(screen==Screen::Selfie&&(k==0||k==1)){
  selfiePose=(selfiePose+(k==0?2:1))%3;
  if(sound)playClip(Wood,.2f);
  return;
 }
 if(k==2||k==3){
  int direction=k==2?-1:1;
  do {focused=(focused+count+direction)%count;}
  while((screen==Screen::WhiteOffer&&(focused==blackIdentity||focused==blackTalk)&&!blackCanAsk(focused))||
        (screen==Screen::Index&&indexTab==6&&!tape.available()&&(focused==2||focused==3))||
        (screen==Screen::Upgrade&&((focused<3&&(inputOffers[focused]<0||(selectBanish&&inputOffers[focused]==Recovery)))||(focused==3&&(selectBanish||inIncident()))))||
        (screen==Screen::Cloud&&(focused==2||(!cloudBackup&&focused==7)||
         (!cloudLinked&&focused>=3&&focused<=4)||(!cloudLinked&&focused==6)||
         (cloudLinked&&!cloudLegacy&&focused<2)))||
        (screen==Screen::Paused&&onlineMatch()&&(focused==1||focused==3))||
        (screen==Screen::Title&&((focused==titleDifficulty&&!savedRun.empty())||(focused==titleSandbox&&!sandboxAvailable())))||
        (screen==Screen::Workshop&&focused<shopPageSize&&focused>=workshopRows(workshopPage))||
        (screen==Screen::Loadout&&((focused==1&&!ranks[Kukirin])||(focused==2&&!ranks[Pomeranian]))));
 }
 if(screen==Screen::Title&&(k==0||k==1)){
  if(focused==titlePiece){chosenRole=PieceRole((int(chosenRole)+(k==0?roleCount-1:1))%roleCount);renderRequested=true;}
  else if(focused==0&&savedRun.empty())cycleStarter(k==0?-1:1);
 }

}
static void pointer(int phase,float nx,float ny,bool finger){
 if(finger&&!touch)renderRequested=true;
 touch|=finger;
 const vec2 p(nx*uw,ny*uh);

 if(blackSunActive){blackSun::pointerInput(phase,p);return;}
 if(finger&&debugTouchInput(phase,p))return;
 if(debugConsoleOpen){debugConsolePointer(phase,p);return;}
 if(trailerCountdown>0||irisDuration>0)return;
 if(brassPartyAge>=0){
  if(phase==2&&brassPartyAge>.5f)endBrassParty();
  return;
 }
 if(phase>=4){
  if(screen==Screen::Play){
   multiTouchTap=true;lastBombTap=-10;
   if(phase==5){touchBombWindow=0;touchTauntWait=.12f;}
   else if(phase==4){
    const auto hit=std::find_if(buttons.begin(),buttons.end(),[&](const Button& b){
     return b.id==75&&p.x>=b.x&&p.x<b.x+b.w&&p.y>=b.y&&p.y<b.y+b.h;
    });
    if(hit!=buttons.end()){touchBombWindow=touchTauntWait=0;invoke(75);}
    else if(dragging&&glm::length(stick)>.05f){
     const bool bombReady=onlineSeat==1?guestBuild.ranks[Bomb]&&guestBuild.bomb.cooldown<=0:
                                      ranks[Bomb]&&bomb.cooldown<=0;
     if(bombReady&&touchBombWindow>0&&!hopQueueOpen(onlineSeat==1)){
      touchBombWindow=0;invoke(75);
     }else{
      touchBombWindow=bombReady?.30f:0.f;
      if(onlineMatch())invoke(1);else castle(stick);
     }
    }
   }
  }
  return;
 }
 if(choosing()&&phase==0&&screenAge<choiceDelay){pointerPress=-1;return;}
 if(finger&&phase==0)multiTouchTap=false;
 if(screen==Screen::Play&&mouseLook){
  if(finger&&phase==0)mouseAim={};
  else if(!finger&&phase==1){
   if(nx<0||nx>1||ny<0||ny>1)mouseAim={};
   else{
    vec2 delta(2*nx-1,2*ny-1);
    auto deadZone=[](float v){return std::copysign(std::max(0.f,std::abs(v)-.16f)/.84f,v);};
    mouseAim={deadZone(delta.x),deadZone(delta.y)};
   }
  }
 }
 if(screen==Screen::Index&&indexTab==6&&scrubReplay(phase,p))return;
 if(screen==Screen::DungeonMap&&dungeonMapPointer(phase,p,finger))return;
 int target=-1;
 for(const auto& b:buttons){
  if(p.x>=b.x&&p.x<b.x+b.w&&p.y>=b.y&&p.y<b.y+b.h){target=b.id;break;}
 }
 if(screen==Screen::Surf){
  if(phase==0){audioWake();pointerPress=target;dragging=target<0;}
  if(phase<=1&&dragging)stick={p.x<uw*.5f?-1.f:1.f,0};
  if(phase>=2){
   const bool activate=phase==2&&pointerPress==target&&target>=0;
   pointerPress=-1;dragging=false;stick={};
   if(activate)invoke(target);
  }
  return;
 }
 if(target<0&&screen==Screen::CheckerBattle&&checkerBattle.winner<0)target=checkerTileAt(p);
 if(screen==Screen::Settings&&settingsList<0&&(sliderRow(pointerPress)||phase==0&&sliderRow(target))){
  if(phase==0){finishSliderDrag();audioWake();focused=hovered=pointerPress=target;keyPress=-1;}
  if(phase<=2){
   const auto bound=std::find_if(buttons.begin(),buttons.end(),[](const Button& b){return b.id==pointerPress;});
   if(bound!=buttons.end()){
    const float slider=(p.x-bound->x-sliderMargin)/(bound->w-2*sliderMargin);
    sliderChanged|=adjustSlider(pointerPress,settingRange(pointerPress).at(slider));
   }
  }
  if(phase>=2){
   if(phase==2&&sound&&pointerPress!=volumeSetting+MusicVolume)playClip(MenuDetentCue,.55f);
   finishSliderDrag();pointerPress=-1;hovered=finger?-1:target;renderRequested=true;
  }
  return;
 }
 if(phase!=1||target!=hovered)renderRequested=true;
 if(phase==0){
  audioWake();keyPress=-1;hovered=target;
  pointerPress=target>=0&&target<=4&&knightDraftLocked()?-1:target;
  if(screen==Screen::Play&&target==tauntAction)tauntPointerAge=0;
  if(target>=0){if(target!=settingsDismiss)focused=target;anchor=p;return;}
  if(((screen==Screen::Play||screen==Screen::Counter)&&(finger||!mouseLook))||(screen==Screen::Duel&&finger)){
   if(screen==Screen::Counter)focused=-1;
   dragging=true;anchor=p;stick={};
  }
 }else if(phase==1){
  hovered=target;
  if(target!=tauntAction&&tauntPointerAge>=0)tauntPointerAge=-1;
  if(dragging){vec2 d=(p-anchor)/22.f;float len=glm::length(d);stick=len>1?d/len:d;}
 }else{
  int id=pointerPress;pointerPress=-1;hovered=finger||phase!=2?-1:target;
  if(phase==2&&finger&&!multiTouchTap&&screen==Screen::Play&&id<0&&target<0&&dragging&&
     glm::distance(p,anchor)<5.f&&(onlineSeat==1?guestBuild.ranks[Bomb]:ranks[Bomb])){
   if(screenAge-lastBombTap<.32f&&glm::distance(p,lastBombTapAt)<14.f){invoke(75);lastBombTap=-10;}
   else{lastBombTap=screenAge;lastBombTapAt=p;}
  }
  dragging=false;stick={};
  if(id==tauntAction){
   releaseTaunt(tauntPointerAge,phase==2&&target==id);
  }else if(phase==2&&screen==Screen::Play&&id==1){
   vec2 aim=p-anchor;
   if(!onlineMatch()&&glm::length(aim)>5.f)castle(aim);else if(target==id)invoke(id);
  }else if(phase==2&&id>=0&&id==target){
   keyReleased(id);
   // The left end of the piece rocker is a reverse step, on the same focus stop.
   if(screen==Screen::Title&&id==titlePiece){
    for(const auto& b:buttons)if(b.id==id&&anchor.x<b.x+std::max(24.f,b.w*.5f-72)){chosenRole=PieceRole((int(chosenRole)+roleCount-1)%roleCount);return;}
   }
   invoke(id);
  }
 }
 if(screen==Screen::Duel&&!onlineMatch()&&finger)matchInputs[0].stick=stick;
}
static void resizeGame(int w,int h){
 w=std::max(1,w);h=std::max(1,h);
 if(w==fw&&h==fh)return;
 fw=w;fh=h;renderRequested=worldUploadNeeded=true;
 float scale=std::min(fw/226.f,fh/267.f);
 uw=fw/scale;uh=fh/scale;
}
static void draftSounds(float age,float dt,bool relic,const int* cards){
 if(!sound)return;
 auto crossed=[&](float at){return age<at&&age+dt>=at;};
 int firstRoyal=-1;
 for(int i=0;i<3;i++)if(relic||(cards[i]>=0&&catalog[cards[i]].rarity==Rarity::Royal)){firstRoyal=i;break;}
 if(crossed(draftImpact))playClip(accessibilityMode&&firstRoyal>=0?RoyalCardCue:DraftSlamCue,accessibilityMode?.43f:.59f);
 if(accessibilityMode)return;
 for(int i=0;i<3;i++){
  if(!relic&&cards[i]<0)continue;
  if(crossed(draftEntry(i)+draftTravel*.77f))
   playClip(i==firstRoyal?RoyalCardCue:DraftCardCue,i==firstRoyal?.66f:.31f);
 }
}
// A single accented contact per beat is enough to read a specialization even
// when both rooks trigger several of them together. Reuse the VFX event ring.
// Observe committed attacks after the fixed tick. An interrupted wind-up
// never enters burst, so it cannot leave a delayed release in the mixer.
struct AttackAudio {
 bool winding[N];
 bool royalStrike;
};
static void soundEnemyAttacks(const AttackAudio& before,int oldBeat,float dt){
 // Independent gates keep a weapon contact from swallowing a warning.
 static float wait[2]={};
 for(float& w:wait)w=std::max(0.f,w-dt);
 int clip[2]={-1,-1};
 float gain[2]={};
 const vec2 listener=cameraRook();
 for(int i=0;i<N;++i){
  const auto& u=units[i];
  if(u.hp<=0||before.winding[i]==(u.wind>0))continue;
  const bool release=before.winding[i];
  if(wait[release]>0||(release&&u.burst<=0))continue;
  int id;
  if(u.kind==SweeperKind)id=release?SweepCut:SweepDraw;
  else if(u.kind==MortarKind)id=release?MortarDrop:MortarLift;
  else if(u.kind==BellKind)id=release?BellPeal:BellLift;
  else if(u.kind==1&&u.phase<0)id=release?PinSnap:PinLock;
  else if(u.kind==1)id=release?Slide:Brush;
  else if(u.kind==2)id=release?Slab:Reel;
  else if(u.kind==3)id=release?Brush:Knock;
  else continue;
  const vec2 source=u.kind==MortarKind?vec2(u.ax,u.az):vec2(u.x,u.z);
  const vec2 gap=source-listener;
  const bool ordinary=u.kind<4&&id!=PinLock&&id!=PinSnap;
  const float volume=(ordinary?.30f:release?.56f:.49f)/(1.f+.055f*glm::dot(gap,gap));
  if(volume>gain[release]){gain[release]=volume;clip[release]=id;}
 }
 for(int i=0;i<2;++i)if(gain[i]>.085f){
  playClip(clip[i],gain[i]);wait[i]=.092f;
 }
 if(!court.summoned||court.defeated||debt.active||court.arbiter())return;
 if(oldBeat!=court.beat&&court.warning>0)
  playClip(court.regent()?GlassTell:court.gatekeeper()?GateLift:court.hollowKnight()?HoofTell:IronTell,.56f);
 // A leaping knight lands at the end of the strike. Other bosses hit at its start.
 if(knightLeap()?(before.royalStrike&&court.strike<=0):(!before.royalStrike&&court.strike>0))
  playClip(court.regent()?GlassCut:court.gatekeeper()?GateSlam:court.hollowKnight()?HoofLand:IronStrike,.61f);
}
static float contactCueWait=0;
static void soundImpactMarks(unsigned first,float dt){
 contactCueWait=std::max(0.f,contactCueWait-dt);
 if(!sound||first==nextWorldBurst)return;
 const unsigned count=std::min<unsigned>(nextWorldBurst-first,worldBursts.size());
 int chosen=-1;float best=0;
 for(unsigned i=0;i<count;++i){
  const auto& burst=worldBursts[(nextWorldBurst-1-i)%worldBursts.size()];
  const bool royal=burst.kind==BurstKind::CrownBreak;
  if(burst.age!=0||(!royal&&contactCueWait>0))continue;
  int clip;
  switch(burst.kind){
   case BurstKind::Ram:clip=Slab;break;
   case BurstKind::Fold:case BurstKind::Snare:clip=SpringCatchCue;break;
   case BurstKind::PassSlash:case BurstKind::Fork:clip=BankCutCue;break;
   case BurstKind::Staple:clip=Stamp;break;
   case BurstKind::ShortCircuit:clip=ArcContactCue;break;
   case BurstKind::Bellows:clip=AirPistonCue;break;
   case BurstKind::CrownBreak:clip=BoardMate;break;
   default:continue;
  }
  const vec2 gap=vec2(burst.point.x,burst.point.z)-cameraRook();
  float gain=(royal?.65f:.43f)/(1.f+.06f*glm::dot(gap,gap));
  if(gain>best){best=gain;chosen=clip;}
 }
 if(chosen>=0&&best>.06f){playClip(chosen,best);contactCueWait=.14f;}
}
static void soundToolCycle(const Run& rook,float previousPhase,float previousSerial,float previousArc,float arc,float gain){
 if(rook.serial!=previousSerial){
  if(rook.weapon==Hammer)playClip(AirPistonCue,.30f*gain);
  if(rook.weapon==SpoolSlot)playClip(CardThrow,.24f*gain);
  if(rook.weapon==Chair)playClip(Reel,.19f*gain);
 }
 if(rook.weapon==SpoolSlot&&previousPhase<spoolReturn&&rook.phase>=spoolReturn)
  playClip(SpringCatchCue,.31f*gain);
 const int pulse=int(arc/arcPulseInterval);
 if(pulse>int(previousArc/arcPulseInterval)&&pulse%4==1)playClip(ArcContactCue,.36f*gain);
}
static void startBrassParty(){
 brassPartyAge=0;++brassPartySerial;
 clearInput();refreshSoundtrack();
}
static void soundFoundry(float previous);
static void tickFrame(float elapsed){
 float dt=std::min(std::max(elapsed,0.f),.1f);

 if(blackSunActive){blackSun::tick(dt);return;}
 if(debugConsoleOpen||tickTrailer(dt))return;
 if(irisDuration>0){
  irisElapsed=std::min(irisDuration*2,irisElapsed+dt);
  if(irisMidpoint&&irisElapsed>=irisDuration){
   auto cut=irisMidpoint;irisMidpoint=nullptr;irisElapsed=irisDuration;cut();
  }
  if(irisElapsed>=irisDuration*2){irisDuration=0;boardCut=BoardCut::None;if(screen==Screen::Puzzle)arbiter.boardAge=std::max(arbiter.boardAge,.34f);}
  renderRequested=true;
  return;
 }
 if((shopPulse>0&&shopPulse<=dt)||(redrawPulse>0&&redrawPulse<=dt))renderRequested=true;
 if(draftScreen()){
  const int* draftOffers=coopActive&&coopDraftSeat==1?guestBuild.offers:offers;
  draftSounds(screenAge,dt,screen==Screen::Promotion,draftOffers);
 }
 if(screen==Screen::Index&&indexTab==6)tapePlayer.advance(dt);
 updateScore(dt);
 // A slow first render must not stretch the choice input lock. Paused
 // previews use elapsed time, while the simulation keeps its normal cap.
 menuTime+=dt;
 screenAge+=choosing()?std::clamp(elapsed,0.f,.5f):dt;
 shutterAge+=dt;checkAge+=dt;redrawPulse=std::max(0.f,redrawPulse-dt);shopPulse=std::max(0.f,shopPulse-dt);brassPulse=std::max(0.f,brassPulse-dt);
 if((screen==Screen::Play||screen==Screen::WhiteOffer)&&night.talks.wait>0&&!night.talks.full()){
  float before=night.talks.wait;
  night.talks.wait=std::max(0.f,before-dt);
  if(screen==Screen::WhiteOffer&&std::ceil(before)!=std::ceil(night.talks.wait))renderRequested=true;
 }
 if(screen==Screen::WhiteOffer&&blackDialogue::exchange.tick(dt)){
  if(focused==blackSpeech&&!blackDialogue::exchange.more())focused=whiteLeave;
  checkBlackMention();
  renderRequested=true;
  if(blackDialogue::exchange.closing){show(Screen::Play);return;}
 }
 if(screen==Screen::Victory&&sound&&!accessibilityMode&&endingDuration()>0){
  if(screenAge-dt<.22f&&screenAge>=.22f)playClip(Reel,.49f);
  if(screenAge-dt<1.46f&&screenAge>=1.46f)playClip((endingEvidence&ReservePower)?DoorLift:Stamp,.55f);
  if(screenAge-dt<2.58f&&screenAge>=2.58f)playClip(Shutter,.47f);
 }
 if(screen==Screen::Victory&&victoryFanfarePending&&(accessibilityMode||victoryClock()>=victoryLanding)){
  victoryFanfarePending=false;
  if(sound)playClip(VictoryFanfareCue,.72f);
 }
 if(brassPartyAge>=0){
  brassPartyAge+=dt;
  if(brassPartyAge>=6.f)endBrassParty();
  renderRequested=true;
  return;
 }
 if(!trailerTake&&!onlineMatch()&&profile.brass>=2137&&!(profile.awards&brassPartySeen)&&!saveError){
  Profile next=profile;next.awards|=brassPartySeen;
  if(storeProfile(next,savedRun)){
   startBrassParty();
   return;
  }
 }
 if(!unlockReviewVisible())tickAwards(dt);
 tickUnlockReview(dt);
 if(competitive(screen)){
  matchAccumulator+=dt;
  constexpr float frame=1.f/60;
  while(matchAccumulator>=frame){
   matchAccumulator-=frame;
   if(screen==Screen::Duel){
    int health=duel.players[0].hp+duel.players[1].hp,winner=duel.winner;
    duel.step(frame);
    if(sound&&duel.winner>=0&&duel.winner!=winner)playClip(BossBreakCue,.67f);
    else if(sound&&duel.players[0].hp+duel.players[1].hp<health)playClip(RookDamageCue,.48f);
   }else{
    int lives=checkerBattle.lane[0].lives+checkerBattle.lane[1].lives,winner=checkerBattle.winner;
    checkerBattle.step(frame);
    if(sound&&checkerBattle.winner>=0&&checkerBattle.winner!=winner)playClip(BossBreakCue,.67f);
    else if(sound&&checkerBattle.lane[0].lives+checkerBattle.lane[1].lives<lives)playClip(RookDamageCue,.36f);
   }
   for(auto& input:matchInputs)input.pressed=0;
  }
  return;
 }
 if(screen==Screen::Surf){
  int gate=surfRun.checkpoint,falls=surfRun.falls;
  bool won=surfRun.won;
  float spin=surfRun.spin;
  surfRun.advance(dt,playMovement());
  if(surfRun.won&&!won)paySpillway();
  if(sound&&!won){
   if(surfRun.won)playClip(AwardCue,.61f);
   else if(surfRun.falls!=falls)playClip(Brush,.48f);
   else if(surfRun.checkpoint!=gate)playClip(SpringCatchCue,.44f);
   else if(surfRun.started&&int(spin/trickBeat)!=int(surfRun.spin/trickBeat))
    playClip(trickPunch(surfRun.spin)?SweepCut:Chink,trickPunch(surfRun.spin)?.33f:.15f);
  }
  return;
 }
 if(screen==Screen::Puzzle){if(checkerThrow.active)advanceCheckerThrow(dt);else advanceArbiter(dt);return;}
 if(screen!=Screen::Play)return;
 if(offerEvolution())return;
 for(auto& remaining:tauntTime)remaining=std::max(0.f,remaining-dt);
 if(!onlineMatch())tickTouchActions(dt);
 if(!networkCoop){
  bombDashTap.advance(dt);
  if(coopActive)partnerBombDashTap.advance(dt);
 }
 bool minorSound=false;
 for(int seat=0;seat<(coopActive?2:1);++seat){
  auto& receipt=minorReceipts[seat];
  receipt.left=std::max(0.f,receipt.left-dt);
  const unsigned serial=seat?guestBuild.minorGrantSerial:minorGrantSerial;
  if(serial==receipt.seen)continue;
  receipt.seen=serial;receipt.upgrade=seat?guestBuild.lastMinorUpgrade:lastMinorUpgrade;
  if(receipt.upgrade>=0&&receipt.upgrade<UpgradeCount){
   GuestFighter fighter(seat==1);
   receipt.rank=rankOf(receipt.upgrade);
  }
  if(serial&&(!onlineMatch()||onlineSeat==seat)){receipt.left=minorHold;minorSound=true;}
 }
 if(minorSound&&sound)playClip(MinorLevelCue,.44f);
 pickedPulse=std::max(0.f,pickedPulse-dt);
 castleReadyPulse=std::max(0.f,castleReadyPulse-dt);
 float oldLandmarkNotice=landmarkNoticeTime;
 landmarkNoticeTime=std::max(0.f,landmarkNoticeTime-dt);
 if(sound&&landmarkNotice>=0&&landmarks[landmarkNotice].kind==KnockBell){
  for(float at:{2.77f,2.52f,2.27f})if(oldLandmarkNotice>at&&landmarkNoticeTime<=at)playClip(Wood,.20f);
 }
 hpPulse=std::max(0.f,hpPulse-dt);xpPulse=std::max(0.f,xpPulse-dt);sealPulse=std::max(0.f,sealPulse-dt);
 bankNotice=std::max(0.f,bankNotice-dt);
 bossIntro=std::max(0.f,bossIntro-dt);
 accumulator+=dt;
 constexpr float step=1.f/60;
 while(accumulator+1.e-7f>=step&&screen==Screen::Play){
  accumulator-=step;float serial=g.serial,swing=g.swing;
  effectMix.collecting=true;
  const bool echoPending=echoAt>=0,guestEchoPending=guestBuild.echoAt>=0;
  const unsigned guestShot=guestBuild.rivet.serial,guestReelHits=guestBuild.spoolStrikes;
  const unsigned guestCardHits=guestBuild.cardStrikes,guestChecks=guestBuild.castleChecks;
  const float guestXp=guestRook.xp;
  AttackAudio attackAudio;
  attackAudio.royalStrike=court.strike>0;
  bool airborne[N];
  for(int i=0;i<N;i++){
   airborne[i]=units[i].y>0;
   attackAudio.winding[i]=units[i].wind>0;
  }
  int oldMintBrass=mint.brass,strokes=mint.strokes;float oldMintWarning=mint.warning;
  int hits=court.hits,blocked=court.blocked,earned=runBrass(),beat=court.beat,seals=court.seals;
  const int capturesBefore=court.captures;
  const float beforeRoyalWreck=units[kingSlot].dead;
  bool hadVictory=court.defeated,trialActive=trial.phase==TrialPhase::Running;
  int health=int(g.hp),xp=int(g.xp),kills=int(g.kills);
  unsigned bumps=scooterBumps,shotBefore=rivetShot.serial,elites=eliteCaptures,reelHits=spoolStrikes,cardHits=cardStrikes,checks=castleChecks;bool hadBoss=court.summoned;
  bool castleWasCharging=(onlineSeat==1?guestBuild.castleCooldown:castleCooldown)>0.f;
  float guestSwing=guestRook.swing,guestSerial=guestRook.serial;
  int guestHits=guestBuild.hits,guestBlocks=guestBuild.blocked,doorCue=enemyDoorSound;
  const auto wasCut=field.cut;
  const float beforeCart=field.travelled,priorBrake=field.braked,priorArrival=court.arrival;
  const auto priorDelivery=field.delivery;
  const auto priorBreaks=battleDamage.broken;
  const int guestHealth=int(guestRook.hp),guestKills=int(guestRook.kills);
  auto localBankShot=[]{
   return onlineSeat==1?guestRook.levels[Cards]>=3&&guestBuild.ranks[Piercing]>0:bankShotUnlocked();
  };
  const bool hadBankShot=localBankShot();
  const float beforeBomb=bomb.age,beforeGuestBomb=guestBuild.bomb.age;
  if(coopActive)partnerMove=partnerStick+(networkCoop?vec2(0):padTravel[1])+vec2(float(partnerKeys[1])-partnerKeys[0],float(partnerKeys[3])-partnerKeys[2]);
  if(sandboxRun&&sandboxInvincible)g.inv=std::max(g.inv,.1f);
  const unsigned burstStart=nextWorldBurst;
  const float beforePhase=g.phase,beforeGuestPhase=guestRook.phase;
  const float beforeArc=arcAge,beforeGuestArc=guestBuild.arcAge;
  balance::observedStep(step);
  ageBursts(step);
  const vec2 intent=playMovement();
  const bool wasCollection=debt.active;
  const auto& collector=units[kingSlot];
  const float beforeEntry=collector.wait,beforeShot=collector.vy,beforeCollectorHp=collector.hp,beforeFall=collector.dead;
  const int beforeFloor=court.floor;
  const float beforeMachine=g.clock,trialBefore=trial.time;
  const unsigned beforeReserve=reserveStep;
  const unsigned previousTeamEvent=teamPlay.serial;
  float beforeChest=treasure.age;
  const KnightHop beforeHop[]={knightHop,guestBuild.hop};
  // Sample only the edges that feed the mixer. The geometric attack paths
  // can be much larger than the timers that drive their cues.
  struct MoveCues{
   float trail,orbitLeft,flare,pulse,promoted;
   bool ready,returning;
   MoveCues(const PieceMove& m):trail(m.trail),orbitLeft(m.orbitLeft),flare(m.rush.flare),
      pulse(m.pulse),promoted(m.promoted),ready(m.rush.ready()),returning(m.returning()){}
  };
  const MoveCues beforeMove[]={pieceMove,guestBuild.skill};
  const float beforeDash[]={castleTime,guestBuild.castleTime};
  const float beforeWave[]={hammerWave.age,guestBuild.wave.age};
  const float eventAge=night.age;
  borrowedTime::sample(step);
  tick(step,intent.x,intent.y);
  if(sound&&night.event!=Disturbance::Quiet&&night.age<34){
   if(eventAge<3&&night.age>=3)playClip(night.event==Disturbance::Lockdown?GateSlam:Reel,.62f);
   else if(eventAge<33&&night.age>=33)playClip(DoorLift,.44f);
   else if(activeEvent(Disturbance::Lockdown)&&shutterPhase()<step)playClip(GateSlam,.4f);
  }
  if(borrowedTime::rescue()){
   rig.reset();flashAge=10;effectMix.flush();
   if(sound){playClip(Reel,.62f);playClip(WhiteFreezeCue,.60f);}
   checkpoint(true);continue;
  }
  for(int seat=0;sound&&seat<(coopActive?2:1);++seat){
   const float gain=seat==(onlineSeat==1)?1.f:.50f;
   const auto& skill=seat?guestBuild.skill:pieceMove;
   const auto& oldSkill=beforeMove[seat];
   if(skill.rush.ready()&&!oldSkill.ready)playClip(FirstNote+10,.36f*gain);
   if(skill.rush.flare>oldSkill.flare)playClip(SweepCut,.42f*gain);
   if(roles[seat]==PieceRole::Fishguy){
    const float left=seat?guestBuild.castleTime:castleTime;
    const float cut=PieceMove::scoopTime*(1-PieceMove::scoopStart);
    if(beforeDash[seat]>cut&&left<=cut)playClip(SweepCut,.63f*gain);
   }
   if(roles[seat]==PieceRole::Bishop&&skill.trail>oldSkill.trail)
    playClip(skill.rewind?SweepCut:IrisSlide,.61f*gain);
   if(roles[seat]==PieceRole::Pawn){
    if(skill.pulse>oldSkill.pulse)playClip(skill.blocked?PowerUpCue:Slab,.58f*gain);
    if(skill.promoted==0&&oldSkill.promoted>0)playClip(PowerDownCue,.35f*gain);
   }
   if(roles[seat]==PieceRole::Queen){
    // The local press happens before tick(), the partner's inside tick().
    const bool advanced=skill.orbitLeft<oldSkill.orbitLeft;
    if(skill.orbitLeft>0&&(oldSkill.orbitLeft==0||(advanced&&oldSkill.orbitLeft==PieceMove::courtTime)))
     playClip(SweepDraw,.54f*gain);
    if(skill.returning()&&(!oldSkill.returning||(advanced&&oldSkill.orbitLeft==PieceMove::returnTime)))
     playClip(SweepCut,.58f*gain);
   }
   if(roles[seat]!=PieceRole::Knight)continue;
   const auto& hop=seat?guestBuild.hop:knightHop;
   const auto& old=beforeHop[seat];
   if(old.air>0&&hop.air==0&&hop.grace>0){
    playClip(Landing,.26f*gain);
    if(hop.charged||hop.streak>0)playClip(HoofLand,(.18f+.036f*std::min(hop.streak,4))*gain);
   }
   if(hop.air>old.air&&hop.streak>0)playClip(Brush,.22f*gain);
   if(old.streak<3&&hop.streak>=3)playClip(SpringCatchCue,.52f*gain);
   else if(int(hop.spin/trickBeat)>int(old.spin/trickBeat))
    playClip(trickPunch(hop.spin)?SweepCut:Chink,(trickPunch(hop.spin)?.34f:.17f)*gain);
   if((seat?guestBuild.wave:hammerWave).age<beforeWave[seat])playClip(EchoHit,.68f*gain);
  }
  if(beforeChest<chestFlash&&treasure.age>=chestFlash&&treasure.reward>=0){
   if(sound){
    playClip(MintCashCue,.60f);
    playClip(FirstNote+3+(treasure.reward>=UpgradeCount?2:int(catalog[treasure.reward].rarity))*3,.48f);
   }
   if(!accessibilityMode)emitBurst(BurstKind::Royal,treasure.prize?units[kingSlot].x:treasure.at.x,.65f,treasure.prize?units[kingSlot].z:treasure.at.y);
  }
  if(coopActive&&sound&&teamPlay.serial!=previousTeamEvent&&teamPlay.notice>0&&teamPlay.event!=TeamPlay::Revived)
   playClip(teamPlay.event==TeamPlay::Tandem?CastleCheckCue:FirstNote+7,.48f);
  if(beforeReserve<reserveStep&&screen==Screen::Play){
   if(night.campaign&&reserveStep==3)profile.black.clues|=PowerFound;
   if(sound)playClip(reserveStep==3?MintCashCue:FirstNote+reserveStep*3,.54f);
   checkpoint(true);
  }
  if(sound&&court.floor==beforeFloor&&!wasCollection){
   soundFoundry(beforeMachine);
   if(trialActive&&trial.phase==TrialPhase::Expired)playClip(GateSlam,.38f);
   if(trialActive&&trial.phase==TrialPhase::Running){
    if(court.captures>capturesBefore)
     playClip(FirstNote+std::min(11,(court.captures-trial.captures)*11/trialTarget()),.23f);
    if(trial.time<3.f&&std::ceil(trialBefore)>std::ceil(trial.time))playClip(Stamp,.32f);
   }
  }
  if(inIncident()&&incidentTicks<UINT32_MAX)++incidentTicks;
  if(!coopActive)tape.record();
  if(wasCollection&&debt.active){
   if(sound&&beforeEntry>0){
    const float then=kwietekIntroTime-beforeEntry,now=kwietekIntroTime-collector.wait;
    if(then<.58f&&now>=.58f)playClip(KwietekDemandCue,.86f);
    if(then<4.48f&&now>=4.48f)playClip(KwietekCollectionCue,.86f);
   }
   if(sound&&collector.vy>beforeShot&&collector.vy>0)playClip(RivetShotCue,.72f);
   if(sound&&collector.hp<=0&&beforeFall>kwietekWinTime-kwietekStampAt&&
      collector.dead<=kwietekWinTime-kwietekStampAt)playClip(Stamp,.88f);
   if((beforeEntry>0&&collector.wait<=0)||(beforeCollectorHp>0&&collector.hp<=0))refreshSoundtrack();
  }
  if(wasCollection!=bool(debt.active)||(wasCollection&&beforeFloor!=court.floor)){
   rig.reset();checkpoint(true);refreshSoundtrack();
   if(wasCollection&&!debt.active&&!accessibilityMode){runIris=true;screenAge=0;}
  }

  if(balance::active&&networkCoop&&onlineDrafts[onlineSeat].pending&&!balance::offered){
   GuestFighter seat(onlineSeat==1);balance::offer(false);
  }
  if(sound){
   auto hearBlast=[](float previous,const BombState& blast,bool doubleFire){
    if(previous<0)return;
    const bool first=previous<bombFuse&&blast.age>=bombFuse;
    const float repeatAt=bombFuse+bombRepeatDelay;
    const bool repeat=doubleFire&&previous<repeatAt&&blast.age>=repeatAt;
    if(!first&&!repeat)return;
    const float distance=glm::distance(blast.target,cameraRook());
    playClip(repeat?MortarDrop:BombBlastCue,(repeat?.48f:.60f)/(1.f+.06f*distance));
   };
   const bool guestLocal=coopActive&&onlineSeat==1;
   const float separation=coopActive?glm::distance(partnerPosition(),vec2(g.x,g.z)):0;
   const float farGain=1.f/(1.f+.16f*separation);
   soundToolCycle(g,beforePhase,serial,beforeArc,arcAge,guestLocal?farGain:1.f);
   if(coopActive)soundToolCycle(guestRook,beforeGuestPhase,guestSerial,beforeGuestArc,guestBuild.arcAge,guestLocal?1.f:farGain);
   auto contacts=[](const RivetShot& shot,unsigned serial,bool echo,float gain){
    if(shot.serial!=serial){
     playClip(RivetShotCue,.67f*gain);
     if(shot.count)playClip(RivetHitCue,.46f*gain);
    }
    if(echo)playClip(EchoHit,.58f*gain);
   };
   contacts(rivetShot,shotBefore,echoPending&&echoAt<0,guestLocal?farGain:1.f);
   if(coopActive)contacts(guestBuild.rivet,guestShot,guestEchoPending&&guestBuild.echoAt<0,guestLocal?1.f:farGain);
   hearBlast(beforeBomb,bomb,ranks[Overclock]);
   if(coopActive)hearBlast(beforeGuestBomb,guestBuild.bomb,guestBuild.ranks[Overclock]);
  }
  captureCueWait=std::max(0.f,captureCueWait-step);
  const int captures=court.captures-capturesBefore;
  if(sound&&captures>0&&captureCueWait==0&&court.defeated==hadVictory){
   // One cracking sound for the whole strike. Let the crown take precedence.
   const bool localHit=onlineSeat==1?guestRook.kills>guestKills:g.kills>kills;
   const float distance=coopActive&&!localHit?glm::distance(partnerPosition(),vec2(g.x,g.z)):0.f;
   const bool crowd=captures>1;
   playClip(crowd?CaptureScatterCue:CaptureSnapCue,(crowd?.64f:.50f)/(1.f+.13f*distance));
   captureCueWait=crowd?.17f:.09f;
  }
  soundImpactMarks(burstStart,step);
  if(sound&&priorDelivery==Delivery::Moving&&fieldEnabled()){
   if(!delivering())playClip(field.delivery==Delivery::Intercepted?MintCashCue:GateSlam,.62f);
   else if(!wasCut&&field.cut)playClip(Hinge,.61f);
   else if(!priorBrake&&field.braked>0)playClip(SpringCatchCue,.68f);
   else if(court.arrival<=0){
    float range=glm::distance(cameraRook(),convoyRoad().at(field.travelled));
    if(priorArrival>0||int(beforeCart/6)!=int(field.travelled/6))playClip(ConvoyBell,.58f/(1+.075f*range));
    if(range<9&&int(beforeCart*2.7f)!=int(field.travelled*2.7f))
     playClip(int(field.travelled*2.7f)%2?Knock:Chink,.30f/(1+.22f*range));
   }
  }
  if(sound&&(battleDamage.broken&~priorBreaks)&&glm::distance(lastFixtureBreak,cameraRook())<8.f)playClip(CaptureScatterCue,.46f);
  if(sound&&enemyDoorSound>doorCue&&std::any_of(enemyDoors.begin(),enemyDoors.end(),[](const EnemyDoor& door){
   return door.queued>0&&glm::distance(door.wall,cameraRook())<8.f;
  }))playClip(DoorLift,.39f);
  int lost=court.hits!=hits?court.lastLoss:0;
  if(!hadBankShot&&localBankShot())bankNotice=1.6f;
  if(ownedStock(BrassRatingStock)){
   int nearby=0,guestNearby=0;
   for(const auto& unit:units){
    if(unit.hp<=0)continue;
    float dx=unit.x-g.x,dz=unit.z-g.z;
    nearby+=dx*dx+dz*dz<16.f;
    if(coopActive){
     dx=unit.x-guestRook.x;dz=unit.z-guestRook.z;
     guestNearby+=dx*dx+dz*dz<16.f;
    }
   }
   upgradeFit.observe(step,lost,std::max(0,int(g.hp)-health+lost),nearby,std::max(0,int(g.kills)-kills));
   if(coopActive){
    int guestLost=guestHits!=guestBuild.hits?guestBuild.lastLoss:0;
    guestUpgradeFit.observe(step,guestLost,std::max(0,int(guestRook.hp)-guestHealth+guestLost),
      guestNearby,std::max(0,int(guestRook.kills)-guestKills));
   }
  }
  stepLessons(seals);
  if(castleWasCharging&&(onlineSeat==1?guestBuild.castleCooldown:castleCooldown)==0.f)castleReadyPulse=.47f;
  if(g.hp>health){hpGain=int(g.hp)-health;hpPulse=.68f;if(sound)playClip(RepairPickup,.61f);}
  if(g.xp>xp){xpGain=int(g.xp)-xp;xpPulse=.32f;}
  static float pickupWait=0;
  pickupWait=std::max(0.f,pickupWait-step);
  if(sound&&pickupWait==0&&court.seals==seals&&
     (onlineSeat==1?guestRook.xp>guestXp:g.xp>xp)){
   playClip(ShardPickup,.23f);
   pickupWait=.12f;
  }
  if(sound&&coopActive&&guestRook.hp>guestHealth)playClip(RepairPickup,onlineSeat==1?.61f:.34f);
  if(court.seals>seals){sealPulse=.62f;if(sound)playClip(SealPickup,.69f);}
  const bool mainCheck=castleChecks>checks,guestCheck=coopActive&&guestBuild.castleChecks>guestChecks;
  if(mainCheck||guestCheck){
   checkSeat=guestCheck&&(!mainCheck||onlineSeat==1);
   lastCheck=checkSeat?guestBuild.castleImpact:castleImpact;
   checkReady=(checkSeat?guestBuild.castleCooldown:castleCooldown)<=0;
   checkAge=0;
   if(sound)playClip(CastleCheckCue,onlineMatch()&&onlineSeat!=checkSeat?.54f:.93f);
  }
  if(!hadBoss&&court.summoned){bossIntro=1.2f;if(sound)playClip(BossArriveCue,.76f);}
  if(hadBoss&&!wasCollection&&!debt.active&&units[kingSlot].hp>0){
   const auto& boss=units[kingSlot];
   if(sound&&beforeEntry>royalEntryTime*.72f&&boss.wait<=royalEntryTime*.72f)
    playClip(court.regent()?GlassTell:court.hollowKnight()?HoofTell:Hinge,.43f);
   if(beforeEntry>royalTouchdown&&boss.wait<=royalTouchdown){
    if(sound)playClip(court.regent()?GlassCut:court.hollowKnight()?HoofLand:GateSlam,.68f);
   }
  }
  if(sound&&mint.strokes>strokes)playClip(Reel,.44f);
  if(sound&&oldMintWarning>0&&mint.warning==0)playClip(HammerHit,.61f);
  bool award=g.kills>0&&unlockAward(FirstCapture);
  award|=collectWeaponFeats();
  if(eliteCaptures!=elites)award|=unlockAward(EliteCapture);
  if(mint.brass>oldMintBrass){
   emitBurst(BurstKind::Royal,mintCenter.x,.38f,mintCenter.y);
   if(sound)playClip(MintCashCue,.75f);
   unlockAward(FirstMint);award=true;
  }
  if(sound&&hadVictory&&beforeRoyalWreck>bossBreakDuration-crownSettleTime&&
     (units[kingSlot].dead<=bossBreakDuration-crownSettleTime||g.mode==5||g.mode==7))
   playClip(FirstNote+9,.47f);
  if(court.defeated&&!hadVictory){
   if(sound){
    const auto& boss=units[kingSlot];
    float distance=glm::distance(vec2(boss.x,boss.z),cameraRook());
    playClip(RoyalShearCue,.82f/(1.f+.06f*distance));
   }
   award|=unlockAward(RoyalCapture);
   if(court.gatekeeper())award|=unlockAward(GateBroken);
   if(court.hollowKnight())award|=unlockAward(KnightFallen);
  }
  if(trialActive&&trial.phase==TrialPhase::Won){
   if(sound)playClip(TrialWinCue,.76f);
   emitBurst(BurstKind::Royal,g.x,.33f,g.z);
   award|=unlockAward(TrialVictory);
  }
  if(night.refused&&court.defeated&&whitePresent()&&g.mode==1&&g.hp>0){
   // The crown can land under the player. Freeze before it becomes collectible.
   if(night.campaign)profile.black.clues|=Proved;
   else night.refused=0;
   whiteCenter={g.x,g.z};
   for(const vec2 offset:{vec2(.85f,0),vec2(-.85f,0),vec2(0,-.85f),vec2(0,.85f)}){
    const vec2 p=vec2(g.x,g.z)+offset;
    if(dungeon.clear(g.x,g.z,p.x,p.y,.3f)){whiteCenter=p;break;}
   }
   speakToBlack();
  }
  if(award)checkpoint();
  if(runBrass()>earned){brassGained=runBrass()-earned;brassPulse=.85f;}
  if(sound&&(spoolStrikes!=reelHits||(coopActive&&guestReelHits!=guestBuild.spoolStrikes)))playClip(SpoolImpactCue,.54f);
  cardCueWait=std::max(0.f,cardCueWait-step);
  if(sound&&(cardStrikes!=cardHits||(coopActive&&guestCardHits!=guestBuild.cardStrikes))&&cardCueWait<=0){playClip(CardStick,.62f);cardCueWait=.09f;}
  if(sound&&beforeFloor==court.floor)soundEnemyAttacks(attackAudio,beat,step);
  if(sound&&(onlineSeat==1?guestHits!=guestBuild.hits:hits!=court.hits))playClip(RookDamageCue,.76f);
  else if(sound&&coopActive&&onlineSeat<0&&guestHits!=guestBuild.hits)playClip(RookDamageCue,.52f);
  if(sound&&coopActive&&(onlineSeat==1||glm::distance(partnerPosition(),vec2(g.x,g.z))<5.f)){
   if(guestSwing!=guestRook.swing)playClip(guestRook.weapon==Hammer?HammerDrive:ChairClang,.63f);
   if(guestSerial!=guestRook.serial&&guestRook.weapon==Cards)playClip(CardCut,.59f);
  }
  if(sound&&(onlineSeat==1?guestBlocks!=guestBuild.blocked:blocked!=court.blocked))playClip(RookGuardCue,.82f);
  else if(sound&&coopActive&&onlineSeat<0&&guestBlocks!=guestBuild.blocked)playClip(RookGuardCue,.58f);
  if(sound&&bumps!=scooterBumps)playClip(SpoolImpactCue,.43f);
  flashAge+=step;guestFlashAge+=step;landWait-=step;
  if(guestSwing!=guestRook.swing)guestFlashAge=0;
  if(serial!=g.serial&&g.weapon==Cards&&sound)playClip(CardCut,.72f);
  if(swing!=g.swing){
   flashAge=0;
   if(sound)playClip(g.weapon==Hammer?HammerDrive:ChairClang,.72f);
  }
  for(int i=0;i<N&&landWait<=0;i++)if(airborne[i]&&units[i].hp>0&&units[i].y==0){
   emitBurst(BurstKind::Dust,units[i].x,.075f,units[i].z);
   if(sound&&i!=kingSlot)playClip(Landing,.42f/(1.f+.12f*glm::distance(cameraRook(),vec2(units[i].x,units[i].z))));
   landWait=.12f;
  }
  if(!networkCoop){
   const unsigned previousFootfall=rig.footfalls();
   rig.step(step,accessibilityMode);
   rig.pullLook(step,float(fw)/fh,mouseLook?mouseAim:vec2(0));
   const unsigned footfall=rig.footfalls();
   if(sound&&footfall!=previousFootfall)
    playClip(footfall%2?CeilingTing:CeilingTingAlt,.11f*(.68f+.32f*rig.legPresence));
  }
  worldUploadNeeded=true;
  effectMix.flush();
  if(practiceCleared()){
   show(Screen::Over);if(sound)playClip(Stamp,.66f);break;
  }
  if(g.mode==6){
   checkpoint();
   if(onlineMatch()?onlineDumbassMode:dumbassMode)irisCut(openArbiter,.16f);
   else foldBoard(BoardCut::Enter,openArbiter);
   break;
  }
  if(g.mode==5){show(Screen::Promotion);checkpoint();}

  if(g.mode==7){
   const bool crossover=blackSun::eligible(sandboxRun,coopActive,inIncident(),runWon,court.floor,runFinalFloor);
   if(inIncident())finishIncident(true);
   if(!sandboxRun&&!coopActive){
    if(whiteDeal!=WhiteDeal::None)profile.black.result=2;
    creditRunProgress(profile.lifetime,runProgress(g,court.floor,runWon));
    recordRunResult(RunResult::Victory);
    awardPieceCrown(profile,roles[0]);
    unlockAward(FinalCrown);
    if(endingEvidence)unlockAward(endingEvidence==ShiftRegister?RegisterEnding:endingEvidence==ReservePower?LiftEnding:ShiftEnding);
    if(lastOperator()){profile.black.clues|=Released;unlockAward(LastOperator);}
    if(runFinalFloor==9)unlockAward(NinthCrown);
    if(runFinalFloor==10)unlockAward(TenthCrown);
    if(runDifficulty>0)unlockAward(Ascendant);
    if(court.hits==0)unlockAward(FlawlessCourt);
    if(mint.brass>=mintPayout*runFinalFloor)unlockAward(MasterMinter);
    if(runDifficulty==profile.highestDifficulty&&runDifficulty<maximumDifficulty)runUnlocks.ascension=++profile.highestDifficulty;
    if(runDifficulty>=3&&court.hits==0)unlockAward(Unbroken);
    if(runDifficulty>=2&&std::count_if(std::begin(weaponUpgradeIds),std::end(weaponUpgradeIds),[](int id){return rankOf(id)>0;})==1)
     unlockAward(LoneBastion);
    if(runDifficulty==maximumDifficulty){profile.awards|=sandboxEarned;unlockAward(BlackStandard);}
   }

   if(crossover)blackSun::begin(false);
   show(Screen::Victory,1);
   victoryFanfarePending=true;
   checkpoint(true);
  }
  if(g.mode==2){show(Screen::Upgrade);checkpoint();}
  if(screen==Screen::Play&&(saveClock+=step)>=2.f)checkpoint();
  if(g.mode==3){
   if(inIncident())finishIncident(false);
   if(!sandboxRun&&!coopActive){
    if(whiteDeal!=WhiteDeal::None&&!runWon)profile.black.result=1;
    auto& lost=profile.black.lost;
    lost={};lost.floor=std::min(255,court.floor);lost.skin=equippedRook();
    lost.role=uint8_t(activeRole());lost.primary=uint8_t(g.weapon);lost.relics=balance::relicBits();
    lost.level=std::min(255,int(g.level));
    for(int id=0;id<UpgradeCount;id++)lost.rank[id]=std::min(255,rankOf(id));
    for(int i=0;i<weaponKinds;i++)lost.finish[i]=equippedWeapon(i);
    if(tape.available()){
     lost.frames=std::min(32,tape.count);
     for(int i=0;i<lost.frames;i++){
      const auto& f=tape.at(tape.count-lost.frames+i);
      vec2 enemy=f.rook;float distance=1000;
      for(int j=0;j<f.count;j++){
       float d=glm::distance(f.pieces[j].at,f.rook);
       if(d<distance){enemy=f.pieces[j].at;distance=d;}
      }
      auto quantize=[](float v){return int8_t(std::clamp(std::round(v*12.f),-127.f,127.f));};
      lost.trace[i]={quantize(f.rook.x-g.x),quantize(f.rook.y-g.z),quantize(enemy.x-g.x),quantize(enemy.y-g.z)};
     }
    }
    recordDefeat();
    saveProgress({});best=std::max(best,int(g.score));savePrefs();
   }
   show(Screen::Over);
   if(sound)playClip(CaptureScatterCue,.57f);
  }
 }
}
#include "landmark_art.hpp"
#include "floor_art.hpp"
#include "floor_light.hpp"
static const char* currentFloorName(){
 if(route==Route::Foundry)return "FOUNDRY";
 if(route==Route::Treasury)return "TREASURY";
 if(route==Route::Archive)return "ARCHIVE";
 if(route==Route::Subbasement)return "SUBBASEMENT";
 return floorNames[floorThemeIndex(court.floor)];
}
#include "variation_art.hpp"
#include "reinforcement_art.hpp"
#include "architecture.hpp"
#include "floor_sections.hpp"
#include "kwietek_art.hpp"
#include "white_art.hpp"
#include "dance_art.hpp"
static void createMap(){
 if(enemyDoorGeneration!=dungeon.generation)resetEnemyDoors();
 mapMesh.clear();
 const int theme=debt.active?int(FloorTheme::Conservatory):foundryWorks()?int(FloorTheme::Boilerworks):route==Route::Treasury?int(FloorTheme::Assay):
                 route==Route::Archive?int(FloorTheme::Records):route==Route::Subbasement?int(FloorTheme::Signals):floorThemeIndex(court.floor);
 if(drawnGeneration!=dungeon.generation){
  floorLight::bake(FloorTheme(theme));
  architecture::build(FloorTheme(theme));
  floorSections::prepare(FloorTheme(theme));
  architecture::upload();
 }
 constexpr float half=Dungeon::tile*.5f;
 auto edge=[](int cell){return Dungeon::center(cell)-half;};
 std::array<unsigned char,Dungeon::area> remaining=floorSections::deck;
 // Merge the remaining coplanar runs around the open channels.
 for(int z=1;z<Dungeon::side-1;z++)for(int x=1;x<Dungeon::side-1;x++){
  if(!remaining[Dungeon::index(x,z)])continue;
  int endX=x+1,endZ=z+1;
  while(remaining[Dungeon::index(endX,z)])++endX;
  while(endZ<Dungeon::side-1){
   auto row=remaining.begin()+Dungeon::index(x,endZ);
   if(std::find(row,row+(endX-x),0)!=row+(endX-x))break;
   ++endZ;
  }
  for(int row=z;row<endZ;row++)std::fill_n(remaining.begin()+Dungeon::index(x,row),endX-x,0);
  // Overlap adjacent runs just enough to close rasterisation cracks at
  // T junctions. World-space paving remains continuous over the join.
  constexpr float lap=.004f;
  floorSections::panel(mapMesh,edge(x)-lap,edge(endX)+lap,edge(z)-lap,edge(endZ)+lap,0,1,12);
 }

 mapMesh.insert(mapMesh.end(),floorSections::sections.begin(),floorSections::sections.end());
 // Play spaces keep their own floor markings all the way to the doorway.
 if(dungeon.authored){
  for(const auto& room:dungeon.rooms){
   float cx=Dungeon::center(room.center.x),cz=Dungeon::center(room.center.z);
   auto strip=[&](float x,float z,float w,float h,int ink){
    if(dungeon.fits(cx+x,cz+z,std::max(w,h)*.5f+.01f))
     quad(mapMesh,{cx+x-w*.5f,.014f,cz+z-h*.5f},{cx+x+w*.5f,.014f,cz+z-h*.5f},
          {cx+x+w*.5f,.014f,cz+z+h*.5f},{cx+x-w*.5f,.014f,cz+z+h*.5f},1,ink);
   };
   if(room.role==Dungeon::Role::Arena){
    for(float side:{-1.f,1.f})for(float end:{-1.f,1.f}){
     strip(side*2.15f,end*2.38f,.46f,.10f,6);
     strip(side*2.38f,end*2.15f,.10f,.46f,6);
    }
   }else if(room.role==Dungeon::Role::BrassVault||room.role==Dungeon::Role::FieldVault){
    for(float x:{-.45f,0.f,.45f})strip(x,1.51f,.11f,.44f,6);
   }else if(room.role==Dungeon::Role::Combat){
    if(dungeon.district==Dungeon::District::Archives){
     for(float x:{-1.42f,1.42f})for(float z:{-1.4f,0.f,1.4f})strip(x,z,.075f,.85f,7);
    }else if(dungeon.district==Dungeon::District::Foundry){
     for(int i=-2;i<=2;++i)strip(i*.43f,1.65f,.14f,.38f,i%2?7:6);
    }else{
     for(float z:{-2.f,2.f}){
      strip(0,z,2.1f,.075f,7);
      strip(0,z*.92f,.45f,.085f,6);
     }
    }
   }
  }
 }
 for(int i=0;i<9;i++){
  const auto &room=dungeon.rooms[i];
  for(int sx:{-1,1})for(int sz:{-1,1}){
   float x=Dungeon::center(room.center.x+sx*(room.rx-1)),z=Dungeon::center(room.center.z+sz*(room.rz-1));
   if(!dungeon.fits(x,z,.38f))continue;
   for(int j=0;j<1+i%3;j++){
    float a=x+.12f*sx*j;
    float lowZ=std::min(z,z+.36f*sz),highZ=std::max(z,z+.36f*sz);
    quad(mapMesh,{a,.01,lowZ},{a,.01,highZ},{a+.05f,.01,highZ},{a+.05f,.01,lowZ},1,6);
   }
  }
 }
 if(!inPractice()&&!debt.active){
  bakeLandmarks(mapMesh);
  if(route==Route::Treasury)bakeVaultDial(mapMesh);
  bakeFloorReliefs(mapMesh,static_cast<FloorTheme>(theme));
 }
 // The wider portrait field of view and the selfie lens can see above
 // the cornice. Close the hall with an inward-facing coffered ceiling.
 constexpr float extent=Dungeon::side*Dungeon::tile*.5f;
 quad(mapMesh,{-extent,4.2f,-extent},{extent,4.2f,-extent},
      {extent,4.2f,extent},{-extent,4.2f,extent},.42f,65);
 glBindBuffer(GL_ARRAY_BUFFER,buffers[0]);glBufferData(GL_ARRAY_BUFFER,mapMesh.size()*sizeof(Vertex),mapMesh.data(),GL_STATIC_DRAW);
 drawnGeneration=dungeon.generation;drawnDamageRevision=damageRevision;
}
#include "impact.hpp"
// The themed dungeon is drawn at half the display width and height.
struct ThemeWorldBuffer {
 GLuint framebuffer=0,color=0,depth=0;
 int width=0,height=0;
 bool complete=false;

 bool bind(int w,int h){
  if(!framebuffer){
   glGenFramebuffers(1,&framebuffer);
   glGenRenderbuffers(1,&color);
   glGenRenderbuffers(1,&depth);
  }
  glBindFramebuffer(GL_FRAMEBUFFER,framebuffer);
  if(w!=width||h!=height){
   width=w;height=h;
   glBindRenderbuffer(GL_RENDERBUFFER,color);
   glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA8,w,h);
   glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,color);
   glBindRenderbuffer(GL_RENDERBUFFER,depth);
   glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,w,h);
   glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
   glBindRenderbuffer(GL_RENDERBUFFER,0);
   complete=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
  }
  if(!complete)glBindFramebuffer(GL_FRAMEBUFFER,0);
  return complete;
 }

 void present(int w,int h)const{
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);
  glBindFramebuffer(GL_READ_FRAMEBUFFER,framebuffer);
  glBlitFramebuffer(0,0,width,height,0,0,w,h,GL_COLOR_BUFFER_BIT,GL_NEAREST);
  glBindFramebuffer(GL_FRAMEBUFFER,0);
 }
};
static ThemeWorldBuffer themeWorld;

struct SelfieDepthBuffer {
 GLuint framebuffer=0,texture=0,fallbackTexture=0;
 int width=0,height=0;
 bool complete=false;

 bool bind(int w,int h,GLuint target){
  if(!framebuffer){
   glGenFramebuffers(1,&framebuffer);
   glGenTextures(1,&texture);
  }
  glBindFramebuffer(GL_FRAMEBUFFER,framebuffer);
  glActiveTexture(GL_TEXTURE8);
  if(w!=width||h!=height){
   width=w;height=h;
   glBindTexture(GL_TEXTURE_2D,texture);
   glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,w,h,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
   glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,texture,0);
   const GLenum none=GL_NONE;
   glDrawBuffers(1,&none);glReadBuffer(GL_NONE);
   complete=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
  }
  // The scene shader must not sample a texture attached to its current target.
  glBindTexture(GL_TEXTURE_2D,fallbackTexture);
  glActiveTexture(GL_TEXTURE0);
  if(!complete)glBindFramebuffer(GL_FRAMEBUFFER,target);
  return complete;
 }

 void sample(GLuint target)const{
  glBindFramebuffer(GL_FRAMEBUFFER,target);
  glActiveTexture(GL_TEXTURE8);
  glBindTexture(GL_TEXTURE_2D,texture);
  glActiveTexture(GL_TEXTURE0);
 }
};
static SelfieDepthBuffer selfieDepth;
#include "occlusion.hpp"

struct ScenePrograms {GLuint actors=0,ink=0,dungeon=0;};
static std::array<ScenePrograms,ThemeCount> scenePrograms;

static void setThemeEye(vec3 eye){
 currentThemeEye=eye;
 const bool echo=(lightingFlags&MintEcho)&&!accessibilityMode&&screen==Screen::Play&&mint.cleared&&mintReceipt>1.18f;
 const float travel=echo?(2.f-mintReceipt)*8.8f:0;
 glUseProgram(dungeonProgram);glUniform3fv(dungeonThemeEye,1,glm::value_ptr(eye));
 glUniform3f(dungeonWave,mintCenter.x,mintCenter.y,travel);
 glUseProgram(mapProgram);glUniform3fv(mapThemeEye,1,glm::value_ptr(eye));
 glUniform3f(mapWave,mintCenter.x,mintCenter.y,travel);
 glUseProgram(prog);glUniform3fv(sceneThemeEye,1,glm::value_ptr(eye));
}

static GLuint linkSceneProgram(GLuint vertex,const std::string& defines){
 std::string source(frag);
 source.insert(source.find('\n')+1,defines);
 const GLuint shader=compile(GL_FRAGMENT_SHADER,source.c_str());
 const GLuint program=glCreateProgram();
 glAttachShader(program,vertex);glAttachShader(program,shader);
 glLinkProgram(program);
 glDeleteShader(shader);
 GLint linked=0;glGetProgramiv(program,GL_LINK_STATUS,&linked);
 if(!linked){char msg[2048];glGetProgramInfoLog(program,sizeof msg,nullptr,msg);fprintf(stderr,"%s\n",msg);exit(1);}
 return program;
}

static void selectScenePrograms(int theme){
 auto& programs=scenePrograms[theme];
 if(prog&&prog==programs.actors)return;
 if(!programs.actors){
  // Compile only the active material code, and reuse it when the theme returns.
  static_assert(ClassicTheme==0&&Theme2011==1&&StainedGlassTheme==2&&FeltTheme==3);
  const std::string material="#define MATERIAL_THEME "+std::to_string(theme)+"\n";
  const GLuint vertex=compile(GL_VERTEX_SHADER,vert);
  programs.actors=linkSceneProgram(vertex,material);
  programs.dungeon=linkSceneProgram(vertex,material+"#define OPAQUE_MAP\n#define DUNGEON_ONLY\n");
  glDeleteShader(vertex);
  std::string mapVertex(vert);
  mapVertex.insert(mapVertex.find('\n')+1,"#define CARD_INSTANCES\n");
  const GLuint instancedVertex=compile(GL_VERTEX_SHADER,mapVertex.c_str());
  programs.ink=linkSceneProgram(instancedVertex,material+"#define OPAQUE_MAP\n");
  glDeleteShader(instancedVertex);
 }
 prog=programs.actors;mapProgram=programs.ink;dungeonProgram=programs.dungeon;
 glUseProgram(prog);uEye=glGetUniformLocation(prog,"eye");uVP=glGetUniformLocation(prog,"vp");
 uDither=glGetUniformLocation(prog,"inverseDitherCell");uAccent=glGetUniformLocation(prog,"accent");
 uDark=glGetUniformLocation(prog,"darkPalette");
 uSelfieDepthMode=glGetUniformLocation(prog,"selfieDepthMode");
 glUniform1i(glGetUniformLocation(prog,"selfieSubjectDepth"),8);
 sceneThemeEye=glGetUniformLocation(prog,"themeEye");
 mapVP=glGetUniformLocation(mapProgram,"vp");
 mapAccent=glGetUniformLocation(mapProgram,"accent");
 mapDither=glGetUniformLocation(mapProgram,"inverseDitherCell");
 mapDark=glGetUniformLocation(mapProgram,"darkPalette");
 mapThemeEye=glGetUniformLocation(mapProgram,"themeEye");
 glUseProgram(dungeonProgram);
 glUniform1i(glGetUniformLocation(dungeonProgram,"lightField"),10);
 glUniform1i(glGetUniformLocation(dungeonProgram,"paving"),11);
 glUniform1f(glGetUniformLocation(dungeonProgram,"invWorldSpan"),1.f/(Dungeon::side*Dungeon::tile));
 dungeonVP=glGetUniformLocation(dungeonProgram,"vp");
 dungeonAccent=glGetUniformLocation(dungeonProgram,"accent");
 dungeonDither=glGetUniformLocation(dungeonProgram,"inverseDitherCell");
 dungeonAccessibility=glGetUniformLocation(dungeonProgram,"accessibleDungeon");
 dungeonDark=glGetUniformLocation(dungeonProgram,"darkPalette");
 dungeonThemeEye=glGetUniformLocation(dungeonProgram,"themeEye");
 auto bindWave=[](GLuint program){
  glUseProgram(program);
  glUniform1i(glGetUniformLocation(program,"mintArrival"),15);
  glUniform1f(glGetUniformLocation(program,"inverseMintSpan"),1.f/(floorLight::echoCells*Dungeon::tile));
  return glGetUniformLocation(program,"mintWave");
 };
 dungeonWave=bindWave(dungeonProgram);mapWave=bindWave(mapProgram);
 cardInstanced=glGetUniformLocation(mapProgram,"instancedCards");
 glUseProgram(mapProgram);glUniform1i(glGetUniformLocation(mapProgram,"fractureMask"),3);
 glUseProgram(prog);glUniform1i(glGetUniformLocation(prog,"fractureMask"),3);
 glUniform1i(glGetUniformLocation(prog,"spritesOverhead"),4);
 glUniform1i(glGetUniformLocation(prog,"kwietekAtlas"),5);
 glUniform1i(glGetUniformLocation(prog,"whiteAtlas"),6);
 glUniform1i(glGetUniformLocation(prog,"danceAtlas"),7);
 glUniform1i(glGetUniformLocation(prog,"variationAtlas"),9);
 setThemeEye(currentThemeEye);
}

static void initGame(){
 themeWorld={};selfieDepth={};ambient={};floorLight::init();architecture::init();
 kwietekTexture=whiteTexture=danceTexture=variationTexture=0;
 if(clips[0].empty())decodeRecordings();
 drawnGeneration=0;displayedTheme=-1;activeAccent=activeDither=activeAccessibility=activeDark=-1;
 scenePrograms={};
 prog=0;
 currentThemeEye=vec3(0);
 selectScenePrograms(ClassicTheme);
 GLuint tex;
 glGenVertexArrays(worldBuffers,vertexArrays);glGenBuffers(worldBuffers,buffers);glGenBuffers(2,uiElements);
 graphUploadNeeded=renderRequested=worldUploadNeeded=true;
 for(int v=0;v<worldBuffers;v++){
  glBindVertexArray(vertexArrays[v]);glBindBuffer(GL_ARRAY_BUFFER,buffers[v]);
  if(v==2||v==3)glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,uiElements[v-2]);
  glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),nullptr);
  glVertexAttribPointer(1,1,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,tone));
  glVertexAttribPointer(2,4,GL_UNSIGNED_BYTE,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,kind));
  for(int i=0;i<3;i++)glEnableVertexAttribArray(i);
 }
 const auto fractures=makeFractureMask();
 GLuint fractureTexture;
 glGenTextures(1,&fractureTexture);glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,fractureTexture);
 glTexImage2D(GL_TEXTURE_2D,0,GL_R8,tileSize,tileSize,0,GL_RED,GL_UNSIGNED_BYTE,fractures.data());
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glActiveTexture(GL_TEXTURE0);
 glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);auto atlas=generateChessAtlas(fractures);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,tileSize*atlasColumns,tileSize*atlasRows,0,GL_RGB,GL_UNSIGNED_BYTE,atlas.data());
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 GLuint overheadTexture;
 glGenTextures(1,&overheadTexture);glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,overheadTexture);
 auto overhead=generateChessAtlas(fractures,true);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,tileSize*views,tileSize*atlasActors,0,GL_RGB,GL_UNSIGNED_BYTE,overhead.data());
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 selfieDepth.fallbackTexture=tex;
 glActiveTexture(GL_TEXTURE8);glBindTexture(GL_TEXTURE_2D,tex);
 glActiveTexture(GL_TEXTURE9);glBindTexture(GL_TEXTURE_2D,tex);
 glActiveTexture(GL_TEXTURE0);
 initCards();initImpact();glDisable(GL_DITHER);actorsMesh.reserve(20000);actorSprites.reserve(18*kingSlot+24);ui.reserve(21000);
}
static void drawMesh(int buffer,const Mesh& m,bool upload=true){
 if(m.empty())return;
 perf.calls++;perf.triangles+=int(m.size()/3);
 glBindVertexArray(vertexArrays[buffer]);
 if(buffer&&upload){
  glBindBuffer(GL_ARRAY_BUFFER,buffers[buffer]);
  glBufferData(GL_ARRAY_BUFFER,m.size()*sizeof(Vertex),m.data(),GL_STREAM_DRAW);
 }
 glDrawArrays(GL_TRIANGLES,0,m.size());
}
static void usePalette(){
 const int theme=equippedTheme();
 if(displayedTheme==theme&&activeAccent==accent&&activeDither==ditherIndex&&activeAccessibility==accessibilityMode&&activeDark==darkMode&&activeLighting==lightingFlags)return;
 selectScenePrograms(theme);
 displayedTheme=theme;activeLighting=lightingFlags;activeAccent=accent;activeDither=ditherIndex;activeAccessibility=accessibilityMode;activeDark=darkMode;
 unsigned color=accents[accent].rgb;
 float red=((color>>16)&255)/255.f,green=((color>>8)&255)/255.f,blue=(color&255)/255.f;
 if(darkMode){red=.18f+.82f*red;green=.18f+.82f*green;blue=.18f+.82f*blue;}
 float cell=1.f/ditherCells[ditherIndex];
 glUseProgram(dungeonProgram);
 glUniform1i(glGetUniformLocation(dungeonProgram,"materialFlags"),lightingFlags);
 glUniform1i(dungeonDark,darkMode);glUniform1i(dungeonAccessibility,accessibilityMode);
 glUniform1f(dungeonDither,cell);glUniform3f(dungeonAccent,red,green,blue);
 glUseProgram(mapProgram);
 glUniform1i(glGetUniformLocation(mapProgram,"materialFlags"),lightingFlags);
 glUniform1i(mapDark,darkMode);glUniform1f(mapDither,cell);glUniform3f(mapAccent,red,green,blue);
 glUseProgram(prog);
 glUniform1i(glGetUniformLocation(prog,"materialFlags"),lightingFlags);
 glUniform1i(uDark,darkMode);glUniform1f(uDither,cell);glUniform3f(uAccent,red,green,blue);
}
static void useFlatInk(const mat4& vp){
 glUseProgram(mapProgram);
 glUniformMatrix4fv(mapVP,1,GL_FALSE,glm::value_ptr(vp));
}
static void drawDungeonMap(const mat4& vp,vec3 eye,bool inside){
 glUseProgram(dungeonProgram);
 glUniformMatrix4fv(dungeonVP,1,GL_FALSE,glm::value_ptr(vp));
 // Faces point into the rooms. The gameplay lens stays inside the walls.
 if(inside)glEnable(GL_CULL_FACE);
 drawMesh(0,mapMesh);
 architecture::draw(vp,eye,inside);
 if(inside)glDisable(GL_CULL_FACE);
}
#include "combat_motion.hpp"
#include "knight_art.hpp"
#include "coronation.hpp"
#include "royal_entrance.hpp"
#include "court_art.hpp"
#include "detour_art.hpp"
#include "evolution_art.hpp"
#include "arsenal_art.hpp"
#include "mint_art.hpp"
#include "discovery_art.hpp"
#include "trial_art.hpp"
template<size_t Count>
static void cardBlank(Mesh& mesh,const std::array<vec2,Count>& outline,vec2 center,float low,float top,int ink){
 for(size_t i=0;i<Count;++i){
  auto a=outline[i],b=outline[(i+1)%Count];
  quad(mesh,{a.x,low,a.y},{b.x,low,b.y},{b.x,top,b.y},{a.x,top,a.y},.28f,8);
  tri(mesh,{center.x,top,center.y},{a.x,top,a.y},{b.x,top,b.y},1,ink);
  tri(mesh,{center.x,low,center.y},{b.x,low,b.y},{a.x,low,a.y},1,7);
 }
}
static Mesh makeCardModel(bool bankedCard,int style=0){
 Mesh model;
 if(style==4){
  box(model,vec3(0),{.428f,.039f,.286f},1,bankedCard?6:7);
  box(model,vec3(0),{.401f,.045f,.259f},1,5);
  for(float y:{-.026f,.026f}){
   for(float s:{-1.f,1.f})finishes::strut(model,{s*.202f,y,-.119f},{0,y,.021f},.012f,7);
   tube(model,{0,y,0},{0,y*1.35f,0},.049f,.049f,10,1,6);
  }
 }else if(style==5){
  const std::array<vec2,9> stone={vec2(-.155f,.22f),{-.155f,-.09f},{-.13f,-.17f},{-.07f,-.216f},
    {0,-.23f},{.07f,-.216f},{.13f,-.17f},{.155f,-.09f},{.155f,.22f}};
  cardBlank(model,stone,{},-.024f,.024f,7);
  box(model,{0,0,-.04f},{.048f,.063f,.255f},1,bankedCard?6:5);
  box(model,{0,0,-.074f},{.181f,.064f,.044f},1,bankedCard?6:5);
  box(model,{0,0,.193f},{.34f,.068f,.061f},1,6);
 }else if(style==6){
  box(model,vec3(0),{.33f,.049f,.414f},1,bankedCard?6:7);
  for(int i=-1;i<=1;i++){
   box(model,{0,0,i*.125f},{.292f,.054f,.104f},1,5);
   box(model,{0,0,i*.125f},{.221f,.056f,.062f},1,i?6:7);
  }
 }else if(style==1){
  constexpr std::array<vec2,8> razor={vec2(0,-.294f),{.118f,-.175f},{.177f,-.018f},{.121f,.175f},
   {0,.294f},{-.121f,.175f},{-.177f,-.018f},{-.118f,-.175f}};
  cardBlank(model,razor,{},-.018f,.018f,7);
  auto inset=razor;for(auto& point:inset)point*=.78f;
  cardBlank(model,inset,{},.019f,.027f,5);
  quad(model,{-.048f,.031f,0},{0,.031f,-.102f},{.048f,.031f,0},{0,.031f,.102f},1,bankedCard?6:7);
 }else if(style==2){
  // Two offset blades are riveted to a spine. The two open ends read during a throw.
  for(float side:{-1.f,1.f}){
   const vec2 center(side*.103f,side*.02f);
   std::array<vec2,5> blade={vec2(-.075f,-.18f),{.070f,-.18f},{.079f,.157f},{.025f,.252f},{-.070f,.16f}};
   for(auto& point:blade)point=center+vec2(point.x,point.y+side*.22f*point.x);
   cardBlank(model,blade,center,-.019f,.025f,side>0?5:7);
   box(model,{center.x,.029f,center.y+.09f},{.075f,.012f,.070f},1,bankedCard?6:side>0?7:5);
  }
  box(model,{0,.006f,-.08f},{.25f,.046f,.075f},.63f,8);
  box(model,{0,.034f,-.08f},{.068f,.011f,.039f},1,6);
 }else if(style==3){
  constexpr std::array<vec2,8> seal={vec2(-.085f,-.25f),{.085f,-.25f},{.185f,-.124f},{.15f,.085f},
   {.085f,.204f},{0,.269f},{-.085f,.204f},{-.15f,.085f}};
  cardBlank(model,seal,{},-.026f,.018f,7);
  auto inset=seal;for(auto& point:inset)point*=.81f;
  cardBlank(model,inset,{},.019f,.027f,5);
  tube(model,{0,.028f,0},{0,.060f,0},.091f,.081f,8,1,bankedCard?6:7);
  box(model,{0,.063f,0},{.081f,.012f,.026f},1,bankedCard?7:6);
  box(model,{0,.063f,0},{.026f,.012f,.081f},1,bankedCard?7:6);
 }else{
  box(model,{0,0,0},{.31f,.032f,.45f},.05f,8);
  box(model,{0,.018f,0},{.26f,.01f,.39f},1,5);
  box(model,{0,.027f,0},{.09f,.012f,.09f},1,6);
  if(bankedCard)tri(model,{-.127f,.032f,.19f},{.127f,.032f,.19f},{.127f,.032f,-.04f},1,6);
 }
 return model;
}
static void initCards(){
 Mesh cards;
 for(int form=0;form<3;++form)for(int finish=0;finish<weaponStyleCount;++finish)for(int banked=0;banked<2;++banked){
  int variant=(form*weaponStyleCount+finish)*2+banked;
  Mesh model=makeCardModel(banked!=0,finish);
  addKit(model,mat4(1),Cards,form);
  cardFirst[variant]=cards.size();cardCount[variant]=model.size();
  cards.insert(cards.end(),model.begin(),model.end());
 }
 glGenVertexArrays(4,cardVao);
 glGenBuffers(1,&cardVertices);glGenBuffers(4,cardData);
 glBindBuffer(GL_ARRAY_BUFFER,cardVertices);
 glBufferData(GL_ARRAY_BUFFER,cards.size()*sizeof(Vertex),cards.data(),GL_STATIC_DRAW);
 for(int kind=0;kind<4;kind++){
  glBindVertexArray(cardVao[kind]);glBindBuffer(GL_ARRAY_BUFFER,cardVertices);
  glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),nullptr);
  glVertexAttribPointer(1,1,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,tone));
  glVertexAttribPointer(2,4,GL_UNSIGNED_BYTE,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,kind));
  for(int i=0;i<3;i++)glEnableVertexAttribArray(i);
  glBindBuffer(GL_ARRAY_BUFFER,cardData[kind]);
  glVertexAttribPointer(4,4,GL_FLOAT,GL_FALSE,sizeof(glm::vec4),nullptr);
  glEnableVertexAttribArray(4);glVertexAttribDivisor(4,1);
 }
}
static void drawCards(bool upload){
 if(std::none_of(activeCards.begin(),activeCards.end(),[](int count){return count>0;}))return;
 glUniform1i(cardInstanced,1);
 for(int i=0;i<4;i++){
  int count=activeCards[i];
  if(!count)continue;
  glBindVertexArray(cardVao[i]);
  if(upload){
   glBindBuffer(GL_ARRAY_BUFFER,cardData[i]);
   glBufferData(GL_ARRAY_BUFFER,count*sizeof(glm::vec4),cardOffsets[i].data(),GL_STREAM_DRAW);
  }
  const auto& owner=i<2?mastery:guestBuild.mastery;
  int variant=2*(owner.form[Cards]*weaponStyleCount+equippedWeapon(Cards))+i%2;
  glDrawArraysInstanced(GL_TRIANGLES,cardFirst[variant],cardCount[variant],count);
  perf.calls++;perf.triangles+=cardCount[variant]/3*count;
 }
 glUniform1i(cardInstanced,0);
}
#include "loot_guide.hpp"
#include "burst_art.hpp"
#include "scooter_art.hpp"
#include "tutorial_art.hpp"
#include "arc_art.hpp"
#include "bomb_art.hpp"
static float cooldownFill(float remaining,float period){
 return std::clamp(1.f-remaining/period,0.f,1.f);
}
static void cooldownRing(Mesh& mesh,vec3 p,float radius,float fill,int ink){
 constexpr int sectors=24;
 const auto& circle=unitCircle(sectors);
 const float filled=fill*sectors;
 auto paint=[&](vec2 a,vec2 b,float width,float tone,int material,float y){
  const vec3 start(-a.y,y,a.x),end(-b.y,y,b.x);
  const vec3 h(0,y,0);
  quad(mesh,p+h+(start-h)*radius,p+h+(end-h)*radius,p+h+(end-h)*(radius+width),
       p+h+(start-h)*(radius+width),tone,material);
 };
 for(int i=0;i<sectors;i++){
  const auto& a=circle[i];const auto& b=circle[i+1];
  vec2 start(a.x,a.y),end(b.x,b.y);
  float part=std::clamp(filled-i,0.f,1.f);
  if(part<1.f)paint(start,end,.034f,.32f,10,.020f);
  if(part>0.f)paint(start,glm::mix(start,end,part),.056f,1.f,ink,.028f);
 }
}
static float drawTaunt(Mesh& mesh,vec3 rook,vec3 eye,float remaining){
 if(remaining<=0)return 0;
 const float age=tauntLength-remaining;
 const float raise=(.60f+.40f*smooth(0.f,.075f,age))*(1.f-smooth(.34f,.59f,age));
 const float bow=smooth(.35f,.53f,age)*(1.f-smooth(.57f,.95f,age));
 if(raise>.02f){
  const vec3 toward=glm::normalize((eye-rook)*vec3(1,0,1)+vec3(.0001f,0,0));
  const vec3 outward=glm::normalize(spriteRight*vec3(1,0,1)+toward*.30f);
  const vec3 across(outward.z,0,-outward.x);
  const vec3 bulb=rook+outward*(.36f+.18f*raise)+toward*.24f+vec3(0,.41f+.86f*raise,0);
  const vec3 neck=bulb+outward*.23f,bell=neck+outward*.29f+vec3(0,.065f,0);
  const float squeeze=1.f-.35f*(smooth(0.f,.055f,age)-smooth(.10f,.23f,age));
  tube(mesh,bulb-outward*.09f,bulb+outward*.09f,.12f*squeeze,.14f*squeeze,9,1,6);
  tube(mesh,bulb+outward*.06f,neck,.055f,.044f,8,.95f,8);
  tube(mesh,neck,bell,.05f,.15f,10,.94f,8);
  tube(mesh,bell,bell+outward*.03f,.158f,.158f,10,1,6);
  if(age<.32f){
   const float pop=age/.32f;
   for(int i=-1;i<=1;++i){
    const vec3 lead=bell+outward*(.20f+.70f*pop)+across*(i*.21f)*(1+pop)+vec3(0,.14f+.20f*pop,0);
    const vec3 tail=lead-outward*(.22f+.17f*(1-pop));
    tri(mesh,lead,tail+across*.052f*(1-pop),tail-across*.052f*(1-pop),1,6);
   }
  }
 }
 return .23f*raise-.39f*bow;
}
static void drawRunWeapons(Mesh& m,vec3 p,vec3 eye,const ViewVolume& view,bool second){
 const float phase=g.phase;
 if(g.serial>0&&g.weapon==SpoolSlot&&phase<spoolCatch)drawSpool(m,p);
 if(arcLocked())drawArcAttack(m,p,eye);
 if(g.serial>0&&g.weapon==RivetSlot&&phase<.43f){
  vec3 direction(g.dirX,0,g.dirZ),side(-g.dirZ,0,g.dirX);
  bool fired=rivetShot.serial==unsigned(g.serial);
  float age=phase-rivetFireTime;
  float kick=fired?.24f*(1.f-smooth(0.f,.14f,age)):0;
  float lift=.15f*smooth(rivetFireTime-rivetWindup,rivetFireTime,phase);
  vec3 grip=p+vec3(0,.64f+lift,0)-direction*(.12f+kick);
  vec3 tip=drawRivetTool(m,grip,direction,equippedWeapon(RivetSlot));
  addKit(m,glm::rotate(glm::translate(mat4(1),grip),atan2f(-direction.z,direction.x),vec3(0,1,0)),RivetSlot,mastery.form[RivetSlot]);
  if(fired&&age>=0&&age<.20f&&!accessibilityMode){
   // The spent collar springs sideways as the piston settles.
   const float t=age/.20f;
   const vec3 collar=grip+direction*.10f+side*(.15f+.58f*t)+vec3(0,.90f*t-1.10f*t*t,0);
   const vec3 axis=direction*(.08f*(1-t))+vec3(0,.09f*t,0);
   tube(m,collar-axis,collar+axis,.045f,.04f,4,1,7);
  }
  if(fired&&age<rivetFlashTime){
   if(!accessibilityMode&&age<.055f){
    float flare=1.f-age/.055f;
    vec3 muzzle=tip+direction*.05f;
    tri(m,muzzle-side*.11f*flare,muzzle+side*.11f*flare,muzzle+direction*.34f*flare,1,6);
    tri(m,muzzle-vec3(0,.085f,0)*flare,muzzle+vec3(0,.085f,0)*flare,muzzle+direction*.27f*flare,1,5);
   }
   vec3 origin(rivetShot.origin.x,.79f,rivetShot.origin.y);
   vec3 end(rivetShot.end.x,.79f,rivetShot.end.y);
   float trail=.043f*(1-smooth(0.f,rivetFlashTime,age));
   vec3 lead=glm::mix(origin,end,.17f);
   if(glm::length(end-origin)>.08f){
    quad(m,lead-side*trail,lead+side*trail,end+side*trail*.24f,end-side*trail*.24f,1,6);
   }
   for(int hit=0;hit<rivetShot.count;++hit){
    vec2 point=rivetShot.hits[hit];
    vec3 impact(point.x,.73f,point.y);
    const int sparks=accessibilityMode?0:2;
    for(int i=-sparks;i<=sparks;++i){
     vec3 axis=side*(i*.31f)+vec3(0,.5f-.06f*std::abs(i),0)-direction*.22f;
     vec3 root=impact+axis*(.12f+age*2.7f);
     tri(m,root-side*trail,root+side*trail,root+axis*.38f,1,i%2?7:6);
    }
   }
  }
 }
 if(g.serial>0&&phase<.61f&&g.weapon==Chair)drawChairSweep(m,p,g.heading,phase);
 if(g.serial>0&&phase<.61f&&g.weapon==Hammer){
  // Remap the original authored pose so its contact lands on the simulation hit tick.
  const float pose=hammerContact[second].pending?.23f:phase;
  float t=pose<=.23f?4.34f+pose*(.94f/.23f):5.28f+(pose-.23f)*(.89f/.38f);
  size_t first=m.size();
  drawHammer(m,vec3(0),t,equippedWeapon(Hammer),!accessibilityMode);
  addKit(m,hammerPose(vec3(0),t),Hammer,mastery.form[Hammer]);
  mat4 facing=glm::rotate(glm::translate(mat4(1),p),g.heading-2.61f,{0,1,0});
  for(size_t i=first;i<m.size();i++)m[i].p=worldAt(facing,m[i].p);
 }
 // Keep the two card meshes on the GPU. Upload only each card's position
 // and rotation so wide volleys don't rebuild the same geometry every frame.
 for(const auto& shot:shots){
  if(shot.life<=0||!view.containsSphere({shot.x,.69f,shot.z},.32f))continue;
  float angle=shot.life*19.f;
  int kind=(shot.touched&banked)!=0;
  if(!accessibilityMode){
   const vec3 center(shot.x,.685f,shot.z),back(-shot.vx,0,-shot.vz);
   const vec3 across(-back.z,0,back.x);
   const float length=kind?.112f:.059f;
   tri(m,center+across*.011f,center-across*.011f,center+back*length,1,kind?6:7);
  }
  if(second)kind+=2;
  cardOffsets[kind][activeCards[kind]++]={shot.x,shot.z,cosf(angle),sinf(angle)};
 }
}
#include "lost_art.hpp"
#include "disturbance_art.hpp"
#include "tactics_art.hpp"
#include "piece_art.hpp"
static void drawRunRook(std::vector<Vertex>& m,vec3 eye,const ViewVolume& view,bool second){
 const bool local=!coopActive||second==(onlineSeat==1);
 const bool predicted=local&&networkCoop&&roomPartnerVisualReady&&screen==Screen::Play;
 vec2 center=predicted?roomPartnerVisual:!local&&networkCoop&&roomRemoteVisualReady&&screen==Screen::Play?roomRemoteVisual:vec2(g.x,g.z);
 vec3 p(center.x,0,center.y);
 if(bomb.age>=0)drawBombAttack(m,bombSmoke,eye,view);
 if(miracles.life>0){
  vec3 q(miracles.queen.x,.03f,miracles.queen.y);
  contact(m,q,.34f);
  ring(m,q,.40f,.055f,0,2*Pi,1,6);
  piece(actorSprites,q+vec3(0,.08f+.04f*sinf(g.clock*6),0),eye,0,playerActor(PieceRole::Queen,0),PieceSize::Opponent,0,runPieceMaterial(14),0,0,.78f);
  if(miracles.wait>.71f){
   vec3 end(miracles.beam.x,.60f,miracles.beam.y);
   q.y=.72f;
   tri(m,q-vec3(.055f,0,0),q+vec3(.055f,0,0),end,1,6);
  }
 }
 if(miracles.fall>0||miracles.landed>0){
  vec3 target(miracles.drop.x,.034f,miracles.drop.y);
  float t=1-miracles.fall/.72f;
  contact(m,target,.35f+.6f*t);
  for(int n=0;n<8;++n)ring(m,target,2.25f,.043f,n*Pi/4,.67f,1,6);
  ring(m,target,2.25f*(1-t),.06f,0,2*Pi,1,6);
  if(t>.42f){
   float f=(t-.42f)/.58f;
   piece(actorSprites,target+vec3(0,2.8f*(1-f*f),0),eye,0,rookAtlasActor,PieceSize::Rook,0,runPieceMaterial(14),0,miracles.landed,1.71f);
  }
 }
 drawHammerWave(m);
 if(!view.containsSphere(p+vec3(0,.8f,0),3.7f)&&!local)return;
 const auto& hop=predicted?roomLocalHop:knightHop;
 const bool jumping=g.hp>0&&activeRole()==PieceRole::Knight;
 contact(m,p+vec3(0,.01,0),.55f-(jumping?.126f*hop.lift():0.f));
 if(coopActive)ring(m,p+vec3(0,.026f,0),.49f,.035f,0,2*Pi,1,second?6:7);
 if(coopActive&&g.hp<=0&&!(teamPlay.rescued&(second?2u:1u))){
  ring(m,p+vec3(0,.034f,0),rescueRadius,.034f,0,2*Pi,1,7);
  if(teamPlay.rescue>0)ring(m,p+vec3(0,.04f,0),rescueRadius,.075f,0,2*Pi*teamPlay.rescue/rescueDuration,1,6);
 }
 drawPieceMove(m,p,eye);
 if(castleTime>0&&!accessibilityMode&&(activeRole()==PieceRole::Rook||jumping)){
  vec3 dir(castleDirection.x,0,castleDirection.y),side(dir.z,0,-dir.x);
  float tail=1.f-castleTime/castleDuration;
  for(int i=-1;i<=1;i++){
   vec3 tip=p-dir*.26f+side*(i*.20f)+vec3(0,.06f,0);
   tri(m,tip-side*.045f,tip+side*.045f,tip-dir*(.25f+tail*(i==0?1.1f:.68f)),1,i==0?6:7);
  }
 }
 const float jump=jumping?hop.lift()*(accessibilityMode?.54f:1.04f):0.f;
 vec3 rider=p+vec3(0,jump,0);
 if(ridingScooter()){
  drawScooter(m,p);
  vec2 heading=scooterDirection(scooter.yaw);
  rider+=vec3(-heading.x*.25f,.31f,-heading.y*.25f);
 }
 const int rookLook=coopActive?coopSkins[second]:equippedRook();
 const float heading=predicted?roomLocalHeading:ridingScooter()?scooter.yaw:g.heading;
 const vec2 travel=predicted?roomLocalVelocity:walkVelocity;
 const bool spring=jumping&&!accessibilityMode&&(hop.air>0||hop.grace>KnightHop::late-.17f);
 auto pose=combatMotion::fighter(second,spring?vec2(0):travel);
 if(spring)hopPose(m,pose,rider,hop,travel);
 if(g.hp>0&&danceTime[second]>0){
  danceBillboard(actorSprites,rider,eye,heading,danceTime[second]);
  if(local)rookOutline.clear();
 }else{
  rider+=pose.shift;
  const float tilt=g.hp>0?drawTaunt(m,rider,eye,tauntTime[second])+pose.lean:0;
  if(castleChain.hop>0&&!accessibilityMode)rider.y+=.36f*sinf(Pi*castleChain.hop/.16f);
  if(g.hp>0&&activeRole()==PieceRole::Knight)drawFlourish(m,rider,eye,hop);
  if(g.hp>0)combatMotion::shadow(m,{p.x,rider.y-pose.shift.y,p.z},1.42f,.44f,pose);
  const int actor=playerActor(displayedRole(),rookActor(rookLook));
  int frame=0;
  float bearing=heading+pose.turn;
  if(actor==visitor::fish&&g.hp>0){
   if(castleTime>0){
    bearing=atan2f(castleDirection.x,castleDirection.y);
    frame=10+PieceMove::scoopFrame(castleTime);
   }else if(!ridingScooter()&&glm::dot(travel,travel)>.08f){
    frame=visitor::stride(g.clock*12.f);
    // Footfalls and hip drop are already in the skinned walk cycle.
    rider.y-=pose.shift.y;
   }
  }
  piece(actorSprites,rider,eye,bearing,actor,PieceSize::Rook,g.hp<=0?1.12f:tilt,
        !accessibilityMode&&court.hurt>.48f?21:runRookMaterial(rookLook),fractureStage(g.hp,float(court.maxHP())),pose.press,1,frame);
  if(local){
   rookOutline.assign(actorSprites.end()-6,actorSprites.end());
   for(auto &v:rookOutline){if(v.kind==visitor::ink)v.tone+=32;else v.kind=20;}
  }
 }
 if(kikoActive()){
  vec3 companion(dog.position.x,.012f,dog.position.y);
  const int look=equippedKiko();
  const bool full=look==4;
  if(view.containsSphere(companion,full?1.88f:.95f)){
   contact(m,companion,full?.43f:.37f);
   if(full){
    const int frame=dog.speed>.17f?visitor::stride(dog.stride/3.f):0;
    piece(actorSprites,companion,eye,dog.yaw,visitor::mister,PieceSize::Rook,0,kikoMaterial(look),0,0,1,frame);
   }else{
    float trot=std::min(dog.speed/4.f,1.f);
    float hop=.075f*trot*std::abs(sinf(dog.stride));
    piece(actorSprites,companion+vec3(0,hop,0),eye,dog.yaw,4,PieceSize::Pawn,.11f*trot*cosf(dog.stride),kikoMaterial(look));
   }
   if(dog.fetchFlash>0){
    float age=1.f-dog.fetchFlash/.24f;
    ring(m,companion+vec3(0,.026f,0),.24f+.46f*age,.024f,(1-age)*Pi,(1+age)*Pi,1,6);
   }
  }
 }
 if(g.hp>0){
  if(!ridingScooter())cooldownRing(m,p,.54f,cooldownFill(castleCooldown,castlePeriod()),6);
  if(guardEquipped())cooldownRing(m,p,.70f,cooldownFill(guardTimer,guardPeriod()),7);
  if(ranks[Bomb]&&bomb.cooldown<=0&&screen==Screen::Play)drawBombReady(m,p,screenAge);
 }
 if(echoAt>=0)ring(m,{echoX,.026f,echoZ},echoRadius(ranks[Aftershock])*(1.f-.86f*std::clamp(echoAt/.38f,0.f,1.f)),.045f,0,2*Pi,1,6);
 drawRunWeapons(m,p+pose.shift*.56f+vec3(0,jump,0),eye,view,second);
 float age=second?guestFlashAge:flashAge;
 if(local&&age<.32f){float r=.52f+age*6.4f;
  float a=atan2f(g.dirZ,g.dirX)-.87f;
  ring(m,p+vec3(0,.035,0),r,.08f*(1-age/.32f),a,1.74f,1,6);}
}
#include "capture_art.hpp"
static void worldActors(const mat4& vp,vec3 eye){
 auto &m=actorsMesh;m.clear();actorSprites.clear();bombSmoke.clear();
 if(coronation::visible()){
  activeCards.fill(0);rookOutline.clear();
  coronation::draw(m,eye);return;
 }
 const ViewVolume view(vp);
 if(debt.active){
  activeCards.fill(0);rookOutline.clear();
  if(units[kingSlot].wait<=0)drawRunRook(m,eye,view,false);
  kwietekActor(actorSprites,eye);
  collectionTelegraph(m);drawWorldBursts(m,view,eye);
  return;
 }
 if(screen==Screen::Play){
  updateLootGuide();
  bool active=lootGuide.age>=guideLineDelay;
  if(active!=lineMusicActive){lineMusicActive=active;refreshSoundtrack();}
  drawLootGuide(m,view);
  drawLessonCues(m,view);
 }
 drawDisturbance(m,view);
 architecture::animate(m,view,eye);
 if(architecture::glassSound&&sound&&screen==Screen::Play)playClip(GlassCut,.40f);
 floorSections::ripples(m,view);
 drawFoundry(m,view,eye);drawHotPlates(m,view);drawDetours(m,view);
 if(!inPractice()&&route==Route::Regular)for(const auto& site:landmarks){
  if(site.kind!=GreedAltar)continue;
  vec3 panel(site.center.x,.54f,site.center.y-.20f);
  if(!view.containsSphere(panel,.6f))continue;
  for(int j=0;j<3;++j){
   int ink=j<greedTier?6:5;
   box(m,panel+vec3((j-1)*.25f,0,0),{.13f,.19f,.07f},landmarkTone(ink),landmarkMaterial(ink));
  }
 }
 if(!inPractice()&&mirrorPiece())for(const auto& site:landmarks){
  if(site.kind!=RejectedRook||landmarkUsed(unsigned(&site-landmarks.data())))continue;
  vec3 p(site.center.x,.24f,site.center.y-1.18f);
  if(!view.containsSphere(p,2.f))continue;
  p.x-=clamp((g.x-p.x)*.46f,-.68f,.68f);
  p.z+=clamp((g.z-site.center.y)*.18f,-.29f,.29f);
  contact(m,p+vec3(0,.012f,0),.38f);
  piece(actorSprites,p,eye,atan2f(-g.dirX,g.dirZ),rookActor(equippedRook()),PieceSize::Rook,0,runRookMaterial(equippedRook()));
 }
 auto drawCuts=[&](const PassState& state){
  for(const auto& cut:state.cuts)if(cut.slot>=0){
   auto& unit=units[cut.slot];
   if(unit.hp<=0||!view.containsSphere({unit.x,.6f,unit.z},1.f))continue;
   const float phase=1.f-cut.remaining/.22f;
   vec3 center(unit.x,.67f+unit.y,unit.z);
   center+=glm::normalize(eye-center)*.42f;
   vec3 stroke=pieceView(center,eye).right*.65f+vec3(0,.39f,0);
   tube(m,center-stroke,center+stroke,.043f,.018f,5,.9f,7);
   if(phase>.001f)tube(m,center-stroke,center+stroke*(phase*2-1),.061f,.037f,5,1,6);
  }
 };
 drawCuts(passes);
 if(coopActive)drawCuts(guestBuild.passes);
 for(const auto& trace:chainTraces){
  if(trace.age>=.26f)continue;
  const vec3 a(trace.from.x,.6f,trace.from.y),b(trace.to.x,.6f,trace.to.y);
  if(trace.from==trace.to){
   const float phase=trace.age/.26f;
   ring(m,{a.x,.047f,a.z},chainRadius*(.24f+.76f*smooth(0,.8f,phase)),.075f*(1.f-phase),0,2*Pi,1,6);
  }else if(trace.age<.16f)arcRibbon(m,a,b,eye,trace.age,.036f*(1.f-trace.age/.16f));
 }
 if(night.tape.floor||boothOpen())drawLostTape(m,view);
 if(consequences.ally){
  const vec3 pos(consequences.at.x,0,consequences.at.y);
  if(view.containsSphere(pos,2.4f)){
   Unit ally{};ally.hp=ally.maxHp=1;ally.heading=consequences.heading;
   drawLostFighter(m,ally,pos,eye,true);
  }
 }
 if(route==Route::Foundry)for(const auto& site:landmarks)if(site.kind==FoundrySwitch){
  const vec3 hinge(site.center.x,1.10f,site.center.y-.72f);
  if(!view.containsSphere(hinge,1.8f))continue;
  const float sign=consequences.power==PowerMode::Cut?-1:consequences.power==PowerMode::Overdrive?1:0;
  const vec3 knob=hinge+vec3(0,sign*.35f,.48f-.14f*std::abs(sign));
  for(float s:{-.22f,.22f}){
   const vec3 offset(s,0,0);
   tube(m,hinge+offset,knob+offset,.056f,.056f,6,.22f,8);
  }
  tube(m,knob-vec3(.36f,0,0),knob+vec3(.36f,0,0),.13f,.13f,8,1,sign<0?7:6);
 }
 drawField(m,view);
 drawEnemyDoors(m,actorSprites,view,eye);royalBoard(m);drawLoot(m,view);if(!inPractice())drawDiscoveries(m,view);drawWhite(m,actorSprites,view,eye);drawWorldBursts(m,view,eye);
 if(!inPractice())for(const auto& site:landmarks)if(site.kind==ObservationCell&&view.containsSphere({site.center.x,.5f,site.center.y-1.45f},1.6f)){
  unsigned index=unsigned(&site-landmarks.data());
  float search=.68f*sinf(g.clock*1.6f);
  float follow=.58f+.30f*std::clamp(eye.x-site.center.x,-1.f,1.f);
  float x=site.center.x+(landmarkUsed(index)?follow:search),z=site.center.y-1.67f;
  auto pawn=[&](float lo,float hi,float a,float b,int ink){
   tube(m,{x,lo,z},{x,hi,z},a,b,8,landmarkTone(ink),landmarkMaterial(ink));
  };
  pawn(.061f,.13f,.19f,.15f,7);pawn(.13f,.32f,.14f,.065f,5);
  pawn(.32f,.47f,.075f,.148f,5);pawn(.47f,.64f,.148f,.079f,5);
  box(m,{x,.515f,z+.122f},{.19f,.04f,.04f},1,6);
 }
 if(!inPractice()&&view.containsSphere({mintCenter.x,.4f,mintCenter.y},2.4f))drawMint(m);
 drawTrial(m,view,eye);
 activeCards.fill(0);rookOutline.clear();
 if(screen!=Screen::WhiteOffer)drawRunRook(m,eye,view,false);
 if(coopActive){GuestFighter fighter;drawRunRook(m,eye,view,true);}
 for(int i=0;i<N;i++){
  auto &e=units[i];if(e.hp<=0&&e.dead<=0)continue;
  vec3 base(e.x,.008f,e.z);
  // A frozen piece between the conversation lens and Black mustn't mask him.
  if(screen==Screen::WhiteOffer){
   const vec2 gap=whiteCenter-vec2(eye.x,eye.z);
   const vec2 along=vec2(e.x-eye.x,e.z-eye.z);
   const float t=std::clamp(glm::dot(gap,along)/glm::dot(gap,gap),0.f,1.f);
   if(glm::length(along-gap*t)<(e.kind==4?1.8f:.97f))continue;
  }
  float limit=e.wind>0||e.burst>0?8.f:3.5f+e.y;
  if(!view.containsSphere(base+vec3(0,1,0),limit)){
   if(e.hp>0&&e.kind==MortarKind&&(e.wind>0||e.burst>0)&&view.containsSphere({e.ax,0,e.az},mortarRadius))
    variantTell(m,e,base,true);
   continue;
  }
  if(e.kind==4){
   if(e.hp>0&&e.wait<=0){
    contact(m,base,.36f);
    combatMotion::shadow(m,base+vec3(0,e.y,0),2.02f,.56f);
   }
   royalPiece(m,e);continue;
  }
  if(activeEvent(Disturbance::Mutiny)&&factionMember(i)){
   const auto at=base+vec3(0,.039f,0);
   ring(m,at,.445f,.066f,0,2*Pi,1,i%2?7:6);
   if(i%2)ring(m,at,.54f,.032f,0,2*Pi,1,7);
  }
  if(isEcho(i)){drawLostFighter(m,e,base,eye);continue;}
  if(i==driven.slot||(coopActive&&i==guestBuild.driven.slot))drivenTrail(m,e,base,accessibilityMode);
  if(e.hp<=0){
   captureFragments(actorSprites,e,i,base,eye,accessibilityMode);
   continue;
  }
  contact(m,base,.36f);
  drawScreen(m,i);
  enemyTell(m,e,base);
  if(e.dust>0&&e.y<.03f&&!accessibilityMode){
   float age=1-glm::clamp(e.dust/.52f,0.f,1.f),r=.18f+.53f*age;
   static const auto fan=[]{
    std::array<glm::vec4,12> wedges;
    for(int j=0;j<12;j++){
     float a=j*Pi/6,b=a+.43f;
     wedges[j]={cosf(a),sinf(a),cosf(b),sinf(b)};
    }
    return wedges;
   }();
   // Ground contact sheds a broken rim of chips. Leave its center open so
   // clustered pieces and weapon marks remain readable through the impact.
   for(int j=0;j<12;j+=2){
    const auto& edge=fan[(j+(i&1))%12];
    tri(m,base+vec3(r*edge.x*.68f,.022f,r*edge.y*.68f),
          base+vec3(r*edge.x,.019f,r*edge.y),base+vec3(r*edge.z,.019f,r*edge.w),.38f*(1-age),10);
   }
  }
  base.y+=e.y;
  combatMotion::enemy(actorSprites,m,e,i,base,eye);
 }
}

static constexpr int paper=5,black=7,red=6,blackout=34;
static void clearUi(){
 ui.clear();
 uiIndices.clear();
 uiIndexedThrough=0;
}
static void indexPlainUi(){
 while(uiIndexedThrough<ui.size())uiIndices.push_back(static_cast<uint32_t>(uiIndexedThrough++));
}
static void rect(float x,float y,float w,float h,int ink){
 indexPlainUi();
 uint32_t first=static_cast<uint32_t>(ui.size());
 const bool themed=displayedTheme!=ClassicTheme;
 vec2 pigment(1,themed&&ink==paper?46:themed&&ink==black?47:themed&&ink==red?48:ink);
 ui.emplace_back(vec3(x,y,0),pigment);
 ui.emplace_back(vec3(x+w,y,0),pigment);
 ui.emplace_back(vec3(x+w,y+h,0),pigment);
 ui.emplace_back(vec3(x,y+h,0),pigment);
 if((pigment.y>=46&&pigment.y<=51)||pigment.y==57){
  constexpr vec2 corners[]={{0,0},{1,0},{1,1},{0,1}};
  for(unsigned i=0;i<4;++i)ui[first+i].setSpriteCorner(corners[i]);
 }
 for(unsigned index:{0,1,2,0,2,3})uiIndices.push_back(first+index);
 uiIndexedThrough=ui.size();
}
// Two broken, stepped shock fronts stamp the two sides of the head's
// striking face. Leave the space between them open for the captured piece.
static void hammerContactStamp(const mat4& vp,const HammerContact& contact,bool reduced){
 const glm::vec4 clip=vp*glm::vec4(contact.point,1);
 if(clip.w<=0.f)return;
 const auto toUi=[](glm::vec4 clip){
  return vec2(uw*(.5f+.5f*clip.x/clip.w),uh*(.5f-.5f*clip.y/clip.w));
 };
 const vec2 center=toUi(clip);
 if(center.x<0||center.x>uw||center.y<0||center.y>uh)return;
 const glm::vec4 ahead=vp*glm::vec4(contact.point+vec3(contact.direction.x,0,contact.direction.y),1);
 vec2 axis=toUi(ahead)-center;
 if(glm::dot(axis,axis)<.01f)axis={0,1};
 else axis=glm::normalize(axis);
 const vec2 side(-axis.y,axis.x);
 const float size=reduced?.64f:1.f;
 const float spread=reduced||contact.pending?0.f:3.f*smooth(.018f,hammerStampTime,contact.age);
 for(float wing:{-1.f,1.f}){
  auto at=[&](float along,float across){return vec3(center+size*(axis*along+side*(wing*(across+spread))),0);};
  // Pale keyline and solid ink keep the stepped pressure wave legible on
  // both white floors and black walls. It does not cover the center.
  for(int layer=0;layer<2;++layer){
   const float w=layer?0.f:1.55f;
   const int ink=layer?black:paper;
   quad(ui,at(-15-w,8-w),at(-5+w,10+w),at(3+w,19+w),at(-2-w,17-w),1,ink);
   quad(ui,at(-2-w,17-w),at(3+w,19+w),at(2+w,14-w),at(-2-w,13-w),1,ink);
   tri(ui,at(-2-w,13-w),at(2+w,14-w),at(13+w,22+w),1,ink);
  }
  if(!reduced){
   tri(ui,at(-12,10),at(-5,12),at(-1,16),1,red);
   tri(ui,at(-10,20),at(-5,21),at(2,27),1,black);
  }
 }
}
static void drawHammerContacts(const mat4& vp,bool cinematic,int lead){
 for(int seat=0;seat<(coopActive?2:1);++seat){
  if(cinematic&&seat==lead)continue;
  auto& contact=hammerContact[seat];
  if(!contactVisible(contact,hammerStampTime))continue;
  hammerContactStamp(vp,contact,accessibilityMode);
  contact.pending=false;
 }
}
struct IndexedGlyph {std::vector<uint16_t> points,indices;};
static const auto& indexedGlyphs(){
 static const auto result=[]{
  std::array<IndexedGlyph,std::size(glyphs)> result;
  std::vector<int> local(std::size(glyphPoints),-1);
  for(unsigned ch=0;ch<std::size(glyphs);ch++){
   auto glyph=glyphs[ch];
   auto& compact=result[ch];
   compact.indices.reserve(glyph.count);
   for(int j=0;j<glyph.count;j++){
    uint16_t point=glyphIndex[glyph.first+j];
    if(local[point]<0){local[point]=int(compact.points.size());compact.points.push_back(point);}
    compact.indices.push_back(static_cast<uint16_t>(local[point]));
   }
   for(uint16_t point:compact.points)local[point]=-1;
  }
  return result;
 }();
 return result;
}
template<class Emit> static void textGlyphs(const char* text,float scale,Emit emit){
 for(const auto* p=reinterpret_cast<const unsigned char*>(text);*p;++p){
  if(p[0]==0xe2&&p[1]==0x84&&p[2]==0xa2){
   emit('T',scale*.51f);emit('M',scale*.51f);p+=2;
  }else if(*p>=0xc2&&*p<=0xdf&&(p[1]&0xc0)==0x80){
   unsigned code=((*p&31)<<6)|(p[1]&63);++p;
   if(code==0x142)code=0x141;
   const auto* at=std::find(std::begin(extraGlyphs),std::end(extraGlyphs)-1,code);
   emit(*at?91+unsigned(at-extraGlyphs):' ',scale);
  }else emit((*p>=32&&*p<=90)?*p:*p=='_'?255:' ',scale);
 }
}
static float glyphAdvance(unsigned ch,float scale){
 if(ch==255)return 5.2f*scale;

 return glyphs[ch-32].advance*7.6f*scale/capUnits+.36f*scale;
}
static void literalLabel(float x,float y,const char* s,float scale,int ink){
 indexPlainUi();
 const auto& compact=indexedGlyphs();
 textGlyphs(s,scale,[&](unsigned ch,float glyphScale){
  if(ch==255){
   uiIndexedThrough=ui.size();
   rect(x,y+7.6f*glyphScale,4.7f*glyphScale,.85f*glyphScale,ink);
   x+=glyphAdvance(ch,glyphScale);return;
  }
  float factor=7.6f*glyphScale/capUnits;
  const auto& model=compact[ch-32];
  uint32_t first=static_cast<uint32_t>(ui.size());
  for(uint16_t ix:model.points){
   auto point=glyphPoints[ix];
   ui.emplace_back(vec3(x+point[0]*factor,y+7.6f*glyphScale-point[1]*factor,0),vec2(1.f,float(ink)));
  }
  for(uint16_t ix:model.indices)uiIndices.push_back(first+ix);
  x+=glyphAdvance(ch,glyphScale);
 });
 uiIndexedThrough=ui.size();
}
static void label(float x,float y,const char* text,float scale,int ink){
 literalLabel(x,y,translated(text),scale,ink);
}
static float literalWidth(const char* text,float scale){
 float width=0;
 textGlyphs(text,scale,[&](unsigned ch,float glyphScale){width+=glyphAdvance(ch,glyphScale);});
 return width;
}
static float labelWidth(const char* text,float scale){
 return literalWidth(translated(text),scale);
}
// Names supplied by players must bypass translation, even when they match a menu key.
static void fitLiteral(float x,float y,float maxWidth,const char* text,float scale,int ink){
 float natural=literalWidth(text,scale);
 float fitted=natural>maxWidth?scale*std::max(0.f,maxWidth)/natural:scale;
 if(fitted>0)literalLabel(x,y+3.8f*(scale-fitted),text,fitted,ink);
}
static void fitLabel(float x,float y,float maxWidth,const char* text,float scale,int ink){
 fitLiteral(x,y,maxWidth,translated(text),scale,ink);
}
static void zlotyNote(float x,float y,float scale){
 const auto plate=[&](float dx,float dy,float w,float h,int ink){
  rect(x+dx*scale,y+dy*scale,w*scale,h*scale,ink);
 };
 const auto point=[&](float dx,float dy){return vec3(x+dx*scale,y+dy*scale,0);};
 const auto facet=[&](vec2 a,vec2 b,vec2 c,int ink){
  tri(ui,point(a.x,a.y),point(b.x,b.y),point(c.x,c.y),1,ink);
 };
 plate(1,1,18,11,black);
 plate(0,0,18,11,paper);
 plate(.7f,.7f,16.6f,9.6f,red);
 plate(1.7f,1.7f,14.6f,7.6f,paper);
 // Skullcap, profile and cape form a small engraved portrait.
 facet({5.2f,9.3f},{7.4f,6.6f},{11.f,6.6f},black);
 facet({5.2f,9.3f},{11.f,6.6f},{13.6f,9.3f},black);
 facet({7.2f,6.7f},{10.7f,6.6f},{8.9f,9.1f},paper);
 plate(7.5f,3.8f,3.1f,2.4f,black);
 plate(8.15f,3.1f,2.2f,.75f,red);
 facet({10.3f,4.2f},{11.5f,5.55f},{10.1f,5.65f},black);
 facet({8.1f,5.65f},{10.6f,5.5f},{9.6f,7.4f},black);
 plate(9.2f,4.52f,.8f,.43f,paper);
 for(float line:{3.55f,5.25f,6.95f}){
  plate(2.4f,line,1.6f,.68f,black);
  plate(14.f,line,1.55f,.68f,red);
 }
}
static int uploadUi(int buffer){
 indexPlainUi();
 glBindVertexArray(vertexArrays[buffer]);
 glBindBuffer(GL_ARRAY_BUFFER,buffers[buffer]);
 glBufferData(GL_ARRAY_BUFFER,ui.size()*sizeof(Vertex),ui.data(),GL_STREAM_DRAW);
 glBufferData(GL_ELEMENT_ARRAY_BUFFER,uiIndices.size()*sizeof(uint32_t),uiIndices.data(),GL_STREAM_DRAW);
 return static_cast<int>(uiIndices.size());
}
static void drawIndexedUi(int buffer,int count){
 if(!count)return;
 glBindVertexArray(vertexArrays[buffer]);
 perf.calls++;perf.triangles+=count/3;
 glDrawElements(GL_TRIANGLES,count,GL_UNSIGNED_INT,nullptr);
}
#include "upgrade_icons.hpp"
#include "menu_motion.hpp"
static void button(int id,float x,float y,float w,const char* name,bool primary=false,int checked=-1){
 const bool active=id==(hovered>=0?hovered:focused)||(screen==Screen::Settings&&id==settingsList);
 const bool pressed=id==keyPress||(id==pointerPress&&id==hovered);
 const bool lobbyChoice=screen==Screen::Rooms&&roomStatus==RoomLobby&&id==7;
 const int choice=lobbyChoice?lobbyStarter:starting;
 const bool selector=lobbyChoice||(screen==Screen::Title&&id==0&&savedRun.empty())||(screen==Screen::Replace&&id==2);
 float height=screen==Screen::Settings&&settingsList!=lightingSetting?settingsStep:26;
 buttons.push_back({x,y,w,height,id});
 // The ink underneath stays put as the printed face moves into it.
 rect(x+2,y+3,w-2,height-3,black);
 const float engaged=menuContact.engagement(id);
 float lift=pressed?3.f:(active?1.f-engaged:1.f)+menuContact.recoil(id);
 x+=lift*.5f;y+=lift;w-=2;
 rect(x,y,w,height-3,black);
 int face=primary?(pressed?black:red):active?black:paper;
 int textInk=face==paper?black:paper;
 rect(x+1,y+1,w-2,height-5,face);
 if(active){
  const float rail=std::min(13.f,height-9)*(.55f+.45f*engaged);
  rect(x+3,y+(height-3-rail)*.5f,2,rail,primary?paper:red);
 }
 if(pressed)rect(x+4,y+height-6,w-8,1,textInk);
 if(selector){
  upgradeIcon(weaponUpgradeIds[choice],x+8,y+5,.8f,textInk);
 }
 const bool dropdown=screen==Screen::Settings&&id!=lightingSetting&&settingsChoices(id);
 const bool arrowSpace=w>=68.f;
 const bool arrow=arrowSpace&&(active||primary||selector);
 float textLeft=selector?25.f:8.f;
 float textRight=selector?37.f:checked>=0?25.f:dropdown||arrowSpace?18.f:6.f;
 if(w<24.f&&name[0]&&name[1]=='\0'){
  const float width=std::min(w-4.f,labelWidth(name,1.f));
  fitLabel(x+(w-width)*.5f,y+(height-11)*.5f,width,name,1,textInk);
 }else fitLabel(x+textLeft,y+(height-11)*.5f,w-textLeft-textRight,name,1,textInk);
 if(selector){
  for(int i=0;i<weaponKinds;++i){
   if(i==SpoolSlot&&!spoolUnlocked)continue;
   rect(x+w-33+i*4,y+(i==choice?8:11),2,i==choice?7:4,textInk);
  }
 }
 float cx=x+w-12+(pressed?1.f:active?2.f*(engaged-1):0.f);
 if(checked>=0){
  const float top=y+(height-13)*.5f;
  rect(cx-5,top,10,10,textInk);
  rect(cx-4,top+1,8,8,face);
  if(checked){
   const int mark=face==red?paper:red;
   rect(cx-3,top+5,2,2,mark);rect(cx-1,top+6,2,2,mark);
   for(int i=0;i<4;i++)rect(cx+i,top+5-i,1.5f,2,mark);
  }
 }else if(dropdown){
  tri(ui,{cx-3,y+10,0},{cx+3,y+10,0},{cx,y+14,0},1,textInk);
 }else if(arrow){
  rect(cx-3,y+11,6,1.5f,textInk);
  for(int i=0;i<3;i++){rect(cx+i,y+8.5f+i,1.5f,1.5f,textInk);rect(cx+i,y+13.5f-i,1.5f,1.5f,textInk);}
 }
}
static constexpr float coverTurnRate=.95f,coverScanPeriod=5.f,coverScanDuration=1.10f;
static int coverView(){return accessibilityMode?2:(2+int(menuTime*coverTurnRate))%16;}
static float coverScan(){
 if(accessibilityMode)return -1.f;
 float phase=std::fmod(screenAge,coverScanPeriod)/coverScanDuration;
 return phase<1.f?phase:-1.f;
}
static void visitorPortrait(float cx,float cy,float size,int actor,int view){
 const int id=visitor::sheet(actor,view,0,0);
 const auto& frame=visitor::poses[id];
 const float pitch=size*visitor::pitch*(actor==visitor::fish?.376f:.418f);
 const float x=cx+std::clamp((frame.x-frame.width*.5f)*pitch,-size*.10f,size*.10f);
 const float ground=cy+size*(float(coverAnchor)/tileSize-.5f);
 visitor::draw(ui,{x,ground,0},{1,0,0},{0,-1,0},id,pitch,PieceSize::Flat);
}
static void coverPiece(float cx,float cy,float size,PieceRole role,int view){
 const int actor=playerActor(role,rookActor(equippedRook()));
 if(actor==visitor::fish){visitorPortrait(cx,cy,size,actor,view);return;}
 const int cell=screen!=Screen::Intro?coverBase+coverSlot[actor]*views:(actor*tiers+1)*views;
 float x=cx-size/2,y=cy-size/2;
 quad(ui,{x,y,0},{x+size,y,0},{x+size,y+size,0},{x,y+size,0},cell+view,rookMaterial(equippedRook())|(barePiecesMode?briefsFlag:0));
 vec2 uv[6]={{0,0},{1,0},{1,1},{0,0},{1,1},{0,1}};
 for(int j=0;j<6;j++)ui[ui.size()-6+j].setSpriteCorner(uv[j]);
}
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__) && !defined(ROOK_BENCH)
static std::string desktopUpdateNotice;
#endif
static void mast(){
 if(screen!=Screen::Title){rect(10,9,3,7,red);label(17,9,"ROOKFALL",1,black);}
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__) && !defined(ROOK_BENCH)
 if(screen==Screen::Title&&!desktopUpdateNotice.empty()){
  const float width=std::min(uw-76.f,labelWidth(desktopUpdateNotice.c_str(),.9f)+14.f);
  rect(uw-10-width,4,width,15,red);
  fitLabel(uw-3-width,8,width-14,desktopUpdateNotice.c_str(),.9f,paper);
  return;
 }
#endif
 if(screen==Screen::Title||screen==Screen::Downloads){
  constexpr char version[]="V" ROOKFALL_VERSION;
  const float x=uw-10-labelWidth(version,.86f);
#ifdef __EMSCRIPTEN__
  if(screen==Screen::Title){
   const float width=labelWidth("DOWNLOADS",.78f)+12.f;
   const bool selected=(hovered>=0?hovered:focused)==titleDownloads;
   rect(x-width-7,4,width,14,selected?red:black);
   label(x-width-1,8,"DOWNLOADS",.78f,paper);
   buttons.push_back({x-width-7,1,width,19,titleDownloads});
  }
#endif
  label(x,8,version,.86f,black);
 }else label(uw-57,9,"CAM / 01",1,black);
 if(screen!=Screen::Title)rect(10,20,uw-20,1,black);
}
static void openingTape(){
 rect(0,0,uw,uh,blackout);
 float w=std::min(252.f,uw-28.f),x=(uw-w)*.5f,y=(uh-220.f)*.5f;
 rect(x-3,y-3,w+6,226,red);
 rect(x,y,w,220,paper);
 rect(x+10,y+11,w-20,13,black);
 label(x+15,y+14,introPage?"SERVICE GATE / LIVE":"MINT TANK / ARCHIVE",.86f,paper);
 if(accessibilityMode||int(std::fmod(screenAge,2.f)*5)%2==0)rect(x+w-24,y+15,6,6,red);
 const float feedX=x+12,feedY=y+34,feedW=w-24;
 rect(feedX,feedY,feedW,81,black);
 rect(feedX+2,feedY+2,feedW-4,77,paper);
 for(float corner:{feedX+8,feedX+feedW-20}){
  rect(corner,feedY+8,12,1,black);rect(corner,feedY+71,12,1,black);
 }
 const float center=x+w*.5f;
 if(introPage){
  coverPiece(center,feedY+33,62,chosenRole,coverView());
  rect(feedX+7,feedY+60,feedW-14,15,black);
  fitLabel(feedX+12,feedY+63,feedW-24,"3 FAST CAPTURES CHARGE CROWN RUSH",.87f,paper);
 }
 else{
  // Inspection footage of the tank before the rupture.
  const float tankY=feedY+15;
  for(float leg:{center-26,center+22})rect(leg,tankY+47,4,8,black);
  rect(center-34,tankY+7,68,42,black);
  rect(center-32,tankY+8,64,39,paper);
  for(float edge:{center-32,center+20})
   quad(ui,{edge,tankY+8,0},{edge+12,tankY+8,0},
           {edge+12,tankY+47,0},{edge,tankY+47,0},edge<center?1.57f:1.25f,15);
  rect(center-34,tankY+22,68,2,black);
  rect(center-34,tankY+39,68,2,black);
  for(int rivet=-6;rivet<=6;++rivet)rect(center+4.5f*rivet,tankY+40,1,1,paper);
  quad(ui,{center-34,tankY+7,0},{center-27,tankY,0},
          {center+27,tankY,0},{center+34,tankY+7,0},1,black);
  rect(center+21,tankY+24,3,14,red);
  rect(center+23,tankY+45,2,6,red);
  rect(center+24,tankY+56,10,2,red);
 }
 float scan=feedY+2+(accessibilityMode?38.f:std::fmod(screenAge*42,76.f));
 rect(feedX+2,scan,feedW-4,1,red);
 constexpr const char* text[2][3]={
  {"THE MINT REPORTED A LEAK.","THE COURT SENT A PAINTER.","THE TANK BURST ON THE NIGHT SHIFT."},
  {"THE COURT SEALED THE FLOORS.","THE CROWN OPENS THE SERVICE GATE.","THE KING STILL HAS IT."}
 };
 for(int i=0;i<3;++i)if(accessibilityMode||screenAge>=.10f*i)
  fitLabel(x+13,y+126+i*14,w-26,text[introPage][i],.91f,black);
 float half=(w-26)*.5f;
 button(0,x+10,y+180,half,introPage?"ENTER DUNGEON":"NEXT",true);
 button(1,x+16+half,y+180,half,"SKIP");
}
#include "title_menu.hpp"
#include "viewfinder.hpp"
#include "workshop.hpp"
#include "achievement_ui.hpp"
static void settingsDropdown(float x,float anchor,float width){
 int count=settingsChoices(settingsList),selected=settingsValue(settingsList);
 constexpr float row=21.f;
 float height=row*count+4.f;
 float y=anchor+28;
 if(y+height>uh-7)y=anchor-height-2;
 y=std::clamp(y,7.f,uh-height-7.f);
 rect(x+2,y+2,width,height,black);
 rect(x,y,width,height,black);
 rect(x+1,y+1,width-2,height-2,paper);
 buttons.clear();
 for(int i=0;i<count;i++){
  int id=settingsItem+i;
  float at=y+2+row*i;
  bool active=id==(hovered>=0?hovered:focused);
  if(active)rect(x+2,at,width-4,row,black);
  int ink=active?paper:black;
  char pixels[12];
  const char* text="";
  switch(settingsList){
  case 0:text=accents[i].name;break;
  case 2:snprintf(pixels,sizeof pixels,"%d PX",ditherCells[i]);text=pixels;break;
  case 4:
   if(i<soundtrackCount){text=soundtracks[i].title;break;}
#if defined(_WIN32) || defined(__EMSCRIPTEN__) || defined(__ANDROID__)
   text=lineMusicAvailable()?"REPLACE LINE MUSIC / READY":"IMPORT LINE MUSIC";
#else
   text=lineMusicAvailable()?"LINE MUSIC READY / FOLDER":"OPEN LINE MUSIC FOLDER";
#endif
   break;
  case 5:text=i?"UNCAPPED":"SYNC";break;
  case 6:text=i?"WINDOWED":"BORDERLESS";break;
  }
  if(i==selected)rect(x+8,at+8,5,5,red);
  fitLabel(x+20,at+6,width-27,text,1,ink);
  if(!active&&i+1<count)rect(x+8,at+row-.5f,width-16,.5f,black);
  buttons.push_back({x+2,at,width-4,row,id});
 }
 buttons.push_back({0,0,uw,uh,settingsDismiss});
}
static void drawSettingSlider(int id,float x,float y,float width){
 constexpr const char* names[]={"MASTER VOLUME","MUSIC VOLUME","EFFECTS VOLUME"};
 const auto range=settingRange(id);
 const bool fov=id==fovSetting;
 const float fraction=range.position(range.value);
 const bool active=id==focused||id==hovered||id==pointerPress;
 const float track=width-2*sliderMargin;
 const float knob=x+sliderMargin+track*fraction;
 const float height=std::min(settingsStep,23);
 buttons.push_back({x,y,width,height,id});
 rect(x,y,width,height,active?red:black);
 rect(x+1,y+1,width-2,height-2,paper);
 fitLabel(x+sliderMargin,y+4,track-28,fov?"FIELD OF VIEW":names[id-volumeSetting],.78f,black);
 char value[8];
 if(fov)snprintf(value,sizeof value,"%d",cameraFov.degrees(float(fw)/fh));
 else snprintf(value,sizeof value,"%d%%",range.value);
 const float right=x+width-sliderMargin;
 label(right-labelWidth(value,.78f)-(fov?4:0),y+4,value,.78f,black);
 if(fov)label(right-3,y+3,"O",.42f,black);
 rect(x+sliderMargin,y+15,track,3,black);
 rect(x+sliderMargin,y+15,track*fraction,3,red);
 if(fov)rect(x+sliderMargin+track*range.position(0)-.5f,y+13,1,7,black);
 rect(knob-2,y+13,4,7,active?red:black);
}
static void drawSettingsTabs(float x,float y,float width){
 constexpr float gap=3,height=20;
 const float tabWidth=(width-gap*(settingsTabCount-1))/settingsTabCount;
 for(int i=0;i<settingsTabCount;++i){
  const int id=settingsTabButton+i;
  const float left=x+i*(tabWidth+gap);
  const bool selected=i==settingsTab;
  const bool hot=id==hovered||id==pointerPress;
  buttons.push_back({left,y,tabWidth,height,id});
  rect(left,y,tabWidth,height,selected||hot?red:black);
  rect(left+1,y+1,tabWidth-2,height-2,selected?black:paper);
  if(selected)rect(left,y+height-2,tabWidth,2,red);
  const auto* text=settingsTabs[i].title;
  const float textWidth=std::min(tabWidth-6,labelWidth(text,.86f));
  fitLabel(left+(tabWidth-textWidth)*.5f,y+5,textWidth,text,.86f,selected?paper:black);
 }
}
static vec2 whiteScreenPoint(const mat4& vp,float height){
 const glm::vec4 subject=vp*glm::vec4(whiteCenter.x,height,whiteCenter.y,1);
 if(subject.w<=.01f)return {uw*.5f,uh*.5f};
 return glm::clamp(vec2(uw*(.5f+.5f*subject.x/subject.w),uh*(.5f-.5f*subject.y/subject.w)),
                   vec2(0),vec2(uw,uh));
}
static void whiteDialog(const mat4& vp){
 const bool wide=uw>=395.f;
 const float w=wide?176.f:std::min(228.f,uw-24.f);
 const float x=wide?14.f:(uw-w)*.5f;
 const float h=143.f;
 const float y=wide?(uh-h)*.5f:uh-h-9.f;
 const vec2 subject=whiteScreenPoint(vp,1.78f);
 const auto& exchange=blackDialogue::exchange;
 const auto& line=exchange.page();
 const float speechW=std::min(202.f,wide?uw-x-w-21.f:uw-18.f);
 const float sx=std::clamp(subject.x-speechW*.44f,wide?x+w+12.f:9.f,uw-speechW-9.f);
 const float sy=std::clamp(subject.y-57.f,17.f,wide?uh-43.f:y-38.f);
 // Keep the speech clear of the offers and close to Black.
 if(*line.top){
  rect(sx,sy-12,65,13,black);
  label(sx+6,sy-10,"BUNT BLACK",.83f,paper);
  rect(sx,sy,speechW,31,black);
  rect(sx+1,sy+1,speechW-2,29,paper);
  const bool single=!*line.bottom;
  const int punch=line.stress?red:black;
  fitLabel(sx+7,sy+(single?11:5),speechW-21,line.top,.90f,single?punch:black);
  if(!single)fitLabel(sx+7,sy+17,speechW-21,line.bottom,.90f,punch);
  if(exchange.more()){
   buttons.push_back({sx,sy,speechW,31,blackSpeech});
   const float tip=sx+speechW-6;
   tri(ui,{tip-4,sy+21,0},{tip+1,sy+21,0},{tip-1.5f,sy+25,0},1,hovered==blackSpeech?red:black);
  }
  if(subject.y>sy+31.f){
   const float tail=std::clamp(subject.x,sx+8.f,sx+speechW-8.f);
   tri(ui,{tail-3,sy+31,0},{tail+4,sy+31,0},{tail,sy+36,0},1,black);
  }
 }
 if(exchange.closing)return;
 const bool mate=blackMateAvailable(),identity=blackCanAsk(blackIdentity);
 if(identity)button(blackIdentity,x,y+119,mate?w*.60f:w,"WHO ARE YOU?");
 if(!night.talks.full()&&night.talks.wait>0&&!exchange.more()){
  char delay[32];
  snprintf(delay,sizeof delay,"%s / %d S",translated(exchange.locked?"WHO ARE YOU?":"TALK"),int(std::ceil(night.talks.wait)));
  float cx=x,cy=y+(exchange.locked?120:93),width=exchange.locked?w:w*.47f;
  rect(cx,cy,width,22,black);
  fitLiteral(cx+7,cy+7,width-12,delay,.9f,paper);
  rect(cx,cy+20,width*(1-night.talks.wait/BlackTalkState::interval),2,red);
 }
 if(exchange.locked){
  rect(x,y+47,w,37,black);
  fitLabel(x+7,y+53,w-14,"PROVE YOURSELF",.97f,paper);
  fitLabel(x+7,y+68,w-14,"DEFEAT THIS FLOOR'S BOSS",.81f,red);
  button(whiteLeave,x,y+92,w,"LEAVE");
  return;
 }
 if(mate)button(blackMate,identity?x+w*.63f:x,y+119,identity?w*.37f:w,night.mateSolved?(night.bare?"BARE ON":"BARE OFF"):"MATE?");
 if(whiteDeal!=WhiteDeal::None){
  rect(x,y+3,w,15,black);
  fitLabel(x+6,y+6,w-12,(std::string("REPLACE / ")+whiteOptions[int(whiteDeal)-1].name).c_str(),.78f,paper);
 }
 const auto deals=blackDeals(court.seed);
 for(int index=0;index<int(deals.size());++index){
  const auto& option=whiteOptions[deals[index]];
  const float top=y+21+35*index;
  const bool active=index==(hovered>=0?hovered:focused);
  buttons.push_back({x,top,w,32,index});
  rect(x,top,w-8,32,black);
  quad(ui,{x+w-8,top,0},{x+w-3,top,0},{x+w,top+24,0},{x+w-8,top+24,0},1,black);
  tri(ui,{x+w-8,top+24,0},{x+w,top+24,0},{x+w-8,top+32,0},1,black);
  if(active)quad(ui,{x+1,top+1,0},{x+5,top+1,0},{x+3,top+31,0},{x+1,top+31,0},1,red);
  fitLabel(x+9,top+3,w-16,option.name,.96f,paper);
  fitLabel(x+9,top+13,w-16,option.boon,.72f,paper);
  fitLabel(x+9,top+22,w-16,option.cost,.72f,paper);
 }
 if(blackCanAsk(blackTalk))button(blackTalk,x,y+92,w*.47f,"TALK");
 button(whiteLeave,x+w*.50f,y+92,w*.50f,"LEAVE");
}
static void whiteFreeze(const mat4& vp){
 constexpr int frost=59,edgeInk=60,ice=61;
 const float span=std::min(uw,uh);
 const vec2 center=whiteScreenPoint(vp,1.05f);
 const float progress=accessibilityMode?1.f:clamp(screenAge/.36f);
 const float reach=glm::length(vec2(std::max(center.x,uw-center.x),std::max(center.y,uh-center.y)));
 const float radius=reach*(1.f-(1.f-progress)*(1.f-progress));
 if(progress>0.f&&progress<1.f){
  const auto& circle=unitCircle(40);
  const float width=span*(.035f+.048f*(1.f-progress));
  for(int i=0;i<40;++i){
   const vec2 a(circle[i].x,circle[i].y),b(circle[i+1].x,circle[i+1].y);
   const float inner=std::max(0.f,radius-width*(.70f+.30f*hash(i+1)));
   const float nextInner=std::max(0.f,radius-width*(.70f+.30f*hash((i+1)%40+1)));
   const float edge=radius+span*.016f;
   quad(ui,vec3(center+a*inner,0),vec3(center+b*nextInner,0),
         vec3(center+b*radius,0),vec3(center+a*radius,0),.46f,frost);
   quad(ui,vec3(center+a*radius,0),vec3(center+b*radius,0),
         vec3(center+b*edge,0),vec3(center+a*edge,0),1,ice);
  }
 }
 auto fault=[](vec2 a,vec2 b,float start,float end,int pigment){
  const vec2 d=b-a,n=glm::normalize(vec2(-d.y,d.x));
  quad(ui,vec3(a+n*start,0),vec3(b+n*end,0),vec3(b-n*end,0),vec3(a-n*start,0),1,pigment);
 };
 // Each rim fracture branches and exposes an offset bright face.
 for(int i=0;i<10;++i){
  const float angle=(i+.28f*hash(i+170))*2*Pi/10;
  const vec2 dir(cosf(angle),sinf(angle)),side(-dir.y,dir.x);
  const float xEdge=dir.x>=0?uw-center.x:-center.x;
  const float yEdge=dir.y>=0?uh-center.y:-center.y;
  const float border=std::min(std::abs(dir.x)<.001f?1e6f:xEdge/dir.x,
                              std::abs(dir.y)<.001f?1e6f:yEdge/dir.y);
  if(progress<1.f&&radius<border-span*.13f)continue;
  const float depth=span*(.13f+.09f*hash(i+33));
  const vec2 a=center+dir*(border+3.f),b=a-dir*(.31f*depth)+side*(.21f*depth),
     c=a-dir*(.62f*depth)-side*(.12f*depth),d=a-dir*depth+side*(.12f*depth);
  const vec2 edge=side*(span*.0046f),branch=b-dir*(depth*.39f)+side*(depth*.55f);
  tri(ui,vec3(a-side*(depth*.28f),0),vec3(b+side*(depth*.23f),0),vec3(c,0),.50f,frost);
  tri(ui,vec3(b,0),vec3(c+side*(depth*.35f),0),vec3(d,0),.42f,frost);
  fault(a+edge,b+edge,span*.009f,span*.007f,ice);
  fault(b+edge,c+edge,span*.007f,span*.0045f,ice);
  fault(c+edge,d,span*.0045f,0.f,ice);
  fault(a,b,span*.0059f,span*.0049f,edgeInk);
  fault(b,c,span*.0049f,span*.0033f,edgeInk);
  fault(c,d,span*.0033f,0.f,edgeInk);
  fault(b,branch,span*.0038f,0.f,edgeInk);
  fault(c,c-dir*(depth*.10f)-side*(depth*.31f),span*.0029f,0.f,edgeInk);
 }
}
#include "social_ui.hpp"
#include "roster_ui.hpp"
#include "run_setup_ui.hpp"
static void panel(){
 if(screen==Screen::RunSetup){drawRunSetup();return;}
 const auto settingsRows=visibleSettings();
 const int settingsCount=int(std::count_if(settingsRows.begin(),settingsRows.end(),settingAvailable));
 constexpr float settingsHeaderAndFooter=94.f;
 float ph=screen==Screen::SaveProfiles?176.f:screen==Screen::BalanceData?169.f:screen==Screen::Accessibility?185.f:screen==Screen::Cloud?242.f:screen==Screen::Social?248.f:screen==Screen::Rooms?242.f:screen==Screen::Multiplayer?253.f:screen==Screen::Sandbox?205.f:screen==Screen::Paused?(sandboxRun&&!inIncident()&&!inPractice()?218.f:192.f):screen==Screen::Loadout?(ranks[Kukirin]||ranks[Pomeranian]?218.f:180.f):screen==Screen::Difficulty?215.f:screen==Screen::Settings?settingsHeaderAndFooter+settingsStep*settingsCount:(screen==Screen::Workshop||screen==Screen::Awards||screen==Screen::RunLog)?248.f:screen==Screen::Upgrade?218.f:158.f;
 if(soloDefeat())ph=offerNextPiece()?230.f:182.f;
 if(screen==Screen::Roster)ph=248;
 if(screen==Screen::Loadout)for(const auto& pair:weaponPairs)if(pairActive(pair))ph+=13;
 float w=std::min(screen==Screen::Roster?284.f:screen==Screen::Settings?252.f:224.f,uw-24),x=(uw-w)/2,y=(uh-ph)/2;
 if(screen==Screen::Settings)y=(uh-settingsHeaderAndFooter-settingsStep*settingsTabs[0].rows.size())*.5f;
 const bool lightingPage=screen==Screen::Settings&&settingsList==lightingSetting;
 if(lightingPage){ph=238;y=(uh-ph)*.5f;}
 const bool setup=screen==Screen::Settings&&setupStep>=0;
 if(setup){ph=230;y=(uh-ph)*.5f;}
 const bool tradePanel=screen==Screen::Promotion&&coopActive&&!teamTrade.options.empty();
 if(tradePanel){
  // Collapse only the footer. The peer may be holding down a relic card.
  y=(uh-218.f)*.5f;
  if(teamTrade.open()||teamTrade.done)ph=218.f;
 }
 const bool draftPage=draftScreen();
 if(screen==Screen::Paused||draftPage||screen==Screen::Over)
  heldFeed(x,y,w,ph);
 const float engaged=accessibilityMode?1.f:smooth(0.f,.13f,screenAge);
 rect(x+3,y+4,w,ph,black);
 rect(x-1,y-1,w+2,ph+2,black);rect(x,y,w,ph,paper);
 // The feed freezes on a register mark; the panel itself stays anchored to the hitboxes.
 if(screen==Screen::Paused){
  rect(x,y,w,32,black);
  float rail=w*.21f;
  inkMask(x+w-rail,y,rail,32,.48f,39);
  float left=x+w-25;
  rect(left,y+8+(1-engaged)*4,4,15,paper);
  rect(left+8,y+8-(1-engaged)*4,4,15,paper);
 }else if(screen==Screen::Over){
  rect(x,y,w,32,black);
  inkMask(x+w-45,y,45,32,.25f,39);
  upgradeIcon(CrownBreaker,x+w-37,y+4,1.52f,paper);
  float rule=engaged*(w-48);
  rect(x+1,y+30,rule,2,red);
 }else if(draftPage){
  rect(x,y,3,32*engaged,red);
  char floorStamp[20];
  if(screen==Screen::Promotion)snprintf(floorStamp,sizeof floorStamp,"F%d",court.floor);
  else snprintf(floorStamp,sizeof floorStamp,"%s %d",translated("LV"),int(g.level)+1);
  const float stampW=std::min(36.f,labelWidth(floorStamp,.83f)+8);
  rect(x+w-stampW-9,y+10,stampW,13,black);
  fitLabel(x+w-stampW-5,y+13,stampW-8,floorStamp,.83f,paper);
 }else if(setup){
  rect(x,y,3,32*engaged,red);
  for(int i=0;i<int(std::size(setupPages));++i){
   const float left=x+w-35+i*8;
   rect(left,y+16,6,3,i<=setupStep?red:black);
  }
 }else{
  rect(x,y,3,32*engaged,red);
  if(screen!=Screen::Roster){
   rect(x+w-27,y+9,17,2,black);
   rect(x+w-21,y+14,11,2,red);
  }
 }
 const char* title=screen==Screen::Roster?"ROSTER":screen==Screen::SaveProfiles?"SAVE PROFILES":screen==Screen::BalanceData?"BALANCE DATA":screen==Screen::Accessibility?"ACCESSIBILITY":screen==Screen::Cloud?"CLOUD SAVE":screen==Screen::Social?"FRIENDS":screen==Screen::Rooms?"ONLINE ROOMS":screen==Screen::Multiplayer?"MULTIPLAYER":screen==Screen::Sandbox?"SANDBOX":screen==Screen::Workshop?(codeOpen?"REDEEM CODE":"WORKSHOP"):screen==Screen::Awards?"ACHIEVEMENTS":screen==Screen::RunLog?"STATS":screen==Screen::Difficulty?"ASCENSION":screen==Screen::Replace?"NEW RUN":screen==Screen::Settings?"SETTINGS":screen==Screen::Promotion?"ROYAL RELICS":screen==Screen::Upgrade?"MAJOR DRAFT":screen==Screen::Paused?"PAUSED":screen==Screen::Loadout?"LOADOUT":inPractice()?(practiceCleared()?"CLEARED":"TRY AGAIN"):"RUN OVER";
 fitLabel(x+10,y+9,w-(screen==Screen::Workshop&&!codeOpen?121.f:draftPage?65.f:49.f),lightingPage?"LIGHTING":setup?setupPages[setupStep].title:title,2.4f,
   screen==Screen::Paused||screen==Screen::Over?paper:black);
 rect(x+10,y+34,w-20,1,black);
 rect(x+10,y+33,(w-20)*engaged,1,red);
 if(screen==Screen::Roster){drawRoster(x,y,w);return;}
 char s[192];
 if(screen==Screen::SaveProfiles){
  for(int index=0;index<saveProfileCount;++index){
   snprintf(s,sizeof s,"%s %d%s%s",translated("PROFILE"),index+1,index==saveProfile?" / ":"",index==saveProfile?translated("ACTIVE"):"");
   button(index,x+10,y+42+29*index,w-20,s,index==saveProfile);
  }
  if(saveProfileError)fitLabel(x+10,y+130,w-20,"COULD NOT SWITCH / TRY AGAIN",.79f,red);
  button(saveProfileCount,x+w-78,y+144,68,"BACK");
 }else if(screen==Screen::BalanceData){
  fitLabel(x+10,y+42,w-20,"SHARE RUN STATS WITH ROOKFALL",1.f,black);
  fitLabel(x+10,y+56,w-20,"FLOORS, DAMAGE AND UPGRADE CHOICES",.84f,black);
  fitLabel(x+10,y+68,w-20,"RUN ID AND PLAYER ID WHEN AVAILABLE",.84f,black);
  fitLabel(x+10,y+80,w-20,"LOCAL CO-OP SHARES BOTH HANDS",.84f,black);
  fitLabel(x+10,y+93,w-20,balance::settingsError?"COULD NOT SAVE THIS SETTING":balance::consent?"TURN OFF TO DISCARD QUEUED DATA":"APPLIES TO YOUR NEXT RUN",.84f,red);
  button(0,x+10,y+107,w-20,"SHARE RUN STATS",false,balance::consent);
  button(1,x+10,y+137,w-20,"BACK");
 }else if(screen==Screen::Accessibility){
  button(0,x+10,y+40,w-20,"REDUCED EFFECTS",false,accessibilityMode);
  fitLabel(x+13,y+70,w-26,"STEADY CAMERA / SOFT DITHER / LESS MOTION",.69f,black);
  button(1,x+10,y+89,w-20,"CHESS DUMBASS MODE",false,dumbassMode);
  fitLabel(x+13,y+119,w-26,"REPLACE CHESS PUZZLES WITH A TIMING TEST.",.69f,black);
  button(2,x+10,y+144,w-20,"BACK");
 }else if(screen==Screen::Social){
  drawSocial(x,y,w);
 }else if(screen==Screen::Cloud){
  const char* status[]={"","WORKING","SIGNED IN","SYNCED","LOCAL AND CLOUD SAVES DIFFER",
   "CLOUD HAS A NEWER SAVE / LOCAL SAVE KEPT","USERNAME OR PIN NOT RECOGNIZED","CLOUD SERVICE UNAVAILABLE",
   "START A SOLO RUN FIRST","SIGN IN AGAIN","USERNAME NEEDS AT LEAST 3 CHARACTERS","USERNAME ALREADY TAKEN",
   "TOO MANY ATTEMPTS / TRY LATER","NO CLOUD SAVE YET","PIN MUST BE 4-12 DIGITS","PINS DO NOT MATCH"};
  if(cloudForm){
   fitLabel(x+12,y+40,w-24,cloudStatus?status[cloudStatus]:
    cloudForm==1&&cloudLegacy?"REGISTER / IMPORT LINKED SAVE":cloudForm==1?"REGISTER / PIN 4-12 DIGITS":"SIGN IN",.80f,red);
   auto field=[&](int i,float at,float top,float width,const char* caption){
    std::string text=translated(caption);
    if(!cloudFields[i].empty()){
     text+="  ";
     for(char ch:cloudFields[i])text+=i?'*':ch>='a'&&ch<='z'?char(ch-'a'+'A'):ch;
    }
    button(10+i,at,top,width,text.c_str(),cloudField==i);
   };
   const float half=(w-24)/2;
   field(0,x+10,y+52,w-20,"USERNAME");
   field(1,x+10,y+79,cloudForm==1?half:w-20,"PIN");
   if(cloudForm==1)field(2,x+14+half,y+79,half,"REPEAT PIN");
   const char* rows[]={"1234567890","qwertyuiop","asdfghjkl_","zxcvbnm"};
   const float keyWidth=(w-20)/10;
   for(int row=0;row<4;++row){
    const int columns=int(std::strlen(rows[row]));
    for(int col=0;col<columns;++col){
     char key=rows[row][col],label[2]={char(key>='a'&&key<='z'?key-'a'+'A':key),0};
     button(100+key,x+10+col*keyWidth,y+106+row*27,keyWidth,label);
    }
    if(row==3)button(13,x+10+columns*keyWidth,y+187,(10-columns)*keyWidth,"DELETE");
   }
   button(8,x+10,y+214,half,cloudForm==1?"REGISTER":"SIGN IN",true);
   button(5,x+14+half,y+214,half,"CANCEL");
  }else{
   fitLabel(x+12,y+43,w-24,cloudStatus?status[cloudStatus]:cloudLegacy?"LEGACY CLOUD SAVE LINKED":
    cloudLinked?"SIGNED IN / AUTOMATIC SYNC":"THIS DEVICE ONLY",.88f,red);
   if(!cloudLinked||cloudLegacy){
    button(0,x+10,y+58,w-20,cloudLegacy?"REGISTER & IMPORT":"REGISTER");
    button(1,x+10,y+88,w-20,"SIGN IN");
   }
   if(cloudLinked){
    button(3,x+10,y+118,w-20,"UPLOAD NOW");
    button(4,x+10,y+147,w-20,cloudConfirm==4?"CONFIRM CLOUD RESTORE":"RESTORE CLOUD SAVE");
   }
   if(cloudBackup)button(7,x+10,y+177,w-20,cloudConfirm==7?"CONFIRM LOCAL RESTORE":"RESTORE LOCAL BACKUP");
   const float half=(w-24)/2;
   if(cloudLinked)button(6,x+10,y+207,half,cloudLegacy?"UNLINK":"SIGN OUT");
   button(5,x+(cloudLinked?14+half:10),y+207,cloudLinked?half:w-20,"BACK");
  }
 }else if(screen==Screen::Rooms){
  bool waiting=roomStatus==RoomOpening||roomStatus==RoomWaiting||roomStatus==RoomConnecting;
  if(roomStatus==RoomLobby){
   const char* modes[]={"CO-OP","PIECE DUEL","CHECKER SIEGE"};
   snprintf(s,sizeof s,"%s / %06d",translated(modes[lobbyMode]),roomCode);
   fitLabel(x+12,y+46,w-24,s,1.14f,black);
   for(int seat=0;seat<2;seat++){
    float row=y+64+seat*36;
    const bool ready=lobbyMask&(1<<seat);
    rect(x+10,row,w-20,34,black);
    rect(x+10,row,3,34,ready?red:paper);
    fitLiteral(x+18,row+6,w-36,roomNames[seat].empty()?translated(seat?"GUEST":"HOST"):roomNames[seat].c_str(),1,paper);
    snprintf(s,sizeof s,"%s%s%s",seat==lobbySeat?translated("YOU"):"",seat==lobbySeat?" / ":"",translated(ready?"READY":"WAITING"));
    label(x+18,row+20,s,.76f,paper);
   }
   if(!lobbyMode){
    if(!lobbyConfirmed)button(7,x+10,y+139,w-20,names[lobbyStarter]);
    else fitLabel(x+12,y+146,w-24,names[lobbyStarter],1,black);
   }
   if(!lobbyConfirmed)button(6,x+10,y+171,w-20,"READY",true);
   else fitLabel(x+12,y+178,w-24,"WAITING FOR PARTNER",.94f,black);
  }else if(waiting){
   fitLabel(x+12,y+54,w-24,roomStatus==RoomOpening?"OPENING ROOM":roomStatus==RoomWaiting?"SHARE THIS ROOM CODE":"CONNECTING",1.01f,black);
   if(roomStatus==RoomWaiting||roomStatus==RoomConnecting){snprintf(s,sizeof s,"%06d",roomCode);label(x+12,y+77,s,2.1f,red);}
   if(!roomNames[0].empty())fitLiteral(x+12,y+108,w-24,roomNames[0].c_str(),.94f,black);
  }else if(enteringCode){
   char digits[8]="------";
   if(joinDigits){
    char typed[8];snprintf(typed,sizeof typed,"%0*d",joinDigits,joinCode);
    std::copy_n(typed,joinDigits,digits);
   }
   label(x+12,y+47,digits,1.42f,black);
   fitLabel(x+88,y+49,w-100,editingHostCode?"HOST CODE":"JOIN BY CODE",.89f,black);
   float tile=(w-26)/3;
   for(int i=0;i<12;++i){
    int id=roomKeypad[i];
    char key[2]={char('0'+id-10),0};
    const char* action=!editingHostCode?"JOIN":joinDigits?"SET":"RANDOM";
    button(id,x+10+(i%3)*(tile+3),y+68+30*(i/3),tile,id<20?key:id==20?"DEL":action,id==21&&joinDigits==6);
   }
  }else{
   button(0,x+10,y+43,w-20,"HOST CO-OP",true);
   button(1,x+10,y+73,w-20,"HOST PIECE DUEL");
   button(2,x+10,y+103,w-20,"HOST CHECKER SIEGE");
   button(3,x+10,y+133,w-20,"JOIN BY CODE");
   snprintf(s,sizeof s,"%s / %s",translated("HOST CODE"),hostCode<0?translated("RANDOM"):roomDigits(hostCode).c_str());
   button(8,x+10,y+163,w-20,s);
  }
  const char* message=roomStatus==RoomMissing?"ROOM CODE EXPIRED OR IN USE":
   roomStatus==RoomTaken?"CODE TAKEN / CHOOSE ANOTHER":roomStatus==RoomTimeout?"CONNECTION TIMED OUT":
   roomStatus==RoomClosed?"ROOM CLOSED":
   roomStatus==RoomFailed?"COULD NOT CONNECT":roomStatus==RoomEnded?"CONNECTION ENDED":roomStatus==RoomVersion?"BOTH PLAYERS MUST UPDATE":nullptr;
  if(message)fitLabel(x+12,y+191,w-24,message,.86f,red);
  else if(chosenRole!=roomRole()&&!enteringCode&&(roomStatus!=RoomLobby||!lobbyMode))
   fitLabel(x+12,y+(roomStatus==RoomLobby?198.5f:195.f),w-24,"FISHGUY IS LOCAL ONLY / ROOK ONLINE",.8f,red);
  if(socialCanInviteRoom()){
   const float half=(w-24)*.5f;
   button(5,x+10,y+207,half,"INVITE FRIEND");
   button(4,x+14+half,y+207,half,"CANCEL");
  }else button(4,x+10,y+207,w-20,roomStatus==RoomLobby?"LEAVE ROOM":waiting?"CANCEL":"BACK");
 }else if(screen==Screen::Multiplayer){
  float row=y+43;
  if(supportsRooms){
   const float half=(w-24)*.5f;
   button(4,x+10,row,half,"ONLINE ROOMS",true);
   button(5,x+14+half,row,half,"FRIENDS");
   row+=31;
  }
  button(0,x+10,row,w-20,"LOCAL DUNGEON CO-OP");
  button(1,x+10,row+31,w-20,"LOCAL PIECE DUEL");
  button(2,x+10,row+62,w-20,"SPLIT-SCREEN CHECKER SIEGE");
  label(x+12,row+97,"P1  WASD / SPACE / Q / E / R",.8f,black);
  fitLabel(x+12,row+111,w-24,"P2  ARROWS / R SHIFT / ENTER / L / O",.8f,black);
  button(3,x+10,y+219,w-20,"BACK");
 }else if(screen==Screen::Sandbox){
  float inner=w-20,small=32;
  button(0,x+10,y+44,small,"<");button(1,x+w-10-small,y+44,small,">");
  fitLabel(x+49,y+52,w-98,sandboxTabs[sandboxCategory],1,black);
  button(2,x+10,y+78,small,"<");button(3,x+w-10-small,y+78,small,">");
  fitLabel(x+49,y+86,w-98,sandboxOptionName(),1,black);
  snprintf(s,sizeof s,"%d / %d",sandboxSelection+1,sandboxOptions());
  label(x+50,y+105,s,.74f,red);
  if(sandboxFeedback)fitLabel(x+10,y+124,inner,sandboxFeedback,.84f,red);
  button(4,x+10,y+138,inner,"APPLY",true);
  button(5,x+10,y+171,inner,"BACK");
 }else if(screen==Screen::Workshop){
  workshop(x,y,w);
 }else if(screen==Screen::Awards){
  achievementLog(x,y,w);
 }else if(screen==Screen::Difficulty){
  const int tier=previewDifficulty;
  button(0,x+10,y+42,37,"<");
  button(1,x+w-47,y+42,37,">");
  snprintf(s,sizeof s,"%s +%d",translated("ASCENSION"),tier);
  fitLabel(x+53,y+51,w-106,s,1.04f,black);
  const char* labels[]={"CAMPAIGN FLOORS","PIECE HEALTH","ARRIVAL RATE","BOSS HEALTH","BRASS"};
  int values[]={campaignLength(tier),tier/2,int(std::round(4.5f*tier)),10*tier,brassBonus(tier)};
  for(int row=0;row<5;++row){
   float at=y+72+15*row;
   fitLabel(x+10,at,w-65,labels[row],.87f,black);
   if(row==1)snprintf(s,sizeof s,"+%d %s",values[row],translated("HP"));
   else snprintf(s,sizeof s,row==0?"%d":"+%d%%",values[row]);
   label(x+w-50,at,s,.87f,red);
   rect(x+10,at+12,w-20,.5f,black);
  }
  snprintf(s,sizeof s,"%s / %s %d",translated("CLASSIC"),translated("ELITE PIECES FROM FLOOR"),eliteStartFloor(tier));
  fitLabel(x+10,y+148,w-20,s,.80f,black);
  if(profile.highestDifficulty<maximumDifficulty){
   snprintf(s,sizeof s,"%s +%d %s +%d",translated("WIN AT"),profile.highestDifficulty,translated("TO UNLOCK"),profile.highestDifficulty+1);
   fitLabel(x+10,y+159,w-20,s,.80f,black);
  }
  float half=(w-24)*.5f;
  button(2,x+10,y+177,half,"CANCEL");
  button(3,x+14+half,y+177,half,"USE TIER",true);
 }else if(screen==Screen::RunLog){
  const float tabWidth=(w-24)*.5f;
  button(0,x+10,y+39,tabWidth,"LIFETIME",runLogTab==0);
  button(1,x+14+tabWidth,y+39,tabWidth,"RECENT RUNS",runLogTab==1);
  if(runLogTab==0){
   const auto& stats=profile.lifetime;
   const auto seconds=stats.milliseconds/1000;
   rect(x+10,y+76,w-20,36,black);
   label(x+16,y+81,"SOLO PLAY TIME",.72f,paper);
   snprintf(s,sizeof s,"%llu H %02u M %02u S",static_cast<unsigned long long>(seconds/3600),
            unsigned(seconds/60%60),unsigned(seconds%60));
   fitLabel(x+16,y+93,w-32,s,1.24f,paper);
   const char* names[]={"RUNS STARTED","VICTORIES","DEFEATS","CAPTURES","DEEPEST FLOOR","BEST RUN CAPTURES"};
   const uint64_t counts[]={stats.started,stats.victories,stats.defeats,stats.captures,stats.deepest,stats.bestCaptures};
   for(unsigned i=0;i<std::size(counts);++i){
    const float row=y+119+15.f*i;
    fitLabel(x+12,row,(w-24)*.52f,names[i],.78f,black);
    snprintf(s,sizeof s,"%llu",static_cast<unsigned long long>(counts[i]));
    const float valueWidth=std::min(labelWidth(s,.86f),(w-24)*.46f);
    fitLabel(x+w-12-valueWidth,row,valueWidth,s,.86f,black);
    rect(x+10,row+11,w-20,.45f,black);
   }
  }else{
   float row=y+76;
   for(const auto& record:profile.history){
    if(record.result==RunResult::None)continue;
    const char* result=record.result==RunResult::Victory?"VICTORY":record.result==RunResult::Endless?"ENDLESS":"DEFEAT";
    rect(x+10,row,w-20,24,black);
    snprintf(s,sizeof s,"%s / +%u / %s %u",translated(result),record.difficulty,translated("FLOOR"),record.floor);
    fitLabel(x+16,row+3,w-32,s,.81f,paper);
    snprintf(s,sizeof s,"%u %s / %u:%02u / %u %s",record.captures,translated("CAPTURES"),
     record.seconds/60,record.seconds%60,record.brass,translated("BRASS"));
    fitLabel(x+16,row+13,w-32,s,.73f,paper);
    row+=27;
   }
   if(row==y+76)fitLabel(x+10,row,w-20,"NO FINISHED RUNS",.90f,black);
  }
  button(2,x+10,y+216,w-20,"BACK");
 }else if(screen==Screen::Replace){
  fitLabel(x+9,y+40,w-18,"REPLACE SAVED RUN",1,black);
  button(2,x+10,y+54,w-20,names[starting]);button(0,x+10,y+86,w-20,"START NEW RUN");button(1,x+10,y+118,w-20,"KEEP SAVED RUN");
 }else if(screen==Screen::Settings){
  if(lightingPage){
   const int count=settingsChoices(lightingSetting)-1;
   for(int i=0;i<count;i++)
    button(settingsItem+i,x+10,y+42+26*i,w-20,lightingNames[i],false,(lightingFlags>>i)&1);
   button(settingsItem+count,x+w-78,y+206,68,"BACK");
   return;
  }
  if(!setup)drawSettingsTabs(x+10,y+42,w-20);
  else if(setupStep==0){
   const float width=(w-32)/4;
   for(int i=0;i<4;i++){
    float left=x+10+i*(width+4),top=y+40;
    buttons.push_back({left,top,width,31,flagFirst+i});
    bool hot=(hovered>=0?hovered:focused)==flagFirst+i;
    rect(left,top,width,31,hot?black:paper);
    float fx=left+width/2-11,fy=top+3;
    rect(fx-1,fy-1,24,15,hot?paper:black);
    constexpr int whiteInk=101,blueInk=102,scarlet=103,gold=104;
    rect(fx,fy,22,13,whiteInk);
    if(i==0){
     rect(fx,fy,22,13,blueInk);
     for(int n=0;n<22;n++){
      float dy=n*11.f/21;
      for(float off:{dy,11-dy}){
       rect(fx+n,fy+off,1,2,whiteInk);
       rect(fx+n,fy+off+.5f,1,1,scarlet);
      }
     }
     rect(fx+8,fy,6,13,whiteInk);rect(fx,fy+4,22,5,whiteInk);
     rect(fx+9.5f,fy,3,13,scarlet);rect(fx,fy+5,22,3,scarlet);
    }else if(i==1)rect(fx,fy+6.5f,22,6.5f,scarlet);
    else if(i==2){rect(fx,fy+4,22,5,blueInk);rect(fx,fy+9,22,4,scarlet);}
    else{rect(fx,fy,8,13,blueInk);rect(fx+8,fy,7,13,gold);rect(fx+15,fy,7,13,scarlet);}
    float scale=std::min(.84f,(width-3)/labelWidth(languages[i],1));
    label(left+(width-labelWidth(languages[i],scale))/2,top+19,languages[i],scale,hot?paper:black);
    if(language==i)rect(left,top+28,width,3,red);
   }
  }else if(setupStep==1){
   fitLabel(x+10,y+43,w-20,"THE CAMERA CAN BE NEGOTIATED WITH.",.83f,black);
  }else if(setupStep==2){
   fitLabel(x+10,y+43,w-20,"OPTIONAL. YOUR ROOK CAN TRAVEL.",.83f,black);
  }
  float row=y+(setupStep==0?78:setup?60:67),anchor=row;
  for(int id:settingsRows){
   if(!settingAvailable(id))continue;
   if(sliderRow(id)){drawSettingSlider(id,x+10,row,w-20);row+=settingsStep;continue;}
   const char* text;
   int checked=-1;
   if(id==flagFirst)text=languages[language];
   else if(id==0){snprintf(s,sizeof s,"%s / %s",translated("ACCENT"),translated(accents[accent].name));text=s;}
   else if(id==1){text="MASTER AUDIO";checked=sound;}
   else if(id==2){snprintf(s,sizeof s,"%s / %d PX",translated("DITHER"),ditherCells[ditherIndex]);text=s;}
   else if(id==lightingSetting)text="LIGHTING";
   else if(id==3){text="FRAME GRAPH";checked=perf.enabled;}
   else if(id==4){snprintf(s,sizeof s,"%s / %s",translated("MUSIC"),translated(soundtracks[soundtrack].label));text=s;}
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)
   else if(id==5)text=frameSync?"FRAME RATE / SYNC":"FRAME RATE / UNCAPPED";
   else if(id==6)text=borderless?"DISPLAY / BORDERLESS":"DISPLAY / WINDOWED";
#endif
   else if(id==darkSetting){text="DARK MODE";checked=darkMode;}
   else if(id==mouseLookSetting){text="MOUSE LOOK";checked=mouseLook;}
   else if(id==accessibilitySetting)text="ACCESSIBILITY";
   else if(id==replaySetupSetting)text=setupBackupError?"BACKUP FAILED / TRY AGAIN":"REPLAY SETUP";
   else if(id==saveProfilesSetting){snprintf(s,sizeof s,"%s / %d",translated("SAVE PROFILE"),saveProfile+1);text=s;}
   else if(id==balanceSetting)text=balance::consent?"BALANCE DATA / ON":"BALANCE DATA / OFF";
   else if(id==setupEffects){text="REDUCED EFFECTS";checked=accessibilityMode;}
   else if(id==setupChess){text="CHESS DUMBASS MODE";checked=dumbassMode;}
   else if(id==setupTelemetry){
    const float top=y+126;
    const bool hot=id==(hovered>=0?hovered:focused);
    buttons.push_back({x+10,top,w-20,20,id});
    rect(x+10,top,w-20,20,hot?black:paper);
    rect(x+16,top+5,9,9,hot?paper:black);
    rect(x+17,top+6,7,7,hot?black:paper);
    if(!balance::consent)rect(x+18,top+7,5,5,red);
    fitLabel(x+32,top+4,w-52,"DON'T SEND TELEMETRY",.83f,hot?paper:black);
    if(balance::settingsError)fitLabel(x+16,top+22,w-32,"COULD NOT SAVE THIS SETTING",.74f,red);
    continue;
   }
   else text=roomSettingsControl?"LEAVE ROOM":"CLOUD SAVE";
   button(id,x+10,row,w-20,text,false,checked);
   if(id==settingsList)anchor=row;
   if(setup&&setupStep==1){
    const auto* detail=id==mouseLookSetting?"AIM THE CAMERA. THE ROOK STILL WALKS.":
     id==setupEffects?"SOFTER DITHER. FEWER SURPRISES.":"REPLACE CHESS PUZZLES WITH A TIMING TEST.";
    fitLabel(x+16,row+29,w-32,detail,.8f,black);
    row+=38;
   }else row+=settingsStep;
  }
  if(setup){
   const float footer=y+ph-36;
   rect(x+10,footer-8,w-20,1,black);
   if(setupStep>0)button(settingsBack,x+10,footer,62,"BACK");
   button(setupNext,x+w-87,footer,77,setupStep==2?"FINISH":"NEXT",true);
  }else{
   if(videoSettings())button(barePiecesSetting,x+10,row,w-92,"PORN MODE",false,barePiecesMode);
   button(settingsBack,x+w-78,row,68,"BACK");
  }
  if(settingsList>=0)settingsDropdown(x+10,anchor,w-20);
 }else if(screen==Screen::Promotion||screen==Screen::Upgrade){
  for(int i=0;i<3;i++){
   bool royal=screen==Screen::Promotion;int id=royal?royalHands[royalSeat()][i]:offers[i];if(id<0)continue;
   const auto rarity=royal?Rarity::Royal:catalog[id].rarity;
   const bool stamped=rarity==Rarity::Royal;
   float cardAge=screenAge-draftEntry(i);
   float ease=accessibilityMode?0.f:1.f-smooth(0.f,draftTravel,cardAge);
   float cardX=x+(i%2?-1.f:1.f)*ease*(stamped?5.f:3.f);
   float restY=y+41+i*36,row=restY-ease*(stamped?3.f:1.f);
   const char* tier=!royal&&rankOf(id)?"LV":"NEW";
   if(royal)snprintf(s,sizeof s,"%s",relics[id].name);else if(rankOf(id))snprintf(s,sizeof s,"%s / %s %d",translated(catalog[id].title),translated(tier),rankOf(id)+1);
   else snprintf(s,sizeof s,"%s / %s",translated(catalog[id].title),translated(tier));
   buttons.push_back({x+8,restY,w-16,33,i});
   bool active=i==(hovered>=0?hovered:focused);
   float faceY=row+(keyPress==i||(pointerPress==i&&hovered==i)?2.f:menuContact.recoil(i));
   const int face=stamped?black:paper,letter=stamped?paper:black;
   rect(cardX+10,faceY+2,w-18,31,black);
   rect(cardX+8,faceY,w-18,31,active?red:black);rect(cardX+9,faceY+1,w-20,29,face);
   const float plate=cardX+9;
   rect(plate,faceY+1,24,29,black);
   if(stamped){
    inkMask(plate,faceY+1,24,29,.32f,39);
    const float inset=accessibilityMode?2.f:2.f+2.f*(1.f-smooth(0.f,draftTravel,cardAge));
    registrationCorners(plate+inset,faceY+1+inset,24-2*inset,29-2*inset,3.f,paper);
   }
   rect(plate+23,faceY+1,1,29,stamped?paper:active?red:black);
   if(active){
    rect(plate,faceY+1,2,29,red);
    tri(ui,{plate+1,faceY+10,0},{plate+5,faceY+15,0},{plate+1,faceY+20,0},1,paper);
   }
   upgradeIcon(royal?UpgradeCount+id:id,plate+5,faceY+7,1,paper);
   if(stamped)royalSeal(cardX+8,faceY,w-18,31,cardAge-draftTravel*.77f);
   const char* tierInk=rarity==Rarity::Royal?"ROYAL":rarity==Rarity::Rare?"RARE":"STANDARD";
   float stampWidth=labelWidth(tierInk,.59f)+5;
   float stampX=cardX+w-12-stampWidth;
   rect(stampX,faceY+4,stampWidth,9,stamped?paper:rarity==Rarity::Standard?black:red);
   label(stampX+2,faceY+6,tierInk,.59f,stamped?black:paper);
   if(!touch&&(royal||!ownedStock(BrassRatingStock))){char digit[]={char('1'+i),0};label(cardX+w-18,faceY+20,digit,.64f,letter);}
   int competing=royal?-1:competingUpgrade(id);
   bool rated=!royal&&ownedStock(BrassRatingStock);
   float detailWidth=w-(rated?94:59);
   const auto* pair=royal?nullptr:pairPreview(id);
   if(pair){
    const float tag=std::min(w*.23f,labelWidth(pair->name,.62f)+5);
    stampX-=tag+2;
    rect(stampX,faceY+4,tag,9,red);
    fitLabel(stampX+2,faceY+6,tag-4,pair->name,.62f,paper);
   }
   fitLabel(cardX+37,faceY+4,stampX-cardX-41,s,.91f,letter);
   fitLabel(cardX+37,faceY+(competing<0&&!pair?19:14),detailWidth,royal?relics[id].detail:detailOf(id),.74f,letter);
   if(pair){
    snprintf(s,sizeof s,"+ %s",translated(pair->detail));
    fitLiteral(cardX+37,faceY+23,detailWidth,s,.68f,stamped?paper:red);
   }else if(competing>=0){
    snprintf(s,sizeof s,"%s %s",translated("LOCKS"),translated(catalog[competing].title));
    fitLabel(cardX+37,faceY+23,detailWidth,s,.60f,stamped?paper:red);
   }
   if(rated){
    int rating=brassRating(id);
    float tag=cardX+w-53;
    rect(tag,faceY+16,41,12,black);
    rect(tag+1,faceY+17,39,10,rating==4?red:paper);
    if(rating<4)quad(ui,{tag+27,faceY+17,0},{tag+39,faceY+17,0},{tag+39,faceY+27,0},{tag+27,faceY+27,0},1.f-.20f*rating,8);
    snprintf(s,sizeof s,"BRASS %d",rating);
    fitLabel(tag+3,faceY+19,27,s,.56f,rating==4?paper:black);
   }
  }
  if(tradePanel&&(teamTrade.open()||teamTrade.done)){
   auto& t=teamTrade;
   const auto pair=t.options[t.index];
   snprintf(s,sizeof s,"P1 %s  /  P2 %s",translated(catalog[pair.host].title),translated(catalog[pair.guest].title));
   if(t.done){
    rect(x+8,y+152,w-16,49,black);
    fitLabel(x+14,y+160,w-28,"RANKS EXCHANGED",1.f,paper);
    fitLabel(x+14,y+179,w-28,s,.83f,paper);
   }else{
    button(3,x+8,y+151,w-16,s);
    if(t.options.size()>1)fitLabel(x+w-27,y+158,14,">",.9f,focused==3?paper:black);
    const bool own=networkCoop&&(t.accepted&(1u<<onlineSeat));
    button(4,x+8,y+182,w-16,own?"OFFER SENT":t.accepted?"ACCEPT TRADE":networkCoop?"OFFER TRADE":"SWAP ONE RANK",t.accepted&&!own);
   }
  }
  if(screen==Screen::Upgrade){
   if(redrawPulse>0&&!redrawSuccess){
    snprintf(s,sizeof s,"%s",saveError?"SAVE FAILED":profile.brass<redrawBrass?"NEED 4 BRASS":"NO OTHER CARDS");
   }else if(inIncident())snprintf(s,sizeof s,"REDRAW LOCKED");
   else if(sandboxRun)snprintf(s,sizeof s,"FREE REDRAW");
   else snprintf(s,sizeof s,"%s / 4 %s    %s %d",translated("REDRAW"),translated("BRASS"),translated("BANK"),profile.brass);
   if(selectBanish)snprintf(s,sizeof s,"CHOOSE A CARD TO REMOVE");
   if(selectBanish)label(x+9,y+159,s,.9f,red);
   else if(inIncident())label(x+9,y+159,"FIXED DRAFT",.9f,black);
   else button(3,x+8,y+151,w-16,s);
   if(banishesLeft()>0){
    if(selectBanish)snprintf(s,sizeof s,"CANCEL BANISH");
    else snprintf(s,sizeof s,"%s / %s %d",translated("BANISH"),translated("REMAINING"),banishesLeft());
    button(4,x+8,y+183,w-16,s);
   }
  }
 }else if(screen==Screen::Loadout){
  const int capacity=weaponCapacity();
  const float step=capacity>3?24.f:33.f;
  int row=0;
  for(int id:weaponUpgradeIds){
   if(rankOf(id)<=0)continue;
   float at=y+44+step*row++;
   rect(x+10,at,w-20,step-3,black);upgradeIcon(id,x+15,at+(step-19)*.5f,.94f,paper);
   int slot=int(std::find(std::begin(weaponUpgradeIds),std::end(weaponUpgradeIds),id)-weaponUpgradeIds);
   const bool active=evolved(slot);
   if(active)rect(x+10,at,2,step-3,red);
   const char* fork=nullptr;
   for(int perk=0;perk<UpgradeCount;++perk)if(catalog[perk].requires==id&&rankOf(perk)>0&&competingUpgrade(perk)>=0){
    fork=catalog[perk].title;break;
   }
   const bool inlineFork=fork&&capacity>3;
   snprintf(s,sizeof s,"%s / %s %d%s%s",translated(active?formName(slot,mastery.form[slot]):catalog[id].title),translated("LV"),rankOf(id),inlineFork?" / ":"",inlineFork?translated(fork):"");
   fitLabel(x+38,at+3,w-52,s,.89f,paper);
   if(fork&&!inlineFork)fitLabel(x+38,at+12,w-52,fork,.70f,paper);
   if(active)snprintf(s,sizeof s,"%s",formDetail(slot,mastery.form[slot]));
   else{
    snprintf(s,sizeof s,"%d / %d %s",mastery.kills[slot],evolutions[slot].quota,translated("KILLS TO EVOLVE"));
    rect(x+10,at+step-4,(w-20)*std::min(1.f,float(mastery.kills[slot])/evolutions[slot].quota),1.6f,red);
   }
   fitLabel(x+38,at+step-12,w-52,s,.76f,paper);
  }
  for(;row<capacity;++row)label(x+15,y+50+step*row,"EMPTY WEAPON SLOT",.78f,black);
  const bool hasGear=ranks[Kukirin]||ranks[Pomeranian];
  float gearWidth=ranks[Kukirin]&&ranks[Pomeranian]?(w-24)*.5f:w-20;
  if(ranks[Kukirin])button(1,x+10,y+148,gearWidth,ridingScooter()?"KUKIRIN / ON":"KUKIRIN / OFF");
  if(ranks[Pomeranian]){
   float left=ranks[Kukirin]?x+14+gearWidth:x+10;
   button(2,left,y+148,gearWidth,kikoActive()?"KIKO™ / ON":"KIKO™ / OFF");
  }
  float at=y+(hasGear?183:146);
  for(const auto& pair:weaponPairs)if(pairActive(pair)){
   rect(x+10,at,63,11,red);
   fitLabel(x+13,at+3,57,pair.name,.70f,paper);
   fitLabel(x+77,at+3,w-87,pair.detail,.72f,black);
   at+=13;
  }
  button(0,x+10,at,w-20,"BACK");
 }else if(screen==Screen::Paused){
  float half=(w-24)*.5f;
  button(0,x+10,y+43,w-20,"RESUME",true);
  if(!onlineMatch())button(1,x+10,y+75,half,"SETTINGS");
  button(2,x+14+half,y+75,half,coopActive?"LEAVE CO-OP":inIncident()?"EXIT INCIDENT":inPractice()?"BESTIARY":sandboxRun?"EXIT SANDBOX":"SAVE AND QUIT");
  if(!onlineMatch())button(3,x+10,y+107,w-20,"SELFIE CAMERA");
  button(4,x+10,y+139,half,"LOADOUT");
  button(5,x+14+half,y+139,half,"INDEX");
  if(sandboxRun&&!inIncident()&&!inPractice())button(6,x+10,y+172,w-20,"MOD MENU");
  else if(saveError)label(x+10,y+173,"SAVE FAILED / TRY AGAIN",1,red);
  else if(!sandboxRun&&!onlineMatch()){
   snprintf(s,sizeof s,"%s  /  %s +%d",translated(presetName(runPreset)),translated("ASCENSION"),runDifficulty);
   fitLiteral(x+10,y+173,w-20,s,.92f,black);
  }
 }else{
  if(inPractice())snprintf(s,sizeof s,"%u CHECKS / %d HITS TAKEN",castleChecks,court.hits);
  else if(inIncident())snprintf(s,sizeof s,"%d CAPTURES / %.2f S",int(g.kills),incidentTicks/60.);
  else snprintf(s,sizeof s,"%d CAPTURES / BEST SCORE %d",int(g.kills),best);
  fitLabel(x+10,y+47,w-20,s,1,black);
  if(saveError)snprintf(s,sizeof s,"SAVE FAILED / TRY AGAIN");
  else if(coopActive)snprintf(s,sizeof s,"CO-OP RUN");
  else if(inPractice())snprintf(s,sizeof s,"%s",enemyEntries[practicePage].name);
  else if(inIncident())snprintf(s,sizeof s,"%s",currentIncident().name);
  else if(sandboxRun)snprintf(s,sizeof s,"SANDBOX RUN");
  else snprintf(s,sizeof s,"%d BRASS EARNED / %d IN BANK",runBrass(),profile.brass);label(x+10,y+62,s,.9f,red);
  if(!unlockReviewPending()){
   button(0,x+10,y+76,w-20,"PLAY AGAIN",true);button(1,x+10,y+110,tape.available()?(w-24)/2:w-20,inPractice()?"BESTIARY":"MAIN MENU");
   if(tape.available())button(2,x+w/2+2,y+110,(w-24)/2,"REPLAY");
   if(offerNextPiece()){
    const int id=nextPieceButton();
    const auto& role=roleData(nextPiece());
    const float top=y+145;
    buttons.push_back({x+10,top,w-20,44,id});
    const bool active=id==(hovered>=0?hovered:focused);
    rect(x+10,top,w-20,44,active?red:black);
    rect(x+12,top+2,40,40,paper);
    coverPiece(x+32,top+22,40,nextPiece(),2);
    snprintf(s,sizeof s,"%s %s  /  %s",translated("TRY"),translated(role.name),translated(role.ability));
    fitLabel(x+58,top+9,w-74,s,1.f,paper);
    fitLabel(x+58,top+25,w-74,role.hint,.81f,paper);
   }
   if(soloDefeat())rosterGoal(x+10,y+(offerNextPiece()?195:146),w-20);
  }
 }
}
static void lootGuideHud(){
 if(screen!=Screen::Play||(!lootGuide.teaching&&lootGuide.age<guideArrowDelay))return;
 vec2 direction=lootGuide.direction;
 float distance=glm::length(direction);
 if(distance<.025f)return;
 direction/=distance;
 vec2 side(-direction.y,direction.x),center(uw*.5f-17,41);
 rect(center.x-11,center.y-11,60,22,black);
 auto along=[&](float length,float width){
  vec2 p=center+direction*length+side*width;
  return vec3(p.x,p.y,0);
 };
 tri(ui,along(8,0),along(-6,6),along(-3,0),1,paper);
 tri(ui,along(8,0),along(-3,0),along(-6,-6),1,paper);
 label(center.x+12,center.y-4,lootGuide.waypoint?"PIN":lootGuide.type==Loot::Crown?"CROWN":"SEAL",.78f,paper);
}
static void spiderInFrame(const CeilingRig& cameraRig){
 if(accessibilityMode||cameraRig.legPresence<.01f)return;
 const auto link=[&](vec2 a,vec2 b,float startWidth,float endWidth){
  const vec2 normal=glm::normalize(vec2(a.y-b.y,b.x-a.x));
  quad(ui,vec3(a+normal*startWidth,0),vec3(a-normal*startWidth,0),
          vec3(b-normal*endWidth,0),vec3(b+normal*endWidth,0),1,black);
  quad(ui,vec3(a+normal*startWidth*.53f,0),vec3(a,0),
          vec3(b,0),vec3(b+normal*endWidth*.53f,0),.48f,8);
 };
 const auto leg=[&](bool left,float step,float scale,float row){
  if(step>=1.f)return;
  const float beat=std::max(0.f,sinf(Pi*step));
  const float reach=beat*cameraRig.legPresence;
  if(reach<.08f)return;
  const float drag=(1-reach)*34.f;
  const float sweep=(.5f-step)*13.f*reach;
  const auto point=[&](float x,float y){
   const float side=scale*x-drag;
   return vec2(left?side:uw-side,y+row);
  };
  const vec2 root=point(-11,106),knee=point(22,66+9*step),ankle=point(15+sweep,36+10*step);
  const vec2 toe=point(22+sweep,32+19*step);
  link(root,knee,4.f*scale,3.2f*scale);
  link(knee,ankle,3.2f*scale,1.6f*scale);
  link(ankle,toe,1.6f*scale,1.1f*scale);
  rect(knee.x-2,knee.y-2,4,4,paper);
  rect(toe.x-1.6f,toe.y-1.6f,3.2f,3.2f,red);
 };
 const float distance=cameraRig.legDistance/CeilingRig::legSpacing;
 const int stride=int(distance);
 const float phase=distance-stride;
 const bool left=(stride%2)==0;
 leg(left,phase/.54f,1.f,0.f);
 leg(!left,(phase+.16f)/.72f,.60f,34.f);
}
static void coopHud(const mat4& vp){
 const bool second=onlineSeat==1;
 const Run& ally=second?g:guestRook;
 const int maxHP=second?court.maxHP():6+2*guestBuild.vitality;
 const char* name=roomPlayerLabel(second?0:1);
 char text[80];
 snprintf(text,sizeof text,"%s / %s",name,translated(ally.hp>0?"ALLY":"DOWN"));
 rect(7,38,64,16,black);fitLabel(11,42,56,text,.83f,paper);
 rect(7,54,64,2,black);
 rect(7,54,64*std::clamp(ally.hp/maxHP,0.f,1.f),2,red);
 const char* status=nullptr;
 if(g.hp<=0||guestRook.hp<=0){
  if(teamPlay.rescued&(g.hp<=0?1u:2u))status="BACK NEXT FLOOR";
  else if(teamPlay.rescue>0)status="REVIVING";
  else status=ally.hp<=0?"STAY CLOSE TO REVIVE":"WAIT FOR ALLY";
 }else if(teamPlay.notice>0){
  status=teamPlay.event==TeamPlay::Revived?"REVIVED":teamPlay.event==TeamPlay::Tandem?"TANDEM / -40%":"FOLLOW UP / +2";
 }
 if(status){
  rect(7,59,96,16,black);
  fitLabel(11,63,88,status,.83f,paper);
  if(teamPlay.rescue>0)rect(7,73,96*teamPlay.rescue/rescueDuration,2,red);
 }
 const glm::vec4 clip=vp*glm::vec4(ally.x,.58f,ally.z,1);
 if(clip.w>0&&std::abs(clip.x)<.94f*clip.w&&std::abs(clip.y)<.94f*clip.w&&
    dungeon.clear(rig.body.x,rig.body.y,ally.x,ally.z,.04f))return;
 vec2 direction(clip.x,-clip.y);
 if(glm::dot(direction,direction)<.001f)direction={0,1};
 direction=glm::normalize(direction);
 vec2 size(uw*.5f-25,uh*.5f-44);
 float scale=1.f/std::max(std::abs(direction.x)/size.x,std::abs(direction.y)/size.y);
 vec2 at=vec2(uw,uh)*.5f+direction*scale,side(-direction.y,direction.x);
 tri(ui,vec3(at+direction*9.f,0),vec3(at-direction*9.f+side*7.f,0),vec3(at-direction*9.f-side*7.f,0),1,red);
 const vec2 badge=at-direction*18.f;
 const float width=std::clamp(literalWidth(name,.84f)+6.f,18.f,68.f);
 const float left=std::clamp(badge.x-width*.5f,3.f,uw-width-3.f);
 rect(left,badge.y-6,width,12,black);
 fitLiteral(left+3,badge.y-3,width-6,name,.84f,paper);
}
#include "dungeon_map.hpp"
static void guardFractures(float time){
 const float retreat=accessibilityMode?1.f:smooth(0.f,.22f,time);
 if(retreat<=0)return;
 const float span=std::min(uw,uh);
 const float reach=span*retreat*(accessibilityMode?.064f:.125f);
 // The fractures enter from the frame, leaving the player and attack tells clear.
 for(int i=0;i<6;++i){
  const float offset=i%2==0?.23f:.72f;
  const vec2 roots[]={{0,uh*offset},{uw,uh*(1.f-offset)},{uw*offset,i==4?0.f:uh}};
  const vec2 inward[]={{1,0},{-1,0},{0,i==4?1.f:-1.f}};
  const vec2 root=roots[i/2],dir=inward[i/2],side(-dir.y,dir.x);
  const float flip=i%2==0?1.f:-1.f,depth=reach*(i%3==0?1.f:.77f);
  const vec2 a=root-dir, b=root+depth*(.28f*dir+.19f*flip*side),
             c=root+depth*(.59f*dir-.08f*flip*side), d=root+depth*(dir+.07f*flip*side);
  const vec2 split=b+depth*(.27f*dir+.53f*flip*side);
  const auto facet=[&](vec2 from,vec2 to,float wide,float narrow,int ink,vec2 shift){
   const vec2 line=to-from,normal=glm::normalize(vec2(-line.y,line.x));
   from+=shift;to+=shift;
   quad(ui,vec3(from+normal*wide,0),vec3(to+normal*narrow,0),
           vec3(to-normal*narrow,0),vec3(from-normal*wide,0),1,ink);
  };
  const float width=std::clamp(span*.0047f,.8f,1.6f)*retreat;
  const vec2 glint=side*(width*.85f);
  tri(ui,vec3(a-side*depth*.20f,0),vec3(b+side*depth*.14f,0),vec3(c,0),.40f,39);
  facet(a,b,width*1.35f,width,red,glint);
  facet(b,c,width,width*.68f,paper,glint);
  facet(c,d,width*.68f,0.f,paper,glint);
  facet(a,b,width,width*.77f,black,vec2(0));
  facet(b,c,width*.77f,width*.51f,black,vec2(0));
  facet(c,d,width*.51f,0.f,black,vec2(0));
  facet(b,split,width*.57f,0.f,black,vec2(0));
 }
}
static void checkFeedback(const mat4& vp){
 if(treasure.reward>=0&&treasure.age>=chestFlash&&treasure.age<chestDuration){
  const bool sigil=treasure.reward>=UpgradeCount;
  const auto& card=catalog[sigil?0:treasure.reward];
  float w=std::min(182.f,uw-20),x=(uw-w)*.5f;
  float y=uh-94+(accessibilityMode?0:8*(1-smooth(chestFlash,.47f,treasure.age)));
  rect(x+2,y+2,w,29,red);rect(x,y,w,29,black);
  upgradeIcon(treasure.reward,x+6,y+6,1,paper);
  char title[80];
  snprintf(title,sizeof title,"%s%s%s",treasure.prize?"BOUNTY / ":"",coopActive?(treasure.seat?"P2 / ":"P1 / "):"",sigil?relics[IronSigil].name:card.title);
  fitLabel(x+28,y+4,w-33,title,.91f,paper);
  fitLabel(x+28,y+17,w-33,sigil?relics[IronSigil].detail:card.detail,.65f,paper);
  rect(x,y+28,w*(chestDuration-treasure.age)/(chestDuration-chestFlash),1,red);
 }
 if(critStamp.age<.42f&&critStamp.multiplier>1&&checkAge>=.35f){
  const auto clip=vp*glm::vec4(critStamp.at.x,1.45f,critStamp.at.y,1);
  if(clip.w>.01f){
   const float x=uw*(.5f+.5f*clip.x/clip.w)-27;
   const float y=uh*(.5f-.5f*clip.y/clip.w)-17-(accessibilityMode?0.f:critStamp.age*23);
   if(x>0&&x+54<uw&&y>38&&y<uh-42){
    char text[28];snprintf(text,sizeof text,"CRIT X%d",critStamp.multiplier);
    rect(x+2,y+2,54,14,red);rect(x,y,54,14,black);
    fitLabel(x+4,y+3,46,text,.90f,paper);
   }
  }
 }
 if(checkAge>=.86f)return;
 const auto clip=vp*glm::vec4(lastCheck.at.x,1.08f,lastCheck.at.y,1);
 vec2 p(uw*.5f,uh*.42f);
 if(clip.w>.01f)p={uw*(.5f+.5f*clip.x/clip.w),uh*(.5f-.5f*clip.y/clip.w)};
 const float rise=accessibilityMode?0.f:smooth(0.f,.22f,checkAge)*8;
 const bool right=p.x<uw-120;
 const float x=std::clamp(p.x+(right?37.f:-113.f),5.f,uw-81);
 const float y=std::clamp(p.y-55-rise,54.f,uh-72);
 const float edge=right?x:x+76;
 tri(ui,{edge,y+7,0},{edge+(right?-6.f:6.f),y+13,0},{edge,y+19,0},1,black);
 rect(x+2,y+2,76,25,red);rect(x,y,76,25,black);
 const char* title=coopActive?(checkSeat?"P2 CHECK":"P1 CHECK"):lastCheck.interrupted?"CHECK!":"CHECK";
 char chainTitle[24];
 if(lastCheck.count>1){
  snprintf(chainTitle,sizeof chainTitle,"%s X%d",title,lastCheck.count);
  title=chainTitle;
 }
 fitLabel(x+5,y+3,66,title,1.09f,paper);
 fitLabel(x+5,y+15,66,checkReady?"READY":lastCheck.count==3?"80% REFUND":lastCheck.count==2?"67% REFUND":"HALF RECHARGE",.72f,paper);
 rect(x,y+24,76*(1-checkAge/.86f),2,red);
}
static void hud(){
 if(screen==Screen::Play&&court.block>0)guardFractures(court.block);
 spiderInFrame(rig);
 float bottom=uh-uh*bottomInsetPx/fh;
 rect(7,7,75,14,black);rect(11,11,5,5,red);label(20,11,inPractice()?"PRACTICE":"CAM 01",1,paper);
 if(!inPractice()){
  char balance[20];snprintf(balance,sizeof balance,"%d ZŁ",marks);
  rect(83,22,57,12,black);zlotyNote(86,24,.66f);fitLabel(101,25,36,balance,.80f,paper);
 }
 int maxHP=court.maxHP();float cell=std::min(8.f,72.f/maxHP);
 rect(7,22,cell*maxHP+1,8,paper);
 for(int i=0;i<maxHP;i++)rect(8+i*cell,24,std::max(.4f,cell-1),4,i<int(g.hp)?red:black);
 if(hpPulse>0&&court.hurt<=0){
  float drift=(1-hpPulse/.68f)*5;
  char heal[16];snprintf(heal,sizeof heal,"+%d HP",hpGain);
  rect(8,33-drift,34,11,black);label(11,35-drift,heal,.87f,paper);
  for(int i=std::max(0,int(g.hp)-hpGain);i<int(g.hp);i++)
   rect(8+i*cell,29,std::max(.4f,cell-1),1.2f,red);
 }
 if(court.hurt>0){
  float life=court.hurt/.74f,edge=accessibilityMode?1.5f:1+4*life;
  rect(0,0,uw,edge,red);rect(0,uh-edge,uw,edge,red);rect(0,0,edge,uh,red);rect(uw-edge,0,edge,uh,red);
  vec2 bearing(court.bearingX,court.bearingZ);
  if(life>.62f){
   const float strength=(life-.62f)/.38f;
   const bool lateral=std::abs(bearing.x)>=std::abs(bearing.y);
   vec2 rim=lateral?vec2(bearing.x>0?uw:0,uh*.5f):vec2(uw*.5f,bearing.y>0?uh:0);
   vec2 inward=lateral?vec2(bearing.x>0?-1:1,0):vec2(0,bearing.y>0?-1:1);
   vec2 side(-inward.y,inward.x);
   for(int i=-2;i<=2;++i){
    vec2 root=rim+side*(i*16.f),tip=root+inward*((i==0?25.f:14.f)*strength)+side*(i*3.f);
    tri(ui,vec3(root-side*8.f,0),vec3(root+side*8.f,0),vec3(tip,0),1,i%2?7:6);
   }
  }
  float ox=uw*.5f+bearing.x*18,oy=uh*.5f+bearing.y*16-27-5*(1-life);
  char loss[16];snprintf(loss,sizeof loss,"-%d HP",court.lastLoss);
  rect(ox-21,oy-4,43,16,red);rect(ox-19,oy-3,39,13,black);label(ox-14,oy,loss,1,paper);
  for(int j=0;j<court.lastLoss;j++)rect(8+(g.hp+j)*cell,22-3*life,cell-1,4,paper);
 }else if(court.block>0){
  rect(8,31,69,12,black);rect(10,33,2,8,red);
  fitLabel(16,34,58,"HIT BLOCKED",.86f,paper);
 }
 if(glm::length(mintCenter-vec2(g.x,g.z))<4.f&&(!mint.cleared||mintReceipt>0)){
  float x=uw*.5f-45,y=bottom-38;
  rect(x,y,90,16,black);
  char receiptText[72];
  snprintf(receiptText,sizeof receiptText,"%s / +%d %s",translated("MINT"),runBrass()-scaledBrass(std::max(0,mint.brass+discoveries.brass-mintPayout)),translated("BRASS"));
  const char* status=mint.cleared?receiptText:mint.warning>0?"DODGE MARKED HALF":mint.charge>0?"HOLD THE PLATE":"BRASS MINT / HOLD";
  fitLabel(x+4,y+3,82,status,.86f,paper);
  rect(x+2,y+12,86,2,paper);rect(x+2,y+12,86*mint.charge/mintHold,2,red);
 }
 if(borrowedTime::flash>0&&screen==Screen::Play){
  float x=uw*.5f-72,y=uh*.31f;
  if(!accessibilityMode)for(int i=0;i<5;i++){
   float offset=fmodf(i*19+borrowedTime::flash*130,uh);
   rect(0,offset,uw,1,red);
  }
  rect(x,y,144,16,black);fitLabel(x+6,y+4,132,"<< BORROWED TIME / -1 MAX HP",.83f,paper);
 }
 const bool atConsole=screen==Screen::Play&&!nearWhite()&&boothOpen()&&glm::distance(vec2(g.x,g.z),boothCenter)<2.6f;
 const bool whitePrompt=screen==Screen::Play&&(nearWhite()||atConsole);
 if(atConsole){
  const float x=uw*.5f-72;
  rect(x,bottom-72,144,14,black);
  fitLabel(x+6,bottom-69,132,night.transmitted?"CAM 00 / RECORDING":"CAM 00 / OPERATOR ABSENT",.84f,paper);
  if(nearBooth())button(boothAction,x,bottom-55,144,touch?"START RECORDING":"E / START RECORDING");
 }else if(whitePrompt)button(whiteAction,uw*.5f-54,bottom-55,108,touch?"BUNT BLACK":"E / BUNT BLACK");
 if(!whitePrompt&&screen==Screen::Play&&(nearTrial()||trial.phase==TrialPhase::Running)){
  float x=uw*.5f-54,y=bottom-60;
  if(trial.phase==TrialPhase::Running){
   char trialLabel[80];snprintf(trialLabel,sizeof trialLabel,"%s %d/%d / %02d S",translated("TRIAL"),
    std::min(trialTarget(),court.captures-trial.captures),trialTarget(),int(std::ceil(trial.time)));
   rect(x,y,108,16,black);fitLabel(x+6,y+4,96,trialLabel,.88f,paper);
  }else if(g.hp>1){
   button(2,x,y-9,108,touch?"TIMED CAPTURE / 1 HP":"E / TRIAL / 1 HP");
   char trialOffer[96];snprintf(trialOffer,sizeof trialOffer,"%d %s / %d S / +1 %s",trialTarget(),translated("CAPTURES"),int(trialDuration()),translated("LV"));
   rect(x,y-22,108,13,black);
   fitLabel(x+4,y-19,100,trialOffer,.69f,paper);
  }else{
   rect(x,y,108,16,black);fitLabel(x+6,y+4,96,"TRIAL / NEED 2 HP",.88f,paper);
  }
 }
 if(!whitePrompt&&screen==Screen::Play&&trial.phase!=TrialPhase::Running&&!nearChest()&&!nearContract()&&!nearOvertime()&&nearDiscovery()<0){
  if(reserveOpen()&&glm::distance(vec2(g.x,g.z),vec2(0))<3.6f&&(reserveStep<3||reservePulse>0)){
   const char* message=reserveStep==3?"LIFT ONLINE / 40 ZŁ":"STEP ON THE LIT PLATE";
   rect(uw*.5f-62,33,124,15,black);
   fitLabel(uw*.5f-57,37,114,message,.86f,paper);
  }
  int room=landmarkAt(2.92f);
  int notice=landmarkNoticeTime>0?landmarkNotice:-1;
  if(notice>=0||room>=0){
   int index=notice>=0?notice:room;
   auto kind=landmarks[index].kind;
   const bool sidePrompt=kind==CircuitBreaker&&uw>385;
   const float w=std::min(sidePrompt?122.f:175.f,uw-28.f),x=sidePrompt?10.f:(uw-w)*.5f;
   if(kind==GreedAltar){
    const bool ready=notice<0&&!debt.active&&!landmarkUsed(index)&&!court.defeated&&greedTier<3&&g.hp>0;
    const int tier=greedTier+int(ready);
    char title[48],risk[64],reward[64];
    snprintf(title,sizeof title,"GREED ALTAR  /  %d OF 3",tier);
    snprintf(risk,sizeof risk,"+%d%% ENEMY HP   +%d%% WAVES",15*tier,20*tier);
    snprintf(reward,sizeof reward,"+%d XP AND %d ZŁ PER 4 KILLS",tier,tier);
    float y=bottom-91;
    rect(x+2,y+2,w,36,red);rect(x,y,w,36,black);
    fitLabel(x+6,y+3,w-12,title,.84f,paper);
    fitLabel(x+6,y+15,w-12,risk,.69f,paper);
    fitLabel(x+6,y+25,w-12,reward,.69f,paper);
    if(ready&&landmarkAt(1.48f)==index)button(3,x,y+40,w,touch?"ACCEPT / THIS FLOOR":"E / ACCEPT FOR THIS FLOOR");
   }else if(kind==LostRecording||kind==FoundrySwitch){
    const bool recording=kind==LostRecording;
    const bool used=landmarkUsed(index);
    if(!used||!recording){
     float y=bottom-(used?45:79);
     rect(x,y,w,28,black);
     fitLabel(x+6,y+4,w-12,landmarkNames[kind],.84f,paper);
     const char* status=recording?"FIGHT OR RECRUIT":!used?"CONTROL THE PRESSES":
      consequences.power==PowerMode::Cut?"OFF / BLACKOUT NEXT FLOOR":"OVERDRIVE / +1 XP PER KILL";
     fitLabel(x+6,y+16,w-12,status,.8f,paper);
     if(!used&&landmarkAt(1.48f)==index)button(3,x,y+30,w,touch?"INSPECT":"E / INSPECT");
    }
   }else if(notice>=0){
    float age=3.25f-landmarkNoticeTime;
    float rise=smooth(0.f,.19f,age)*smooth(0.f,.25f,landmarkNoticeTime);
    float y=bottom-53+10.f*(1-rise);
    const char* records[]={"11 / NIGHT SHIFT CLOCKED IN","11 / LIFT TAKEN OUT OF SERVICE","11 / STAIRS BRICKED UP","11 / OVERTIME APPROVED"};
    const char* lines[]={"SPARE PLATING FITTED","LETTERS NEVER SENT","IT FOLLOWS THE LENS","THREE KNOCKS FURTHER DOWN","FACTORY SECOND. STILL WAITING.",records[index],reserveOpen()?"RESERVE LOCK / ENTRANCE":"RAIL DISCONNECTED"};
    rect(x+2,y+2,w,25,red);rect(x,y,w,25,black);rect(x+4,y+4,3,17,red);
    fitLabel(x+11,y+3,w-15,kind==ArchiveReader&&usedLandmarks==landmarkMask?"REGISTER COMPLETE":landmarkNames[kind],.84f,paper);
    fitLabel(x+11,y+14,w-15,kind==ObservationCell?cellMessage():kind==DeadLetters&&night.campaign&&(profile.black.clues&Witness)?"WHITE / OBSERVATION CELL":kind==RejectedRook&&mirrorPiece()?"YOU MOVED FIRST.":lines[kind],.70f,paper);
    rect(x+11,y+23,(w-15)*landmarkNoticeTime/3.25f,1,red);
   }else{
    float y=bottom-60;
    rect(x,y-9,w,12,black);fitLabel(x+5,y-7,w-10,landmarkNames[kind],.80f,paper);
    if(!landmarkUsed(index)&&landmarkAt(1.48f)==index){
     const char* action=kind==ArchiveReader?"READ FILE":kind==CircuitBreaker?"CUT POWER":kind==RepairBench?"FIT SPARE PLATING":kind==DeadLetters?"OPEN LETTERS":kind==KnockBell?"RING BELL":"INSPECT";
     char prompt[48];
     if(kind==RepairBench&&g.hp>=court.maxHP())label(x+5,y+8,"HEALTH FULL",.77f,black);
     else{
      snprintf(prompt,sizeof prompt,touch?"%s":"E / %s",translated(action));
      button(3,x,y+5,w,prompt);
     }
    }
   }
  }
 }
 if(!whitePrompt&&screen==Screen::Play){
  int nearby=nearDiscovery();
  if(nearChest()){
   const float x=uw*.5f-65,y=bottom-(trial.phase==TrialPhase::Running?92:55);
   char prompt[64];
   if(marks>=chestPrice()&&treasureReward()>=0){
    snprintf(prompt,sizeof prompt,touch?"OPEN / %d ZŁ":"E / OPEN FOR %d ZŁ",chestPrice());
    button(chestAction,x,y,130,prompt);
   }else{
    snprintf(prompt,sizeof prompt,marks<chestPrice()?"NEED %d MORE ZŁ":"NO UPGRADES LEFT",chestPrice()-marks);
    rect(x,y,130,16,black);fitLabel(x+6,y+4,118,prompt,.84f,paper);
   }
  }else if(nearby>=0){
   float x=uw*.5f-54,y=bottom-(trial.phase==TrialPhase::Running?87:50);
   button(4,x,y-5,108,nearby==0?(touch?"OPEN BRASS STASH":"E / BRASS STASH"):
                                    (touch?"OPEN FIELD CACHE":"E / FIELD CACHE"));
  }else if(!nearTrial()&&(nearContract()||nearOvertime())){
   const bool curse=nearContract();
   float w=std::min(182.f,uw-28.f),x=(uw-w)*.5f,y=bottom-(trial.phase==TrialPhase::Running?124:84);
   rect(x,y,w,28,black);rect(x,y,3,28,red);
   fitLabel(x+8,y+4,w-13,curse?(armoredCourt()?"IRON CROWN / +50% BOSS HP":"HASTE / 50% FASTER BOSS RECHARGE"):"OVERTIME / STRONGER WAVES EVERY 15 S",.78f,paper);
   fitLabel(x+8,y+16,w-13,curse?"WIN A RARE OR ROYAL UPGRADE":"+1 XP AND 1 ZŁ PER KILL / CROWN TO EXIT",.68f,paper);
   button(curse?curseAction:overtimeAction,x,y+30,w,curse?(touch?"CURSE BOSS":"E / CURSE BOSS"):(touch?"START OVERTIME":"E / START OVERTIME"));
  }
 }
 if(!debt.active){
  char objective[128];
  if(inPractice())snprintf(objective,sizeof objective,"%s",enemyEntries[practicePage].name);
  else if(court.defeated&&units[kingSlot].dead>bossBreakDuration-crownSettleTime)
   snprintf(objective,sizeof objective,"%s / %s",translated(court.bossName()),translated("DEFEATED"));
  else if(overtime())snprintf(objective,sizeof objective,"OVERTIME %d / CROWN TO EXIT",overtimeTier());
  else if(court.defeated)snprintf(objective,sizeof objective,"TAKE THE CROWN");
  else if(plated())snprintf(objective,sizeof objective,"%s / ARMOURED",court.bossName());
  else if(court.summoned)snprintf(objective,sizeof objective,"%s%s",bossCursed()?(armoredCourt()?"IRON / ":"HASTE / "):"",court.bossName());
  else if(delivering()){
   const int remaining=int(bool(field.escorts&1))+int(bool(field.escorts&2));
   if(field.braked>0)snprintf(objective,sizeof objective,"BRAKED %.1f / TAKE ONE ROOK",field.braked);
   else snprintf(objective,sizeof objective,"MINT CONVOY / %d %s",remaining,remaining==1?"ROOK":"ROOKS");
  }else if(bossCursed())snprintf(objective,sizeof objective,"%s / SEALS %d/%d",armoredCourt()?"IRON CROWN":"HASTE",court.seals,court.quota());
  else if(inIncident())snprintf(objective,sizeof objective,"%.1f S   %s %d/%d",incidentTicks/60.,translated("SEALS"),court.seals,court.quota());
  else if(court.floor>runFinalFloor)snprintf(objective,sizeof objective,"%s F%d  %s %d/%d",translated("ENDLESS"),court.floor,translated("SEALS"),court.seals,court.quota());
  else snprintf(objective,sizeof objective,"F%d/%d  %s %d/%d",court.floor,runFinalFloor,translated("SEALS"),court.seals,court.quota());
  const bool introducing=bossIntro>0&&court.summoned&&!court.defeated&&!inPractice()&&!accessibilityMode;
  const float open=introducing?combatMotion::beat(1.2f-bossIntro,0,.19f,1.2f):0.f;
  const float size=1+.44f*open;
  float ow=std::min(uw-36.f,labelWidth(objective,size)+12.f+16*open);
  float left=(uw-ow)*.5f,y=bottom-19-10*open;
  // Expand the actual health strip into the nameplate. It always stays
  // below the fight, including in portrait and with a longer translation.
  if(introducing){
   for(float sign:{-1.f,1.f}){
    float x=uw*.5f+sign*ow*.5f;
    tri(ui,{x,y,0},{x+sign*12*open,y+9*open,0},{x,y+18*open,0},1,red);
   }
  }
  rect(left,y,ow,14+10*open,black);
  fitLabel(left+5+8*open,y+3+2*open,ow-10-16*open,objective,size,paper);
  if(delivering()){
   const auto& road=convoyRoad();
   rect(left,bottom-7,ow,2,black);
   float p=field.braked>0?field.braked/5.f:field.travelled/road.length;
   rect(left,bottom-7,ow*clamp(p,0,1),2,red);
   if(field.travelled<road.crossing)rect(left+ow*road.crossing/road.length,bottom-9,1.3f,5,paper);
  }
  if(sealPulse>0&&!court.summoned){
   float lift=6*(1-sealPulse/.62f);
   float x=(uw-ow)/2,y=bottom-22-lift;
   rect(x,y,ow,1.3f,red);
   for(float side:{-1.f,1.f}){
    float at=uw*.5f+side*(ow*.5f+6+lift);
    tri(ui,{at-2,y+5,0},{at+2,y+5,0},{at,y-1,0},1,red);
   }
  }
  if(court.summoned&&!court.defeated&&!inPractice()){
   rect((uw-ow)/2,bottom-8,ow,3,paper);rect((uw-ow)/2,bottom-8,ow*units[kingSlot].hp/court.kingHealth,3,red);
   if(plated()){
    float split=ow*(1-field.plate/float(court.kingHealth));
    rect(left+split,bottom-8,ow*units[kingSlot].hp/court.kingHealth-split,3,black);
    rect(left+split-1,bottom-9,1,5,paper);
   }
  }
 }
 if(field.notice>0&&fieldEnabled()&&screen==Screen::Play&&court.arrival<=0&&bossIntro<=0){
  const char* text=field.delivery==Delivery::Escaped?"CONVOY ESCAPED / BOSS ARMOURED":
    field.delivery==Delivery::Intercepted?"CONVOY STOPPED / +48 ZŁ":
    field.cut?"BRAKE SET / TAKE ONE ROOK":"TAKE BOTH ROOKS FOR 48 ZŁ";
  float w=std::min(uw-36.f,labelWidth(text,.82f)+14.f),x=(uw-w)*.5f,y=uw<300.f?61.f:33.f;
  if(canCut()){
   w=std::min(uw-36.f,174.f);x=(uw-w)*.5f;
   rect(x,y+14,w,12,black);
   fitLabel(x+7,y+14,w-12,"TRIP THE BRAKE / TAKE JUST ONE",.68f,paper);
  }
  rect(x,y,w,14,black);rect(x,y,3,14,red);fitLabel(x+7,y+3,w-12,text,.82f,paper);
 }
 if(night.event!=Disturbance::Quiet&&night.age>=1.55f&&night.age<33&&screen==Screen::Play){
  const char* names[]={"","BLACKOUT","LOCKDOWN","CIVIL WAR","FLOOD","CAMERA FAILURE"};
  const char* hints[]={"","EMERGENCY LIGHTS ONLY","SHUTTERS CYCLE EVERY 6 S","OPPOSING RANKS FIGHT EACH OTHER","DRY TILES KEEP YOUR SPEED","BACKUP FEED ONLINE"};
  const int index=int(night.event);
  char title[68];snprintf(title,sizeof title,"%s / %02d",translated(names[index]),int(std::ceil(33-night.age)));
  float w=std::min(uw-36,night.age<6?164.f:104.f),x=(uw-w)*.5f;
  const float y=uw<300.f?61.f:33.f;
  rect(x,y,w,night.age<6?25:14,black);rect(x,y,3,14,red);
  fitLabel(x+7,y+3,w-12,title,.85f,paper);
  if(night.age<6)fitLabel(x+7,y+14,w-12,hints[index],.72f,paper);
 }
 if(court.arrival>0&&bossIntro<=0){
  char floor[112];
  if(inIncident())snprintf(floor,sizeof floor,"%s / %s",translated(challengeRules?"CUSTOM":incidentPage?"SEALED":"DAILY"),translated(currentIncident().name));
  else snprintf(floor,sizeof floor,"F%d / %s",court.floor,translated(currentFloorName()));
  float appear=smooth(0.f,.22f,1.5f-court.arrival)*smooth(0.f,.24f,court.arrival);
  const float width=std::min(uw-40.f,std::max(106.f,labelWidth(floor,1.17f)+20));
  float x=(uw-width)*.5f,y=34.f-12.f*(1-appear);
  rect(x-9,y+8,width+18,2,red);rect(x,y,width,20,black);
  fitLabel(x+9,y+5,width-18,floor,1.17f,paper);
 }
 char s[160];snprintf(s,sizeof s,"%s %d   %s %d",translated("LV"),int(g.level),translated("DRAFT"),nextMajorLevel(int(g.level)));
 const float meterW=std::min(94.f,uw*.36f),meterX=uw-34-meterW;
 rect(meterX,6,meterW,19,paper);
 if(inPractice()){
  snprintf(s,sizeof s,"%u %s   %d %s",castleChecks,translated("CHECKS"),court.hits,translated("HITS"));
  fitLabel(meterX+3,8,meterW-6,s,.88f,black);
  const auto& enemy=units[enemyEntries[practicePage].tile<0?kingSlot:0];
  const char* state=enemy.hp<=0?"":enemy.wait>0&&enemy.kind==4?"ENTERING":
   enemy.stun>0&&enemy.kind!=4?"STUNNED":
   court.strike>0||enemy.burst>0?"ATTACK":
   court.warning>0||(enemy.wind>0&&(!debt.active||enemy.wind<=kwietekTell))?"WIND-UP":
   debt.active&&enemy.phase==0&&enemy.wind>kwietekTell?"RELOADING":"";
  fitLabel(meterX+3,17,meterW-6,state,.72f,red);
  rect(meterX,25,meterW,2,black);
  rect(meterX,25,meterW*glm::clamp(enemy.hp/std::max(1.f,enemy.maxHp),0.f,1.f),2,red);
 }else{
 fitLabel(meterX+3,8,meterW-6,s,.88f,black);
 snprintf(s,sizeof s,"%s %d/%d",translated("XP"),int(g.xp),int(g.goal));
 fitLabel(meterX+3,17,meterW*.64f,s,.67f,black);
 rect(meterX,25,meterW,2,black);
 rect(meterX,25,meterW*glm::clamp(g.xp/g.goal,0.f,1.f),2,red);
 if(xpPulse>0){
  char gain[16];snprintf(gain,sizeof gain,"+%d",xpGain);
  fitLabel(meterX+meterW*.7f,17,meterW*.28f,gain,.67f,red);
 }
 }
 if(screen==Screen::Play){
  int row=0;
  for(int seat=0;seat<(coopActive?2:1);++seat){
   const auto& receipt=minorReceipts[seat];
   if(receipt.left<=0||receipt.upgrade==-1||receipt.upgrade>=UpgradeCount||(onlineMatch()&&onlineSeat!=seat))continue;
   const bool upgrade=receipt.upgrade>=0;
   const char* name=upgrade?catalog[receipt.upgrade].title:"+1 ZŁ";
   char stackName[112];
   if(upgrade&&stackingRank(receipt.upgrade)){
    snprintf(stackName,sizeof stackName,"%s X%d",translated(name),receipt.rank);
    name=stackName;
   }
   const char* heading=upgrade?"AUTO UPGRADE":"LEVEL REWARD";
   if(coopActive)snprintf(s,sizeof s,"%s / %s",roomPlayerLabel(seat),translated(heading));
   else snprintf(s,sizeof s,"%s",heading);
   const float width=std::min(105.f,26.f+std::max(labelWidth(s,.65f),labelWidth(name,.94f)));
   const float ease=accessibilityMode?1.f:smooth(0.f,.10f,minorHold-receipt.left);
   const float x=7.f,y=(bankNotice>0?65.f:coopActive?61.f:49.f)+row++*24.f-2*(1-ease);
   rect(x,y,width,22,black);
   rect(x+3,y+3,16,15,red);
   if(upgrade)upgradeIcon(receipt.upgrade,x+5,y+5,.88f,paper);
   else zlotyNote(x+4,y+7,.72f);
   fitLabel(x+22,y+3,width-26,s,.65f,paper);
   fitLabel(x+22,y+11,width-26,name,.94f,paper);
   rect(x,y+21,width*receipt.left/minorHold,1,red);
  }
 }
 if(screen==Screen::Play)button(tauntAction,uw-57,31,50,touch?"TAUNT":"T / TAUNT");
 if(pickedPulse>0&&pickedName&&screen==Screen::Play&&bossIntro<=0&&court.arrival<=0){
  const bool evolvedNow=pickedEvolution>=0;
  const float duration=evolvedNow?evolutionHold:1.02f;
  // Keep the touch taunt target and currency visible while the pick lands.
  const float width=std::min(evolvedNow?198.f:164.f,uw-72.f),height=evolvedNow?31:22;
  const float x=std::min((uw-width)*.5f,uw-63-width);
  const float y=36-(accessibilityMode?0.f:5.f*(1-smooth(0.f,.13f,duration-pickedPulse)));
  rect(x+2,y+2,width,height,red);rect(x,y,width,height,black);
  upgradeIcon(pickedIcon,x+5,y+(evolvedNow?8:4),.85f,paper);
  if(evolvedNow){
   snprintf(s,sizeof s,"%s / %s",translated("EVOLVED"),translated(pickedName));
   fitLabel(x+24,y+4,width-29,s,.95f,paper);
   fitLabel(x+24,y+16,width-29,formDetail(pickedEvolution,pickedPath),.78f,paper);
  }else fitLabel(x+24,y+7,width-29,pickedName,.87f,paper);
  rect(x+24,y+height-4,(width-31)*pickedPulse/duration,1.f,red);
 }
 if(bankNotice>0&&bankShotUnlocked()){
  rect(8,51,75,12,black);fitLabel(11,54,69,"BANK SHOT ONLINE",.8f,paper);
 }
 if(brassPulse>0){char earned[32];snprintf(earned,sizeof earned,"%s +%d",translated("BRASS"),brassGained);
  rect(8,38,53,11,paper);fitLabel(10,40,49,earned,.8f,red);}
 rect(uw-26,5,21,21,black);rect(uw-20,11,3,8,paper);rect(uw-15,11,3,8,paper);
 if(screen==Screen::Play){
  buttons.push_back({uw-32,0,32,31,0});
  float cx=touch?uw-56:8,cy=touch?bottom-73:bottom-26;
  if(ridingScooter()){
   rect(cx,cy,48,17,black);label(cx+4,cy+4,"KUKIRIN",.86f,paper);rect(cx,cy+14,48,3,red);
  }else{
  const auto role=activeRole();
  const bool blink=role==PieceRole::Bishop&&pieceMove.anchorLeft>0;
  const bool orbit=role==PieceRole::Queen&&pieceMove.orbitLeft>0;
  const bool brace=role==PieceRole::Pawn&&castleTime>0;
  const bool again=pieceMove.secondPress(role)&&castleTime<=0;
  const auto& rush=pieceMove.rush;
  if(rush.ready()&&pieceMove.promoted<=0&&!reserveOpen()&&knightHop.streak<3&&
     (role==PieceRole::Knight||again||(!orbit&&castleTime<=0&&castleCooldown<=0))){
   const char* hint=touch?"CROWN RUSH":role==PieceRole::Knight?"CROWN RUSH / SPACE":"CROWN RUSH / SHIFT";
   const float w=labelWidth(hint,.79f)+10,left=touch?cx+45-w:cx;
   rect(left,cy-16,w,14,red);fitLabel(left+5,cy-13,w-10,hint,.79f,paper);
  }else if(pieceMove.promoted>0){
   const float bannerX=touch?cx+45-68:cx;
   rect(bannerX,cy-16,68,14,black);
   fitLabel(bannerX+3,cy-14,62,"QUEEN / 2X DAMAGE",.75f,paper);
   rect(bannerX,cy-5,68*pieceMove.promoted/PieceMove::promotionTime,2,red);
  }else if(!blink&&!orbit&&!brace&&!reserveOpen()&&knightHop.streak<3&&castleCooldown<=0&&!castleChecks&&!debt.active&&!coopActive&&!court.summoned&&court.arrival<=0&&g.clock<30&&
     !whitePrompt&&!nearTrial()&&!nearChest()&&!nearContract()&&!nearOvertime()&&nearDiscovery()<0&&landmarkAt(2.92f)<0&&landmarkNoticeTime<=0){
   const char* tip=activeRole()==PieceRole::Knight?
    (touch?"TAP JUMP NEAR LANDING TO CHAIN":"SPACE   /   JUMP AGAIN NEAR LANDING"):
    (touch?"DASH INTO A PIECE TO CHECK":"LEFT SHIFT   /   DASH INTO A PIECE TO CHECK");
   if(role==PieceRole::Bishop)tip="BLINK AGAIN TO CUT BACK";
   if(role==PieceRole::Pawn)tip="PARRY JUST BEFORE A HIT";
   if(role==PieceRole::Queen)tip="MOVE TO WIDEN THE ORBIT";
   if(role==PieceRole::Fishguy)tip=touch?"FACE THE ATTACK / TAP SCOOP":"SHIFT   /   FACE THE ATTACK TO RIPOSTE";
   const float w=std::min(uw-19,labelWidth(tip,.75f)+8),left=touch?cx+45-w:cx;
   rect(left,cy-16,w,13,black);fitLabel(left+4,cy-13,w-8,tip,.75f,paper);
  }
  const bool knight=activeRole()==PieceRole::Knight;
  const auto& hop=networkCoop&&roomPartnerVisualReady?roomLocalHop:knightHop;
  char jump[16];
  if(knight&&hop.streak)snprintf(jump,sizeof jump,"HOP X%d",hop.streak);
  const bool scoop=role==PieceRole::Fishguy&&castleTime>0;
  const bool riposte=scoop&&pieceMove.blocked;
  const char* action=riposte?"RIPOSTE":knight&&hop.streak?jump:again?(blink?"REWIND":"RECALL"):roleData(role).ability;
  rect(cx,cy,45,17,again||riposte?red:black);
  fitLabel(cx+4,cy+4,37,action,.86f,paper);
  const float fill=knight?1.f-hop.air/KnightHop::flight:
    blink?pieceMove.anchorLeft/PieceMove::anchorTime:
    orbit?pieceMove.orbitLeft/PieceMove::courtTime:
    scoop?castleTime/PieceMove::scoopTime:brace?castleTime/PieceMove::braceTime:cooldownFill(castleCooldown,castlePeriod());
  rect(cx,cy+14,45*fill,3,again||riposte?paper:red);
  if(rush.chain>0){
   for(int i=0;i<3;i++){
    rect(cx+i*16,cy+18,13,4,black);
    if(i<rush.chain)rect(cx+i*16+1,cy+19,11,2,rush.ready()?red:paper);
   }
   if(!rush.ready())rect(cx,cy+22,45*rush.window/CrownRush::interval,1,red);
  }
  if(knight&&castleCooldown<=0)rect(cx+40,cy+2,3,3,red);
  if(castleReadyPulse>0){
   float ring=(1.f-castleReadyPulse/.47f)*11.f;
   rect(cx-ring,cy-2,2.1f,21,red);rect(cx+45+ring,cy-2,2.1f,21,red);
  }
  if(touch)buttons.push_back({cx-3,cy-5,51,27,1});
  }
  if(guardEquipped()){
   const float gx=touch?cx-51.f:cx+52.f;
   rect(gx,cy,45,17,black);label(gx+4,cy+4,"GUARD",.86f,paper);
   rect(gx,cy+14,45,3,paper);
   rect(gx+1,cy+14,43*cooldownFill(guardTimer,guardPeriod()),2,red);
  }
  if(ranks[Bomb]){
   const float bx=cx+(touch?-51.f:52.f)*(guardEquipped()?2.f:1.f);
   if(touch)buttons.push_back({bx-3,cy-5,51,27,75});
   rect(bx,cy,45,17,black);label(bx+4,cy+4,touch?"BOMB":"Q / BOMB",.86f,paper);
   rect(bx,cy+14,45*cooldownFill(bomb.cooldown,bombPeriod()),3,red);
  }
 }
 for(float side:{0.f,1.f}){float x=side?uw-9:8;
  rect(x-(side?8:0),bottom-8,9,1,black);rect(x,bottom-15,1,8,black);}
 // Nearby intersections on the feed. Keep their orientation tied to movement controls.
 auto c=Dungeon::cell(g.x,g.z);float mapX=uw-38,mapY=bottom-38;
 rect(mapX-1,mapY-1,32,32,black);rect(mapX,mapY,30,30,paper);
 for(int z=-7;z<=7;z++)for(int x=-7;x<=7;){
  if(dungeon.open(c.x+x,c.z+z)){++x;continue;}
  int end=x+1;
  while(end<=7&&!dungeon.open(c.x+end,c.z+z))++end;
  rect(mapX+2*(x+7),mapY+2*(z+7),2*(end-x),2,black);
  x=end;
 }
 const auto roomMarker=[&](vec2 world,MapMark kind){
  const auto cell=Dungeon::cell(world.x,world.y);
  const int dx=cell.x-c.x,dz=cell.z-c.z,range=std::max({7,std::abs(dx),std::abs(dz)});
  drawMapMark(kind,{mapX+14+std::round(14.f*dx/range),mapY+14+std::round(14.f*dz/range)},1);
 };
 if(delivering()){roomMarker(convoyRoad().at(field.travelled),MapMark::Cart);if(canCut())roomMarker(convoyRoad().lever,MapMark::Brake);}
 if(mapMintAvailable())roomMarker(mintCenter,MapMark::Mint);
 if(mapTrialAvailable())roomMarker(trialCenter,MapMark::Trial);
 for(const auto& d:drops)if(d.type==Loot::Seal||d.type==Loot::Crown){
  auto at=Dungeon::cell(d.x,d.z);int x=std::clamp(at.x-c.x,-7,7),z=std::clamp(at.z-c.z,-7,7);
  rect(mapX+2*(x+7)-1,mapY+2*(z+7)-1,4,4,red);rect(mapX+2*(x+7),mapY+2*(z+7),2,2,paper);
 }
 if(whitePresent()){
  auto at=Dungeon::cell(whiteCenter.x,whiteCenter.y);
  float dx=at.x-c.x,dz=at.z-c.z,range=std::max({7.f,std::abs(dx),std::abs(dz)});
  whiteMapMark({mapX+15+12*dx/range,mapY+15+12*dz/range},.78f);
 }
 if(hasWaypoint()){
  auto at=guideCellCenter(waypointCell);
  auto target=Dungeon::cell(at.x,at.y);
  float dx=target.x-c.x,dz=target.z-c.z,range=std::max({7.f,std::abs(dx),std::abs(dz)});
  waypointMapMark({mapX+15+12*dx/range,mapY+15+12*dz/range},.7f);
 }
 if(screen==Screen::Play&&canOpenDungeonMap()){
  rect(mapX-1,mapY-9,32,8,black);
  fitLabel(mapX+1,mapY-8,28,touch?"MAP":"M / MAP",.53f,paper);
  buttons.push_back({mapX-4,mapY-10,37,46,mapAction});
 }
 rect(mapX+13,mapY+13,4,4,red);
 const auto& boss=units[kingSlot];
 if((court.summoned||debt.active)&&!court.defeated&&boss.hp>0){
  const auto cell=Dungeon::cell(boss.x,boss.z);
  const int dx=cell.x-c.x,dz=cell.z-c.z,range=std::max({7,std::abs(dx),std::abs(dz)});
  const float x=mapX+14+std::clamp(std::round(14.f*dx/range),-12.f,12.f),
              y=mapY+14+std::clamp(std::round(14.f*dz/range),-12.f,12.f);
  rect(x-3,y-3,7,7,black);rect(x-2,y-2,5,5,red);
  rect(x-2,y-1,5,1,black);rect(x-1,y-2,1,1,black);rect(x+1,y-2,1,1,black);
  rect(x-2,y+2,5,1,paper);
 }
 if(!debt.active&&court.arrival<=0&&bossIntro<=0&&!(pickedPulse>0&&pickedName))lootGuideHud();
 if(touch&&screen==Screen::Play){
  vec2 p=dragging?anchor:vec2(34,bottom-35);
  for(int j=0;j<20;j++){float a=j*Pi/10;rect(p.x+18*cosf(a),p.y+18*sinf(a),2,2,black);}
  rect(p.x+stick.x*14-3,p.y+stick.y*14-3,6,6,red);
 }
}
#include "selfie_art.hpp"
#include "graph.hpp"
#include "arbiter_ui.hpp"
#include "transitions.hpp"
#include "brass_secret.hpp"
#include "counter_art.hpp"
#include "skins_ui.hpp"
#include "multiplayer_ui.hpp"
#include "index_ui.hpp"
#include "evolution_ui.hpp"
#include "counter_ui.hpp"
#include "debug_console_ui.hpp"
#include "unlock_review_ui.hpp"
#include "ending_art.hpp"
static void campaignVictory(){
 const float w=std::min(242.f,uw-20.f),x=(uw-w)*.5f;
 const float age=accessibilityMode?victoryCelebrationTime:victoryClock();
 if(age<0){drawEndingFeed(screenAge);return;}
 const float reveal=smooth(victoryResultsAt,victoryResultsAt+.33f,age);
 const float y=(uh-218.f)*.5f+31.f*(1.f-reveal);
 rect(0,0,uw,uh*.12f,blackout);rect(0,uh*.88f,uw,uh*.12f,blackout);
 if(age>=victoryLanding&&age<victoryCelebrationTime)
  drawConfetti({uw*.5f,uh*.31f},age-victoryLanding,68,0);
 if(age<victoryResultsAt){
  buttons.push_back({0,0,uw,uh,0});
  if(age>=victoryLanding){
   const char* title=translated(endingTitle());
   const float scale=std::min(2.31f,(uw-28)/literalWidth(title,1));
   const float left=(uw-literalWidth(title,scale))*.5f;
   const float top=uh*.81f+13.f*(1.f-smooth(victoryLanding,victoryLanding+.21f,age));
   rect(left-8,top-5,uw-2*left+16,scale*8+9,black);
   rect(left-8,top-5,3,scale*8+9,red);
   literalLabel(left,top,title,scale,paper);
  }
  return;
 }
 inkMask(0,y+22,uw,31,.32f,39);
 rect(x+4,y+4,w,218,red);rect(x,y,w,218,black);
 rect(x+2,y+2,w-4,56,blackout);
 inkMask(x+3,y+3,w-6,54,.40f,39);
 if(secretEnding()){
  drawEndingStrip(x+2,y+2,w-4,56,3.8f);
 }else upgradeIcon(UpgradeCount+KingBrand,uw*.5f-22.f,y+13.f,2.7f,paper);
 rect(x+2,y+58,w-4,158,paper);
 fitLabel(x+12,y+68,w-24,endingTitle(),2.35f,black);
 rect(x+12,y+96,(w-24)*reveal,2,red);
 char line[160];
 const int elapsed=int(g.clock);
 if(inIncident())snprintf(line,sizeof line,"%s / %.2f S / %d %s",translated(incidentRecord?"NEW BEST":"CLEAR"),incidentTicks/60.,int(g.kills),translated("CAPTURES"));
 else snprintf(line,sizeof line,"%d %s   %d %s   %d:%02d",court.floor,translated("FLOORS"),int(g.kills),translated("CAPTURES"),elapsed/60,elapsed%60);
 fitLabel(x+12,y+106,w-24,line,.90f,black);
 if(challengeRules&&!saveError)snprintf(line,sizeof line,"%s / +%d %s",translated(currentIncident().name),challengePaid,translated("BRASS"));
 else if(inIncident())snprintf(line,sizeof line,"%s",saveError?"RECORD SAVE FAILED":currentIncident().name);
 else if(coopActive||sandboxRun)snprintf(line,sizeof line,"%s / %s",translated(coopActive?"CO-OP":"SANDBOX"),translated("FINAL FLOOR CLEARED"));
 else snprintf(line,sizeof line,"+%d %s   /   %s +%d",scaledBrass(finalFloorBrass),translated("BRASS"),translated("ASCENSION AVAILABLE"),profile.highestDifficulty);
 fitLabel(x+12,y+122,w-24,line,.86f,red);
 if(secretEnding())fitLabel(x+12,y+134,w-24,endingCaption(),.78f,black);
 if(!unlockReviewPending()){
  button(0,x+11,y+148,w-22,inIncident()?"PLAY AGAIN":"CONTINUE ENDLESS");
  button(1,x+11,y+181,tape.available()?w*.5f-13:w-22,"END RUN");
  if(tape.available())button(2,x+w*.5f+2,y+181,w*.5f-13,"REPLAY");
 }
}
static void collectionOverlay(){
 const auto& boss=units[kingSlot];
 if(boss.wait>0){
  const float age=kwietekIntroTime-boss.wait;
  const bool second=age>=4.18f;
  const float bar=second?uh*.19f:uh*.13f;
  rect(0,0,uw,bar,black);rect(0,uh-bar,uw,bar,black);
  if(!accessibilityMode){
   const float kick=second?1.f-smooth(4.18f,4.52f,age):1.f-smooth(.10f,.55f,age);
   for(int i=0;i<20&&kick>.02f;++i){
    const float a=2*Pi*i/20;
    const vec2 ray(cosf(a),sinf(a)),side(-ray.y,ray.x);
    const vec2 at=vec2(uw,uh)*.5f+ray*(uh*.46f+25*hash(i+70));
    const vec2 tip=at-ray*(16.f+42.f*hash(i+110))*kick;
    tri(ui,vec3(at-side*1.15f,0),vec3(at+side*1.15f,0),vec3(tip,0),1,i%4==0?red:black);
   }
  }
  const float x=std::max(9.f,(uw-210.f)*.5f),w=uw-2*x;
  const float y=uh-std::min(bar-2.f,second?29.f:34.f);
  rect(x,y+1,2.f,second?19.f:27.f,red);
  fitLabel(x+7,y,w-14,"EL LIL KWIETEK",.94f,paper);
  fitLabel(x+7,y+11,w-14,second?"COLLECTION STARTS NOW.":"YOU DIDN'T PAY YOUR PROTECTION",.90f,paper);
  if(!second)fitLabel(x+7,y+21,w-14,"MONEY ON TIME, AMIGO.",.90f,paper);
  return;
 }
 if(boss.hp<=0){
  const float age=kwietekWinTime-boss.dead;
  if(age<kwietekStampAt&&!accessibilityMode)return;
  const float beat=accessibilityMode?1.f:smooth(kwietekStampAt,kwietekStampAt+.15f,age);
  const float w=std::min(180.f,uw-24.f),x=(uw-w)*.5f,y=uh*.60f-31.f*(1.f-beat);
  inkMask(x-10,y-6,w+20,51,.46f,39);
  rect(x+3,y+4,w,40,black);rect(x,y,w,40,red);rect(x+3,y+3,w-6,34,paper);
  fitLabel(x+10,y+7,w-20,"TAB PAID",1.82f,black);
  char receipt[80];snprintf(receipt,sizeof receipt,"%d %s",debt.marks,translated("ZŁ CLEARED"));
  fitLabel(x+10,y+24,w-20,receipt,.88f,red);
  if(!accessibilityMode&&boss.dead<kwietekIrisTime)irisOpen({uw*.5f,y+20.f},boss.dead/kwietekIrisTime);
  return;
 }
 const float w=std::min(172.f,uw*.64f);
 const float x=(uw-w)*.5f,y=30.f;
 rect(x,y,w,14,black);
 fitLabel(x+6,y+3,w-12,"EL LIL KWIETEK",.98f,paper);
 rect(x,y+14,w,3,paper);rect(x,y+14,w*std::clamp(boss.hp/boss.maxHp,0.f,1.f),3,red);
 if(boss.phase==0&&boss.burst==0&&boss.wind>kwietekTell){
  rect(x,y+17,65,11,black);
  fitLabel(x+5,y+19,55,"RELOADING",.78f,paper);
 }
}
#include "surf_art.hpp"
#include "black_sun_art.hpp"
static void render(){
 if(blackSunActive){blackSun::paint();return;}
 perf.calls=perf.triangles=0;
 const bool showUnlocks=unlockReviewVisible();
 const bool inDungeon=!showUnlocks&&!choosing()&&screen!=Screen::Surf&&screen!=Screen::DungeonMap&&screen!=Screen::Downloads&&screen!=Screen::SaveProfiles&&screen!=Screen::BalanceData&&screen!=Screen::Cloud&&screen!=Screen::Social&&screen!=Screen::Rooms&&screen!=Screen::Multiplayer&&screen!=Screen::Title&&screen!=Screen::Intro&&screen!=Screen::Workshop&&screen!=Screen::Awards&&screen!=Screen::RunLog&&screen!=Screen::Roster&&screen!=Screen::RunSetup&&screen!=Screen::Difficulty&&screen!=Screen::Replace&&((screen!=Screen::Settings&&screen!=Screen::Accessibility)||settingsParent==Screen::Paused);
 const int theme=equippedTheme();
 const bool downscaled=theme==Theme2011&&inDungeon&&
  screen!=Screen::Puzzle&&screen!=Screen::Duel&&screen!=Screen::CheckerBattle&&
  screen!=Screen::Skins&&screen!=Screen::Counter&&screen!=Screen::Index&&screen!=Screen::Selfie&&
  themeWorld.bind(std::max(1,fw/2),std::max(1,fh/2));
 const int worldWidth=downscaled?themeWorld.width:fw,worldHeight=downscaled?themeWorld.height:fh;
 const GLuint worldFramebuffer=downscaled?themeWorld.framebuffer:0;
 glViewport(0,0,worldWidth,worldHeight);usePalette();
 const int lead=impactSeat();
 const bool useHitFrame=screen==Screen::Play&&hasHammerImpact();
 const bool cachedHit=useHitFrame&&reuseImpact(worldWidth,worldHeight);
 if(!cachedHit&&useHitFrame)beginImpactCapture(worldWidth,worldHeight,worldFramebuffer);
 if(!cachedHit){
  float fill=paperClear();
  if(theme==FeltTheme)glClearColor(.24f,.18f,.15f,1);
  else if(stainedTheme())glClearColor(.047f,.042f,.091f,1);
  else if(theme==Theme2011)glClearColor(.11f,.16f,.28f,1);
  else glClearColor(fill,fill,fill,1);
  glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 }
 buttons.clear();clearUi();
 if(showUnlocks){
  unlockReviewHud();
 }else if(screen==Screen::Surf){
  spillway::scene(surfRun);
 }else if(screen==Screen::Puzzle){
  if(checkerThrow.active)checkerThrowScene();else arbiterScene();
 }else if(screen==Screen::Duel){
  duelScreen();
 }else if(screen==Screen::CheckerBattle){
  checkerScreen();
 }else if(choosing()){
  choiceScreen();
 }else if(screen==Screen::Skins){
  skinsScreen();
 }else if(screen==Screen::Counter){
  GuestFighter fighter(coopActive&&onlineSeat==1);
  counterRoom();
 }else if(screen==Screen::Index){
  fieldIndex();
 }else if(screen==Screen::DungeonMap){
  renderDungeonMap();
 }else if(screen==Screen::Downloads){
  mast();
  const float width=std::min(212.f,uw-34.f),x=(uw-width)*.5f,y=(uh-158.f)*.5f;
  rect(x+3,y+3,width,158,black);rect(x,y,width,158,black);rect(x+1,y+1,width-2,156,paper);
  label(x+12,y+10,"NATIVE DOWNLOADS",1.3f,black);
  rect(x+12,y+27,width-24,1,red);
  button(0,x+12,y+35,width-24,"LINUX / X64");
  button(1,x+12,y+65,width-24,"WINDOWS / X64");
  button(2,x+12,y+95,width-24,"ANDROID / APK");
  button(3,x+12,y+125,width-24,"BACK");
 }else if(screen==Screen::Selfie){
  drawSelfieScene(screenAge,selfiePose);
  selfieControls();
 }else if(inDungeon){
  const float aspect=float(fw)/fh;
  mat4 vp=rig.matrix(aspect);
  if(!debt.active&&screen==Screen::Play)vp=royalEntrance::frame(vp,units[kingSlot]);
  vec3 eye=rig.lens();
  if(coronation::visible()){
   if(crowning())worldUploadNeeded=true;
   vp=coronation::camera(aspect,eye);
  }else if(screen==Screen::WhiteOffer)
   vp=blackConversation(aspect,eye);
  if(debt.active){
   loadKwietekAtlas();
   const auto& boss=units[kingSlot];
   if(screen==Screen::Play&&boss.wait>0){
    const float age=kwietekIntroTime-boss.wait;
    const bool cut=age>=4.18f;
    const vec3 subject(boss.x,cut?1.26f:1.13f,boss.z);
    const float pan=accessibilityMode?0.f:smooth(0.f,3.8f,age)*.36f;
    eye=subject+(cut?vec3(-2.20f,.68f,2.72f):vec3(-1.04f+pan,.78f,2.95f));
    vp=glm::perspective(glm::radians(aspect<1?51.f:35.f),aspect,.055f,70.f)*
       glm::lookAt(eye,subject,vec3(0,1,0));
   }
  }
  if(!cachedHit){
   const bool shadows=!useHitFrame&&ambient.begin(worldWidth,worldHeight,worldFramebuffer);
   setThemeEye(eye);
   glEnable(GL_DEPTH_TEST);
   glUniformMatrix4fv(uVP,1,GL_FALSE,glm::value_ptr(vp));glUniform3f(uEye,eye.x,eye.y,eye.z);

   if(drawnGeneration!=dungeon.generation||drawnDamageRevision!=damageRevision)createMap();
   // The simulation still runs at 60 Hz. A faster display can present the
   // same scene geometry again without rebuilding and uploading it.
   if(worldUploadNeeded){
    spriteRight=glm::normalize(vec3(vp[0][0],vp[1][0],vp[2][0]));
    worldActors(vp,eye);
   }
   drawDungeonMap(vp,eye,true);
   useFlatInk(vp);drawMesh(1,actorsMesh,worldUploadNeeded);drawCards(worldUploadNeeded);
   glUseProgram(prog);drawMesh(4,actorSprites,worldUploadNeeded);
   // Only ink the part hidden behind a nearer piece or weapon.
   glDepthFunc(GL_GREATER);glDepthMask(GL_FALSE);drawMesh(5,rookOutline,worldUploadNeeded);
   glDepthFunc(GL_LESS);
   if(!bombSmoke.empty()){
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    drawMesh(smokeBuffer,bombSmoke,worldUploadNeeded);
    glDisable(GL_BLEND);
   }
   glDepthMask(GL_TRUE);
   worldUploadNeeded=crowning();
   if(shadows)ambient.finish(vp,worldFramebuffer);
  }
  if(useHitFrame)impact(vp,worldWidth,worldHeight,worldFramebuffer);
  if(downscaled){
   themeWorld.present(fw,fh);
   glViewport(0,0,fw,fh);
  }
  if(screen==Screen::Play&&activeEvent(Disturbance::Blackout)){
   const float power=accessibilityMode?.30f:.54f+.36f*smooth(.0f,1.f,sinf(night.age*2.35f));
   const auto p=vp*glm::vec4(g.x,.56f,g.z,1);
   const float x=uw*(.5f+.5f*p.x/p.w),y=uh*(.5f-.5f*p.y/p.w);
   float w=std::max(x,uw-x)+1,h=std::max(y,uh-y)+1;
   inkMask(x-w,y-h,w*2,h*2,power,70);
   const vec2 uv[]={{0,0},{1,0},{1,1},{0,0},{1,1},{0,1}};
   for(int i=0;i<6;i++)ui[ui.size()-6+i].setSpriteCorner(uv[i]);
  }
  if(screen==Screen::Play)drawHammerContacts(vp,useHitFrame,lead);
  if(screen==Screen::WhiteOffer){whiteFreeze(vp);whiteDialog(vp);}
  if(screen!=Screen::Victory&&screen!=Screen::Paused&&screen!=Screen::WhiteOffer&&!draftScreen()&&!roomDraftVisible()&&!roomSettingsOpen()){
   if(!debt.active||(units[kingSlot].wait<=0&&units[kingSlot].hp>0)){GuestFighter fighter(coopActive&&onlineSeat==1);hud();}
   if(debt.active)collectionOverlay();
   if(coopActive)coopHud(vp);
   if(screen==Screen::Play)checkFeedback(vp);
  }
 }else if(screen==Screen::Title)title();else if(screen==Screen::Intro)openingTape();else if(screen!=Screen::Workshop&&screen!=Screen::Roster&&screen!=Screen::RunSetup)mast();
 if(!showUnlocks&&screen==Screen::Victory)campaignVictory();
 else if(!showUnlocks&&!choosing()&&screen!=Screen::Surf&&screen!=Screen::DungeonMap&&screen!=Screen::Downloads&&screen!=Screen::Play&&screen!=Screen::Title&&screen!=Screen::Intro&&screen!=Screen::Selfie&&screen!=Screen::Puzzle&&screen!=Screen::Counter&&screen!=Screen::Index&&screen!=Screen::Skins&&screen!=Screen::WhiteOffer&&!competitive(screen)){
  GuestFighter fighter(coopActive&&screen==Screen::Upgrade&&coopDraftSeat==1);
  panel();
  if(coopChoiceScreen()){
   const bool waiting=networkCoop?!onlineRoyalReady():onlineMatch()&&onlineSeat!=coopDraftSeat;
   char text[96];
   const int seat=screen==Screen::Promotion?royalSeat():coopDraftSeat;
   if(waiting)snprintf(text,sizeof text,"%s %s",translated("WAITING FOR"),roomPlayerLabel(1-onlineSeat));
   else snprintf(text,sizeof text,"%s / %s",roomPlayerLabel(seat),translated(screen==Screen::Promotion?"ROYAL RELIC":"UPGRADE"));
   rect((uw-156)*.5f,6,156,15,black);fitLabel((uw-144)*.5f,10,144,text,.90f,paper);
   if(waiting)buttons.clear();
  }
 }
 if(roomReconnecting&&onlineMatch()){
  const float x=(uw-125)*.5f,y=uh*.5f-9;
  rect(x,y,125,18,black);fitLabel(x+7,y+6,111,"RECONNECTING",.9f,paper);
 }else if(networkCoop&&!roomLoadoutReady()){
  const float x=(uw-125)*.5f,y=uh*.5f-9;
  rect(x,y,125,18,black);fitLabel(x+7,y+6,111,"SYNCING WORKSHOP GEAR",.9f,paper);
 }
 if(roomSettingsOpen()){
  buttons.clear();
  RoomSettingsScope settings;
  panel();
 }else if(roomDraftVisible()){
  buttons.clear();
  GuestFighter fighter(onlineSeat==1);
  const float age=screenAge;
  screen=Screen::Upgrade;screenAge=roomDraftAge;
  panel();if(!accessibilityMode)cutToCards(screenAge);
  if(touch)button(78,(uw-74)*.5f,uh-23,74,"LATER");
  screen=Screen::Play;screenAge=age;
 }else if(roomDraftPending()){
  button(79,uw*.5f-54,52,108,touch?"UPGRADE READY":"E / CHOOSE UPGRADE");
 }
 if(screen==Screen::Puzzle&&irisDuration==0)irisOpen({uw*.5f,uh*.5f},arbiter.boardAge/.34f);
 else if(screen==Screen::Play&&runIris)irisOpen({uw*.5f,uh*.60f},screenAge/.41f);
 else if(draftScreen()&&!accessibilityMode)cutToCards(screenAge);
 if(brassPartyAge>=0)brassParty();else if(!showUnlocks)achievementToast();
 if(boardCut!=BoardCut::None){
  if(screen==Screen::Play&&!accessibilityMode)approachingBoard();
 }else if(irisDuration>0){
  float aperture=std::abs(irisElapsed/irisDuration-1.f);
  irisOpen({uw*.5f,uh*.5f},aperture);
 }
 debugConsoleHud();
 glDisable(GL_DEPTH_TEST);
 mat4 ortho=glm::ortho(0.f,uw,uh,0.f);
 if(offerNextPiece()||(screen==Screen::Workshop&&codeOpen&&crossingOwned())||screen==Screen::Roster||showUnlocks||screen==Screen::Decision||screen==Screen::Title||screen==Screen::Intro||(screen==Screen::Victory&&endingEvidence==(ShiftRegister|ReservePower)&&secretEnding())){
  glUseProgram(prog);
  glUniformMatrix4fv(uVP,1,GL_FALSE,glm::value_ptr(ortho));glUniform3f(uEye,0,0,100);
 }else useFlatInk(ortho);
 drawIndexedUi(2,uploadUi(2));
 if(screen==Screen::Play&&brassPartyAge<0)drawGraph();
 glUseProgram(prog);
}
static bool runFrame(float elapsed){
 balance::pump();
 tickSocial();
 using Clock=std::chrono::steady_clock;
 if(cloudPlayUntil!=Clock::time_point{}){
  if(screen!=Screen::Title)cloudPlayUntil={};
  else if(!cloudChecking||Clock::now()>=cloudPlayUntil){
   cloudPlayUntil={};
   if(savedRun.empty())openRunSetup();else resumeRun();
  }
 }
 bool measure=perf.enabled&&screen==Screen::Play&&elapsed>0;
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__) && !defined(ROOK_BENCH)
 measure=measure||frameLog;
 frameCost={};
#endif
 auto a=measure?Clock::now():Clock::time_point{};
 bool onTitle=screen==Screen::Title;
 int oldView=onTitle?coverView():0;
 float oldScan=onTitle?coverScan():-1.f;
 if(!onlineMatch())tickFrame(elapsed);
 else if(onlineSeat==1)animateRoomGuest(elapsed);
 if(onlineMatch())updateRoomView(elapsed);
 advanceTaunt(elapsed);
 if(screen==Screen::Counter){
  const vec2 previous=counterWalker;
  const float dt=std::clamp(elapsed,0.f,.10f);
  const int boots=networkCoop&&onlineSeat==1?guestBuild.ranks[Boots]:ranks[Boots];
  walkRook(counterWalker.x,counterWalker.y,counterWalkVelocity,playMovement(),boots,dt,moveInCounter);
  const float clerkDistance=glm::distance(counterWalker,vec2(counterClerk.x,counterClerk.z));
  const bool talking=clerkDistance<(counterTalkNear?3.35f:3.1f);
  if(talking&&!counterTalkNear){++counterTalkVisits;if(sound)playClip(Brush,.30f);}
  if(talking!=counterTalkNear){counterTalkNear=talking;renderRequested=true;}
  const vec2 travelDirection=counterWalker-previous;
  if(glm::dot(travelDirection,travelDirection)>.000001f)
   counterWalkerHeading=atan2f(travelDirection.x,travelDirection.y);
  const vec2 tracked(counterWalker.x,std::min(counterWalker.y+2.38f,counterRoomMax.y-.23f));
  const vec2 past=counterRig.body;
  const float cameraBlend=1.f-expf(-dt*11.f);
  counterRig.body=glm::mix(past,tracked,cameraBlend);
  counterRig.aim=glm::mix(counterRig.aim,vec3(counterWalker.x,.65f,counterWalker.y-.90f),cameraBlend);
  const float travel=glm::distance(past,counterRig.body);
  counterRig.legDistance+=travel;
  counterRig.legPresence=glm::mix(counterRig.legPresence,std::min(1.f,travel/(.001f+dt*2.f)),cameraBlend);
  counterRig.gait=accessibilityMode?0.f:counterRig.legPresence*sinf(counterRig.legDistance*6.f);
  if(counterWalker!=previous||travel>.0005f)renderRequested=true;
 }
 const bool live=choosing()||brassPartyAge>=0||screen==Screen::Surf||screen==Screen::Play||screen==Screen::Intro||screen==Screen::Selfie||screen==Screen::Skins||(screen==Screen::Index&&(indexTab==3||indexTab==6))||competitive(screen)||(screen==Screen::Counter&&!accessibilityMode)||awardRead<awardWrite
  ||(screen==Screen::Puzzle&&(checkerThrow.active||arbiter.turn!=ArbiterTurn::White||arbiter.markAge>0||arbiter.hintNotice>0||arbiter.moveAge<.21f||arbiter.boardAge<.42f))
  ||(onTitle&&(oldView!=coverView()||oldScan!=coverScan()));
 const bool contactTransition=menuContact.advance(std::clamp(elapsed,0.f,.1f));
 const bool panelTransition=unlockReviewAnimating()||
   (!accessibilityMode&&screen!=Screen::Play&&screenAge<(screen==Screen::Victory?endingDuration()+victoryCelebrationTime:screen==Screen::WhiteOffer?.46f:draftScreen()?.45f:.18f));
 if(!live&&!contactTransition&&!panelTransition&&!renderRequested)return false;
 renderRequested=contactTransition||panelTransition;
 auto b=measure?Clock::now():Clock::time_point{};
 render();
 if(measure){
  auto c=Clock::now();
  FrameCost cost={1000.f*elapsed,std::chrono::duration<float,std::milli>(b-a).count(),
   std::chrono::duration<float,std::milli>(c-b).count(),perf.calls,perf.triangles};
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__) && !defined(ROOK_BENCH)
  frameCost=cost;
#endif
  if(perf.enabled&&screen==Screen::Play)perf.add(cost);
 }
 return true;
}
#if !defined(__EMSCRIPTEN__) && !defined(ROOK_BENCH)
static int eventWait(bool presented){
 if(presented||renderRequested)return 0;
 if(screen==Screen::Title){
  if(accessibilityMode)return -1;
  float scan=std::fmod(screenAge,coverScanPeriod);
  if(scan<coverScanDuration)return 8;
  float turn=menuTime*coverTurnRate;
  float untilTurn=(std::floor(turn)+1-turn)/coverTurnRate;
  return std::clamp(int(std::ceil(1000.f*std::min(coverScanPeriod-scan,untilTurn))),1,96);
 }
 // The board is frozen, but Black's lines and answer timer still run.
 if(screen==Screen::WhiteOffer&&(blackDialogue::exchange.more()||blackDialogue::exchange.closing||
    (!night.talks.full()&&night.talks.wait>0)))return 80;
 // A settled menu wakes on input. A status message only needs a timer
 // until it expires, and tickFrame accepts up to 100 ms at a time.
 if(shopPulse>0||redrawPulse>0)
  return std::clamp(int(std::ceil(1000.f*std::max(shopPulse,redrawPulse))),1,90);
 return -1;
}
#endif
#include "room_game.hpp"
#include "controllers.hpp"
#include "platform.hpp"
