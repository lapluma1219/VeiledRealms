#include "VeiledRealmsGameMode.h"
#include "VeiledRealmsRules.h"
#include "Modules/ModuleManager.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"
#include "Rendering/DrawElements.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Fonts/CompositeFont.h"
#include "UnrealClient.h"
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, VeiledRealms, "VeiledRealms");
using namespace VeiledRealms;
namespace {
const FLinearColor Ink(.91,.89,.79),Muted(.52,.61,.61),Gold(.93,.65,.22),Teal(.15,.62,.57),Red(.80,.28,.22),Panel(.055,.095,.12),Night(.025,.046,.065);
FText T(const FString& s){return FText::FromString(s);}
FString U(const std::string& s){return UTF8_TO_TCHAR(s.c_str());}
FSlateFontInfo Font(int size){static TSharedPtr<const FCompositeFont> Face=MakeShared<FCompositeFont>(FName(TEXT("Regular")),FPaths::EngineContentDir()/TEXT("Slate/Fonts/DroidSansFallback.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);return FSlateFontInfo(Face,size);}
FString CardName(Card c){const TCHAR* n[]={TEXT("砍杀"),TEXT("防御"),TEXT("锻造"),TEXT("招架"),TEXT("火球术·弱"),TEXT("法术溢流"),TEXT("治疗术"),TEXT("祷告"),TEXT("自绝"),TEXT("悲悯"),TEXT("连斩"),TEXT("淬甲"),TEXT("盾击"),TEXT("炉心"),TEXT("回响"),TEXT("流星"),TEXT("焰幕"),TEXT("连祷"),TEXT("献礼"),TEXT("圣餐"),TEXT("守夜")};return n[int(c)];}
FString EnemyName(int e){const TCHAR* n[]={TEXT("哥布林"),TEXT("小龙"),TEXT("暗黑法师"),TEXT("黑甲哥布林"),TEXT("恶龙·灰烬之翼")};return n[e];}
FString KindName(Kind k){const TCHAR* n[]={TEXT("战斗"),TEXT("休息"),TEXT("事件"),TEXT("精英"),TEXT("神圣祝福"),TEXT("恶龙首领"),TEXT("商店")};return n[int(k)];}
FString BlessName(int n,Hero hero=Hero::Swordsman){bool mage=hero==Hero::Mage;if(hero==Hero::Priest){const TCHAR* a[]={TEXT("空杯誓约"),TEXT("血契"),TEXT("长祷"),TEXT("归息")};return a[n];}if(mage&&n==2)return TEXT("回春祷文");if(mage&&n==3)return TEXT("余烬祷文");const TCHAR* a[]={TEXT("守村誓约"),TEXT("圣水余泽"),TEXT("坚臂祷文"),TEXT("磨刃祷文")};return a[n];}
FString BlessDetail(int n,Hero hero=Hero::Swordsman){bool mage=hero==Hero::Mage;if(hero==Hero::Priest){const TCHAR* a[]={TEXT("生命上限 -8（最低20）\n祷告、连祷、圣餐、悲悯治疗 +4"),TEXT("生命上限与当前生命 +10\n自绝失血 +8，随后回血 +10"),TEXT("祷告、连祷、圣餐、悲悯治疗 +3"),TEXT("自绝之后额外恢复6生命")};return a[n];}if(mage&&n==2)return TEXT("治疗术额外恢复2点生命");if(mage&&n==3)return TEXT("每张火球术（弱）额外造成1点伤害");const TCHAR* a[]={TEXT("最大生命与当前生命+8"),TEXT("每次普通/精英战胜利额外恢复3血"),TEXT("防御、淬甲获得的护盾 +2"),TEXT("所有砍杀额外造成1点伤害")};return a[n];}
FLinearColor CardColor(Card c){if(c==Card::TwinSlash||c==Card::ShieldStrike||c==Card::Offering)return Red;if(c==Card::Temper||c==Card::Litany||c==Card::Communion)return Gold;if(c==Card::Kindle||c==Card::Meteor)return FLinearColor(.95,.36,.07);if(c==Card::Echo||c==Card::Vigil)return FLinearColor(.65,.43,.85);return c==Card::Prayer?Gold:c==Card::Sacrifice?Red:c==Card::Mercy?FLinearColor(.65,.43,.85):c==Card::Fireball?FLinearColor(.95,.36,.07):c==Card::Overflow?FLinearColor(.48,.3,.82):c==Card::Slash?Red:c==Card::Forge?Gold:Teal;}
const FSlateBrush* ArtBrush(bool background,int cell=0){
 static TMap<int,TSharedPtr<FSlateDynamicImageBrush>> Cache;int key=background?100:cell;
 if(!Cache.Contains(key)){auto b=MakeShared<FSlateDynamicImageBrush>(FName(*(FPaths::ProjectContentDir()/TEXT("UIArt")/(background?TEXT("forest.png"):TEXT("characters.png")))),background?FVector2D(1536,864):FVector2D(512,512));
 if(!background){float x=(cell%3)/3.f,y=cell<3?0.f:.47f;b->SetUVRegion(FBox2f(FVector2f(x,y),FVector2f(x+1.f/3,cell<3?.465f:1.f)));}Cache.Add(key,b);}return Cache[key].Get();
}
const FSlateBrush* MageArt(){static TSharedPtr<FSlateDynamicImageBrush> b=MakeShared<FSlateDynamicImageBrush>(FName(*(FPaths::ProjectContentDir()/TEXT("UIArt/mage.png"))),FVector2D(1024,1536));return b.Get();}
const FSlateBrush* PriestArt(bool spirit=false){static TMap<int,TSharedPtr<FSlateDynamicImageBrush>> cache;int key=spirit?1:0;if(!cache.Contains(key))cache.Add(key,MakeShared<FSlateDynamicImageBrush>(FName(*(FPaths::ProjectContentDir()/TEXT("UIArt")/(spirit?TEXT("outer-lord.png"):TEXT("priest.png")))),FVector2D(1024,1536)));return cache[key].Get();}
const FSlateBrush* HeroArt(Hero hero){return hero==Hero::Priest?PriestArt():hero==Hero::Mage?MageArt():ArtBrush(false,0);}
const FSlateBrush* CardArt(int cell){static TMap<int,TSharedPtr<FSlateDynamicImageBrush>> Cache;if(!Cache.Contains(cell)){auto b=MakeShared<FSlateDynamicImageBrush>(FName(*(FPaths::ProjectContentDir()/TEXT("UIArt/cards.png"))),FVector2D(256,341));if(cell>=10){int group=cell<13?0:cell<17?1:2;int offset=group==0?10:group==1?13:17;float columns=group==0?3.f:4.f;const TCHAR* files[]={TEXT("sword-v03.png"),TEXT("mage-v03.png"),TEXT("priest-v03.png")};b=MakeShared<FSlateDynamicImageBrush>(FName(*(FPaths::ProjectContentDir()/TEXT("UIArt")/files[group])),FVector2D(384,1024));b->SetUVRegion(FBox2f(FVector2f((cell-offset)/columns,0),FVector2f((cell-offset+1)/columns,1)));}else if(cell<4)b->SetUVRegion(FBox2f(FVector2f(cell/4.f,0),FVector2f((cell+1)/4.f,1)));else if(cell>=7){b=MakeShared<FSlateDynamicImageBrush>(FName(*(FPaths::ProjectContentDir()/TEXT("UIArt/priest-cards.png"))),FVector2D(512,1024));b->SetUVRegion(FBox2f(FVector2f((cell-7)/3.f,0),FVector2f((cell-6)/3.f,1)));}else {const TCHAR* files[]={TEXT("fireball.png"),TEXT("overflow.png"),TEXT("healing.png")};b=MakeShared<FSlateDynamicImageBrush>(FName(*(FPaths::ProjectContentDir()/TEXT("UIArt")/files[cell-4])),FVector2D(1024,1536));}Cache.Add(cell,b);}return Cache[cell].Get();}
FVector2D MapPoint(const Game& g,int c,int r){if(g.legacyMap){float x[]={120,310,540,800};return FVector2D(x[c],g.Width(c)==1?320:r?455:185);}return FVector2D(105+c*120,g.Width(c)==1?320:g.Width(c)==2?210+r*220:150+r*170);}
// Hand-drawn map furniture stays sharp at every window size.
class SMapDrawing : public SLeafWidget {
public:
 SLATE_BEGIN_ARGS(SMapDrawing):_Model(nullptr),_Glyph(-1),_State(0),_Column(0),_Route(-1){} SLATE_ARGUMENT(const Game*,Model) SLATE_ARGUMENT(int,Glyph) SLATE_ARGUMENT(int,State) SLATE_ARGUMENT(int,Column) SLATE_ARGUMENT(int,Route) SLATE_END_ARGS()
 const Game* Model=nullptr;int Glyph=-1,State=0,Column=0,Route=-1;
 void Construct(const FArguments& a){Model=a._Model;Glyph=a._Glyph;State=a._State;Column=a._Column;Route=a._Route;}
 virtual FVector2D ComputeDesiredSize(float)const override{return Glyph<0?FVector2D(940,650):FVector2D(86,86);}
 virtual int32 OnPaint(const FPaintArgs&,const FGeometry& g,const FSlateRect&,FSlateWindowElementList& out,int32 layer,const FWidgetStyle&,bool)const override{
  FVector2D scale=g.GetLocalSize()/(Glyph<0?FVector2D(940,650):FVector2D(86,86));
  auto line=[&](TArray<FVector2D> pts,FLinearColor color,float thick=2.f){for(auto& pt:pts)pt*=scale;FSlateDrawElement::MakeLines(out,layer,g.ToPaintGeometry(),pts,ESlateDrawEffect::None,color,true,thick);};
  auto box=[&](float x,float y,float w,float h,FLinearColor col){FSlateDrawElement::MakeBox(out,layer,g.ToPaintGeometry(FVector2D(w,h)*scale,FSlateLayoutTransform(FVector2D(x,y)*scale)),FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,col);};
  auto ring=[&](float x,float y,float radius,FLinearColor col,float width){TArray<FVector2D> pts;for(int i=0;i<=64;++i){float a=i*2*PI/64;pts.Add(FVector2D(x+radius*FMath::Cos(a),y+radius*FMath::Sin(a)));}line(pts,col,width);};
  FLinearColor brown(.24,.13,.055),faint(.43,.29,.13,.25);
  if(Glyph<0){
   box(15,23,910,610,FLinearColor(.05,.025,.01,.55));
   for(int i=0;i<100;++i){float t=i/99.f;float edge=FMath::Pow(FMath::Abs(t-.5f)*2,5.f);box(25+i*8.9f,13,9,610,FLinearColor(.77f-.22f*edge,.65f-.23f*edge,.43f-.21f*edge));}
   for(int i=0;i<70;++i){float x=45+(i*137%845),y=35+(i*79%560);line({{x,y},{x+18,y-2},{x+30,y}},FLinearColor(.3,.18,.06,.045),1);}
   line({{51,48},{889,48},{889,588},{51,588},{51,48}},faint,1);
   for(int i=0;i<12;++i){float x=280+i*35,y=280+(i%3)*16;line({{x-19,y+30},{x,y-18},{x+22,y+30}},faint,1.5);line({{x-7,y},{x,y-18},{x+9,y+3}},faint,1);}
   for(int i=0;i<16;++i){float x=125+(i*47%590),y=92+(i%3)*20;line({{x,y+22},{x,y-8},{x-10,y+10},{x+10,y+10},{x,y-8}},faint,1.5);}
   if(Model){const auto& m=*Model;for(int c=0;c<m.RouteLength()-1;++c)for(int r=0;r<m.Width(c);++r)for(int next=0;next<m.Width(c+1);++next)if(m.Connected(c,r,next)){
    auto a=MapPoint(m,c,r),b=MapPoint(m,c+1,next);auto direction=(b-a).GetSafeNormal();a+=direction*36;b-=direction*36;float len=(b-a).Size();bool used=m.trail[c]==r&&m.trail[c+1]==next;bool blocked=(c<m.column&&m.trail[c]!=r)||(c+1<m.column&&m.trail[c+1]!=next)||(c>=m.column&&!m.Potential(c,r));auto color=used?FLinearColor(.08,.36,.28):blocked?FLinearColor(.36,.30,.24,.75):brown;
    for(float d=0;d<len;d+=14)line({a+(b-a)*(d/len),a+(b-a)*(FMath::Min(d+7,len)/len)},color,used?3.f:2.f);
    if(blocked&&c==m.column-1){auto mid=(a+b)*.5f;line({mid+FVector2D(-5,-5),mid+FVector2D(5,5)},FLinearColor(.45,.15,.10),2);line({mid+FVector2D(-5,5),mid+FVector2D(5,-5)},FLinearColor(.45,.15,.10),2);}
   }}
   ring(790,100,32,faint,1);line({{790,59},{790,141},{749,100},{831,100}},faint,1);line({{790,65},{781,109},{790,101},{799,109},{790,65}},brown,2);
   for(int x:{18,905}){box(x,6,18,626,FLinearColor(.33,.20,.085));box(x+4,7,7,624,FLinearColor(.74,.55,.29));box(x-5,4,28,10,brown);box(x-5,626,28,10,brown);}
  }else{
   FLinearColor ink=State==4?FLinearColor(.27,.25,.22):State==3?FLinearColor(.08,.32,.26):State==2?FLinearColor(.53,.22,.055):State==1?brown:FLinearColor(.39,.30,.19);
   ring(43,45,33,FLinearColor(.22,.12,.04,.16),7);ring(43,43,32,State==4?FLinearColor(.61,.56,.45):FLinearColor(.86,.75,.52),12);ring(43,43,34,ink,State==2?3:1.5);if(State==4){line({{63,60},{77,74}},ink,3);line({{63,74},{77,60}},ink,3);}if(State==3)line({{61,67},{67,73},{78,59}},ink,3);if(State==1||State==2)ring(43,43,39,ink,1);
   if(Glyph==0||Glyph==4){line({{25,61},{58,24},{63,22},{62,29},{29,65}},ink,3);line({{23,51},{36,63}},ink,3);line({{61,61},{28,24},{23,22},{24,29},{57,65}},ink,3);line({{63,51},{50,63}},ink,3);if(Glyph==4)line({{28,22},{25,10},{37,16},{43,6},{49,16},{61,10},{58,22},{28,22}},ink,2.5);}
   if(Glyph==1){line({{32,32},{32,26},{39,22},{48,22},{55,27},{55,34},{44,43},{43,49}},ink,4);ring(43,60,2,ink,4);}
   if(Glyph==2){line({{43,21},{43,62},{29,62},{57,62}},ink,3);line({{22,32},{64,32}},ink,3);for(int x:{27,59}){line({{x,32},{x-10,49},{x+10,49},{x,32}},ink,2);line({{x-10,49},{x-5,54},{x+5,54},{x+10,49}},ink,2);}}
   if(Glyph==5){line({{43,17},{50,35},{68,43},{50,50},{43,69},{36,50},{18,43},{36,35},{43,17}},ink,2.5);ring(43,43,7,ink,2);}
   if(Glyph==3){line({{27,65},{60,56}},ink,4);line({{28,56},{58,65}},ink,4);line({{42,18},{35,36},{30,41},{31,48},{39,54},{48,54},{56,46},{54,36},{47,28},{47,43},{41,46},{38,41},{42,18}},ink,2.5);}
  }return layer+1;
 }
};
class SHandCard : public SCompoundWidget {
public:
 SLATE_BEGIN_ARGS(SHandCard){} SLATE_ARGUMENT(TSharedPtr<SWidget>,Content) SLATE_ARGUMENT(TFunction<void(bool)>,Hover) SLATE_END_ARGS()
 void Construct(const FArguments& a){Hover=a._Hover;ChildSlot[a._Content.ToSharedRef()];}
 virtual void OnMouseEnter(const FGeometry& g,const FPointerEvent& e)override{SCompoundWidget::OnMouseEnter(g,e);if(Hover)Hover(true);}
 virtual void OnMouseLeave(const FPointerEvent& e)override{SCompoundWidget::OnMouseLeave(e);if(Hover)Hover(false);}
 TFunction<void(bool)> Hover;
};
// AI-generated illustrated scene and transparent character atlas staged with the app.
class SRealmArt : public SCompoundWidget {
public:
 SLATE_BEGIN_ARGS(SRealmArt):_Role(Hero::Swordsman),_Enemy(-1){} SLATE_ARGUMENT(Hero,Role) SLATE_ARGUMENT(int32,Enemy) SLATE_END_ARGS()
 void Construct(const FArguments& a){auto o=SNew(SOverlay);o->AddSlot()[SNew(SScaleBox).Stretch(EStretch::ScaleToFill).Clipping(EWidgetClipping::ClipToBounds)[SNew(SImage).Image(ArtBrush(true))]];
 if(a._Enemy>=0){o->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(20,0)[SNew(SBox).WidthOverride(220).HeightOverride(240)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(SImage).Image(HeroArt(a._Role))]]];
 o->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(20,0)[SNew(SBox).WidthOverride(250).HeightOverride(240)[SNew(SImage).Image(ArtBrush(false,a._Enemy+1))]];}ChildSlot[o];}
};
class SSpellBolt : public SLeafWidget {
public:
 SLATE_BEGIN_ARGS(SSpellBolt):_Progress(0),_Count(1){} SLATE_ATTRIBUTE(float,Progress) SLATE_ARGUMENT(int,Count) SLATE_END_ARGS()
 TAttribute<float> Progress;int Count=1;
 void Construct(const FArguments& a){Progress=a._Progress;Count=a._Count;}
 virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(100,100);}
 virtual int32 OnPaint(const FPaintArgs&,const FGeometry& g,const FSlateRect&,FSlateWindowElementList& out,int32 layer,const FWidgetStyle&,bool)const override{
  float t=Progress.Get();if(t<0||t>1.7f)return layer;auto size=g.GetLocalSize();int count=FMath::Min(Count,7);
  for(int j=0;j<count;++j){float q=FMath::Clamp(t-j*.045f,0.f,1.f),x=size.X*(.30f+.43f*q),y=size.Y*.70f+(j-(count-1)*.5f)*15;float fade=FMath::Clamp((1.7f-t)/.7f,0.f,1.f);
   for(int ring=0;ring<3;++ring){TArray<FVector2D> points;float radius=(ring==0?15: ring==1?9:4)+(t>1?(t-1)*35:0);for(int k=0;k<=24;++k){float angle=k*2*PI/24;points.Add(FVector2D(x+radius*FMath::Cos(angle),y+radius*FMath::Sin(angle)));}FSlateDrawElement::MakeLines(out,layer+ring,g.ToPaintGeometry(),points,ESlateDrawEffect::None,FLinearColor(1,ring==0?.16f:.7f,ring==2?.65f:.04f,fade*(ring==0?.35f:1.f)),true,ring==0?12:7);}
   if(t<1){TArray<FVector2D> tail={FVector2D(x-65,y+4),FVector2D(x-20,y),FVector2D(x,y)};FSlateDrawElement::MakeLines(out,layer,g.ToPaintGeometry(),tail,ESlateDrawEffect::None,FLinearColor(1,.3,.03,.6),true,5);}
  }return layer+3;
 }
};
class SSpiritRay : public SLeafWidget {
public:
 SLATE_BEGIN_ARGS(SSpiritRay):_Strength(0){} SLATE_ATTRIBUTE(float,Strength) SLATE_END_ARGS()
 TAttribute<float> Strength;void Construct(const FArguments& a){Strength=a._Strength;}
 virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(100,100);}
 virtual int32 OnPaint(const FPaintArgs&,const FGeometry& g,const FSlateRect&,FSlateWindowElementList& out,int32 layer,const FWidgetStyle&,bool)const override{
  float alpha=Strength.Get();if(alpha<=0)return layer;auto size=g.GetLocalSize();FVector2D end(size.X*.73,size.Y*.68);TArray<FVector2D> ray={FVector2D(size.X*.28,size.Y*.48),end};
  FSlateDrawElement::MakeLines(out,layer,g.ToPaintGeometry(),ray,ESlateDrawEffect::None,FLinearColor(.6,.3,1,alpha*.4),true,18);
  FSlateDrawElement::MakeLines(out,layer+1,g.ToPaintGeometry(),ray,ESlateDrawEffect::None,FLinearColor(1,.85,1,alpha),true,3);
  for(int n=0;n<12;++n){float a=n*PI/6,r=12+(1-alpha/.8f)*45;FVector2D d(FMath::Cos(a),FMath::Sin(a));TArray<FVector2D> spark={end+d*r,end+d*(r+18)};FSlateDrawElement::MakeLines(out,layer+2,g.ToPaintGeometry(),spark,ESlateDrawEffect::None,FLinearColor(1,.8,.5,alpha),true,2);}return layer+3;
 }
};
class SVeiledRealmsGame : public SCompoundWidget {
public:
 SLATE_BEGIN_ARGS(SVeiledRealmsGame){}SLATE_END_ARGS()
 void Construct(const FArguments&){
  QA=FParse::Param(FCommandLine::Get(),TEXT("VeiledRealmsQA"));
  SavePath=FPaths::Combine(FPlatformProcess::UserSettingsDir(),TEXT("VeiledRealms/Saved/VeiledRealmsRun-v3.sav"));
  IFileManager::Get().MakeDirectory(*FPaths::GetPath(SavePath),true);
  UE_LOG(LogTemp,Display,TEXT("VeiledRealms save path: %s"),*SavePath);
  if(QA)SavePath=FPaths::GetPath(SavePath)/TEXT("VeiledRealmsQA-v3.sav");
  FString stored;bool legacy=false;if(!FFileHelper::LoadFileToString(stored,*SavePath)&&!QA){legacy=FFileHelper::LoadFileToString(stored,*(FPaths::GetPath(SavePath)/TEXT("VeiledRealmsRun-v2.sav")));}
  if(!stored.IsEmpty()){HasSave=G.Load(TCHAR_TO_UTF8(*stored))&&G.CanResume();if(HasSave&&legacy&&G.layer==0&&G.route==1&&G.column>=3)--G.column;}
  NewSeed=uint32(FDateTime::Now().GetTicks());
  uint32 Seed=0;if(FParse::Value(FCommandLine::Get(),TEXT("VeiledRealmsSeed="),Seed))G.Reset(Seed);
  FParse::Value(FCommandLine::Get(),TEXT("VeiledRealmsSmoke="),Smoke);
  if(!QA&&Smoke.IsEmpty())FFileHelper::SaveStringToFile(TEXT("New game identity initialized; legacy import disabled."),*(FPaths::GetPath(SavePath)/TEXT(".legacy-migrated")));
  if(!Smoke.IsEmpty()){
   G.Reset(20261118);Front=Smoke==TEXT("Title")?0:Smoke==TEXT("Role")?1:Smoke==TEXT("LayerEnd")?3:2;if(Smoke==TEXT("RolePlaceholder")){Front=1;RoleIndex=1;}if(Smoke==TEXT("SelectedMap")){PickedColumn=0;PickedRoute=0;}if(Smoke==TEXT("Fork")){G.column=1;PickedColumn=1;PickedRoute=1;}if(Smoke==TEXT("Route")){G.column=3;G.route=1;PickedColumn=3;PickedRoute=1;}if(Smoke==TEXT("LayerEnd"))G.layer=1;
   if(Smoke==TEXT("Enhanced")||Smoke==TEXT("Battle")||Smoke==TEXT("Plan")||Smoke==TEXT("Hover")||Smoke==TEXT("Boss")||Smoke==TEXT("Motion")||Smoke==TEXT("Impact")||Smoke==TEXT("Cinema")){G.Enter(0,0);if(Smoke==TEXT("Enhanced")){G.slashBonus=1;G.forgePower=2;G.hand={Card::Forge,Card::Slash,Card::Guard,Card::Slash,Card::Slash};G.Place(0,0);G.Place(1,1);}if(Smoke==TEXT("Plan")){G.hand={Card::Forge,Card::Slash,Card::Guard,Card::Slash,Card::Slash};G.Place(0,0);G.Place(2,1);G.Place(1,2);}if(Smoke==TEXT("Motion")||Smoke==TEXT("Impact")||Smoke==TEXT("Cinema")){G.hand={Card::Slash,Card::Guard,Card::Slash,Card::Forge,Card::Slash};G.Place(0,0);}if(Smoke==TEXT("Boss")){G.enemyId=4;G.StartBattle();}}
   else if(Smoke==TEXT("Reward")){G.phase=Phase::Reward;G.offers={0,3};}
   else if(Smoke==TEXT("Event")){G.phase=Phase::Event;G.current=Kind::Event;}else if(Smoke==TEXT("Rest")){G.phase=Phase::Event;G.current=Kind::Rest;G.hp=43;}else if(Smoke==TEXT("Shop")){G.column=1;G.Enter(1,1);G.gold=20;}
  }
  if(Smoke==TEXT("Map2")||Smoke==TEXT("Map3")){Front=2;G.layer=Smoke==TEXT("Map2")?1:2;PickedColumn=1;PickedRoute=0;}if(Smoke==TEXT("Menu")||Smoke==TEXT("ExitPrompt")||Smoke==TEXT("MenuRules")){Front=2;MenuOpen=true;ExitPrompt=Smoke==TEXT("ExitPrompt");MenuRules=Smoke==TEXT("MenuRules");}if(Smoke==TEXT("BlessingBook")||Smoke==TEXT("FullBook")){Front=2;Book=true;G.sharpenPending=1;if(Smoke==TEXT("FullBook")){G.deck.push_back(Card::Stand);G.blessings.fill(true);G.blessingCount=4;G.forgePower=2;}}
  if(Smoke==TEXT("Victory")||Smoke==TEXT("Defeat")||Smoke==TEXT("EndedTitle")){G.phase=Smoke==TEXT("Defeat")?Phase::Defeat:Phase::Victory;G.layer=2;HasSave=true;Front=Smoke==TEXT("EndedTitle")?0:2;}
  if(Smoke==TEXT("SharpenPlan")){Front=2;G.sharpenPending=1;G.Enter(0,0);G.hand={Card::Forge,Card::Forge,Card::Slash};G.Place(0,0);G.Place(1,1);G.Place(2,2);}
  if(Smoke.StartsWith(TEXT("Mage"))||Smoke==TEXT("Keyword")){G.Reset(20261118,Hero::Mage);Front=2;G.Enter(0,0);G.hp=42;G.hand={Card::Overflow,Card::Fireball,Card::Fireball,Card::Healing,Card::Fireball};if(Smoke==TEXT("MageRole")){Front=1;RoleIndex=1;}else if(Smoke==TEXT("MageRest")){G.phase=Phase::Event;G.current=Kind::Rest;}else if(Smoke==TEXT("MageEvent")){G.phase=Phase::Event;G.current=Kind::Event;}else if(Smoke==TEXT("MageBook")){Book=true;G.sharpenPending=1;G.forgePower=2;}else if(Smoke==TEXT("MageMany")){G.hand.insert(G.hand.end(),16,Card::Fireball);}else{G.UseImmediate(0);G.Place(1,0);G.Place(2,0);G.Place(5,0);G.Place(6,0);G.Place(7,0);G.Place(3,1);}if(Smoke==TEXT("Keyword"))KeywordOpen=true;}
  if(Smoke.StartsWith(TEXT("Priest"))){G.Reset(20261201,Hero::Priest);Front=2;G.Enter(0,0);G.hp=45;G.spiritCharge2=52;G.hand={Card::Prayer,Card::Sacrifice,Card::Mercy,Card::Prayer,Card::Prayer};if(Smoke==TEXT("PriestRole")){Front=1;RoleIndex=2;}else if(Smoke==TEXT("PriestEvent")){G.phase=Phase::Event;G.current=Kind::Event;}else if(Smoke==TEXT("PriestRest")){G.phase=Phase::Event;G.current=Kind::Rest;}else if(Smoke==TEXT("PriestBook")){Book=true;G.PriestGrowth(0);G.sharpenPending=1;}else if(Smoke==TEXT("PriestSpirit")){KeywordOpen=true;KeywordTopic=1;}else if(Smoke==TEXT("PriestPrayer")){G.sharpenPending=1;G.Place(0,0);G.Place(3,1);}else if(Smoke==TEXT("PriestBurst")){G.hp=60;G.spiritCharge2=60;G.Place(0,0);}else {G.Place(2,0);G.Place(1,1);G.Place(0,2);}}
  if(Smoke.StartsWith(TEXT("V03"))){Front=2;G.Reset(37,Smoke.Contains(TEXT("Mage"))?Hero::Mage:Smoke.Contains(TEXT("Priest"))?Hero::Priest:Hero::Swordsman);
   if(Smoke==TEXT("V03Map")){G.column=3;G.route=1;G.trail[0]=0;G.trail[1]=0;G.trail[2]=1;PickedColumn=3;PickedRoute=1;}
   else if(Smoke==TEXT("V03Event")||Smoke==TEXT("V03Outcome")){G.phase=Phase::Event;G.current=Kind::Event;G.eventId=1;if(Smoke==TEXT("V03Outcome"))G.EventChoice(0);}
   else if(Smoke==TEXT("V03FullBlessings")){G.blessings.fill(true);G.PrepareBlessing();}
   else if(Smoke.Contains(TEXT("Book"))){Book=true;for(int card:G.CardPool())G.deck.push_back(Card(card));G.forgePower=3;}
   else{G.Enter(0,0);G.enemyHp=G.enemyMax=100;if(G.hero==Hero::Swordsman){G.hand={Card::Temper,Card::ShieldStrike,Card::Stand,Card::TwinSlash,Card::Forge};G.Place(0,0);G.Place(1,1);G.Place(2,2);}else if(G.hero==Hero::Mage){G.hand={Card::Kindle,Card::Fireball,Card::Fireball,Card::FlameWard,Card::Echo,Card::Meteor};G.Place(0,0);G.Place(1,1);G.Place(2,1);G.Place(3,2);}else {G.hand={Card::Vigil,Card::Offering,Card::Litany,Card::Communion,Card::Mercy};G.hp=45;G.Place(0,0);G.Place(1,1);G.Place(2,2);}}
  }
  Build();if(G.locked&&Front==2)StartBeat();if(Smoke==TEXT("Hover"))Hovered=0;UE_LOG(LogTemp,Display,TEXT("VeiledRealms UI initialized; seed=%u phase=%d"),G.seed,int(G.phase));
 }
 virtual FReply OnKeyDown(const FGeometry& geo,const FKeyEvent& event)override{if(event.GetKey()==EKeys::Escape&&KeywordOpen){KeywordOpen=false;Build();return FReply::Handled();}if(event.GetKey()==EKeys::Escape&&Front==2&&!Transitioning){if(ExitPrompt)ExitPrompt=false;else if(MenuRules)MenuRules=false;else MenuOpen=!MenuOpen;Build();return FReply::Handled();}return SCompoundWidget::OnKeyDown(geo,event);}
 virtual bool SupportsKeyboardFocus()const override{return true;}
 virtual void Tick(const FGeometry& geo,const double time,const float dt)override{SCompoundWidget::Tick(geo,time,dt);
  SpiritFlash=FMath::Max(0.f,SpiritFlash-dt);
  MapOpen=FMath::Min(1.f,MapOpen+dt/ .65f);if(MapSheet.IsValid()){float t=MapOpen*MapOpen*(3-2*MapOpen);MapSheet->SetRenderTransform(FSlateRenderTransform(FScale2D(.05f+.95f*t,1.f)));}
  if(Transitioning){TransitionClock+=dt;if(!TransitionSwapped&&TransitionClock>=.24f){TransitionSwapped=true;auto next=MoveTemp(PendingPage);if(next)next();MapOpen=0;Build();}if(TransitionClock>=.55f)Transitioning=false;}
  if(!Smoke.IsEmpty()){SmokeClock+=dt;if((Smoke==TEXT("Motion")||Smoke==TEXT("Impact")||Smoke==TEXT("Cinema")||Smoke==TEXT("MageMotion")||Smoke==TEXT("PriestBurst"))&&!G.locked&&G.round==1&&G.enemyHp==G.enemyMax&&SmokeClock>(Smoke==TEXT("Cinema")?.6f:Smoke==TEXT("Motion")?1.4f:1.2f)){G.Lock();StartBeat();Build();}if(SmokeClock>2&&!Shot){Shot=true;FString dir=FPaths::GetPath(SavePath)/TEXT("Screenshots");FParse::Value(FCommandLine::Get(),TEXT("VeiledRealmsSmokeDir="),dir);IFileManager::Get().MakeDirectory(*dir,true);FScreenshotRequest::RequestScreenshot(dir/TEXT("Smoke-")+Smoke+TEXT(".png"),true,false);UE_LOG(LogTemp,Display,TEXT("VeiledRealms smoke requested screenshot: %s to %s"),*Smoke,*dir);}if(SmokeClock>4)FPlatformMisc::RequestExit(false);}
  FocusZoom=FMath::FInterpConstantTo(FocusZoom,(Front==2&&(BeatActive||(G.phase==Phase::Battle&&G.locked)))?1.f:0.f,dt,2.5f);
  for(auto& widget:FadeWidgets)if(widget.IsValid())widget->SetRenderOpacity(1-FocusAmount());
  if(BeatActive&&Front==2&&!Transitioning&&!Help&&!Book&&!Confirm&&!MenuOpen&&!KeywordOpen&&FocusZoom>=.999f){Clock+=dt;
   if(!Impacted&&Clock>=.32f){Impacted=true;int hp=G.hp,ehp=G.enemyHp,armor=G.shield,forge=G.forgeBonus,bursts=G.spiritBursts;G.Step();if(G.spiritBursts>bursts)SpiritFlash=.8f;SupportGain=FMath::Max(0,G.shield-armor)+FMath::Max(0,G.forgeBonus-forge)+FMath::Max(0,G.hp-hp);HeroHit=FMath::Max(0,hp-G.hp);EnemyHit=FMath::Max(0,ehp-G.enemyHp);Build();}
   float lunge=Clock<.32f?FMath::Sin(Clock/.32f*PI*.5f):FMath::Max(0.f,1.f-(Clock-.32f)/.38f);
   float shake=Clock>=.32f&&Clock<.62f?FMath::Sin(Clock*100.f)*(1.f-(Clock-.32f)/.3f)*9.f:0;
   if(HeroSprite.IsValid()){HeroSprite->SetRenderTransform(FSlateRenderTransform(FVector2D(AnimActor==0&&AnimAttack?(G.hero==Hero::Mage?25:130+70*FocusAmount())*lunge:HeroHit?shake:0,0)));HeroSprite->SetColorAndOpacity(HeroHit&&Clock>.32f&&Clock<.46f?FLinearColor(1,.4,.3):FLinearColor::White);}
   if(EnemySprite.IsValid()){EnemySprite->SetRenderTransform(FSlateRenderTransform(FVector2D(AnimActor==1&&AnimAttack?-(130+70*FocusAmount())*lunge:EnemyHit?shake:0,0)));EnemySprite->SetColorAndOpacity(EnemyHit&&Clock>.32f&&Clock<.46f?FLinearColor(1,.4,.3):FLinearColor::White);}
   if(Clock>=.85f){BeatActive=false;Build();if(G.phase==Phase::Battle&&G.locked){StartBeat();Build();}}
  }
  if(LandingVisual.IsValid()){LandClock+=dt;float t=FMath::Max(0.f,1.f-LandClock/.22f);LandingVisual->SetRenderTransform(FSlateRenderTransform(1.f+.1f*t,FVector2D(0,-16*t)));if(t==0)Landing=-1;}
  for(int h=0;h<HandVisuals.Num();++h){if(!HandVisuals[h].IsValid())continue;float target=Hovered==h?1.f:0.f;HandLift[h]=FMath::FInterpTo(HandLift[h],target,dt,16.f);float t=HandLift[h];HandVisuals[h]->SetRenderTransform(Concatenate(FScale2D(1.f+.28f*t),FQuat2D(HandAngles[h]*(1-t)),FVector2D(0,-42*t)));if(HandSlots[h])HandSlots[h]->SetZOrder(Hovered==h?100.f:float(h));}
 }
private:
 bool KeywordOpen=false;int KeywordTopic=0;float SpiritFlash=0;int HandPage=0;
 int RoleIndex=0;int Front=0,PickedColumn=-1,PickedRoute=-1;bool HasSave=false,Transitioning=false,TransitionSwapped=false;float TransitionClock=0;uint32 NewSeed=0;TFunction<void()> PendingPage;
 float FadeAmount()const{if(!Transitioning)return 0;return TransitionClock<.24f?FMath::Clamp(TransitionClock/.24f,0.f,1.f):FMath::Clamp(1-(TransitionClock-.24f)/.31f,0.f,1.f);}
 void Travel(TFunction<void()> next){if(Transitioning)return;PendingPage=MoveTemp(next);TransitionClock=0;TransitionSwapped=false;Transitioning=true;Hovered=-1;}
 void Advance(TFunction<void()> action){Travel([this,action](){int layer=G.layer;action();PickedColumn=PickedRoute=-1;if(G.layer>layer&&G.phase==Phase::Map){Persist();Front=3;}});}
 void Mount(TSharedRef<SWidget> content){auto overlay=SNew(SOverlay);overlay->AddSlot()[SNew(SBox).IsEnabled(!MenuOpen&&!KeywordOpen)[content]];if(MenuOpen)overlay->AddSlot()[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0,0,0,.75)).HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).WidthOverride(MenuRules?1060:640)[MenuPage()]]];if(KeywordOpen)overlay->AddSlot()[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0,0,0,.78)).HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).WidthOverride(580)[Pane(SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight().Padding(0,0,0,20)[Label(KeywordTopic==1?TEXT("【神外之主】"):TEXT("【蓄力】"),30,Gold)]+SVerticalBox::Slot().AutoHeight()[Label(KeywordTopic==1?TEXT("战斗中，每失去1点生命获得0.5充能；每溢出1点治疗获得1充能。\n\n满40充能后自动清空，对敌方随机分配60点伤害。\n\n充能在本场战斗内保留，战后清空。"):TEXT("可堆叠在同名手牌之上。首张正常消耗行动值，后续叠加的牌不消耗行动值。"),23)]+SVerticalBox::Slot().AutoHeight().Padding(0,24,0,0)[Button(TEXT("关闭"),[this](){KeywordOpen=false;})])]]];overlay->AddSlot()[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor_Lambda([this](){return FSlateColor(FLinearColor(.006,.012,.018,FadeAmount()));}).Visibility_Lambda([this](){return Transitioning?EVisibility::Visible:EVisibility::Collapsed;})];ChildSlot[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Night).Padding(18)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(SBox).WidthOverride(1320).HeightOverride(900)[overlay]]]];}
 TArray<TSharedPtr<SWidget>> FadeWidgets;float FocusZoom=0;float FocusAmount()const{return FocusZoom*FocusZoom*(3-2*FocusZoom);}
 TSharedRef<SWidget> Fold(TSharedRef<SWidget> content,float height){auto box=SNew(SBox).HeightOverride_Lambda([this,height](){return FOptionalSize(height*(1-FocusAmount()));}).Clipping(EWidgetClipping::ClipToBounds).Visibility_Lambda([this](){return FocusZoom>.001f?EVisibility::HitTestInvisible:EVisibility::Visible;})[content];FadeWidgets.Add(box);return box;}
 TSharedPtr<SImage> HeroSprite,EnemySprite;TSharedPtr<SWidget> LandingVisual;int Landing=-1;float LandClock=1;
 TArray<TSharedPtr<SWidget>> HandVisuals;TArray<SConstraintCanvas::FSlot*> HandSlots;TArray<float> HandLift,HandAngles;
 bool BeatActive=false,Impacted=false,AnimAttack=false;int AnimPile=1,AnimActor=0,HeroHit=0,EnemyHit=0,SupportGain=0;
 void StartBeat(){if(!G.locked||G.cursor>=int(G.timeline.size()))return;while(G.locked&&G.cursor<int(G.timeline.size())&&G.timeline[G.cursor].type==Act::Player){int n=0;for(int i=0;i<G.cursor;++i)if(G.timeline[i].type==Act::Player)++n;if(G.slots[n]>=0)break;int r=G.round;G.Step();if(G.phase!=Phase::Battle||G.round!=r){Build();return;}}if(!G.locked)return;Clock=0;BeatActive=true;Impacted=false;HeroHit=EnemyHit=0;SupportGain=0;auto a=G.timeline[G.cursor];AnimActor=a.type==Act::Player?0:1;AnimAttack=a.type==Act::Attack;if(a.type==Act::Player){int n=0;for(int i=0;i<G.cursor;++i)if(G.timeline[i].type==Act::Player)++n;int h=G.slots[n];AnimPile=G.StackCount(n);AnimAttack=h>=0&&(G.hand[h]==Card::Slash||G.hand[h]==Card::Fireball||G.hand[h]==Card::TwinSlash||G.hand[h]==Card::ShieldStrike||G.hand[h]==Card::Meteor);}}
 bool QA=false;Game G;FString Smoke;float SmokeClock=0;bool Shot=false;float Clock=0;bool Help=false,Book=false,Confirm=false,MenuOpen=false,MenuRules=false,ExitPrompt=false,ExitRequested=false;int Hovered=-1;FString Notice,SavePath;
 TSharedRef<SWidget> ShortLabel(FString s,int size=18,FLinearColor color=Ink){return SNew(STextBlock).Text(T(s)).Font(Font(size)).ColorAndOpacity(color).AutoWrapText(false);}
 TSharedRef<SWidget> Label(FString s,int size=18,FLinearColor color=Ink){return SNew(STextBlock).Text(T(s)).Font(Font(size)).ColorAndOpacity(color).AutoWrapText(true);}
 TSharedRef<SWidget> Button(FString s,TFunction<void()> f,FLinearColor c=Teal,bool enabled=true){return SNew(SButton).ButtonColorAndOpacity(c==Gold?FLinearColor(.33,.24,.10):FLinearColor(.07,.12,.13)).HAlign(HAlign_Center).ContentPadding(FMargin(20,14)).IsEnabled(enabled).OnClicked_Lambda([this,f,enabled](){if(Transitioning)return FReply::Handled();if(enabled)f();Build();return FReply::Handled();})[SNew(STextBlock).Text(T(s)).Font(Font(17)).ColorAndOpacity(enabled?Ink:Muted).AutoWrapText(false)];}
 TSharedRef<SWidget> Pane(TSharedRef<SWidget> content,FLinearColor color=Panel){return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(color).Padding(18)[content];}
 FString CardEffect(Card c){if(c==Card::Slash)return FString::Printf(TEXT("造成 %d 伤害"),G.SlashDamage());if(c==Card::Guard)return FString::Printf(TEXT("获得%d盾\n本回合有效"),6+G.guardBonus);if(c==Card::Stand)return TEXT("抵消下一次攻击\n本回合有效");return FString::Printf(TEXT("本战所有砍杀\n伤害+%d\n战后重置"),G.ForgeStrength());}
 bool Persist(){if(ExitRequested)return false;if(!G.CanResume()){HasSave=false;if(QA||!Smoke.IsEmpty())return true;bool cleared=true;for(const auto& path:TArray<FString>{SavePath,SavePath+TEXT(".tmp"),SavePath.Replace(TEXT("v3.sav"),TEXT("v2.sav"))})if(IFileManager::Get().FileExists(*path)&&!IFileManager::Get().Delete(*path))cleared=false;if(!cleared)Notice=TEXT("本局已结束，但旧存档清理失败；它不会再出现在继续旅程中。");return cleared;}if(QA||!Smoke.IsEmpty()||(Front!=2&&Front!=3))return true;FString tmp=SavePath+TEXT(".tmp");if(FFileHelper::SaveStringToFile(U(G.Save()),*tmp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)&&IFileManager::Get().Move(*SavePath,*tmp,true,true)){HasSave=true;return true;}Notice=TEXT("存档写入失败，请检查磁盘空间。");return false;}
 void QuitRun(bool save){if(save){if(!Persist())return;}else{TArray<FString> paths={SavePath,SavePath+TEXT(".tmp"),SavePath.Replace(TEXT("v3.sav"),TEXT("v2.sav"))};if(!QA&&Smoke.IsEmpty())for(const auto& path:paths)if(IFileManager::Get().FileExists(*path)&&!IFileManager::Get().Delete(*path)){Notice=TEXT("无法清除本局存档，已取消退出。");return;}}ExitRequested=true;FPlatformMisc::RequestExit(false);}
 TSharedRef<SWidget> MenuPage(){if(MenuRules)return HelpPage();auto v=SNew(SVerticalBox);v->AddSlot().AutoHeight().Padding(0,0,0,24)[Label(ExitPrompt?TEXT("放下这次旅途？"):TEXT("主菜单"),32,Gold)];if(ExitPrompt){v->AddSlot().AutoHeight().Padding(0,0,0,24)[Label(TEXT("确认要不保存直接退出吗？这将使你失去本局的所有进度。"),22)];v->AddSlot().AutoHeight().Padding(0,7)[Button(TEXT("确认 · 不保存直接退出"),[this](){QuitRun(false);},Red)];v->AddSlot().AutoHeight().Padding(0,7)[Button(TEXT("取消 · 返回菜单"),[this](){ExitPrompt=false;},Panel)];}else{v->AddSlot().AutoHeight().Padding(0,7)[Button(TEXT("规则"),[this](){MenuRules=true;},Panel)];v->AddSlot().AutoHeight().Padding(0,7)[Button(TEXT("保存退出"),[this](){QuitRun(true);},Panel)];v->AddSlot().AutoHeight().Padding(0,7)[Button(TEXT("直接退出"),[this](){ExitPrompt=true;},Panel)];v->AddSlot().AutoHeight().Padding(0,20,0,0)[Button(TEXT("继续冒险"),[this](){MenuOpen=false;},Gold)];}if(!Notice.IsEmpty())v->AddSlot().AutoHeight()[Label(Notice,16,Gold)];return Pane(v);}
 void Build(){
  Persist();Hovered=-1;FadeWidgets.Empty();HandVisuals.Empty();HandSlots.Empty();HandLift.Empty();HandAngles.Empty();HeroSprite.Reset();EnemySprite.Reset();LandingVisual.Reset();auto root=SNew(SVerticalBox);if(Front!=2){Mount(Front==0?TitlePage():Front==1?RolePage():LayerEndPage());return;}bool battle=(G.phase==Phase::Battle||BeatActive)&&!Help&&!Book&&!Confirm;
  auto head=SNew(SHorizontalBox);
  if(!battle)head->AddSlot().FillWidth(1)[Label(TEXT("旅途"),26,Gold)];else head->AddSlot().FillWidth(1)[SNullWidget::NullWidget];
  head->AddSlot().AutoWidth().Padding(4)[Button(TEXT("行囊"),[this](){Book=!Book;Help=false;},Panel)];
  head->AddSlot().AutoWidth().Padding(4)[Button(TEXT("主菜单"),[this](){MenuOpen=true;MenuRules=ExitPrompt=false;},Panel)];
  if(battle){auto bar=SNew(SOverlay);bar->AddSlot()[head];bar->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[Label(FString::Printf(TEXT("%d-%d"),G.layer+1,G.column+1),20,Gold)];root->AddSlot().AutoHeight()[Fold(bar,72)];}else root->AddSlot().AutoHeight().Padding(0,0,0,12)[head];
  if(!battle)root->AddSlot().AutoHeight().Padding(0,0,0,12)[Pane(Label(FString::Printf(TEXT("生命 %d / %d     金币 %d     牌组 %d 张     祝福 %d     第 %d / 3 层"),G.hp,G.maxHp,G.gold,int(G.deck.size()),G.BlessingTotal(),G.layer+1),17),Panel)];
  TSharedRef<SWidget> body=SNullWidget::NullWidget;
  if(Confirm)body=ConfirmPage();else if(Help)body=HelpPage();else if(Book)body=BookPage();else if(G.phase==Phase::Map)body=MapPage();else if(G.phase==Phase::Battle||BeatActive)body=BattlePage();else if(G.phase==Phase::Reward)body=RewardPage();else if(G.phase==Phase::Event)body=EventPage();else body=EndPage();
  root->AddSlot().FillHeight(1)[body];
  if(!Notice.IsEmpty())root->AddSlot().AutoHeight()[Label(Notice,14,Gold)];
  Mount(root);
 }
 FString NodeLabel(int c,int r){return c==G.RouteLength()-1?TEXT("关底"):KindName(G.NodeKind(c,r));}
 TSharedRef<SWidget> TitlePage(){
  auto page=SNew(SOverlay);page->AddSlot()[SNew(SScaleBox).Stretch(EStretch::ScaleToFill).Clipping(EWidgetClipping::ClipToBounds)[SNew(SImage).Image(ArtBrush(true))]];
  page->AddSlot()[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.005,.012,.018,.18))];
  auto menu=SNew(SVerticalBox);menu->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,28,0,25)[ShortLabel(TEXT("秘境行纪"),48,Gold)];
  menu->AddSlot().AutoHeight().Padding(50,0,50,60)[SNew(SBox).HeightOverride(1)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Gold)]];
  if(HasSave)menu->AddSlot().AutoHeight().Padding(0,8)[Button(TEXT("继续旅程"),[this](){Travel([this](){Front=2;Help=Book=Confirm=false;if(G.locked)StartBeat();});},Gold)];
  menu->AddSlot().AutoHeight().Padding(0,8)[Button(TEXT("开始旅程"),[this](){Travel([this](){NewSeed=uint32(FDateTime::Now().GetTicks());if(HasSave){Front=2;Confirm=true;}else Front=1;RoleIndex=0;});},HasSave?Panel:Gold)];
  menu->AddSlot().AutoHeight().Padding(0,8,0,25)[Button(TEXT("退出游戏"),[](){FPlatformMisc::RequestExit(false);},Panel)];
  page->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(85,0,0,0)[SNew(SBox).WidthOverride(390)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.48,.39,.22,.7)).Padding(1)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.018,.035,.04,.92)).Padding(30)[menu]]]];return page;
 }
 TSharedRef<SWidget> RolePage(){
  bool mage=RoleIndex==1,priest=RoleIndex==2;auto v=SNew(SVerticalBox);v->AddSlot().AutoHeight().Padding(40,25)[Label(TEXT("选择同行者"),34,Gold)];
  auto row=SNew(SHorizontalBox);row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(12)[Button(TEXT("<"),[this](){RoleIndex=(RoleIndex+2)%3;},Panel)];
  row->AddSlot().FillWidth(1)[SNew(SBox).HeightOverride(565)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(SImage).Image(HeroArt(static_cast<Hero>(RoleIndex)))]]];
  auto info=SNew(SVerticalBox);info->AddSlot().AutoHeight()[Label(priest?TEXT("老牧师"):mage?TEXT("见习魔法师"):TEXT("见习剑士"),38,Gold)];
  info->AddSlot().AutoHeight().Padding(0,20)[Label(priest?TEXT("他行过长夜，身后的影子亦然。"):mage?TEXT("微小的火光，也能照亮漫长的旅途。"):TEXT("以守护为誓，让手中的剑越战越强。"),22)];
  info->AddSlot().AutoHeight().Padding(0,15)[Label(priest?TEXT("生命 60     每轮行动值 3\n\n初始牌组\n祷告 ×4    自绝 ×2    悲悯 ×2\n\n背后灵  【神外之主】"):mage?TEXT("生命 60     每轮行动值 3\n\n初始牌组\n火球术（弱）×5\n治疗术 ×2    法术溢流 ×1"):TEXT("生命 60     每轮行动值 3\n\n初始牌组\n砍杀 ×5    防御 ×2    锻造 ×1"),21)];
  row->AddSlot().FillWidth(1).VAlign(VAlign_Center).Padding(30,0)[info];row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(12)[Button(TEXT(">"),[this](){RoleIndex=(RoleIndex+1)%3;},Panel)];v->AddSlot().FillHeight(1)[row];
  auto actions=SNew(SHorizontalBox);actions->AddSlot().FillWidth(1)[Button(TEXT("返回"),[this](){Travel([this](){Front=0;});},Panel)];actions->AddSlot().FillWidth(2).Padding(20,0)[Button(priest?TEXT("选择牧师 · 出发"):mage?TEXT("选择法师 · 出发"):TEXT("选择剑士 · 出发"),[this](){Travel([this](){G.Reset(NewSeed,static_cast<Hero>(RoleIndex));Front=2;BeatActive=false;FocusZoom=0;HandPage=0;Help=Book=Confirm=false;PickedColumn=PickedRoute=-1;Notice=TEXT("");});},Gold)];v->AddSlot().AutoHeight().Padding(55,25)[actions];return v;
 }

 TSharedRef<SWidget> LayerEndPage(){
  auto v=SNew(SVerticalBox);v->AddSlot().AutoHeight().Padding(50,45)[Label(FString::Printf(TEXT("第 %d 层 · 旅途完成"),G.layer),36,Gold)];
  v->AddSlot().FillHeight(1)[SNew(SRealmArt).Enemy(-1)];v->AddSlot().AutoHeight().Padding(50,25)[Label(FString::Printf(TEXT("这一段道路已经走完，新的旅途在前方等待。\n\n生命 %d / %d    金币 %d    牌组 %d 张"),G.hp,G.maxHp,G.gold,int(G.deck.size())),23)];
  v->AddSlot().AutoHeight().Padding(50,10)[Button(TEXT("继续前往下一层"),[this](){Travel([this](){Front=2;});},Gold)];v->AddSlot().AutoHeight().Padding(50,10)[Button(TEXT("返回开始界面"),[this](){Travel([this](){Front=0;});},Panel)];return v;
 }
 TSharedPtr<SWidget> MapSheet;float MapOpen=0;
 TSharedRef<SWidget> MapPage(){
  auto map=SNew(SOverlay);map->AddSlot()[SNew(SMapDrawing).Model(&G).Column(G.column).Route(G.route)];auto canvas=SNew(SConstraintCanvas);
  for(int c=0;c<G.RouteLength();++c)for(int r=0;r<G.Width(c);++r){auto position=MapPoint(G,c,r);bool selected=PickedColumn==c&&PickedRoute==r;bool visited=c<G.column&&G.trail[c]==r;bool available=G.Reachable(c,r);bool blocked=c<G.column?!visited:!G.Potential(c,r);auto k=G.NodeKind(c,r);int glyph=c==G.RouteLength()-1?4:k==Kind::Shop?2:k==Kind::Event?1:k==Kind::Rest?3:k==Kind::Blessing?5:k==Kind::Elite?4:0;
   auto marker=SNew(SVerticalBox);marker->AddSlot().AutoHeight()[SNew(SBox).WidthOverride(72).HeightOverride(72)[SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder")).ContentPadding(0).OnClicked_Lambda([this,c,r](){if(!Transitioning){PickedColumn=c;PickedRoute=r;Build();}return FReply::Handled();})[SNew(SMapDrawing).Glyph(glyph).State(selected?2:visited?3:blocked?4:available?1:0)]]];marker->AddSlot().AutoHeight().HAlign(HAlign_Center)[ShortLabel(FString::Printf(TEXT("%d-%d"),G.layer+1,c+1),14,FLinearColor(.28,.16,.07))];
   canvas->AddSlot().Alignment(FVector2D::ZeroVector).Offset(FMargin(position.X-36,position.Y-36,72,98))[marker];
  }
  canvas->AddSlot().Alignment(FVector2D::ZeroVector).Offset(FMargin(90,57,400,50))[ShortLabel(G.layer==0?TEXT("村 外 小 径"):G.layer==1?TEXT("暮 色 森 林"):TEXT("恶 龙 山 径"),27,FLinearColor(.28,.16,.07))];
  canvas->AddSlot().Alignment(FVector2D::ZeroVector).Offset(FMargin(335,561,350,30))[ShortLabel(FString::Printf(TEXT("第 %d / 3 层"),G.layer+1),16,FLinearColor(.37,.24,.12))];
  map->AddSlot()[canvas];MapSheet=SNew(SBox).WidthOverride(940).HeightOverride(650)[map];MapSheet->SetRenderTransformPivot(FVector2D(.5,.5));auto page=SNew(SVerticalBox);page->AddSlot().FillHeight(1)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[MapSheet.ToSharedRef()]];
  auto selection=SNew(SHorizontalBox);if(PickedColumn>=0&&PickedRoute>=0){bool reachable=G.Reachable(PickedColumn,PickedRoute);selection->AddSlot().FillWidth(1).VAlign(VAlign_Center)[ShortLabel(FString::Printf(TEXT("%d-%d  ·  %s"),G.layer+1,PickedColumn+1,*NodeLabel(PickedColumn,PickedRoute)),23,Gold)];selection->AddSlot().AutoWidth()[Button(reachable?TEXT("进入"):PickedColumn<G.column?TEXT("已完成"):TEXT("不可通行"),[this](){int c=PickedColumn,r=PickedRoute;Travel([this,c,r](){G.Enter(c,r);PickedColumn=PickedRoute=-1;FocusZoom=0;});},Gold,reachable)];}page->AddSlot().AutoHeight().Padding(130,8)[SNew(SBox).HeightOverride(60)[selection]];return page;
 }
 TSharedRef<SWidget> KeywordLabel(bool compact){
  auto button=SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder")).ContentPadding(0).OnClicked_Lambda([this](){KeywordTopic=0;KeywordOpen=true;Build();return FReply::Handled();});
  TWeakPtr<SButton> weak=button;auto font=Font(compact?13:16);
  button->SetContent(SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(T(TEXT("【蓄力】"))).Font(font).ColorAndOpacity(Gold).ShadowOffset(FVector2D(.7,0)).ShadowColorAndOpacity(Gold)]+SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(1).Visibility_Lambda([weak](){auto b=weak.Pin();return b.IsValid()&&b->IsHovered()?EVisibility::Visible:EVisibility::Hidden;})[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Gold)]]);return button;
 }
 TSharedRef<SWidget> CardBody(Card c,int damage=-1,bool compact=false,int forgeStrength=-1,int stackCount=1,int prayerStrength=-1,const Game* projected=nullptr){
  const Game& stats=projected?*projected:G;auto v=SNew(SVerticalBox);auto title=SNew(SHorizontalBox);
  title->AddSlot().AutoWidth()[Label(FString::FromInt(Game::Cost(c)),compact?16:20,Gold)];
  title->AddSlot().FillWidth(1).HAlign(HAlign_Center)[ShortLabel(CardName(c),compact?(int(c)>=4?12:17):(int(c)>=4?16:21),Ink)];v->AddSlot().AutoHeight()[title];
  v->AddSlot().FillHeight(1).Padding(0,5)[SNew(SScaleBox).Stretch(EStretch::ScaleToFill).Clipping(EWidgetClipping::ClipToBounds)[SNew(SImage).Image(CardArt(int(c)))]];
  int total=damage>=0?damage:G.SlashDamage();int bonus=FMath::Max(0,total-5);
  FString effect=c==Card::Slash?(bonus>0?(compact?FString::Printf(TEXT("造成%d（+%d）\n伤害"),total,bonus):FString::Printf(TEXT("造成%d（+%d）伤害"),total,bonus)):TEXT("造成5伤害")):c==Card::Forge?FString::Printf(TEXT("砍杀 +%d\n本场战斗"),forgeStrength>=0?forgeStrength:G.ForgeStrength()):FString::Printf(TEXT("%d 护盾\n本回合有效"),c==Card::Stand?13:6+G.guardBonus);
  if(c==Card::Fireball)effect=FString::Printf(TEXT("造成%d伤害"),stats.FireballDamage()*stackCount);
  if(c==Card::Prayer)effect=FString::Printf(TEXT("恢复%d生命"),(prayerStrength>=0?prayerStrength:G.PrayerAmount()));
  if(c==Card::Sacrifice)effect=G.sacrificeRecovery?FString::Printf(TEXT("失去%d生命\n随后恢复%d"),G.SacrificeAmount(),G.sacrificeRecovery):FString::Printf(TEXT("失去%d生命"),G.SacrificeAmount());
  if(c==Card::Mercy)effect=FString::Printf(TEXT("受击额外失血\n回合末恢复%d"),G.MercyAmount());
  if(c==Card::Mercy)v->SetToolTipText(T(TEXT("本回合每次受到攻击，在护盾抵挡后额外失去一次等量生命。回合结束恢复生命；多张悲悯只叠加回复量，不重复叠加失血。")));
  if(c==Card::Healing)effect=FString::Printf(TEXT("恢复%d生命"),6+G.guardBonus);
  if(c==Card::Overflow)effect=FString::Printf(TEXT("立即获得%d张\n火球术（弱）"),G.OverflowCount());
  if(c==Card::Stand)effect=TEXT("抵消下一次攻击\n本回合有效");
  if(c==Card::TwinSlash)effect=FString::Printf(TEXT("造成%d伤害×2\n锻造加成翻倍"),total+FMath::Max(0,total-5-G.slashBonus));
  if(c==Card::Temper)effect=FString::Printf(TEXT("%d护盾\n锻造 +%d"),6+G.guardBonus,forgeStrength>=0?forgeStrength:G.ForgeStrength());
  if(c==Card::ShieldStrike)effect=FString::Printf(TEXT("耗尽护盾\n造成%d伤害"),2+stats.shield+stats.forgeBonus);
  if(c==Card::Kindle)effect=TEXT("火球伤害 +1\n本场战斗");
  if(c==Card::Echo)effect=FString::Printf(TEXT("立即获得%d张\n火球·至多6张"),G.EchoCount());
  if(c==Card::Meteor)effect=FString::Printf(TEXT("造成%d伤害\n本轮每火球 +2"),4+2*stats.firePlayed);
  if(c==Card::FlameWard)effect=FString::Printf(TEXT("获得%d护盾\n火球加成至多8"),stats.FlameWardAmount());
  if(c==Card::Litany)effect=FString::Printf(TEXT("恢复%d生命\n回合末再恢复%d"),G.LitanyAmount()/2,G.LitanyAmount()-G.LitanyAmount()/2);
  if(c==Card::Offering)effect=FString::Printf(TEXT("失去%d生命\n回合末恢复%d"),G.OfferingLoss(),G.OfferingHeal());
  if(c==Card::Communion)effect=FString::Printf(TEXT("恢复%d生命\n不产生溢出治疗"),G.CommunionAmount());
  if(c==Card::Vigil)effect=TEXT("下次失血量\n回合末回复");
  if(c==Card::FlameWard)v->SetToolTipText(T(TEXT("获得4点基础护盾，本回合此前每打出一张火球术（弱）再增加1点，最多增加8点。祝福额外护盾另计。")));
  if(c==Card::ShieldStrike)v->SetToolTipText(T(TEXT("耗尽当前护盾，造成2 + 消耗护盾 + 本场锻造加成的伤害。")));
  if(c==Card::Communion)v->SetToolTipText(T(TEXT("恢复生命，但超出生命上限的治疗直接舍弃，不为神外之主充能。")));
  if(c==Card::Echo)v->SetToolTipText(T(TEXT("点击即消耗1点行动值，生成与出牌区最大火球牌堆张数相同的火球术（弱），最多6张。没有火球牌堆时不能使用。")));
  if(c==Card::Vigil)v->SetToolTipText(T(TEXT("本回合下一次实际失去的生命，在回合末等额恢复。包含自伤与悲悯追加失血；重复守夜不叠加。")));
  if(Game::HasKeyword(c,Keyword::Charge))v->AddSlot().AutoHeight().HAlign(HAlign_Left)[KeywordLabel(compact)];
  v->AddSlot().AutoHeight()[Label(effect,compact?(c==Card::Mercy||int(c)>=10?12:14):(c==Card::Mercy||int(c)>=10?15:17),c==Card::Slash&&bonus>0?FLinearColor(.35,.9,.46):Ink)];
  if(c==Card::Slash)v->SetToolTipText(T(FString::Printf(TEXT("基础伤害 5\n永久祝福 +%d（本次冒险保留）\n本场锻造 +%d（战后清零）\n总伤害 %d"),G.slashBonus,FMath::Max(0,total-5-G.slashBonus),total)));
  auto face=SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(CardColor(c)).Padding(2)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Night).Padding(compact?8:12)[v]];
  return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0,0,0,.65)).Padding(FMargin(0,0,4,5))[face];
 }
 TSharedRef<SWidget> Fighter(bool enemy){
  int hp=enemy?G.enemyHp:G.hp,max=enemy?G.enemyMax:G.maxHp;auto preview=G.locked?G:G.Preview();int after=enemy?preview.enemyHp:preview.hp;
  auto bar=SNew(SOverlay);bar->AddSlot()[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Night)];
  auto segment=[&](float fraction,FLinearColor color){return SNew(SHorizontalBox)+SHorizontalBox::Slot().FillWidth(FMath::Max(.0001f,fraction))[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(color)]+SHorizontalBox::Slot().FillWidth(FMath::Max(.0001f,1-fraction))[SNullWidget::NullWidget];};
  bar->AddSlot().Padding(2)[segment(float(hp)/max,enemy?FLinearColor(.7,.22,.18,.3):FLinearColor(.15,.65,.55,.3))];
  bar->AddSlot().Padding(2)[segment(float(after)/max,enemy?Red:Teal)];
  bar->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[ShortLabel(FString::Printf(TEXT("%d / %d"),hp,max),14)];
  auto v=SNew(SVerticalBox);v->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(24)[bar]];
  if(!enemy&&G.hero==Hero::Priest){auto charge=SNew(SOverlay);charge->AddSlot()[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Night)];charge->AddSlot().Padding(2)[segment(float(G.spiritCharge2)/80,FLinearColor(.42,.19,.65))];charge->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[ShortLabel(FString::Printf(TEXT("神外之主  %g / 40"),G.spiritCharge2*.5),12,Ink)];v->AddSlot().AutoHeight().Padding(0,4)[SNew(SBox).HeightOverride(23)[SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder")).ContentPadding(0).OnClicked_Lambda([this](){KeywordTopic=1;KeywordOpen=true;Build();return FReply::Handled();})[charge]]];if(G.mercyHeal>0)v->AddSlot().AutoHeight().HAlign(HAlign_Center)[ShortLabel(FString::Printf(TEXT("回合末恢复  %d"),G.mercyHeal),12,Gold)];}
 if(!enemy&&G.parry>0)v->AddSlot().AutoHeight().HAlign(HAlign_Center)[ShortLabel(TEXT("招架"),13,Gold)];if(!enemy&&G.vigil)v->AddSlot().AutoHeight().HAlign(HAlign_Center)[ShortLabel(TEXT("守夜"),13,Gold)];int shield=enemy?G.enemyShield:G.shield;if(shield)v->AddSlot().AutoHeight().HAlign(HAlign_Center)[Label(FString::Printf(TEXT("护盾 %d"),shield),14,Teal)];return v;
 }
 TSharedRef<SWidget> BattlePage(){
  auto v=SNew(SVerticalBox);auto scene=SNew(SOverlay);
  scene->AddSlot()[SNew(SScaleBox).Stretch(EStretch::ScaleToFill).Clipping(EWidgetClipping::ClipToBounds)[SNew(SImage).Image(ArtBrush(true))]];
  if(G.hero==Hero::Priest)scene->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(TAttribute<FMargin>::CreateLambda([this](){return FMargin(110-50*FocusAmount(),0,0,25);}))[SNew(SBox).WidthOverride_Lambda([this](){return FOptionalSize(320+240*FocusAmount());}).HeightOverride_Lambda([this](){return FOptionalSize(290+360*FocusAmount());})[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(SImage).Image(PriestArt(true)).ColorAndOpacity_Lambda([this](){return FLinearColor(1,1,1,.25f+G.spiritCharge2/200.f+SpiritFlash*.5f);}).Visibility(EVisibility::HitTestInvisible)]]];
  scene->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(TAttribute<FMargin>::CreateLambda([this](){return FMargin(220-100*FocusAmount(),0,0,8);}))[SNew(SBox).WidthOverride_Lambda([this](){return FOptionalSize(270*(1+.75f*FocusAmount()));}).HeightOverride_Lambda([this](){return FOptionalSize((G.hero==Hero::Priest?235:265)*(1+.75f*FocusAmount()));})[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SAssignNew(HeroSprite,SImage).Image(HeroArt(G.hero))]]];
  scene->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(TAttribute<FMargin>::CreateLambda([this](){return FMargin(0,0,220-100*FocusAmount(),8);}))[SNew(SBox).WidthOverride_Lambda([this](){return FOptionalSize(290*(1+.75f*FocusAmount()));}).HeightOverride_Lambda([this](){return FOptionalSize(265*(1+.75f*FocusAmount()));})[SAssignNew(EnemySprite,SImage).Image(ArtBrush(false,G.enemyId+1))]];
  scene->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(TAttribute<FMargin>::CreateLambda([this](){return FMargin(250,10+350*FocusAmount(),0,0);}))[SNew(SBox).WidthOverride(210)[Fighter(false)]];
  scene->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(TAttribute<FMargin>::CreateLambda([this](){return FMargin(0,10+350*FocusAmount(),260,0);}))[SNew(SBox).WidthOverride(210)[Fighter(true)]];
  for(int side=0;side<2;++side)scene->AddSlot().HAlign(side?HAlign_Right:HAlign_Left).VAlign(VAlign_Top).Padding(TAttribute<FMargin>::CreateLambda([this,side](){return side?FMargin(0,60+350*FocusAmount(),340,0):FMargin(330,60+350*FocusAmount(),0,0);}))[SNew(STextBlock).Text_Lambda([this,side](){int hit=side?EnemyHit:HeroHit;return T(BeatActive&&Impacted&&hit?FString::Printf(TEXT("-%d"),hit):TEXT(""));}).Font(Font(32)).ColorAndOpacity(Red).RenderTransform_Lambda([this](){return TOptional<FSlateRenderTransform>(FSlateRenderTransform(FVector2D(0,-FMath::Max(0.f,Clock-.32f)*55)));})];
  scene->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(TAttribute<FMargin>::CreateLambda([this](){return FMargin(330,65+350*FocusAmount(),0,0);}))[SNew(STextBlock).Text_Lambda([this](){return T(BeatActive&&Impacted&&SupportGain>0?FString::Printf(TEXT("+%d"),SupportGain):TEXT(""));}).Font(Font(34)).ColorAndOpacity(Gold).RenderTransform_Lambda([this](){return TOptional<FSlateRenderTransform>(FSlateRenderTransform(FVector2D(0,-FMath::Max(0.f,Clock-.32f)*65)));})];
  if(G.hero==Hero::Priest)scene->AddSlot()[SNew(SSpiritRay).Strength_Lambda([this](){return SpiritFlash;}).Visibility(EVisibility::HitTestInvisible)];
  scene->AddSlot()[SNew(SSpellBolt).Count(AnimPile).Progress_Lambda([this](){return G.hero==Hero::Mage&&BeatActive&&AnimActor==0&&AnimAttack?Clock/.32f:-1.f;}).Visibility(EVisibility::HitTestInvisible)];
  v->AddSlot().AutoHeight()[SNew(SBox).HeightOverride_Lambda([this](){return FOptionalSize(315+565*FocusAmount());}).Clipping(EWidgetClipping::ClipToBounds)[scene]];
  Game projected=G;projected.locked=true;if(!G.locked)projected.cursor=0;auto timeline=SNew(SHorizontalBox);int slot=0,anticipated=G.forgeBonus;bool sharpenAvailable=G.sharpenPending>0,prayerAvailable=G.sharpenPending>0;
  for(int i=0;i<int(G.timeline.size());++i){auto a=G.timeline[i];bool current=G.locked&&i==G.cursor,done=G.locked&&i<G.cursor;int playerSlot=-1;TSharedRef<SWidget> content=SNullWidget::NullWidget;
   if(a.type==Act::Player){int n=slot++,h=G.slots[n];playerSlot=n;
    if(h>=0){Card c=G.hand[h];int gain=G.forgePower+(sharpenAvailable?1:0);content=CardBody(c,5+G.slashBonus+anticipated,true,gain,G.StackCount(n),G.PrayerAmount()-(G.sharpenPending&&!prayerAvailable?6:0),&projected);if(c==Card::Prayer&&!done)prayerAvailable=false;if((c==Card::Forge||c==Card::Temper)&&!done){anticipated+=gain;sharpenAvailable=false;}
     if(G.StackCount(n)>1){auto pile=SNew(SOverlay);pile->AddSlot().Padding(6,0,0,0)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Gold*.6f)];pile->AddSlot().Padding(0,5,6,0)[content];pile->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0,36,8,0)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Night).Padding(3)[ShortLabel(FString::Printf(TEXT("×%d"),G.StackCount(n)),17,Gold)]];content=pile;}}
    else content=SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor((G.selected>=0?Gold:FLinearColor(.13,.21,.23))).Padding(2)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Night).HAlign(HAlign_Center).VAlign(VAlign_Center)[Label(TEXT("＋"),30,Muted)]];
    content=SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder")).ContentPadding(0).OnClicked_Lambda([this,n](){if(!G.locked&&!BeatActive&&!Transitioning){if(G.selected>=0){if(!G.Place(G.selected,n))Notice=TEXT("体力不足");else{Notice=TEXT("");Landing=n;LandClock=0;}}else G.Remove(n);Build();}return FReply::Handled();})[content];
   }else{auto face=SNew(SVerticalBox);face->AddSlot().AutoHeight().HAlign(HAlign_Center)[ShortLabel(a.type==Act::Attack?TEXT("袭击"):TEXT("守势"),17,Ink)];face->AddSlot().FillHeight(1).Padding(0,5)[SNew(SScaleBox).Stretch(EStretch::ScaleToFill).Clipping(EWidgetClipping::ClipToBounds)[SNew(SImage).Image(CardArt(a.type==Act::Attack?0:1)).ColorAndOpacity(FLinearColor(.85,.45,.4))]];face->AddSlot().AutoHeight().HAlign(HAlign_Center)[Label((a.hits>1?FString::Printf(TEXT("%d × %d"),a.value,a.hits):FString::FromInt(a.value)),19,Ink)];content=SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Red*.65f).Padding(2)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.08,.025,.025)).Padding(8)[face]];}
   auto card=SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(current?Gold:FLinearColor::Transparent).Padding(3)[content];card->SetRenderOpacity(done?.28f:1.f);if(playerSlot>=0&&playerSlot==Landing){LandingVisual=card;card->SetRenderTransformPivot(FVector2D(.5,.5));}
   if(i>=projected.cursor&&projected.phase==Phase::Battle)projected.Step(true);
   timeline->AddSlot().AutoWidth().Padding(6,0)[SNew(SBox).WidthOverride(132).HeightOverride(184)[card]];
  }
  v->AddSlot().AutoHeight()[Fold(SNew(SBox).HAlign(HAlign_Center).Padding(FMargin(25,14,25,4))[timeline],202)];
  auto actions=SNew(SHorizontalBox);auto energy=SNew(SHorizontalBox);int remaining=G.locked?G.energy:G.energy-G.PlannedCost();
  for(int i=0;i<3;++i)energy->AddSlot().AutoWidth().Padding(4)[SNew(SBox).WidthOverride(18).HeightOverride(18)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(i<remaining?Gold:Panel)]];
  actions->AddSlot().FillWidth(1).VAlign(VAlign_Center)[energy];
  if(!G.locked)actions->AddSlot().AutoWidth().Padding(5)[Button(TEXT("收回"),[this](){if(!BeatActive){G.ClearPlan();}},Panel)];
  actions->AddSlot().AutoWidth().Padding(5)[Button(G.locked?TEXT("快进"):TEXT("出击"),[this](){if(BeatActive&&!G.locked)return;if(G.locked){BeatActive=false;int r=G.round;while(G.phase==Phase::Battle&&G.locked&&G.round==r)G.Step();}else if(G.Lock())StartBeat();},Gold)];
  v->AddSlot().AutoHeight()[Fold(SNew(SBox).Padding(FMargin(30,0))[actions],76)];
  std::vector<int> available;for(int h=0;h<int(G.hand.size());++h)if(!G.IsAssigned(h)&&!G.IsSpent(h))available.push_back(h);
  int pages=FMath::Max(1,(int(available.size())+6)/7);HandPage=FMath::Clamp(HandPage,0,pages-1);
  if(pages>1){auto nav=SNew(SHorizontalBox);nav->AddSlot().AutoWidth()[Button(TEXT("<"),[this](){--HandPage;},Panel,HandPage>0)];nav->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(14,0)[ShortLabel(FString::Printf(TEXT("%d / %d"),HandPage+1,pages),15,Muted)];nav->AddSlot().AutoWidth()[Button(TEXT(">"),[this](){++HandPage;},Panel,HandPage+1<pages)];actions->InsertSlot(1).AutoWidth()[nav];}
  auto hand=SNew(SConstraintCanvas).Visibility_Lambda([this](){return FocusZoom>.001f?EVisibility::HitTestInvisible:EVisibility::Visible;});int count=FMath::Min(7,int(available.size())-HandPage*7),index=0;float spacing=150,start=(1320-(count?180+(count-1)*spacing:0))/2.f;
  HandVisuals.SetNum(G.hand.size());HandSlots.Init(nullptr,G.hand.size());HandLift.Init(0,G.hand.size());HandAngles.Init(0,G.hand.size());
  for(int j=HandPage*7;j<FMath::Min(int(available.size()),HandPage*7+7);++j){int h=available[j];float d=index-(count-1)/2.f;
   auto face=SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(G.selected==h?Gold:FLinearColor::Transparent).Padding(2)[CardBody(G.hand[h])];
   auto button=SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder")).ContentPadding(0).OnClicked_Lambda([this,h](){if(!G.locked&&!BeatActive&&!Transitioning){if(Game::Immediate(G.hand[h])){if(!G.UseImmediate(h))Notice=TEXT("行动值不足或缺少火球牌堆");else Notice=TEXT("");}else G.selected=G.selected==h?-1:h;Build();}return FReply::Handled();})[face];
   auto wrapper=SNew(SHandCard).Content(button).Hover([this,h](bool in){if(in&&!G.locked)Hovered=h;else if(Hovered==h)Hovered=-1;});
   wrapper->SetRenderTransformPivot(FVector2D(.5,1));HandVisuals[h]=wrapper;HandAngles[h]=d*.045f;
   hand->AddSlot().Expose(HandSlots[h]).Alignment(FVector2D::ZeroVector).Offset(FMargin(start+index*spacing,2+FMath::Abs(d)*3,180,205)).ZOrder(h)[wrapper];++index;
  }
  FadeWidgets.Add(hand);v->AddSlot().FillHeight(1)[hand];return v;
 }
 TSharedRef<SWidget> OfferCard(Card card,TFunction<void()> action,FString caption,bool enabled=true){
  auto v=SNew(SVerticalBox);v->AddSlot().AutoHeight()[SNew(SBox).WidthOverride(216).HeightOverride(305)[CardBody(card,5+G.slashBonus)]];
  v->AddSlot().AutoHeight().Padding(0,14)[Button(caption,action,enabled?Gold:Panel,enabled)];return v;
 }
 TSharedRef<SWidget> RewardPage(){
  auto v=SNew(SVerticalBox);bool bless=G.rewardType==1;
  if(G.rewardType==2){v->AddSlot().FillHeight(1).VAlign(VAlign_Center).HAlign(HAlign_Center)[Pane(SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight().Padding(0,20)[Label(TEXT("护符余辉"),34,Gold)]+SVerticalBox::Slot().AutoHeight().Padding(0,20)[Label(TEXT("已拥有全部祝福，余辉化为15金币。"),22)]+SVerticalBox::Slot().AutoHeight().Padding(0,20)[Button(TEXT("收下 · 继续前行"),[this](){Advance([this](){G.Reward(0);});},Gold)])];return v;}
  v->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,26)[ShortLabel(bless?TEXT("旅途的祝福"):TEXT("战利品"),34,Gold)];
  v->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,24)[ShortLabel(bless?TEXT("选择一项祝福"):TEXT("选择一张加入行囊"),18,Muted)];
  auto row=SNew(SHorizontalBox);for(int j=0;j<int(G.offers.size());++j){int n=G.offers[j];TSharedRef<SWidget> offer=bless?SNew(SBox).WidthOverride(280).HeightOverride(320)[Button(BlessName(n,G.hero)+TEXT("\n\n")+BlessDetail(n,G.hero),[this,j](){Advance([this,j](){G.Reward(j);});},Panel)]:OfferCard(static_cast<Card>(n),[this,j](){Advance([this,j](){G.Reward(j);});},TEXT("收入行囊"));row->AddSlot().AutoWidth().Padding(28,0)[offer];}
  v->AddSlot().AutoHeight().HAlign(HAlign_Center)[row];
  v->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,28)[Button(TEXT("保持牌组 · 继续旅途"),[this](){Advance([this](){G.Reward(int(G.offers.size()));});},Panel)];return v;
 }
 TSharedRef<SWidget> EventPage(){
  auto v=SNew(SVerticalBox);
  if(G.current==Kind::Shop){v->AddSlot().AutoHeight().Padding(18,18)[Label(TEXT("林间商队"),32,Gold)];auto row=SNew(SHorizontalBox);
   for(int j=0;j<int(G.offers.size());++j){bool sold=G.bought[j],enough=G.gold>=12;row->AddSlot().AutoWidth().Padding(18,15)[OfferCard(static_cast<Card>(G.offers[j]),[this,j](){G.Purchase(j);},sold?TEXT("已收入行囊"):enough?TEXT("购买 · 12 金币"):TEXT("金币不足 · 12"),!sold&&enough)];}
   auto potion=SNew(SVerticalBox);potion->AddSlot().AutoHeight().Padding(0,22)[ShortLabel(TEXT("旅行药水"),23,Gold)];potion->AddSlot().AutoHeight().Padding(0,18)[Label(FString::Printf(TEXT("恢复 %d 生命"),FMath::Min(12,G.maxHp-G.hp)),21)];potion->AddSlot().AutoHeight().Padding(0,18)[Label(TEXT("商队的最后一瓶补给。"),16,Muted)];potion->AddSlot().AutoHeight().Padding(0,26)[Button(G.bought[3]?TEXT("已使用"):G.hp==G.maxHp?TEXT("生命已满"):G.gold<10?TEXT("金币不足 · 10"):TEXT("饮用 · 10 金币"),[this](){G.Purchase(3);},Teal,!G.bought[3]&&G.hp<G.maxHp&&G.gold>=10)];
   row->AddSlot().FillWidth(1).Padding(25,15)[Pane(potion)];v->AddSlot().AutoHeight()[row];v->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,30)[Button(TEXT("收好行囊 · 离开"),[this](){Advance([this](){G.LeaveShop();});},Panel)];return v;
  }
  FString title,story,left,right;
  if(G.current==Kind::Rest){title=TEXT("余火未熄");story=TEXT("");left=FString::Printf(TEXT("休息 · 恢复 %d 生命"),FMath::Min(18,G.maxHp-G.hp));right=G.hero==Hero::Priest?TEXT("获得祝福：余祷"):G.hero==Hero::Mage?TEXT("获得祝福：余焰"):TEXT("获得祝福：磨刃");}
  else if(G.legacyMap||G.eventId<0){title=TEXT("旅途相逢");story=TEXT("");if(G.hero==Hero::Priest){left=TEXT("空杯誓约 · 上限-8，治疗+4");right=TEXT("血契 · 上限+10，自伤+8，回复+10");}else if(G.layer==0){left=G.hero==Hero::Mage?TEXT("研习 · 法术溢流额外获得1张火球"):TEXT("学习 · 锻造效果变为 +2");right=TEXT("捎信 · 获得8金币");}else{left=TEXT("休整 · 恢复10生命");right=G.layer==1?TEXT("酬谢 · 获得12金币"):TEXT("祈愿 · 生命上限与当前生命+4");}}
  else {const auto& event=EventData(G.eventId);title=U(event.title);story=G.eventResolved?U(G.eventResult):U(event.story);left=U(event.left);right=U(event.right);if(G.eventId==10&&!G.eventResolved){left=G.hero==Hero::Priest?TEXT("空杯誓约 · 上限-8，治疗+4"):TEXT("研习 · 获得职业传承");right=G.hero==Hero::Priest?TEXT("血契 · 上限+10，自伤+8，回复+10"):TEXT("立誓 · 获得守村誓约");}}
  auto row=SNew(SHorizontalBox);auto illustration=SNew(SOverlay);illustration->AddSlot()[SNew(SRealmArt).Enemy(-1)];illustration->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).WidthOverride(210).HeightOverride(210)[SNew(SMapDrawing).Glyph(G.current==Kind::Rest?3:1).State(2)]];
  row->AddSlot().FillWidth(1.1f).Padding(16,35)[SNew(SBox).HeightOverride(450)[illustration]];
  auto info=SNew(SVerticalBox);info->AddSlot().AutoHeight()[Label(title,36,Gold)];info->AddSlot().AutoHeight().Padding(0,24)[Label(story,22)];if(G.eventResolved){info->AddSlot().AutoHeight().Padding(0,16)[Button(G.eventFight>=0?TEXT("迎战"):TEXT("继续前行"),[this](){Advance([this](){G.ContinueEvent();});},Gold)];}else{info->AddSlot().AutoHeight().Padding(0,12)[Button(left,[this](){Advance([this](){G.EventChoice(0);});},Teal,G.CanEventChoice(0))];info->AddSlot().AutoHeight().Padding(0,12)[Button(right,[this](){Advance([this](){G.EventChoice(1);});},Gold,G.CanEventChoice(1))];}row->AddSlot().FillWidth(1).VAlign(VAlign_Center).Padding(38,20)[info];v->AddSlot().FillHeight(1)[row];return v;
 }
 TSharedRef<SWidget> HelpPage(){if(G.hero==Hero::Priest)return Pane(SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight().Padding(0,0,0,25)[Label(TEXT("老牧师 · 规则"),32,Gold)]+SVerticalBox::Slot().AutoHeight()[Label(TEXT("每轮3点行动值，祷告与悲悯消耗1点，自绝消耗0点。\n\n神外之主：实际生命损失的一半、全部溢出治疗转化为充能。充能保留半点，满40自动清空并随机分配60点伤害，仍受护盾抵挡；战后充能清零。\n\n祷告恢复生命；自绝直接失去生命，不受护盾抵挡。\n\n悲悯：本回合受到攻击后，按实际失血追加一次等额生命损失；自绝不会触发此效果。回合结束时治疗，多张悲悯叠加治疗量，不叠加追加失血。\n\n生命降到0立即败北，回合末治疗无法复活。\n\n空杯誓约降低生命上限、强化治疗；血契提高生命上限、强化自绝并提供自绝后的回复。"),21)]+SVerticalBox::Slot().AutoHeight().Padding(0,30)[Button(TEXT("返回"),[this](){if(MenuOpen)MenuRules=false;else Help=false;})]);if(G.hero==Hero::Mage)return Pane(SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight().Padding(0,0,0,25)[Label(TEXT("游戏规则"),32,Gold)]+SVerticalBox::Slot().AutoHeight()[Label(TEXT("每轮获得3点行动值，抽5张手牌。点击手牌，再点击玩家槽位安排动作；出击后按双方顺序结算。\n\n火球术（弱）：每张造成2点伤害。【蓄力】允许叠在同名牌上；首张消耗1点行动值，叠加不额外消耗。未选中手牌时点击牌堆，可整叠收回。\n\n法术溢流：点击即消耗1点行动值，立即获得3张火球术（弱），不占出牌槽。生成的牌只在本场战斗保留。\n\n治疗术：消耗1点行动值，结算时恢复6点生命，不超过生命上限。\n\n未使用和已使用手牌在回合结束后进入弃牌区。抽牌区不足5张时，取完剩余牌，再洗弃牌区补足。\n\n进入地图节点后揭晓事件，行囊可查看牌组与祝福。第三层击败恶龙通关。"),21)]+SVerticalBox::Slot().AutoHeight().Padding(0,30)[Button(TEXT("返回"),[this](){if(MenuOpen)MenuRules=false;else Help=false;})]);return Pane(SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight().Padding(0,0,0,20)[Label(TEXT("游戏规则"),32,Gold)]+SVerticalBox::Slot().AutoHeight()[Label(TEXT("1 地图：点选标记查看节点类型，进入后揭晓具体内容。沿虚线选择下一节点，可在分叉与汇合处更换路线。\n\n2 排牌：点手牌再点玩家槽。不选手牌时点击已填槽撤回，再重新安排位置。每轮3体力，可留空。\n\n3 锻造：锻造让本战所有砍杀伤害+1（铁匠技艺为+2）。先锻造，后面的砍杀立刻更强；战后清零。\n\n4 护盾：双方护盾在本回合内持续有效，受击只扣除抵挡量；剩余护盾在下一轮开始清空。敌人防御不会清除玩家护盾，多段攻击逐次扣盾。\n\n5 锁定：开始执行后不可改牌。任一方死亡立即结束；否则整手已用与未用牌全部弃掉，再重置3体力抽5张。\n\n6 抽牌：抽牌区少于5先拿完剩余，再洗弃牌区补到5；恰好5张不洗。没有保底抽牌。\n\n磨刃：使锻造提高砍杀伤害的效果 +1（可生效一次）。\n\n普通胜利回血3并给金币与可跳过的卡牌二选一；精英另给祝福。第三层击败恶龙通关。自动存档，执行中退出恢复后继续锁定。"),20)]+SVerticalBox::Slot().AutoHeight().Padding(0,20)[Button(TEXT("明白了，返回"),[this](){if(MenuOpen)MenuRules=false;else Help=false;})]);}
 TSharedRef<SWidget> BookPage(){
  auto page=SNew(SVerticalBox);auto heading=SNew(SHorizontalBox);heading->AddSlot().FillWidth(1)[Label(TEXT("行囊"),34,Gold)];heading->AddSlot().AutoWidth()[Button(TEXT("返回"),[this](){Book=false;},Panel)];page->AddSlot().AutoHeight().Padding(0,0,0,25)[heading];
  auto row=SNew(SHorizontalBox);auto deck=SNew(SVerticalBox);deck->AddSlot().AutoHeight().Padding(0,0,0,24)[Label(FString::Printf(TEXT("牌组  /  %d 张"),int(G.deck.size())),23,Gold)];auto cards=SNew(SHorizontalBox);
  for(int c=0;c<Game::CardCount;++c){Card card=static_cast<Card>(c);int count=int(std::count(G.deck.begin(),G.deck.end(),card));if(!count)continue;auto item=SNew(SVerticalBox);item->AddSlot().AutoHeight()[SNew(SBox).WidthOverride(172).HeightOverride(265)[CardBody(card,5+G.slashBonus)]];item->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,15)[ShortLabel(FString::Printf(TEXT("× %d"),count),23,Gold)];cards->AddSlot().AutoWidth().Padding(0,0,12,0)[item];}
  deck->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(340)[SNew(SScrollBox).Orientation(Orient_Horizontal)+SScrollBox::Slot()[cards]]];if(G.phase==Phase::Battle)deck->AddSlot().AutoHeight().Padding(0,30)[Label(FString::Printf(TEXT("抽牌区  %d       手牌  %d       弃牌区  %d"),int(G.draw.size()),int(G.hand.size()),int(G.discard.size())),18,Muted)];
  row->AddSlot().FillWidth(1).Padding(0,0,25,0)[Pane(deck,FLinearColor(.045,.075,.085))];auto blessings=SNew(SVerticalBox);blessings->AddSlot().AutoHeight().Padding(0,0,0,20)[Label(TEXT("祝福"),23,Gold)];auto list=SNew(SScrollBox);
  auto add=[&](FString name,FString duration,FString effect,FLinearColor color){auto tile=SNew(SVerticalBox);tile->AddSlot().AutoHeight()[Label(name,22,color)];tile->AddSlot().AutoHeight().Padding(0,7)[Label(duration,14,Muted)];tile->AddSlot().AutoHeight()[Label(effect,18)];list->AddSlot().Padding(0,0,0,12)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(color).Padding(FMargin(3,0,0,0))[Pane(tile,FLinearColor(.075,.115,.125))]];};
  for(int n=0;n<4;++n)if(G.blessings[n]&&(G.hero!=Hero::Priest||n>=2))add(BlessName(n,G.hero),TEXT("本次冒险"),BlessDetail(n,G.hero),Gold);
  if(G.sharpenPending)add(G.hero==Hero::Priest?TEXT("余祷"):G.hero==Hero::Mage?TEXT("余焰"):TEXT("磨刃"),TEXT("一次性"),G.hero==Hero::Priest?TEXT("下一张祷告的治疗量 +6（可生效一次）"):G.hero==Hero::Mage?TEXT("法术溢流获得的火球术（弱）数量 +1（可生效一次）"):TEXT("使锻造提高砍杀伤害的效果 +1（可生效一次）"),FLinearColor(.35,.9,.46));
  if(G.forgePower>1)add(G.hero==Hero::Mage?TEXT("秘法传承"):TEXT("铁匠传承"),TEXT("本次冒险"),G.hero==Hero::Mage?FString::Printf(TEXT("法术溢流获得的火球术（弱）数量 +%d"),G.forgePower-1):FString::Printf(TEXT("锻造强化效果 +%d"),G.forgePower-1),Gold);
  if(G.hero==Hero::Priest){add(TEXT("神外之主"),TEXT("初始背后灵"),TEXT("失血的50%与溢出治疗转化为充能；40充能释放60伤害。"),FLinearColor(.65,.43,.85));if(G.graceRanks)add(TEXT("空杯誓约"),FString::Printf(TEXT("%d 次强化"),G.graceRanks),TEXT("生命上限降低，祷告、连祷、圣餐与悲悯治疗提高。"),Gold);if(G.bloodRanks)add(TEXT("血契"),FString::Printf(TEXT("%d 次强化"),G.bloodRanks),FString::Printf(TEXT("自绝失去%d生命，随后恢复%d生命。"),G.SacrificeAmount(),G.sacrificeRecovery),Red);}
  if(G.hero!=Hero::Priest&&!G.blessingCount&&!G.sharpenPending&&!G.sharpenActive&&G.forgePower==1)list->AddSlot()[Label(TEXT("暂无祝福"),18,Muted)];blessings->AddSlot().FillHeight(1)[list];row->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(355)[Pane(blessings,FLinearColor(.045,.075,.085))]];page->AddSlot().FillHeight(1)[row];return page;
 }
 TSharedRef<SWidget> ConfirmPage(){return Pane(SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight().Padding(0,20)[Label(TEXT("放下这次冒险，重新开始？"),32,Gold)]+SVerticalBox::Slot().AutoHeight().Padding(0,10)[Label(TEXT("本局存档会被新局替代；不影响工程或其他文件。"),21)]+SVerticalBox::Slot().AutoHeight().Padding(0,10)[Button(TEXT("同种子重开"),[this](){Travel([this](){NewSeed=G.seed;Front=1;RoleIndex=0;Confirm=false;Notice=TEXT("");});})]+SVerticalBox::Slot().AutoHeight().Padding(0,10)[Button(TEXT("新种子开始"),[this](){Travel([this](){NewSeed=uint32(FDateTime::Now().GetTicks());Front=1;RoleIndex=0;Confirm=false;Notice=TEXT("");});})]+SVerticalBox::Slot().AutoHeight().Padding(0,10)[Button(TEXT("继续当前冒险"),[this](){Confirm=false;},Panel)]);}
 TSharedRef<SWidget> EndPage(){bool win=G.phase==Phase::Victory;return Pane(SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight().Padding(0,15)[Label(win?TEXT("恶龙倒下，村庄迎来了黎明。"):TEXT("旅途暂歇，故事可以重新开始。"),36,win?Gold:Red)]+SVerticalBox::Slot().AutoHeight().Padding(0,15)[SNew(SBox).HeightOverride(200)[SNew(SRealmArt).Enemy(4).Role(G.hero)]]+SVerticalBox::Slot().AutoHeight().Padding(0,15)[Label(FString::Printf(TEXT("%s\n击败敌人%d   最终生命%d/%d\n牌组%d张   祝福%d   种子%u"),win?TEXT("你成为了村庄的守护者。"):TEXT("试着调整防守的时点，或选择不同路线。"),G.battles,G.hp,G.maxHp,int(G.deck.size()),G.BlessingTotal(),G.seed),23)]+SVerticalBox::Slot().AutoHeight().Padding(0,15)[Button(TEXT("同种子再来一次"),[this](){Travel([this](){NewSeed=G.seed;Front=1;RoleIndex=0;});})]+SVerticalBox::Slot().AutoHeight()[Button(TEXT("新的冒险"),[this](){Travel([this](){NewSeed=uint32(FDateTime::Now().GetTicks());Front=1;RoleIndex=0;});})]+SVerticalBox::Slot().AutoHeight().Padding(0,15)[Button(TEXT("返回主页"),[this](){Travel([this](){Front=0;Help=Book=Confirm=MenuOpen=MenuRules=ExitPrompt=false;});},Panel)]);}
};
}
void AVeiledRealmsGameMode::BeginPlay(){Super::BeginPlay();if(GEngine&&GEngine->GameViewport){TSharedRef<SVeiledRealmsGame> Widget=SNew(SVeiledRealmsGame);GEngine->GameViewport->AddViewportWidgetContent(Widget,10);if(APlayerController* PC=GetWorld()->GetFirstPlayerController()){PC->bShowMouseCursor=true;FInputModeUIOnly Mode;Mode.SetWidgetToFocus(Widget);Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);PC->SetInputMode(Mode);}}}
