#include "ForgeGameMode.h"
#include "ForgeRules.h"
#include "Modules/ModuleManager.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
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
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, ForgeTheBlade, "ForgeTheBlade");
using namespace Forge;
namespace {
const FLinearColor Ink(.91,.89,.79),Muted(.52,.61,.61),Gold(.93,.65,.22),Teal(.15,.62,.57),Red(.80,.28,.22),Panel(.055,.095,.12),Night(.025,.046,.065);
FText T(const FString& s){return FText::FromString(s);}
FString U(const std::string& s){return UTF8_TO_TCHAR(s.c_str());}
FSlateFontInfo Font(int size){static TSharedPtr<const FCompositeFont> Face=MakeShared<FCompositeFont>(FName(TEXT("Regular")),FPaths::EngineContentDir()/TEXT("Slate/Fonts/DroidSansFallback.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);return FSlateFontInfo(Face,size);}
FString CardName(Card c){const TCHAR* n[]={TEXT("砍杀"),TEXT("防御"),TEXT("锻造"),TEXT("坚守")};return n[int(c)];}
FString EnemyName(int e){const TCHAR* n[]={TEXT("哥布林"),TEXT("小龙"),TEXT("暗黑法师"),TEXT("黑甲哥布林"),TEXT("恶龙·灰烬之翼")};return n[e];}
FString KindName(Kind k){const TCHAR* n[]={TEXT("战斗"),TEXT("休息"),TEXT("事件"),TEXT("精英"),TEXT("神圣祝福"),TEXT("恶龙首领"),TEXT("商店")};return n[int(k)];}
FString BlessName(int n){const TCHAR* a[]={TEXT("守村誓约"),TEXT("圣水余泽"),TEXT("坚臂祷文"),TEXT("磨刃祷文")};return a[n];}
FString BlessDetail(int n){const TCHAR* a[]={TEXT("最大生命与当前生命+8"),TEXT("每次普通/精英战胜利额外恢复3血"),TEXT("所有防御卡获得8盾，不影响坚守"),TEXT("所有砍杀额外造成1点伤害")};return a[n];}
FLinearColor CardColor(Card c){return c==Card::Slash?Red:c==Card::Forge?Gold:Teal;}
// 原创程序绘制的山峦、城堡、剑士及敌人，无外部美术。
class SForgeArt : public SLeafWidget {
public:
 SLATE_BEGIN_ARGS(SForgeArt):_Enemy(-1){} SLATE_ARGUMENT(int32,Enemy) SLATE_END_ARGS()
 void Construct(const FArguments& a){Enemy=a._Enemy;}
 virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(600,150);}
 virtual int32 OnPaint(const FPaintArgs&,const FGeometry& geo,const FSlateRect&,FSlateWindowElementList& out,int32 layer,const FWidgetStyle&,bool)const override {
  const FVector2D size=geo.GetLocalSize();const float sx=size.X/600.f,sy=size.Y/150.f;
  auto line=[&](std::initializer_list<FVector2D> points,FLinearColor c,float thick=3){TArray<FVector2D> v;for(auto p:points)v.Add(FVector2D(p.X*sx,p.Y*sy));FSlateDrawElement::MakeLines(out,layer,geo.ToPaintGeometry(),v,ESlateDrawEffect::None,c,true,thick);};
  auto box=[&](float x,float y,float w,float h,FLinearColor c){FSlateDrawElement::MakeBox(out,layer,geo.ToPaintGeometry(FVector2D(w*sx,h*sy),FSlateLayoutTransform(FVector2D(x*sx,y*sy))),FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,c);};
  box(0,0,600,150,FLinearColor(.035,.075,.10));
  line({{0,120},{70,32},{120,90},{210,20},{290,110},{370,45},{460,105},{530,28},{600,98}},FLinearColor(.09,.19,.22),9);
  line({{0,140},{110,114},{230,140},{330,118},{450,145},{600,115}},FLinearColor(.15,.28,.27),6);
  box(40,72,45,58,FLinearColor(.22,.31,.31));box(34,67,12,15,Muted);box(53,67,12,15,Muted);box(73,67,12,15,Muted);box(56,106,14,24,Night);
  line({{62,69},{62,42},{87,48},{62,55}},Gold,3);
  box(187,92,19,40,Teal);line({{180,89},{183,70},{202,67},{214,82},{207,97},{185,97},{180,89}},Ink,4);
  line({{185,81},{209,81}},Muted,4);line({{191,132},{183,144}},Ink,5);line({{203,130},{211,144}},Ink,5);
  line({{181,99},{167,104},{168,125},{180,134},{190,123},{190,105},{181,99}},Gold,4);
  line({{210,108},{245,72},{251,55},{235,65},{209,102}},Ink,3);line({{220,95},{229,105}},Gold,5);
  if(Enemy==0||Enemy==3){FLinearColor c=Enemy==0?FLinearColor(.39,.67,.30):Muted;
   line({{397,91},{384,69},{407,73},{417,62},{438,73},{460,67},{451,93},{436,103},{410,103},{397,91}},c,5);
   box(411,106,28,27,Enemy==0?FLinearColor(.40,.26,.17):Panel);box(409,82,7,5,Gold);box(436,82,7,5,Gold);
   line({{415,129},{406,144}},c,5);line({{434,129},{444,144}},c,5);line({{448,112},{477,79}},Muted,5);
  }else if(Enemy==2){line({{395,70},{424,30},{451,70},{395,70}},FLinearColor(.49,.32,.64),5);line({{408,82},{395,138},{455,138},{440,82}},FLinearColor(.49,.32,.64),7);box(418,81,6,4,Gold);box(432,81,6,4,Gold);line({{466,140},{466,57},{457,46},{466,33},{476,46},{466,57}},Gold,4);
  }else if(Enemy>=0){FLinearColor c=Enemy==4?Red:FLinearColor(.29,.66,.48);
   line({{424,105},{382,65},{370,23},{411,49},{439,86},{465,49},{508,29},{492,75},{463,110}},c,5);
   line({{417,106},{432,85},{460,88},{473,104},{485,99},{480,119},{454,131},{427,126},{409,142},{389,139},{417,106}},c,6);
   line({{451,88},{454,67},{465,84},{476,71},{476,100}},c,4);box(463,98,5,5,Gold);
   line({{426,129},{430,143},{446,143}},c,5);line({{456,130},{465,141},{482,141}},c,5);
  }return layer+1;
 }
private:int32 Enemy=-1;
};
class SForgeGame : public SCompoundWidget {
public:
 SLATE_BEGIN_ARGS(SForgeGame){}SLATE_END_ARGS()
 void Construct(const FArguments&){
  SavePath=FPaths::Combine(FPlatformProcess::UserSettingsDir(),TEXT("ForgeTheBlade/Saved/ForgeRun-v2.sav"));
  IFileManager::Get().MakeDirectory(*FPaths::GetPath(SavePath),true);
  UE_LOG(LogTemp,Display,TEXT("Forge save path: %s"),*SavePath);
  FString stored;if(FFileHelper::LoadFileToString(stored,*SavePath)){if(!G.Load(TCHAR_TO_UTF8(*stored)))Notice=TEXT("旧版或损坏存档未读取，已开始新局。");}
  uint32 Seed=0;if(FParse::Value(FCommandLine::Get(),TEXT("ForgeSeed="),Seed))G.Reset(Seed);
  FParse::Value(FCommandLine::Get(),TEXT("ForgeSmoke="),Smoke);
  if(!Smoke.IsEmpty()){
   G.Reset(20261118);
   if(Smoke==TEXT("Battle")||Smoke==TEXT("Plan")){G.Enter(0,0);if(Smoke==TEXT("Plan")){G.hand={Card::Forge,Card::Slash,Card::Guard,Card::Slash,Card::Slash};G.Place(0,0);G.Place(2,1);G.Place(1,2);}}
   else if(Smoke==TEXT("Reward")){G.phase=Phase::Reward;G.offers={0,3};}
   else if(Smoke==TEXT("Event")){G.phase=Phase::Event;G.current=Kind::Event;}
  }
  Build();UE_LOG(LogTemp,Display,TEXT("ForgeTheBlade UI initialized; seed=%u phase=%d"),G.seed,int(G.phase));
 }
 virtual bool SupportsKeyboardFocus()const override{return true;}
 virtual void Tick(const FGeometry& geo,const double time,const float dt)override{SCompoundWidget::Tick(geo,time,dt);
  if(!Smoke.IsEmpty()){SmokeClock+=dt;if(SmokeClock>2&&!Shot){Shot=true;FString dir=FPaths::GetPath(SavePath)/TEXT("Screenshots");FParse::Value(FCommandLine::Get(),TEXT("ForgeSmokeDir="),dir);IFileManager::Get().MakeDirectory(*dir,true);FScreenshotRequest::RequestScreenshot(dir/TEXT("Smoke-")+Smoke+TEXT(".png"),true,false);UE_LOG(LogTemp,Display,TEXT("Forge smoke requested screenshot: %s to %s"),*Smoke,*dir);}if(SmokeClock>4)FPlatformMisc::RequestExit(false);}
  if(G.phase==Phase::Battle&&G.locked){Clock+=dt;if(Clock>.65f){Clock=0;G.Step();Build();}}}
private:
 Game G;FString Smoke;float SmokeClock=0;bool Shot=false;float Clock=0;bool Help=false,Book=false,Confirm=false;FString Notice,SavePath;
 TSharedRef<SWidget> Label(FString s,int size=18,FLinearColor color=Ink){return SNew(STextBlock).Text(T(s)).Font(Font(size)).ColorAndOpacity(color).AutoWrapText(true);}
 TSharedRef<SWidget> Button(FString s,TFunction<void()> f,FLinearColor c=Teal,bool enabled=true){return SNew(SButton).ButtonColorAndOpacity(c).ContentPadding(FMargin(13,10)).IsEnabled(true).OnClicked_Lambda([this,f,enabled](){if(enabled)f();Build();return FReply::Handled();})[SNew(STextBlock).Text(T(s)).Font(Font(17)).ColorAndOpacity(enabled?Ink:Muted).AutoWrapText(false)];}
 TSharedRef<SWidget> Pane(TSharedRef<SWidget> content,FLinearColor color=Panel){return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(color).Padding(18)[content];}
 FString CardEffect(Card c){if(c==Card::Slash)return FString::Printf(TEXT("造成%d伤害\n基础5/锻%d/祝%d"),G.SlashDamage(),G.forgeBonus,G.slashBonus);if(c==Card::Guard)return FString::Printf(TEXT("获得%d盾\n抵挡下次敌动作"),6+G.guardBonus);if(c==Card::Stand)return TEXT("获得13盾\n抵挡下次敌动作");return FString::Printf(TEXT("本战所有砍杀\n伤害永久+%d\n战后重置"),G.forgePower);}
 void Persist(){if(!Smoke.IsEmpty())return;FString tmp=SavePath+TEXT(".tmp");if(FFileHelper::SaveStringToFile(U(G.Save()),*tmp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)){if(!IFileManager::Get().Move(*SavePath,*tmp,true,true))Notice=TEXT("存档替换失败。");}else Notice=TEXT("存档写入失败，请检查磁盘空间。");}
 void Build(){
  Persist();auto root=SNew(SVerticalBox);auto head=SNew(SHorizontalBox);
  head->AddSlot().FillWidth(1)[SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight()[Label(TEXT("锻 剑 / FORGE THE BLADE"),28,Gold)]+SVerticalBox::Slot().AutoHeight()[Label(TEXT("见习剑士 · 保卫村庄，向恶龙进发"),15,Muted)]];
  head->AddSlot().AutoWidth().Padding(5,0)[SNew(SBox).WidthOverride(155).HeightOverride(52)[Button(TEXT("牌库/祝福"),[this](){Book=!Book;Help=false;})]];
  head->AddSlot().AutoWidth().Padding(5,0)[SNew(SBox).WidthOverride(115).HeightOverride(52)[Button(TEXT("玩法"),[this](){Help=!Help;Book=false;})]];
  head->AddSlot().AutoWidth().Padding(5,0)[SNew(SBox).WidthOverride(145).HeightOverride(52)[Button(TEXT("重新开始"),[this](){Confirm=true;})]];
  head->AddSlot().AutoWidth().Padding(5,0)[SNew(SBox).WidthOverride(145).HeightOverride(52)[Button(TEXT("保存退出"),[](){FPlatformMisc::RequestExit(false);},Panel)]];
  root->AddSlot().AutoHeight().Padding(0,0,0,12)[head];
  root->AddSlot().AutoHeight().Padding(0,0,0,12)[Pane(Label(FString::Printf(TEXT("生命 %d/%d    金币 %d    牌组 %d张    祝福 %d    锻造技艺 +%d   |   第%d/3层   种子 %u"),G.hp,G.maxHp,G.gold,int(G.deck.size()),G.blessingCount,G.forgePower,G.layer+1,G.seed),17),FLinearColor(.08,.15,.17))];
  TSharedRef<SWidget> body=SNullWidget::NullWidget;
  if(Confirm)body=ConfirmPage();else if(Help)body=HelpPage();else if(Book)body=BookPage();else if(G.phase==Phase::Map)body=MapPage();else if(G.phase==Phase::Battle)body=BattlePage();else if(G.phase==Phase::Reward)body=RewardPage();else if(G.phase==Phase::Event)body=EventPage();else body=EndPage();
  root->AddSlot().FillHeight(1)[body];root->AddSlot().AutoHeight().Padding(0,10,0,0)[Label(Notice.IsEmpty()?TEXT("原创UE5 Demo v0.2 · 自动存档 · 一次排完，再看战斗 · 无回合上限"):Notice,14,Muted)];
  ChildSlot[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Night).Padding(18)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(SBox).WidthOverride(1320).HeightOverride(900)[root]]]];
 }
 FString NodeLabel(int c,int r){Kind k=G.NodeKind(c,r);FString s=KindName(k);if(k==Kind::Combat||k==Kind::Elite||k==Kind::Boss)s+=TEXT("\n")+EnemyName(G.NodeEnemy(c,r));if(k==Kind::Event)s+=G.layer==0?TEXT("\n村外铁匠"):G.layer==1?TEXT("\n迷路旅人"):TEXT("\n废旧礼拜堂");return s;}
 TSharedRef<SWidget> MapPage(){
  auto v=SNew(SVerticalBox);const TCHAR* titles[]={TEXT("I 村外小径"),TEXT("II 暮色森林"),TEXT("III 龙巢山道")};
  v->AddSlot().AutoHeight().Padding(0,0,0,8)[Label(titles[G.layer],30,Gold)];v->AddSlot().AutoHeight().Padding(0,0,0,14)[Label(TEXT("起点S → 选择首节点即承诺路线，不可切线。各支路只在共同终点T汇合。"),18,Muted)];
  v->AddSlot().AutoHeight().Padding(0,0,0,12)[SNew(SBox).HeightOverride(100)[SNew(SForgeArt).Enemy(-1)]];
  const TCHAR* names[3][3]={{TEXT("铁匠小路"),TEXT("商队旧道"),TEXT("")},{TEXT("旅人营地"),TEXT("圣坛险路"),TEXT("林间集市")},{TEXT("礼拜堂小径"),TEXT("黑甲哨道"),TEXT("")}};
  auto branches=SNew(SVerticalBox);
  for(int r=0;r<G.RouteCount();++r){auto row=SNew(SHorizontalBox);bool abandoned=G.route>=0&&G.route!=r;
   row->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(140)[Label(FString::Printf(TEXT("%s\n%d步 %s"),names[G.layer][r],G.RouteLength(r),abandoned?TEXT("已放弃"):G.route==r?TEXT("当前路线"):TEXT("可规划")),18,abandoned?Muted:Gold)]];
   for(int c=0;c<G.RouteLength(r)-1;++c){bool next=G.Reachable(c,r),visited=G.route==r&&c<G.column;FString prefix=c==G.RouteLength(r)-1?TEXT("T共同终点"):FString::Printf(TEXT("%d%c%d"),G.layer+1,'A'+r,c+1);
    FString text=prefix+TEXT("\n")+NodeLabel(c,r)+(visited?TEXT("\n已完成"):next?TEXT("\n点击前往"):TEXT(""));
    row->AddSlot().FillWidth(1).Padding(3,0)[SNew(SBox).HeightOverride(150)[Button(text,[this,c,r](){G.Enter(c,r);},next?Teal:visited?FLinearColor(.14,.23,.25):Panel,next)]];
    if(c<G.RouteLength(r)-1)row->AddSlot().AutoWidth().VAlign(VAlign_Center)[Label(TEXT("→"),20,Muted)];
   }branches->AddSlot().AutoHeight().Padding(0,0,0,12)[row];
  }
  int endRoute=G.route<0?0:G.route,endColumn=G.RouteLength(endRoute)-1;bool endReady=G.route>=0&&G.Reachable(endColumn,endRoute);
  auto graph=SNew(SHorizontalBox);graph->AddSlot().FillWidth(1)[branches];graph->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(6)[SNew(SBox).WidthOverride(185).HeightOverride(145)[Button(TEXT("T 共同终点\n\n")+NodeLabel(endColumn,endRoute)+(endReady?TEXT("\n点击前往"):TEXT("")),[this,endColumn,endRoute](){G.Enter(endColumn,endRoute);},endReady?Teal:Panel,endReady)]];
  v->AddSlot().AutoHeight()[graph];v->AddSlot().FillHeight(1)[Label(TEXT("普通胜利恢复3血并获得金币与可跳过的卡牌候选；休息恢复18血；精英额外给祝福。整层公开，先规划再行动。"),17,Muted)];return v;
 }
 TSharedRef<SWidget> BattlePage(){
  auto v=SNew(SVerticalBox);auto top=SNew(SHorizontalBox);
  top->AddSlot().FillWidth(1)[Pane(SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight()[Label(TEXT("见习剑士"),25,Teal)]+SVerticalBox::Slot().AutoHeight()[Label(FString::Printf(TEXT("生命%d/%d   护盾%d\n第%d轮   体力%d/3\n战内锻剑+%d   砍杀%d伤"),G.hp,G.maxHp,G.shield,G.round,G.energy,G.forgeBonus,G.SlashDamage()),19)])];
  top->AddSlot().FillWidth(1.7).Padding(12,0)[SNew(SBox).HeightOverride(147)[SNew(SForgeArt).Enemy(G.enemyId)]];
  top->AddSlot().FillWidth(1)[Pane(SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight()[Label(EnemyName(G.enemyId),25,Red)]+SVerticalBox::Slot().AutoHeight()[Label(FString::Printf(TEXT("生命%d/%d   护盾%d\n整轮动作已公开\n敌盾在其下次动作开始清除"),G.enemyHp,G.enemyMax,G.enemyShield),19)])];
  v->AddSlot().AutoHeight().Padding(0,0,0,12)[top];
  v->AddSlot().AutoHeight().Padding(0,0,0,8)[Label(G.locked?TEXT("正在执行：禁止改牌，按亮框从左到右结算"):TEXT("点击手牌 → 点击玩家槽。未选中牌时点已填槽撤回；选中已填牌再点槽可换位。"),17,Gold)];
  auto timeline=SNew(SHorizontalBox);int slot=0,anticipated=G.forgeBonus;
  for(int i=0;i<int(G.timeline.size());++i){auto a=G.timeline[i];FString s;FLinearColor col=Panel;bool current=G.locked&&i==G.cursor,done=G.locked&&i<G.cursor;
   if(a.type==Act::Player){int n=slot++,h=G.slots[n];s=FString::Printf(TEXT("玩家槽%d\n"),n+1);
    if(h>=0){Card c=G.hand[h];s+=CardName(c);if(c==Card::Forge){if(!done)anticipated+=G.forgePower;}else if(c==Card::Slash){if(!done)s+=FString::Printf(TEXT("\n%d伤"),5+G.slashBonus+anticipated);}else s+=FString::Printf(TEXT("\n%d盾"),c==Card::Stand?13:6+G.guardBonus);col=CardColor(c)*.5f;}else s+=TEXT("空位");
    if(done)s+=TEXT("\n已执行");else if(current)s+=TEXT("\n即将执行");
    timeline->AddSlot().FillWidth(1).Padding(3)[SNew(SBox).HeightOverride(130)[Button(s,[this,n](){if(G.selected>=0){if(!G.Place(G.selected,n))Notice=TEXT("体力不足：总费最多3，可先撤下一张牌。");else Notice=TEXT("");}else G.Remove(n);},current?Gold:col,!G.locked)]];
   }else{s=a.type==Act::Attack?FString::Printf(TEXT("敌方攻击\n%d%s"),a.value,a.hits>1?TEXT("×2"):TEXT("伤害")):FString::Printf(TEXT("敌方防御\n%d盾"),a.value);if(done)s+=TEXT("\n已执行");else if(current)s+=TEXT("\n即将执行");timeline->AddSlot().FillWidth(1).Padding(3)[Pane(Label(s,18,current?Gold:Red),FLinearColor(.15,.075,.075))];}
  }v->AddSlot().AutoHeight().Padding(0,0,0,10)[timeline];
  auto row=SNew(SHorizontalBox);
  for(int h=0;h<int(G.hand.size());++h){Card c=G.hand[h];int assigned=-1;for(int j=0;j<5;++j)if(G.slots[j]==h)assigned=j;FString sub=G.selected==h?TEXT("已选中：点击目标槽"):assigned>=0?FString::Printf(TEXT("已排入玩家槽%d"),assigned+1):TEXT("点击选择");
   if(G.locked){bool used=false;int index=0;for(int step=0;step<int(G.timeline.size());++step)if(G.timeline[step].type==Act::Player){if(index==assigned&&step<G.cursor)used=true;++index;}if(used)sub=TEXT("本轮已使用");else if(assigned<0)sub=TEXT("未使用·轮末同样弃掉");}
   FString s=FString::Printf(TEXT("%s · %d体力\n%s\n%s"),*CardName(c),Game::Cost(c),*CardEffect(c),*sub);
   row->AddSlot().FillWidth(1).Padding(4)[SNew(SBox).HeightOverride(180)[Button(s,[this,h](){G.selected=G.selected==h?-1:h;Notice=TEXT("");},G.selected==h?CardColor(c):assigned>=0?FLinearColor(.16,.24,.26):Panel,!G.locked)]];
  }v->AddSlot().AutoHeight().Padding(0,0,0,10)[row];
  auto foot=SNew(SHorizontalBox);FString status=U(G.message);
  if(!G.locked){auto p=G.Preview();status=FString::Printf(TEXT("总费%d/3 | 预计我方失去%d血，敌方失去%d血%s\n盾仅保护下次敌动作；未使用手牌轮末同样弃掉。"),G.PlannedCost(),G.hp-p.hp,G.enemyHp-p.enemyHp,p.enemyHp==0?TEXT("，可击杀"):p.hp==0?TEXT("，致命风险！"):TEXT(""));}
  foot->AddSlot().FillWidth(1)[Label(status,18)];foot->AddSlot().AutoWidth().Padding(6,0)[Button(G.locked?TEXT("快进本轮"):TEXT("开始执行"),[this](){if(G.locked){int round=G.round;while(G.phase==Phase::Battle&&G.locked&&G.round==round)G.Step();}else {G.Lock();Clock=0;}},Gold)];
  if(!G.locked)foot->AddSlot().AutoWidth()[Button(TEXT("清空排牌"),[this](){G.slots.fill(-1);G.selected=-1;},Panel)];v->AddSlot().AutoHeight()[Pane(foot)];return v;
 }
 TSharedRef<SWidget> RewardPage(){
  auto v=SNew(SVerticalBox);bool bless=G.rewardType==1;v->AddSlot().AutoHeight().Padding(0,10,0,15)[Label(bless?TEXT("神圣祝福·本局有效"):TEXT("战斗胜利·整理行装"),32,Gold)];
  v->AddSlot().AutoHeight().Padding(0,0,0,22)[Label(bless?TEXT("从未持有的祝福中选择一项，也可以跳过。"):FString::Printf(TEXT("已恢复%d血，获得%d金币。选择一张新牌，或跳过保持精简。"),3+G.healBonus,G.current==Kind::Elite?15:8),20)];
  auto row=SNew(SHorizontalBox);for(int j=0;j<int(G.offers.size());++j){int n=G.offers[j];FString s=bless?BlessName(n)+TEXT("\n\n")+BlessDetail(n):CardName(static_cast<Card>(n))+FString::Printf(TEXT("·%d体力\n\n"),Game::Cost(static_cast<Card>(n)))+CardEffect(static_cast<Card>(n));row->AddSlot().FillWidth(1).Padding(10)[SNew(SBox).HeightOverride(250)[Button(s,[this,j](){G.Reward(j);},Panel)]];}
  v->AddSlot().AutoHeight()[row];v->AddSlot().AutoHeight().Padding(10,22)[Button(TEXT("跳过并继续"),[this](){G.Reward(int(G.offers.size()));},Teal)];return v;
 }
 TSharedRef<SWidget> EventPage(){
  auto v=SNew(SVerticalBox);FString title,story,left,right;
  if(G.current==Kind::Shop){v->AddSlot().AutoHeight().Padding(0,0,0,25)[Label(TEXT("路边商队·每件商品限购一次"),30,Gold)];auto row=SNew(SHorizontalBox);
   for(int j=0;j<4;++j){FString s=j==3?TEXT("旅行药水\n\n恢复12血\n10金币"):CardName(static_cast<Card>(G.offers[j]))+TEXT("\n\n")+CardEffect(static_cast<Card>(G.offers[j]))+TEXT("\n12金币");if(G.bought[j])s+=TEXT("\n已售出");row->AddSlot().FillWidth(1).Padding(5)[SNew(SBox).HeightOverride(250)[Button(s,[this,j](){G.Purchase(j);},Panel,!G.bought[j]&&G.gold>=(j==3?10:12))]];}
   v->AddSlot().AutoHeight()[row];v->AddSlot().AutoHeight().Padding(0,25)[Button(TEXT("离开商队"),[this](){G.LeaveShop();})];return v;
  }
  if(G.current==Kind::Rest){title=TEXT("篝火旁·歇一口气");story=TEXT("你在旧营地升起篝火，擦去剑上的灰尘。村庄还在等你回家。");left=TEXT("休息：恢复18血");}
  else if(G.layer==0){title=TEXT("村外铁匠·火候与耐心");story=TEXT("老铁匠愿意传授更精湛的锻剑技艺：从现在起，本局每次锻造使所有砍杀的战内伤害+2，而不是+1。");left=TEXT("接受传授·免费");right=TEXT("告别铁匠");}
  else if(G.layer==1){title=TEXT("迷路的旅人");story=TEXT("你为旅人指明回村的路。他愿意与你分享补给，或用钱币表达谢意。");left=TEXT("分享补给：恢复10血");right=TEXT("接受酬谢：金币+12");}
  else{title=TEXT("废旧礼拜堂");story=TEXT("残破的彩窗仍透着温暖的光。你可以休整，或在圣坛前许下守村的誓言。");left=TEXT("休整：恢复10血");right=TEXT("祈愿：最大生命与当前生命+4");}
  v->AddSlot().AutoHeight().Padding(0,0,0,16)[Label(title,32,Gold)];v->AddSlot().AutoHeight().Padding(0,0,0,18)[SNew(SBox).HeightOverride(180)[SNew(SForgeArt).Enemy(-1)]];v->AddSlot().AutoHeight().Padding(0,0,0,25)[Pane(Label(story,23))];v->AddSlot().AutoHeight().Padding(0,0,0,12)[Button(left,[this](){G.EventChoice(0);})];if(!right.IsEmpty())v->AddSlot().AutoHeight()[Button(right,[this](){G.EventChoice(1);},Panel)];return v;
 }
 TSharedRef<SWidget> HelpPage(){return Pane(SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight().Padding(0,0,0,20)[Label(TEXT("先排整轮，再让剑说话"),32,Gold)]+SVerticalBox::Slot().AutoHeight()[Label(TEXT("1 地图：整层公开，点击下一节点。路线一旦选择不能跨线。\n\n2 排牌：点手牌再点玩家槽。选已填牌再点槽可以换位；不选牌点击已填槽撤回。每轮3体力，可留空。\n\n3 锻剑：锻造让本战所有砍杀伤害+1（铁匠技艺为+2）。先锻造，后面的砍杀立刻更强；战后清零。\n\n4 护盾：玩家盾只保护下次敌动作，动作结束清零；敌防御也清玩家盾。敌盾在其下次动作开始清除。喷火4×2是一次动作。\n\n5 锁定：开始执行后不可改牌。任一方死亡立即结束；否则整手已用与未用牌全部弃掉，再重置3体力抽5张。\n\n6 抽牌：抽牌区少于5先拿完剩余，再洗弃牌区补到5；恰好5张不洗。没有保底抽牌。\n\n普通胜利回血3并给金币与可跳过的卡牌二选一；精英另给祝福。第三层击败恶龙通关。自动存档，执行中退出恢复后继续锁定。"),20)]+SVerticalBox::Slot().AutoHeight().Padding(0,20)[Button(TEXT("明白了，返回冒险"),[this](){Help=false;})]);}
 TSharedRef<SWidget> BookPage(){auto v=SNew(SVerticalBox);v->AddSlot().AutoHeight().Padding(0,0,0,20)[Label(TEXT("行囊·牌组与神圣祝福"),30,Gold)];auto count=[](const std::vector<Card>& a,Card c){return int(std::count(a.begin(),a.end(),c));};for(int c=0;c<4;++c){Card card=static_cast<Card>(c);v->AddSlot().AutoHeight().Padding(0,0,0,10)[Label(FString::Printf(TEXT("%s 持有%d张   抽牌区%d   弃牌区%d   当前手牌%d"),*CardName(card),count(G.deck,card),count(G.draw,card),count(G.discard,card),count(G.hand,card)),21,CardColor(card))];}
  v->AddSlot().AutoHeight().Padding(0,18)[Label(TEXT("仅展示统计，不暴露未来牌序。初始8张：砍杀×5、防御×2、锻造×1。"),17,Muted)];for(int n=0;n<4;++n)if(G.blessings[n])v->AddSlot().AutoHeight().Padding(0,6)[Label(BlessName(n)+TEXT(" · ")+BlessDetail(n),20,Gold)];if(G.blessingCount==0)v->AddSlot().AutoHeight()[Label(TEXT("尚未获得神圣祝福。"),20,Muted)];v->AddSlot().AutoHeight().Padding(0,20)[Button(TEXT("返回冒险"),[this](){Book=false;})];return Pane(v);
 }
 TSharedRef<SWidget> ConfirmPage(){return Pane(SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight().Padding(0,20)[Label(TEXT("放下这次冒险，重新开始？"),32,Gold)]+SVerticalBox::Slot().AutoHeight().Padding(0,10)[Label(TEXT("本局存档会被新局替代；不影响工程或其他文件。"),21)]+SVerticalBox::Slot().AutoHeight().Padding(0,10)[Button(TEXT("同种子重开"),[this](){G.Reset(G.seed);Confirm=false;Notice=TEXT("");})]+SVerticalBox::Slot().AutoHeight().Padding(0,10)[Button(TEXT("新种子开始"),[this](){G.Reset(uint32(FDateTime::Now().GetTicks()));Confirm=false;Notice=TEXT("");})]+SVerticalBox::Slot().AutoHeight().Padding(0,10)[Button(TEXT("继续当前冒险"),[this](){Confirm=false;},Panel)]);}
 TSharedRef<SWidget> EndPage(){bool win=G.phase==Phase::Victory;return Pane(SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight().Padding(0,15)[Label(win?TEXT("恶龙倒下，村庄迎来了黎明。"):TEXT("剑还未折，故事可以重新开始。"),36,win?Gold:Red)]+SVerticalBox::Slot().AutoHeight().Padding(0,15)[SNew(SBox).HeightOverride(200)[SNew(SForgeArt).Enemy(4)]]+SVerticalBox::Slot().AutoHeight().Padding(0,15)[Label(FString::Printf(TEXT("%s\n击败敌人%d   最终生命%d/%d\n牌组%d张   祝福%d   种子%u"),win?TEXT("你成为了村庄的守护者。"):TEXT("试着调整防守的时点，或选择不同路线。"),G.battles,G.hp,G.maxHp,int(G.deck.size()),G.blessingCount,G.seed),23)]+SVerticalBox::Slot().AutoHeight().Padding(0,15)[Button(TEXT("同种子再来一次"),[this](){G.Reset(G.seed);})]+SVerticalBox::Slot().AutoHeight()[Button(TEXT("新的冒险"),[this](){G.Reset(uint32(FDateTime::Now().GetTicks()));})]);}
};
}
void AForgeGameMode::BeginPlay(){Super::BeginPlay();if(GEngine&&GEngine->GameViewport){TSharedRef<SForgeGame> Widget=SNew(SForgeGame);GEngine->GameViewport->AddViewportWidgetContent(Widget,10);if(APlayerController* PC=GetWorld()->GetFirstPlayerController()){PC->bShowMouseCursor=true;FInputModeUIOnly Mode;Mode.SetWidgetToFocus(Widget);Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);PC->SetInputMode(Mode);}}}
