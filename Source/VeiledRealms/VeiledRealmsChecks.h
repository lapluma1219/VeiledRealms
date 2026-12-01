#pragma once
#include "VeiledRealmsRules.h"
#include <functional>
#include "VeiledRealmsV03Checks.h"
namespace VeiledRealms {
inline void Checks(const std::function<void(const char*,bool)>& ReportCheck){
 ChecksV03(ReportCheck);
 {
 Game p;p.Reset(55,Hero::Priest);p.Enter(0,0);p.enemyHp=p.enemyMax=200;
 ReportCheck("priest starts with prayer sacrifice mercy",p.deck.size()==8&&std::count(p.deck.begin(),p.deck.end(),Card::Prayer)==4);
 p.LoseLife(3);ReportCheck("odd life loss preserves half charge",p.hp==57&&p.spiritCharge2==3);
 p.Heal(5);ReportCheck("only overhealing contributes full charge",p.hp==60&&p.spiritCharge2==7);
 p.spiritCharge2=79;p.LoseLife(1);ReportCheck("40 charge releases 60 and consumes all charge",p.spiritBursts==1&&p.spiritCharge2==0&&p.enemyHp==140);
 p.spiritCharge2=78;p.Heal(50);ReportCheck("overcap charge triggers once and discards excess",p.spiritBursts==2&&p.spiritCharge2==0&&p.enemyHp==80);
 p.shield=4;p.mercyActive=true;p.EnemyHit(7);ReportCheck("mercy doubles actual loss without recursion",p.hp==54&&p.shield==0&&p.spiritCharge2==6);
 p.LoseLife(12);ReportCheck("self loss does not trigger mercy",p.hp==42&&p.spiritCharge2==18);
 Game saved;ReportCheck("priest passive roundtrips",saved.Load(p.Save())&&saved.Save()==p.Save());
 p.hp=3;p.spiritCharge2=79;p.EnemyHit(2);ReportCheck("lethal mercy does not trigger passive or resurrect",p.hp==0&&p.spiritBursts==2);p.Heal(100);ReportCheck("dead priest cannot be healed",p.hp==0);
 Game end;end.Reset(1,Hero::Priest);end.Enter(0,0);end.hp=50;end.hand={Card::Mercy};end.timeline={{Act::Player,0},{Act::Attack,4}};end.Place(0,0);end.Lock();end.Step();Game clone;bool loaded=clone.Load(end.Save());end.Step();clone.Step();ReportCheck("mercy heals once after last attack and expires",loaded&&end.hp==60&&!end.mercyActive&&end.mercyHeal==0&&end.spiritCharge2==8&&end.Save()==clone.Save());
 Game finalHeal;finalHeal.Reset(2,Hero::Priest);finalHeal.Enter(0,0);finalHeal.enemyHp=80;finalHeal.hand={Card::Mercy};finalHeal.timeline={{Act::Player,0},{Act::Shield,0}};finalHeal.spiritCharge2=60;finalHeal.Place(0,0);auto prediction=finalHeal.Preview();finalHeal.Lock();while(finalHeal.locked&&finalHeal.round==1)finalHeal.Step();ReportCheck("end-round overheal can release spirit and matches preview",finalHeal.enemyHp==20&&prediction.enemyHp==20&&finalHeal.spiritBursts==1);
 Game fatal;fatal.Reset(4,Hero::Priest);fatal.Enter(0,0);fatal.hp=10;fatal.hand={Card::Sacrifice};fatal.timeline={{Act::Player,0}};fatal.sacrificeRecovery=50;fatal.Place(0,0);fatal.Lock();fatal.Step();ReportCheck("fatal sacrifice defeats before recovery",fatal.phase==Phase::Defeat&&fatal.hp==0);
 Game blood;blood.Reset(5,Hero::Priest);blood.PriestGrowth(1);blood.Enter(0,0);blood.hand={Card::Sacrifice};blood.timeline={{Act::Player,0},{Act::Shield,0}};blood.Place(0,0);blood.Lock();blood.Step();ReportCheck("blood path increases cap self loss and recovery",blood.maxHp==70&&blood.hp==60&&blood.SacrificeAmount()==20&&blood.spiritCharge2==20);
 Game grace;grace.Reset(6,Hero::Priest);grace.PriestGrowth(0);ReportCheck("grace path reduces cap and raises healing",grace.maxHp==52&&grace.hp==52&&grace.PrayerAmount()==16&&grace.MercyAmount()==22&&grace.spiritCharge2==0);
 for(int j=0;j<10;++j)grace.PriestGrowth(0);ReportCheck("grace maximum-health floor",grace.maxHp==20);
 grace.phase=Phase::Event;grace.current=Kind::Rest;grace.EventChoice(1);grace.StartBattle();grace.hand={Card::Prayer};grace.timeline={{Act::Player,0},{Act::Shield,0}};int boosted=grace.PrayerAmount();grace.Place(0,0);grace.Lock();grace.Step();ReportCheck("priest rest blessing consumed by one prayer",!grace.sharpenPending&&grace.PrayerAmount()==boosted-6);
 p.Reset(7,Hero::Priest);p.Enter(0,0);p.spiritCharge2=53;p.mercyActive=true;p.mercyHeal=20;p.spiritPool=5;p.StartBattle();ReportCheck("new combat clears charge and round effects",p.spiritCharge2==0&&p.spiritPool==0&&!p.mercyActive&&p.mercyHeal==0);
 int budget=60;std::mt19937 random(9);auto allocations=Game::AllocateSpirit({5,0,12,100},budget,random);int sum=0;bool capped=true;int health[]={5,0,12,100};for(int j=0;j<4;++j){sum+=allocations[j];capped=capped&&allocations[j]<=health[j];}ReportCheck("multi target allocation excludes dead and never overkills",sum==60&&budget==0&&allocations[1]==0&&capped);
 budget=60;allocations=Game::AllocateSpirit({3,7},budget,random);ReportCheck("unallocated spirit damage is retained only in round budget",budget==50&&allocations[0]==3&&allocations[1]==7);p.spiritPool=budget;p.NextRound();ReportCheck("unused spirit budget expires at round end",p.spiritPool==0);
 bool candidates=true;for(int n=0;n<20;++n){p.GenerateOffers(4,3);for(int c:p.offers)candidates=candidates&&(c>=7&&c<=9||c>=17&&c<=20);}ReportCheck("priest rewards are role specific",candidates);
 }
 {Game mage;mage.Reset(71,Hero::Mage);mage.Enter(0,0);
 ReportCheck("mage initial deck and keyword ownership",mage.deck.size()==8&&std::count(mage.deck.begin(),mage.deck.end(),Card::Fireball)==5&&Game::HasKeyword(Card::Fireball,Keyword::Charge)&&!Game::HasKeyword(Card::Slash,Keyword::Charge));
 mage.hand={Card::Overflow,Card::Fireball,Card::Fireball,Card::Healing,Card::Fireball};mage.hp=40;
 ReportCheck("overflow immediate costs one and generates three",mage.UseImmediate(0)&&mage.energy==2&&mage.hand.size()==8&&mage.IsSpent(0));
 ReportCheck("immediate card cannot be replayed or put in slot",!mage.UseImmediate(0)&&!mage.Place(0,0));
 ReportCheck("first fireball reserves one action",mage.Place(1,0)&&mage.PlannedCost()==1);
 ReportCheck("charge stacks at no additional cost",mage.Place(2,0)&&mage.Place(5,0)&&mage.StackCount(0)==3&&mage.PlannedCost()==1);
 ReportCheck("separate fireball pile pays again",mage.Place(4,1)&&mage.PlannedCost()==2&&!mage.Place(6,2));
 ReportCheck("charge still stacks with no remaining actions",mage.Place(6,0)&&mage.PlannedCost()==2);
 ReportCheck("moving pile preserves stack",mage.Place(1,3)&&mage.StackCount(3)==4&&mage.slots[0]==-1);
 mage.Remove(1);mage.Place(3,1);auto forecast=mage.Preview();
 Game restoredMage;ReportCheck("mage stacks generated cards and spent actions survive save",restoredMage.Load(mage.Save())&&restoredMage.Save()==mage.Save());
 mage.Lock();mage.Step();Game lockedMage;ReportCheck("locked mage save resumes identically",lockedMage.Load(mage.Save())&&lockedMage.Save()==mage.Save());
 int r= mage.round;while(mage.locked&&mage.round==r)mage.Step();
 ReportCheck("stacked damage and healing match preview",mage.hp==forecast.hp&&mage.enemyHp==forecast.enemyHp);
 restoredMage.ClearPlan();ReportCheck("returning stacks restores all cards but not spent energy",restoredMage.Assigned()==0&&restoredMage.energy==2&&restoredMage.IsSpent(0));
 restoredMage.energy=0;ReportCheck("first charge card cannot be free",!restoredMage.Place(1,0));
 Game many;many.Reset(9,Hero::Mage);many.Enter(0,0);many.hand.assign(1001,Card::Fireball);bool placed=true;for(int h=0;h<1001;++h)placed= many.Place(h,0)&&placed;
 Game manySave;ReportCheck("charge has no gameplay stack cap",placed&&many.StackCount(0)==1001&&many.PlannedCost()==1&&manySave.Load(many.Save())&&manySave.StackCount(0)==1001);
 many.stacks[0].push_back(0);ReportCheck("reject duplicate card inside stack",!many.ValidPlan()&&!manySave.Load(many.Save()));
 Game noCharge;noCharge.Enter(0,0);noCharge.hand={Card::Slash,Card::Slash};noCharge.Place(0,0);noCharge.Place(1,0);ReportCheck("same name without charge replaces rather than stacks",noCharge.StackCount(0)==1&&!noCharge.IsAssigned(0));
 Game blessing;blessing.Reset(8,Hero::Mage);blessing.phase=Phase::Event;blessing.current=Kind::Rest;blessing.EventChoice(1);blessing.StartBattle();blessing.hand={Card::Overflow,Card::Overflow};blessing.forgePower=2;
 ReportCheck("mage once-only blessing boosts overflow",blessing.OverflowCount()==5&&blessing.UseImmediate(0)&&blessing.hand.size()==7&&!blessing.sharpenPending);
 ReportCheck("second overflow has only permanent bonus",blessing.UseImmediate(1)&&blessing.hand.size()==11);
 blessing.StartBattle();ReportCheck("generated fireballs reset between battles",blessing.draw.size()+blessing.hand.size()==8&&blessing.deck.size()==8);
 blessing.hp=59;blessing.hand={Card::Healing};blessing.Place(0,0);ReportCheck("healing preview respects maximum health",blessing.Preview().hp<=blessing.maxHp);
 bool mageOffers=true;for(int seed=0;seed<30;++seed){Game m;m.Reset(seed,Hero::Mage);m.GenerateOffers(4,3);for(int c:m.offers)mageOffers=mageOffers&&(c>=4&&c<=6||c>=13&&c<=16);}
 ReportCheck("mage rewards and merchant only offer mage cards",mageOffers);
 }
 Game lifecycle;ReportCheck("active adventure can resume",lifecycle.CanResume());for(auto ended:{Phase::Victory,Phase::Defeat}){lifecycle.phase=ended;Game loaded;ReportCheck("terminal save cannot resume after reload",loaded.Load(lifecycle.Save())&&!loaded.CanResume());loaded.Reset(123);ReportCheck("new adventure becomes resumable only after reset",loaded.CanResume());}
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
 g.Reset(42);g.legacyMap=true;ReportCheck("two routes at first start",g.Reachable(0,0)&&g.Reachable(0,1)&&!g.Reachable(0,2));
 g.Enter(0,0);g.phase=Phase::Map;g.FinishNode();ReportCheck("shared start opens both branches",g.route==-1&&g.Reachable(1,1)&&g.Reachable(1,0));
 g.Enter(1,0);ReportCheck("route not enterable twice",!g.Enter(1,0));g.EventChoice(0);ReportCheck("blacksmith upgrade",g.forgePower==2);ReportCheck("branch choice commits route",g.Reachable(2,0)&&!g.Reachable(2,1));
 ReportCheck("reward/event no replay",!g.EventChoice(0)&&!g.Reward(0));
 int routeVariants=0;for(int a=0;a<2;++a)for(int b=0;b<2;++b)for(int c=0;c<2;++c){Game m;m.legacyMap=true;int rs[]={a,b,c},steps=0,fights=0;for(int layer=0;layer<3;++layer){m.layer=layer;int r=rs[layer];for(int z=0;z<m.RouteLength(r);++z){++steps;auto k=m.NodeKind(z,r);if(k==Kind::Combat||k==Kind::Elite||k==Kind::Boss)++fights;}}ReportCheck("route 12-15 steps 6-9 battles",steps>=12&&steps<=15&&fights>=6&&fights<=9);++routeVariants;}ReportCheck("8 full routes",routeVariants==8);
 // 护盾跨敌动作保留，回合结束清空；预览与存档遵循相同规则。
 g.Reset(5);g.StartBattle();g.locked=true;g.shield=13;g.hp=30;g.timeline={{Act::Attack,4,2},{Act::Shield,5},{Act::Attack,3},{Act::Player,0}};g.cursor=0;
 g.Step();ReportCheck("multi hit consumes only absorbed shield",g.hp==30&&g.shield==5);g.Step();ReportCheck("enemy defense preserves player shield",g.shield==5&&g.enemyShield==5);
 Game shieldResume;ReportCheck("remaining shield survives save",shieldResume.Load(g.Save())&&shieldResume.shield==5&&shieldResume.enemyShield==5);g.Step();ReportCheck("later attack consumes remaining shield",g.hp==30&&g.shield==2&&g.enemyShield==5);g.Step();ReportCheck("both shields clear on next round",g.shield==0&&g.enemyShield==0&&g.round==2);
 Game defense;defense.StartBattle();defense.hand={Card::Guard};defense.slots={{0,-1,-1,-1,-1}};defense.timeline={{Act::Player,0},{Act::Attack,4},{Act::Shield,3},{Act::Attack,4}};auto defensePreview=defense.Preview();defense.Lock();while(defense.Step()){}ReportCheck("round shield forecast matches real damage",defense.hp==58&&defense.hp==defensePreview.hp);
 g.Reset(8);g.StartBattle();g.hand={Card::TwinSlash,Card::Slash,Card::Guard};g.slots.fill(-1);ReportCheck("2 energy twin slash",g.Place(0,0)&&g.Place(1,1)&&!g.Place(2,2)&&g.PlannedCost()==3);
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
 Game shop;shop.legacyMap=true;shop.route=1;shop.column=1;shop.Enter(1,1);shop.gold=100;auto offer=shop.offers;ReportCheck("shop purchase once",shop.Purchase(0)&&shop.gold==88&&!shop.Purchase(0)&&shop.deck.size()==9);Game shopLoad;ReportCheck("shop candidates persist",shopLoad.Load(shop.Save())&&shopLoad.offers==offer&&!shopLoad.Purchase(0));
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
 for(int variant=0;variant<2;++variant){Game run(20261118);run.legacyMap=true;int turns=0;
 while(run.phase!=Phase::Victory&&run.phase!=Phase::Defeat&&turns<500&&(variant==0||run.layer==0)){
  if(run.phase==Phase::Map){int l=run.route<0?(run.layer==0?variant:0):run.route;run.Enter(run.column,l);}
  else if(run.phase==Phase::Event){if(run.current==Kind::Shop)run.LeaveShop();else run.EventChoice(run.current==Kind::Rest&&run.hp==run.maxHp?1:0);}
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
 if(variant==0)ReportCheck("seeded complete three layer victory",run.phase==Phase::Victory&&turns<500);else ReportCheck("merchant first layer playable to completion",run.layer==1&&run.phase==Phase::Map&&run.hp>0&&turns<500);}
 Game camp;camp.phase=Phase::Event;camp.current=Kind::Rest;camp.route=0;camp.column=2;camp.hp=30;camp.EventChoice(1);ReportCheck("camp sharpening trades healing for run damage",camp.hp==30&&camp.slashBonus==0&&camp.sharpenPending==1&&camp.column==3);Game campLoad;ReportCheck("camp growth survives save",campLoad.Load(camp.Save())&&campLoad.sharpenPending==1&&campLoad.slashBonus==0);camp.enemyId=1;camp.StartBattle();ReportCheck("camp damage carries into boss",camp.SlashDamage()==5&&camp.ForgeStrength()==2);auto firstIntent=camp.timeline;camp.NextRound();ReportCheck("young dragon alternates telegraphed patterns",camp.timeline[4].type==Act::Attack&&camp.timeline[4].hits==2&&firstIntent[1].value==4);
 Game activeLoad;ReportCheck("active blessing survives resume",activeLoad.Load(camp.Save())&&activeLoad.sharpenPending==1);auto campPreview=camp.Preview();ReportCheck("preview cannot consume blessing",camp.sharpenPending==1);
 camp.enemyHp=1;camp.hand={Card::Slash};camp.slots={{0,-1,-1,-1,-1}};camp.timeline={{Act::Player,0}};camp.cursor=0;camp.Lock();camp.Step();ReportCheck("unused blessing survives battle victory",camp.phase==Phase::Reward&&camp.sharpenPending==1);camp.StartBattle();ReportCheck("following battle returns to base damage",camp.SlashDamage()==5);
 Game oneUse;oneUse.sharpenPending=1;oneUse.StartBattle();oneUse.hand={Card::Forge,Card::Forge,Card::Slash};oneUse.slots={{0,1,2,-1,-1}};oneUse.timeline={{Act::Player,0},{Act::Player,0},{Act::Player,0},{Act::Attack,1}};oneUse.enemyHp=99;auto forecast=oneUse.Preview();ReportCheck("preview includes one sharpen use without consuming original",forecast.forgeBonus==3&&forecast.enemyHp==91&&oneUse.sharpenPending==1);oneUse.Lock();oneUse.Step();ReportCheck("first forge receives extra point and consumes blessing",oneUse.forgeBonus==2&&oneUse.sharpenPending==0);Game consumed;ReportCheck("consumption survives save reload",consumed.Load(oneUse.Save())&&consumed.sharpenPending==0);oneUse.Step();ReportCheck("second forge has ordinary effect",oneUse.forgeBonus==3);oneUse.NextRound();ReportCheck("forge benefit stays for battle",oneUse.SlashDamage()==8);oneUse.StartBattle();ReportCheck("used blessing does not return next battle",oneUse.SlashDamage()==5&&oneUse.ForgeStrength()==1);
 Game legacy;legacy.layer=1;legacy.column=3;legacy.route=1;legacy.slashBonus=2;std::istringstream legacyIn(legacy.Save());std::vector<std::string> tokens;std::string tok;while(legacyIn>>tok)tokens.push_back(tok);tokens.erase(tokens.begin()+60,tokens.end()-625);tokens[0]="FORGE_V2_1";tokens.erase(tokens.begin()+31,tokens.begin()+33);std::ostringstream legacyOut;for(auto& t:tokens)legacyOut<<t<<' ';Game migrated;ReportCheck("old save migrates camp and long route",migrated.Load(legacyOut.str())&&migrated.column==2&&migrated.sharpenPending==1&&migrated.slashBonus==0);
 for(int layer=0;layer<3;++layer){Game map;map.legacyMap=true;map.layer=layer;ReportCheck("all layers share two four-node paths",map.RouteCount()==2&&map.RouteLength(0)==4&&map.RouteLength(1)==4);map.Enter(0,0);map.FinishNode();ReportCheck("every shared opening allows both branches",map.Reachable(1,0)&&map.Reachable(1,1));}
 Game potion;potion.legacyMap=true;potion.column=1;potion.Enter(1,1);potion.gold=20;auto beforePotion=potion.Save();ReportCheck("full health potion cannot waste gold",!potion.Purchase(3)&&potion.Save()==beforePotion);potion.hp=55;ReportCheck("potion heals up to max and charges once",potion.Purchase(3)&&potion.hp==60&&potion.gold==10&&!potion.Purchase(3));
 Game smith;smith.legacyMap=true;smith.column=1;smith.Enter(1,0);smith.EventChoice(1);ReportCheck("smith alternative grants gold without forge upgrade",smith.gold==20&&smith.forgePower==1&&smith.column==2);
 Game resetDamage;resetDamage.slashBonus=1;resetDamage.forgeBonus=2;resetDamage.StartBattle();ReportCheck("new battle clears forge but keeps explicit run damage",resetDamage.forgeBonus==0&&resetDamage.SlashDamage()==6);resetDamage.forgePower=2;resetDamage.hand={Card::Forge,Card::Slash};resetDamage.slots={{0,1,-1,-1,-1}};auto enhanced=resetDamage.Preview();ReportCheck("planned forge bonus does not modify actual hand damage",resetDamage.SlashDamage()==6&&enhanced.forgeBonus==2);resetDamage.slashBonus=0;resetDamage.forgeBonus=4;resetDamage.StartBattle();ReportCheck("unmodified character starts every battle at five",resetDamage.SlashDamage()==5);
 Game first;first.legacyMap=true;ReportCheck("first layer has two four-node routes",first.RouteCount()==2&&first.RouteLength(0)==4&&first.RouteLength(1)==4);ReportCheck("first layer paths have distinct services and rest",first.NodeKind(1,0)==Kind::Event&&first.NodeKind(1,1)==Kind::Shop&&first.NodeKind(2,0)==Kind::Rest&&first.NodeKind(2,1)==Kind::Rest);
}
}
