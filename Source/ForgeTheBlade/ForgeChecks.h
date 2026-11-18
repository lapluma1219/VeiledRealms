#pragma once
#include "ForgeRules.h"
#include <functional>
namespace Forge {
inline void Checks(const std::function<void(const char*,bool)>& check){
 Game g(42);check("initial deck 8",g.deck.size()==8);
 g.draw={Card::Forge};g.discard={Card::Guard,Card::Slash,Card::Slash,Card::Guard,Card::Slash};g.DrawHand();
 check("short draw first preserves remaining card",g.hand.size()==5&&g.hand.front()==Card::Forge&&g.draw.size()==1&&g.discard.empty());
 g.draw=std::vector<Card>(5,Card::Slash);g.discard={Card::Forge};g.DrawHand();
 check("exactly x does not shuffle",g.discard.size()==1&&g.draw.empty());
 g.draw={Card::Forge};g.discard={Card::Guard};g.DrawHand();
 check("n less than x never duplicates",g.hand.size()==2&&g.draw.empty()&&g.discard.empty());
 g.StartBattle();g.hand={Card::Forge,Card::Slash,Card::Slash,Card::Guard,Card::Slash};g.enemyHp=100;g.enemyMax=100;
 g.timeline={{Act::Player,0},{Act::Player,0},{Act::Player,0},{Act::Player,0},{Act::Player,0}};
 check("place forge",g.Place(0,0));check("place slash",g.Place(1,1));check("place third",g.Place(2,2));
 check("energy denies fourth",!g.Place(3,3));g.Place(1,2);check("instance moves not copies",g.slots[1]==2&&g.slots[2]==1);
 g.Lock();check("lock denies editing",!g.Place(3,1)&&!g.Remove(0));
 auto preview=g.Preview();g.Step();check("forge immediately increases all slash",g.SlashDamage()==6);g.Step();g.Step();
 check("preview agrees with real",g.enemyHp==preview.enemyHp&&g.enemyHp==88);
 g.Step();g.Step();check("all hand discarded, next round 5",g.hand.size()==5&&g.forgeBonus==1);
 g.StartBattle();check("forge clears next battle",g.forgeBonus==0);
 g.hand={Card::Forge,Card::Slash};g.timeline={{Act::Player,0},{Act::Player,0},{Act::Attack,999}};g.slots={{0,1,-1,-1,-1}};g.forgePower=2;g.enemyHp=7;g.Lock();g.Step();int health=g.hp;g.Step();
 check("death cancels later actions",g.phase==Phase::Reward&&g.hp==health&&!g.Step());
 g.Reset(43);g.phase=Phase::Battle;g.enemyHp=99;g.hp=1;g.locked=true;g.timeline={{Act::Attack,2},{Act::Player,0}};g.cursor=0;g.Step();check("player death immediate",g.phase==Phase::Defeat&&g.cursor==1&&!g.Step());
 g.Reset(42);check("two routes at first start",g.Reachable(0,0)&&g.Reachable(0,1)&&!g.Reachable(0,2));
 g.Enter(0,0);g.phase=Phase::Map;g.FinishNode();check("no cross route after commitment",!g.Reachable(1,1)&&g.Reachable(1,0));
 g.Enter(1,0);check("route not enterable twice",!g.Enter(1,0));g.EventChoice(0);check("blacksmith upgrade",g.forgePower==2);
 check("reward/event no replay",!g.EventChoice(0)&&!g.Reward(0));
 int routeVariants=0;for(int a=0;a<2;++a)for(int b=0;b<3;++b)for(int c=0;c<2;++c){Game m;int rs[]={a,b,c},steps=0,fights=0;for(int layer=0;layer<3;++layer){m.layer=layer;int r=rs[layer];for(int z=0;z<m.RouteLength(r);++z){++steps;auto k=m.NodeKind(z,r);if(k==Kind::Combat||k==Kind::Elite||k==Kind::Boss)++fights;}}check("route 12-15 steps 6-9 battles",steps>=12&&steps<=15&&fights>=6&&fights<=9);++routeVariants;}check("12 full routes",routeVariants==12);
 // 一次敌动作的边界，包含多段攻击。
 g.Reset(5);g.StartBattle();g.locked=true;g.shield=6;g.hp=30;g.timeline={{Act::Attack,4,2},{Act::Shield,5},{Act::Attack,1}};g.cursor=0;g.Step();check("multi hit shield continuous then cleared",g.hp==28&&g.shield==0);g.shield=6;g.Step();check("defend action clears player shield",g.shield==0&&g.enemyShield==5);g.Step();check("enemy old shield cleared at next action",g.enemyShield==0);
 g.Reset(8);g.StartBattle();g.hand={Card::Stand,Card::Slash,Card::Guard};g.slots.fill(-1);check("2 energy stand",g.Place(0,0)&&g.Place(1,1)&&!g.Place(2,2)&&g.PlannedCost()==3);
 std::string saved=g.Save();Game restored;check("save roundtrip",restored.Load(saved)&&restored.Save()==saved);g.Lock();saved=g.Save();check("locked save cannot edit",restored.Load(saved)&&!restored.Place(2,2));check("bad save rejected",!restored.Load("FORGE_V2_0 broken"));
 Game a(123),b(123);a.StartBattle();b.StartBattle();check("same seed replay",a.hand==b.hand&&a.timeline.size()==b.timeline.size()&&a.enemyHp==b.enemyHp);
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
 check("seeded complete three layer victory",run.phase==Phase::Victory&&turns<500);
}
}
