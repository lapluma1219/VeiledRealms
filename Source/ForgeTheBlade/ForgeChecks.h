#pragma once
#include "ForgeRules.h"
#include <functional>
namespace Forge {
inline void Checks(const std::function<void(const char*,bool)>& ReportCheck){
 Game g(42);ReportCheck("initial deck 8",g.deck.size()==8);
 g.draw={Card::Forge};g.discard={Card::Guard,Card::Slash,Card::Slash,Card::Guard,Card::Slash};g.DrawHand();
 ReportCheck("short draw first preserves remaining card",g.hand.size()==5&&g.hand.front()==Card::Forge&&g.draw.size()==1&&g.discard.empty());
 g.draw=std::vector<Card>(5,Card::Slash);g.discard={Card::Forge};g.DrawHand();
 ReportCheck("exactly x does not shuffle",g.discard.size()==1&&g.draw.empty());
 g.draw={Card::Forge};g.discard={Card::Guard};g.DrawHand();
 ReportCheck("n less than x never duplicates",g.hand.size()==2&&g.draw.empty()&&g.discard.empty());
 g.StartBattle();g.hand={Card::Forge,Card::Slash,Card::Slash,Card::Guard,Card::Slash};g.enemyHp=100;g.enemyMax=100;
 g.timeline={{Act::Player,0},{Act::Player,0},{Act::Player,0},{Act::Player,0},{Act::Player,0}};
 ReportCheck("place forge",g.Place(0,0));ReportCheck("place slash",g.Place(1,1));ReportCheck("place third",g.Place(2,2));
 ReportCheck("energy denies fourth",!g.Place(3,3));g.Place(1,2);ReportCheck("instance moves not copies",g.slots[1]==2&&g.slots[2]==1);
 g.Lock();ReportCheck("lock denies editing",!g.Place(3,1)&&!g.Remove(0));
 auto preview=g.Preview();g.Step();ReportCheck("forge immediately increases all slash",g.SlashDamage()==6);g.Step();g.Step();
 ReportCheck("preview agrees with real",g.enemyHp==preview.enemyHp&&g.enemyHp==88);
 g.Step();g.Step();ReportCheck("all hand discarded, next round 5",g.hand.size()==5&&g.forgeBonus==1);
 g.StartBattle();ReportCheck("forge clears next battle",g.forgeBonus==0);
 g.hand={Card::Forge,Card::Slash};g.timeline={{Act::Player,0},{Act::Player,0},{Act::Attack,999}};g.slots={{0,1,-1,-1,-1}};g.forgePower=2;g.enemyHp=7;g.Lock();g.Step();int health=g.hp;g.Step();
 ReportCheck("death cancels later actions",g.phase==Phase::Reward&&g.hp==health&&!g.Step());
 g.Reset(43);g.phase=Phase::Battle;g.enemyHp=99;g.hp=1;g.locked=true;g.timeline={{Act::Attack,2},{Act::Player,0}};g.cursor=0;g.Step();ReportCheck("player death immediate",g.phase==Phase::Defeat&&g.cursor==1&&!g.Step());
 g.Reset(42);ReportCheck("two routes at first start",g.Reachable(0,0)&&g.Reachable(0,1)&&!g.Reachable(0,2));
 g.Enter(0,0);g.phase=Phase::Map;g.FinishNode();ReportCheck("no cross route after commitment",!g.Reachable(1,1)&&g.Reachable(1,0));
 g.Enter(1,0);ReportCheck("route not enterable twice",!g.Enter(1,0));g.EventChoice(0);ReportCheck("blacksmith upgrade",g.forgePower==2);
 ReportCheck("reward/event no replay",!g.EventChoice(0)&&!g.Reward(0));
 int routeVariants=0;for(int a=0;a<2;++a)for(int b=0;b<3;++b)for(int c=0;c<2;++c){Game m;int rs[]={a,b,c},steps=0,fights=0;for(int layer=0;layer<3;++layer){m.layer=layer;int r=rs[layer];for(int z=0;z<m.RouteLength(r);++z){++steps;auto k=m.NodeKind(z,r);if(k==Kind::Combat||k==Kind::Elite||k==Kind::Boss)++fights;}}ReportCheck("route 12-15 steps 6-9 battles",steps>=12&&steps<=15&&fights>=6&&fights<=9);++routeVariants;}ReportCheck("12 full routes",routeVariants==12);
 // 一次敌动作的边界，包含多段攻击。
 g.Reset(5);g.StartBattle();g.locked=true;g.shield=6;g.hp=30;g.timeline={{Act::Attack,4,2},{Act::Shield,5},{Act::Attack,1}};g.cursor=0;g.Step();ReportCheck("multi hit shield continuous then cleared",g.hp==28&&g.shield==0);g.shield=6;g.Step();ReportCheck("defend action clears player shield",g.shield==0&&g.enemyShield==5);g.Step();ReportCheck("enemy old shield cleared at next action",g.enemyShield==0);
 g.Reset(8);g.StartBattle();g.hand={Card::Stand,Card::Slash,Card::Guard};g.slots.fill(-1);ReportCheck("2 energy stand",g.Place(0,0)&&g.Place(1,1)&&!g.Place(2,2)&&g.PlannedCost()==3);
 std::string saved=g.Save();Game restored;ReportCheck("save roundtrip",restored.Load(saved)&&restored.Save()==saved);g.Lock();saved=g.Save();ReportCheck("locked save cannot edit",restored.Load(saved)&&!restored.Place(2,2));ReportCheck("bad save rejected",!restored.Load("FORGE_V2_0 broken"));
 Game a(123),b(123);a.StartBattle();b.StartBattle();ReportCheck("same seed replay",a.hand==b.hand&&a.timeline.size()==b.timeline.size()&&a.enemyHp==b.enemyHp);
 // 页面两轮算例逐动作复现。
 Game example(1);example.StartBattle();example.hp=30;example.enemyHp=18;example.hand={Card::Slash,Card::Slash,Card::Guard,Card::Forge,Card::Slash};example.slots={{3,0,1,-1,-1}};example.Lock();while(example.Step()){};
 ReportCheck("paper example round one 21/6",example.hp==21&&example.enemyHp==6&&example.forgeBonus==1);
 example.hand={Card::Guard,Card::Slash,Card::Slash,Card::Forge,Card::Slash};example.slots={{3,0,1,-1,-1}};example.Lock();while(example.Step()){};
 ReportCheck("paper example victory heal to24",example.hp==24&&example.enemyHp==0&&example.phase==Phase::Reward&&example.forgeBonus==0);
 Game saveReward;ReportCheck("reward save is valid",saveReward.Load(example.Save()));
 example.Reset(50);Game saveReset;ReportCheck("new run fully clears battle state",saveReset.Load(example.Save())&&!saveReset.locked&&saveReset.selected==-1);
 example.StartBattle();example.slots={{0,0,-1,-1,-1}};ReportCheck("lock rejects duplicate instance",!example.Lock());example.slots={{99,-1,-1,-1,-1}};ReportCheck("lock rejects invalid instance",!example.Lock());
 Game shop;shop.route=1;shop.column=1;shop.Enter(1,1);shop.gold=100;auto offer=shop.offers;ReportCheck("shop purchase once",shop.Purchase(0)&&shop.gold==88&&!shop.Purchase(0)&&shop.deck.size()==9);Game shopLoad;ReportCheck("shop candidates persist",shopLoad.Load(shop.Save())&&shopLoad.offers==offer&&!shopLoad.Purchase(0));
 Game blessing;blessing.PrepareBlessing();int chosen=blessing.offers[0];blessing.route=0;blessing.Reward(0);blessing.PrepareBlessing();ReportCheck("blessing never repeats owned",std::find(blessing.offers.begin(),blessing.offers.end(),chosen)==blessing.offers.end());
 // 确定性回放、每种卡的牌堆守恒和执行途中存档恢复。
 bool replayOk=true,conservation=true,previewOk=true;
 for(unsigned seed=1;seed<=30;++seed){Game sim(seed);sim.enemyId=int(seed%5);sim.StartBattle();sim.hp=sim.maxHp=500;
  for(int turn=0;turn<25&&sim.phase==Phase::Battle;++turn){
   for(int h=0;h<int(sim.hand.size());++h)sim.Place(h,int((seed+h*2)%5));
   auto forecast=sim.Preview();auto snapshot=sim.Save();Game loaded;replayOk=replayOk&&loaded.Load(snapshot)&&loaded.Save()==snapshot;
   sim.Lock();loaded.Lock();int hpBefore=sim.hp,enemyBefore=sim.enemyHp;
   int startingRound=sim.round;while(sim.phase==Phase::Battle&&sim.locked&&sim.round==startingRound){bool advanced=sim.Step(),replayed=loaded.Step();replayOk=replayOk&&(advanced==replayed)&&sim.Save()==loaded.Save();}
   if(sim.phase==Phase::Battle){previewOk=previewOk&&sim.hp==forecast.hp&&sim.enemyHp==forecast.enemyHp;for(int c=0;c<4;++c){Card card=static_cast<Card>(c);int total=0;for(auto* pile:{&sim.draw,&sim.discard,&sim.hand})total+=int(std::count(pile->begin(),pile->end(),card));conservation=conservation&&total==int(std::count(sim.deck.begin(),sim.deck.end(),card));}}
   else if(sim.phase==Phase::Reward)previewOk=previewOk&&forecast.enemyHp==0&&sim.hp==std::min(sim.maxHp,forecast.hp+3);
   (void)hpBefore;(void)enemyBefore;
  }
 }
 ReportCheck("30 seeds deterministic step replay and save restore",replayOk);ReportCheck("all card types conserved across shuffles",conservation);ReportCheck("30 seeds preview equals resolution",previewOk);
 // 模拟一整场局：前两层起点走事件再战斗，再祝福；第三层走战斗。
 Game run(20261118);int turns=0;
 while(run.phase!=Phase::Victory&&run.phase!=Phase::Defeat&&turns<500){
  if(run.phase==Phase::Map){int l=run.column==0?0:run.route;run.Enter(run.column,l);}
  else if(run.phase==Phase::Event){if(run.current==Kind::Shop)run.LeaveShop();else run.EventChoice(0);}
  else if(run.phase==Phase::Reward)run.Reward(run.rewardType==1?0:int(run.offers.size()));
  else if(run.phase==Phase::Battle){
   // 穷举最多三张牌的排法，选择存活优先、伤害/锻造/生命兼顾的示范策略。
   Game best=run;double score=-1e20;
   std::function<void(Game,int,int)> search=[&](Game state,int slot,int count){
    if(slot==5){auto p=state.Preview();double v=p.phase==Phase::Defeat?-1e8:(run.enemyHp-p.enemyHp)*2.5+(p.hp-run.hp)*3+(p.forgeBonus-run.forgeBonus)*6+(p.phase==Phase::Reward||p.phase==Phase::Victory?500:0);if(v>score){score=v;best=state;}return;}
    search(state,slot+1,count);if(count==3)return;
    for(int h=0;h<int(state.hand.size());++h){bool used=false;for(int x:state.slots)used=used||x==h;if(!used){Game next=state;next.Place(h,slot);search(next,slot+1,count+1);}}
   };search(run,0,0);run=best;run.Lock();while(run.Step()){}++turns;
  }
 }
 ReportCheck("seeded complete three layer victory",run.phase==Phase::Victory&&turns<500);
}
}
