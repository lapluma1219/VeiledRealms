#pragma once
// 与界面、引擎无关的确定性规则。预览和正式结算复用同一个 Step。
#include <algorithm>
#include <array>
#include <random>
#include <string>
#include <vector>
#include <cstdint>
#include <sstream>
#include <iomanip>
#include "VeiledRealmsEvents.h"
namespace VeiledRealms {
enum class Card { Slash, Guard, Forge, Stand, Fireball, Overflow, Healing, Prayer, Sacrifice, Mercy, TwinSlash, Temper, ShieldStrike, Kindle, Echo, Meteor, FlameWard, Litany, Offering, Communion, Vigil };
enum class Hero { Swordsman, Mage, Priest };
enum class Keyword { Charge };
enum class Phase { Map, Battle, Reward, Event, Victory, Defeat };
enum class Kind { Combat, Rest, Event, Elite, Blessing, Boss, Shop };
enum class Act { Player, Attack, Shield };
struct Action { Act type; int value; int hits=1; };
struct Node { Kind kind; int lane; };
struct Game {
 static constexpr int HandLimit=5, EnergyLimit=3;
 static constexpr int CardCount=21;
 bool legacyMap=false;
 std::array<int,7> trail{{-1,-1,-1,-1,-1,-1,-1}};
 std::vector<int> seenEvents;
 int eventId=-1,eventFight=-1,eventBounty=0;
 bool eventResolved=false;
 std::string eventResult;
 int parry=0,firePower=0,firePlayed=0,vigil=0;
 uint32_t seed=0; std::mt19937 rng;
 Phase phase=Phase::Map;
 Hero hero=Hero::Swordsman;
 std::array<std::vector<int>,5> stacks;
 std::vector<int> spent;
 int hp=60,maxHp=60,layer=0,column=0,lane=-1,round=0,enemyHp=0,enemyMax=0;
 int shield=0,enemyShield=0,forgeBonus=0,forgePower=1,slashBonus=0,startShield=0,healBonus=0;
 int gold=12,route=-1,guardBonus=0;
 int sharpenPending=0,sharpenActive=0;
 // Charge uses half-points: 80 units = 40 charge. These fields are battle-local.
 int spiritCharge2=0,spiritPool=0,spiritBursts=0,mercyHeal=0;
 bool mercyActive=false;
 int prayerBonus=0,sacrificeBonus=0,sacrificeRecovery=0,graceRanks=0,bloodRanks=0;

 std::array<bool,4> blessings{{false,false,false,false}};
 std::vector<int> offers;std::array<bool,4> bought{{false,false,false,false}};
 bool eliteCard=false;
 int selected=-1,cursor=0,energy=EnergyLimit,enemyId=0,rewardType=0,blessingCount=0,battles=0;
 bool locked=false; Kind current=Kind::Combat;
 std::vector<Card> deck,draw,discard,hand;
 std::array<int,5> slots{{-1,-1,-1,-1,-1}};
 std::vector<Action> timeline;
 std::array<std::array<Node,3>,3> nodes;
 std::vector<std::string> chronicle;
 std::string message;
 Game(uint32_t s=20261118) { Reset(s); }
 // 拒绝依赖标准库 shuffle 的实现差异，使同种子可跨编译器重放。
 void Shuffle(std::vector<Card>& a) { for(int i=int(a.size())-1;i>0;--i) std::swap(a[i],a[rng()%uint32_t(i+1)]); }
 void Reset(uint32_t s,Hero role=Hero::Swordsman) {
  spiritCharge2=spiritPool=spiritBursts=mercyHeal=prayerBonus=sacrificeBonus=sacrificeRecovery=graceRanks=bloodRanks=0;mercyActive=false;
  legacyMap=false;trail.fill(-1);seenEvents.clear();eventId=eventFight=-1;eventBounty=0;eventResolved=false;eventResult.clear();parry=firePower=firePlayed=vigil=0;
  hero=role;spent.clear();for(auto& stack:stacks)stack.clear();
  seed=s; rng.seed(s); phase=Phase::Map;hp=maxHp=60;layer=column=0;lane=-1;
  sharpenPending=sharpenActive=0;forgePower=1;slashBonus=startShield=healBonus=blessingCount=battles=guardBonus=0;gold=12;route=-1;blessings.fill(false);offers.clear();
  locked=false;selected=-1;cursor=0;energy=EnergyLimit;round=0;shield=enemyShield=forgeBonus=enemyHp=enemyMax=0;eliteCard=false;current=Kind::Combat;slots.fill(-1);timeline.clear();bought.fill(false);
  deck={Card::Slash,Card::Slash,Card::Slash,Card::Slash,Card::Slash,Card::Guard,Card::Guard,Card::Forge};
  if(hero==Hero::Mage)deck={Card::Fireball,Card::Fireball,Card::Fireball,Card::Fireball,Card::Fireball,Card::Healing,Card::Healing,Card::Overflow};
  if(hero==Hero::Priest)deck={Card::Prayer,Card::Prayer,Card::Prayer,Card::Prayer,Card::Sacrifice,Card::Sacrifice,Card::Mercy,Card::Mercy};
  draw.clear();discard.clear();hand.clear();chronicle.clear();message=""; GenerateMap();
 }
 int BlessingTotal()const{return hero==Hero::Priest?1+(graceRanks>0)+(bloodRanks>0)+int(blessings[2])+int(blessings[3])+(sharpenPending>0):blessingCount+(sharpenPending||sharpenActive?1:0)+(forgePower>1?1:0);}
 bool CanResume() const{return phase!=Phase::Victory&&phase!=Phase::Defeat;}
 int RouteCount() const{return legacyMap?2:3;}
 int RouteLength(int =0)const{return legacyMap?4:7;}
 int Width(int c)const{if(c<0||c>=RouteLength())return 0;if(legacyMap)return (c==0||c==3)?1:2;const int widths[]={1,2,3,2,3,2,1};return widths[c];}
 static uint32_t Mix(uint32_t x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;return x^(x>>16);}
 uint32_t MapRandom(int c,int r)const{return Mix(seed^uint32_t((layer+1)*7919+c*137+r*971));}
 void GenerateMap(){trail.fill(-1);}
 bool Connected(int c,int from,int to)const{
  if(c<0||c>=RouteLength()-1||from<0||from>=Width(c)||to<0||to>=Width(c+1))return false;
  if(Width(c)==1||Width(c+1)==1)return true;
  if(legacyMap)return from==to;
  return Width(c)==2?(from==0?to<=1:to>=1):(from==0?to==0:from==2?to==1:true);
 }
 bool Potential(int c,int r)const{
  if(c<column||r<0||r>=Width(c))return false;
  std::vector<int> frontier;if(column==0)frontier={0};else for(int j=0;j<Width(column);++j)if(Connected(column-1,route<0?0:route,j))frontier.push_back(j);
  for(int k=column;k<c;++k){std::vector<int> next;for(int j=0;j<Width(k+1);++j)for(int n:frontier)if(Connected(k,n,j)){next.push_back(j);break;}frontier=next;}
  return std::find(frontier.begin(),frontier.end(),r)!=frontier.end();
 }
 Kind NodeKind(int c,int r) const {
  if(c==RouteLength()-1)return layer==2?Kind::Boss:layer==1?Kind::Elite:Kind::Combat;
  if(c==0)return Kind::Combat;
  if(legacyMap){if(c==2)return Kind::Rest;return r==0?Kind::Event:layer==1?Kind::Blessing:Kind::Shop;}
  auto random=MapRandom(c,r);
  if(c==1)return Kind::Event;
  if(c==2)return r==1?Kind::Shop:Kind::Combat;
  if(c==3)return random%4==0?Kind::Blessing:Kind::Event;
  if(c==4)return r==1?Kind::Event:r==0?Kind::Elite:Kind::Combat;
  return r==0?Kind::Rest:(random%2?Kind::Shop:Kind::Rest);
 }
 int NodeEnemy(int c,int r)const {
  if(c==RouteLength()-1)return layer==2?4:layer==1?3:1;
  if(NodeKind(c,r)==Kind::Elite)return 3;
  if(c==0&&layer==0)return 0;
  return int(MapRandom(c,r)%uint32_t(layer==0?2:3));
 }
 bool Reachable(int c,int r)const {
  if(legacyMap)return phase==Phase::Map&&r>=0&&r<2&&c==column&&(c==0||c==3||route<0||r==route);
  return phase==Phase::Map&&c==column&&Potential(c,r);
 }
 void PickEvent(){std::vector<int> candidates;for(int n=0;n<EventCount;++n)if((EventData(n).floor<0||EventData(n).floor==layer)&&std::find(seenEvents.begin(),seenEvents.end(),n)==seenEvents.end())candidates.push_back(n);if(candidates.empty())candidates={0};eventId=candidates[rng()%candidates.size()];seenEvents.push_back(eventId);}
 bool Enter(int c,int r) {
  if(!Reachable(c,r))return false;
  route=legacyMap&&c==0?-1:r;lane=r;trail[c]=Width(c)==1?0:r;current=NodeKind(c,r);enemyId=NodeEnemy(c,r);bought.fill(false);
  eventId=eventFight=-1;eventBounty=0;eventResolved=false;eventResult.clear();
  if(current==Kind::Combat||current==Kind::Elite||current==Kind::Boss) StartBattle();
  else if(current==Kind::Blessing) PrepareBlessing();
  else {phase=Phase::Event;if(current==Kind::Shop) GenerateOffers(4,3);else if(current==Kind::Event)PickEvent();}
  return true;
 }
 void FinishNode() {
  if(legacyMap&&column==0)route=-1;
  ++column;message="";
  if(column==RouteLength()){++layer;column=0;lane=-1;route=-1;if(layer>=3){layer=2;phase=Phase::Victory;return;}GenerateMap();}
  phase=Phase::Map;
 }
 int PrayerAmount()const{return 8+prayerBonus+guardBonus+(sharpenPending?6:0);}
 int SacrificeAmount()const{return 20+sacrificeBonus;}
 int LitanyAmount()const{return 8+prayerBonus+guardBonus;}
 int OfferingLoss()const{return 8+sacrificeBonus/2;}
 int OfferingHeal()const{return 4+sacrificeRecovery/2;}
 int CommunionAmount()const{return 20+prayerBonus+guardBonus;}
 int FlameWardAmount()const{return std::min(12,4+firePlayed)+guardBonus;}
 int MercyAmount()const{return 14+prayerBonus+guardBonus;}
 // Allocate a finite budget over living targets, never above a target's current HP.
 // Leftover damage remains in budget until round end, for future summons/targets.
 static std::vector<int> AllocateSpirit(const std::vector<int>& health,int& budget,std::mt19937& random){
  std::vector<int> result(health.size(),0),available;
  for(int n=0;n<int(health.size());++n)if(health[n]>0)available.push_back(n);
  while(budget>0&&!available.empty()){
   int pick=available.size()==1?0:int(random()%available.size()),target=available[pick];
   ++result[target];--budget;if(result[target]>=health[target])available.erase(available.begin()+pick);
  }
  return result;
 }
 void FlushSpirit(){
  if(hero!=Hero::Priest||phase!=Phase::Battle||hp<=0||spiritPool<=0)return;
  auto allocations=AllocateSpirit({enemyHp},spiritPool,rng);
  Hit(allocations[0],enemyHp,enemyShield);
 }
 void ChargeSpirit(int halfPoints){
  if(hero!=Hero::Priest||phase!=Phase::Battle||hp<=0||enemyHp<=0)return;
  spiritCharge2=std::min(80,spiritCharge2+std::max(0,halfPoints));
  if(spiritCharge2==80){spiritCharge2=0;spiritPool+=60;++spiritBursts;FlushSpirit();}
 }
 void Heal(int n){if(hp<=0||n<=0)return;int restored=std::min(n,maxHp-hp);hp+=restored;ChargeSpirit((n-restored)*2);}
 int LoseLife(int n){int lost=std::min(hp,std::max(0,n));hp-=lost;if(vigil&&lost>0){mercyHeal+=lost;vigil=0;}ChargeSpirit(lost);return lost;}
 void EnemyHit(int amount){
  int absorbed=std::min(shield,amount);shield-=absorbed;
  int loss=std::min(hp,amount-absorbed);
  // Both losses are one hit transaction; lethal damage wins over the passive.
  int extra=mercyActive?std::min(hp-loss,loss):0;LoseLife(loss+extra);
 }
 void PriestGrowth(int path){
  if(path==0){int reduction=std::min(8,std::max(0,maxHp-20));maxHp-=reduction;hp=std::min(hp,maxHp);prayerBonus+=4;++graceRanks;}
  else{maxHp+=10;Heal(10);sacrificeBonus+=8;sacrificeRecovery+=10;++bloodRanks;}
 }

 void GrantBlessing(int item){if(blessings[item]){gold+=10;return;}blessings[item]=true;++blessingCount;if(hero==Hero::Priest){if(item<2)PriestGrowth(item);else if(item==2)prayerBonus+=3;else sacrificeRecovery+=6;}else if(item==0){maxHp+=8;Heal(8);}else if(item==1)healBonus=3;else if(item==2)guardBonus=2;else slashBonus=1;}
 void RandomBlessing(){std::vector<int> choices;for(int j=0;j<4;++j)if(!blessings[j])choices.push_back(j);if(choices.empty())gold+=15;else GrantBlessing(choices[rng()%choices.size()]);}
 void CoreGift(){if(hero==Hero::Priest)PriestGrowth(0);else ++forgePower;}
 Card BasicCard()const{return hero==Hero::Swordsman?Card::Slash:hero==Hero::Mage?Card::Fireball:Card::Prayer;}
 void RemoveBasic(){auto it=std::find(deck.begin(),deck.end(),BasicCard());if(it!=deck.end()&&deck.size()>5)deck.erase(it);}
 std::vector<int> CardPool()const{if(hero==Hero::Swordsman)return {0,1,2,3,10,11,12};if(hero==Hero::Mage)return {4,5,6,13,14,15,16};return {7,8,9,17,18,19,20};}
 static bool Immediate(Card c){return c==Card::Overflow||c==Card::Echo;}
 bool CanEventChoice(int choice)const{
  if(phase!=Phase::Event||eventResolved||choice<0||choice>1||current==Kind::Shop)return false;
  if(current==Kind::Rest)return choice==1||hp<maxHp;
  if(eventId<0)return true;
  if(choice==0&&(eventId==3||eventId==14))return gold>=12;
  if(choice==0&&eventId==9)return gold>=8;
  if(choice==0&&eventId==22)return gold>=20;
  return true;
 }
 bool EventChoice(int choice) {
  if(!CanEventChoice(choice))return false;
  if(current==Kind::Rest){if(choice==0)Heal(18);else sharpenPending=1;FinishNode();return true;}
  if(legacyMap||eventId<0){if(hero==Hero::Priest)PriestGrowth(choice);else if(layer==0){if(choice==0)forgePower=std::max(2,forgePower);else gold+=8;}else if(choice==0)Heal(10);else if(layer==1)gold+=12;else {maxHp+=4;Heal(4);}FinishNode();return true;}
  eventResolved=true;
  auto card=[&](){auto pool=CardPool();deck.push_back(Card(pool[rng()%pool.size()]));};
  auto fight=[&](int foe,int bounty){eventFight=foe;eventBounty=bounty;};
  switch(eventId){
   case 0:if(choice==0){RandomBlessing();eventResult="老人留下了一枚护符，转身消失在岔路。获得随机祝福；祝福齐全时改为15金币。";}else{CoreGift();eventResult="你记住了他演示的技艺。获得职业传承祝福，可在行囊查看。";}break;
   case 1:if(choice==0){fight(2,24);eventResult="锁链落地，笼中的身影却化为暗影。击败伏击者可获得24金币、卡牌与祝福。";}else eventResult="你绕过铁笼，身后的求救声渐渐远去。";break;
   case 2:if(choice==0){if(rng()%3){Heal(24);eventResult="泉水温热。恢复24生命。";}else{LoseLife(9);eventResult="水中浮起苦涩的黑沫。失去9生命。";}}else{gold+=5;eventResult="你在井沿找到5枚旧币。";}break;
   case 3:if(choice==0){gold-=12;card();card();eventResult="包裹里有两张保存完好的手牌。失去12金币，获得两张随机职业牌。";}else eventResult="你把包裹留给了下一位旅人。";break;
   case 4:if(choice==0){LoseLife(10);RandomBlessing();eventResult="荆棘刺入掌心，祭坛亮起微光。失去10生命，获得随机祝福。";}else{Heal(6);eventResult="你在祭坛旁歇了一会儿。恢复6生命。";}break;
   case 5:if(choice==0){RemoveBasic();eventResult="一页旧日的招式随风而去。移除一张初始基础牌（牌组至少保留5张）。";}else{deck.push_back(BasicCard());deck.push_back(BasicCard());eventResult="镜中映出熟悉的动作。获得两张基础牌。";}break;
   case 6:if(choice==0){if(rng()%2){gold+=30;eventResult="桥下的旧箱里躺着30金币。";}else{LoseLife(8);gold+=10;eventResult="绳索断裂。失去8生命，仍抓住了10金币。";}}else eventResult="你从浅滩绕行，平安抵达对岸。";break;
   case 7:if(choice==0){Heal(30);eventResult="香味并非幻觉。恢复30生命。";}else{sharpenPending=1;eventResult="你带走了一份温热的点心。获得一次性职业祝福。";}break;
   case 8:if(choice==0){fight(layer==0?0:3,30);eventResult="你接下悬赏。战胜目标后获得30金币、卡牌与祝福。";}else{gold+=3;eventResult="你替信使捎了一段路，获得3金币。";}break;
   case 9:if(choice==0){gold-=8;if(rng()%4==0){RandomBlessing();gold+=35;eventResult="所有骰子都朝向了你。获得随机祝福与35金币。";}else eventResult="骰子停在陌生的符号上。失去8金币。";}else eventResult="你没有落座。";break;
   case 10:if(hero==Hero::Priest){PriestGrowth(choice);eventResult=choice==0?"获得空杯誓约：生命上限-8，治疗+4。":"获得血契：生命上限+10，自绝失血+8，随后回复+10。";}else if(choice==0){CoreGift();eventResult="你解读了碑上的技艺。获得职业传承祝福。";}else{GrantBlessing(0);eventResult="你在石碑前立下誓言。获得守村誓约；已拥有则获得10金币。";}break;
   case 11:if(choice==0){card();eventResult="纸页在掌中重新拼合。获得一张随机职业牌。";}else{RemoveBasic();Heal(8);eventResult="你放下了一个旧习惯。移除一张基础牌，恢复8生命。";}break;
   case 12:if(choice==0){deck.push_back(hero==Hero::Swordsman?Card::Temper:hero==Hero::Mage?Card::Kindle:Card::Litany);eventResult="小徒弟把练习所得赠给了你。获得一张职业进阶牌。";}else{gold+=16;eventResult="你帮忙搬完货物，获得16金币。";}break;
   case 13:if(choice==0){LoseLife(6);gold+=22;eventResult="蜂群追了你半条小径。失去6生命，卖出蜂蜜获得22金币。";}else{Heal(8);eventResult="你摘下树旁的浆果。恢复8生命。";}break;
   case 14:if(choice==0){gold-=12;CoreGift();eventResult="旅人把毕生心得写在纸上。失去12金币，获得职业传承祝福。";}else eventResult="你向旅人道别。";break;
   case 15:if(choice==0){fight(1,20);eventResult="你深入了巢穴。击败幼龙后获得20金币、卡牌与祝福。";}else{gold+=6;eventResult="你拾起巢外的6枚钱币。";}break;
   case 16:if(choice==0){if(rng()%2){RandomBlessing();eventResult="树后的身影赠予你一个祝福。";}else{fight(2,35);eventResult="呼声引来了林中猎手。胜利后获得35金币、卡牌与祝福。";}}else eventResult="你捂住耳朵，走出了雾气。";break;
   case 17:if(choice==0){LoseLife(12);CoreGift();eventResult="灵光穿过血肉。失去12生命，获得职业传承祝福。";}else{Heal(20);eventResult="你取走了清澈的那一瓶。恢复20生命。";}break;
   case 18:if(choice==0){RemoveBasic();RemoveBasic();eventResult="你把两段旧习惯留在了树洞。移除至多两张基础牌。";}else{card();card();eventResult="树洞吐出了两张随机职业牌。";}break;
   case 19:if(choice==0){fight(3,40);eventResult="冠冕的主人从泥土中站起。击败它可获得40金币、卡牌与祝福。";}else{sharpenPending=1;eventResult="你收起一片微亮的叶子。获得一次性职业祝福。";}break;
   case 20:if(choice==0){LoseLife(16);RandomBlessing();RandomBlessing();eventResult="灰烬灼伤了双手。失去16生命，获得两个随机祝福。";}else{Heal(24);eventResult="你在背风处饮尽水囊。恢复24生命。";}break;
   case 21:if(choice==0){fight(3,50);eventResult="守门人拔出残剑。击败他可获得50金币、卡牌与祝福。";}else{gold+=12;eventResult="你收起散落的12金币，离开了回廊。";}break;
   case 22:if(choice==0){gold-=20;Heal(maxHp);CoreGift();eventResult="最后一炉火仍然温暖。失去20金币，恢复全部生命，获得职业传承祝福。";}else{Heal(10);eventResult="店主递给你一碗热汤。恢复10生命。";}break;
   case 23:if(choice==0){LoseLife(std::min(20,std::max(0,hp-1)));CoreGift();RandomBlessing();eventResult="你将血留在断崖。失去至多20生命（保留1），获得职业传承与随机祝福。";}else{gold+=25;eventResult="你收起前人遗落的钱袋。获得25金币。";}break;
  }
  if(hp<=0){phase=Phase::Defeat;eventFight=-1;}
  return true;
 }
 bool ContinueEvent(){if(phase!=Phase::Event||!eventResolved)return false;if(eventFight>=0){enemyId=eventFight;eventFight=-1;current=Kind::Elite;StartBattle();}else FinishNode();return true;}
 void GenerateOffers(int,int count){offers.clear();auto options=CardPool();for(int j=0;j<count&&!options.empty();++j){int n=int(rng()%options.size());offers.push_back(options[n]);options.erase(options.begin()+n);}}
 void PrepareBlessing(){phase=Phase::Reward;rewardType=1;offers.clear();std::vector<int> options;for(int i=0;i<4;++i)if(!blessings[i])options.push_back(i);while(!options.empty()&&offers.size()<2){int n=int(rng()%options.size());offers.push_back(options[n]);options.erase(options.begin()+n);}if(offers.empty()){rewardType=2;offers={0};}}
 bool Reward(int choice) {
  if(phase!=Phase::Reward || choice<0||choice>int(offers.size()))return false;
  if(choice<int(offers.size())){
   int item=offers[choice];
   if(rewardType==0)deck.push_back(static_cast<Card>(item));
   else if(rewardType==2)gold+=15;else GrantBlessing(item);
  }
  if(eliteCard){eliteCard=false;PrepareBlessing();}else FinishNode();return true;
 }
 bool Purchase(int item){
  if(phase!=Phase::Event||current!=Kind::Shop||item<0||item>3||bought[item])return false;
  int cost=item==3?10:12;if(gold<cost||(item==3&&hp>=maxHp))return false;
  if(item==3)Heal(12);else {if(item>=int(offers.size()))return false;deck.push_back(static_cast<Card>(offers[item]));}
  bought[item]=true;gold-=cost;return true;
 }
 bool LeaveShop(){if(phase!=Phase::Event||current!=Kind::Shop)return false;FinishNode();return true;}
 void DrawHand() {
  // 仅在抽牌区严格小于 x 时洗弃牌，剩余旧牌先入手，手牌绝不参与洗牌。
  hand.clear();
  if(draw.size()<HandLimit){
   while(!draw.empty()){hand.push_back(draw.back());draw.pop_back();}
   draw=discard;discard.clear();Shuffle(draw);
  }
  while(hand.size()<HandLimit&&!draw.empty()){hand.push_back(draw.back());draw.pop_back();}
 }
 void StartBattle() {
  phase=Phase::Battle;parry=firePower=firePlayed=vigil=0;spiritCharge2=spiritPool=spiritBursts=mercyHeal=0;mercyActive=false;
  const int healths[]={18,26,24,36,65};enemyMax=healths[enemyId]+(legacyMap?0:layer*4+(column>0?column*2:0));
  enemyHp=enemyMax;forgeBonus=0;round=0;draw=deck;discard.clear();hand.clear();Shuffle(draw);NextRound();
 }
 void NextRound() {
  mercyActive=false;mercyHeal=0;spiritPool=0;parry=firePlayed=vigil=0;
  ++round;shield=startShield;enemyShield=0;energy=EnergyLimit;cursor=0;locked=false;selected=-1;
  ClearPlan();spent.clear();DrawHand();timeline.clear();
  auto P=[&](int n){for(int i=0;i<n;++i)timeline.push_back({Act::Player,0});};
  auto A=[&](int n,int hits=1){timeline.push_back({Act::Attack,n,hits});};
  auto D=[&](int n){timeline.push_back({Act::Shield,n});};
  if(enemyId==0){P(2);A(4);P(3);A(5);}
  if(enemyId==1){if(round%2==1){P(1);A(4);P(2);D(4);P(2);A(7);}else{P(2);D(3);P(1);A(3,2);P(2);A(5);}}
  if(enemyId==2){P(2);D(3);P(1);A(6);P(2);A(6);}
  if(enemyId==3){P(2);A(7);P(1);D(6);P(2);A(9);}
  if(enemyId==4){P(2);A(7);P(1);D(6);P(2);A(4,2);}
  message="安排整轮卡牌后，点击开始结算。所有敌方动作已公开。";
 }
 static bool HasKeyword(Card c,Keyword k){return k==Keyword::Charge&&c==Card::Fireball;}
 bool IsSpent(int h)const{return std::find(spent.begin(),spent.end(),h)!=spent.end();}
 bool IsAssigned(int h)const{for(int n=0;n<5;++n)if(slots[n]==h||std::find(stacks[n].begin(),stacks[n].end(),h)!=stacks[n].end())return true;return false;}
 int Assigned()const{int n=0;for(int j=0;j<5;++j)if(slots[j]>=0)n+=1+int(stacks[j].size());return n;}
 int StackCount(int slot)const{return slots[slot]<0?0:1+int(stacks[slot].size());}
 static int Cost(Card c){return c==Card::Sacrifice?0:c==Card::Temper||c==Card::TwinSlash||c==Card::Meteor||c==Card::Communion?2:1;}
 int PlannedCost()const{int n=0;for(int a:slots)if(a>=0)n+=Cost(hand[a]);return n;}
 int OverflowCount()const{return 2+forgePower+(sharpenPending?1:0);}
 int FireballDamage()const{return 2+slashBonus+firePower;}
 int EchoCount()const{int n=0;for(int j=0;j<5;++j)if(slots[j]>=0&&hand[slots[j]]==Card::Fireball)n=std::max(n,StackCount(j));return std::min(6,n);}
 bool UseImmediate(int h){
  if(phase!=Phase::Battle||locked||h<0||h>=int(hand.size())||!Immediate(hand[h])||IsSpent(h)||IsAssigned(h)||energy-PlannedCost()<Cost(hand[h]))return false;
  int count=hand[h]==Card::Echo?EchoCount():OverflowCount();if(count==0)return false;energy-=Cost(hand[h]);spent.push_back(h);if(hand[h]==Card::Overflow)sharpenPending=0;
  hand.insert(hand.end(),count,Card::Fireball);selected=-1;return true;
 }
 void ClearPlan(){slots.fill(-1);for(auto& stack:stacks)stack.clear();selected=-1;}
 bool Place(int h,int slot){
  if(phase!=Phase::Battle||locked||h<0||h>=int(hand.size())||slot<0||slot>=5||IsSpent(h)||Immediate(hand[h]))return false;
  int old=-1;for(int i=0;i<5;++i)if(slots[i]==h)old=i;
  if(old>=0){std::swap(slots[old],slots[slot]);std::swap(stacks[old],stacks[slot]);selected=-1;return true;}
  if(IsAssigned(h))return false;
  // Only the incoming card's keyword waives its cost; a new pile always pays.
  if(slots[slot]>=0&&hand[slots[slot]]==hand[h]&&HasKeyword(hand[h],Keyword::Charge))stacks[slot].push_back(h);
  else {if(PlannedCost()-(slots[slot]<0?0:Cost(hand[slots[slot]]))+Cost(hand[h])>energy)return false;slots[slot]=h;stacks[slot].clear();}
  selected=-1;return true;
 }
 bool Remove(int slot){if(locked||slot<0||slot>=5)return false;slots[slot]=-1;stacks[slot].clear();return true;}
 bool ValidPlan(bool checkEnergy=true)const {
  std::vector<bool> used(hand.size(),false);
  for(int h:spent){if(h<0||h>=int(hand.size())||used[h]||!Immediate(hand[h]))return false;used[h]=true;}
  int cost=0;
  for(int n=0;n<5;++n){int h=slots[n];if(h<-1||h>=int(hand.size()))return false;
   if(h<0){if(!stacks[n].empty())return false;continue;}
   if(used[h]||Immediate(hand[h]))return false;used[h]=true;cost+=Cost(hand[h]);
   for(int extra:stacks[n]){if(extra<0||extra>=int(hand.size())||used[extra]||hand[extra]!=hand[h]||!HasKeyword(hand[extra],Keyword::Charge))return false;used[extra]=true;}
  }
  return !checkEnergy||cost<=energy;
 }
 bool Lock(){if(phase!=Phase::Battle||locked||!ValidPlan())return false;locked=true;cursor=0;return true;}
 int ForgeStrength()const{return forgePower+(sharpenPending?1:0);}
 int SlashDamage()const{return 5+slashBonus+forgeBonus;}
 void Hit(int amount,int& health,int& armor){int absorbed=std::min(armor,amount);armor-=absorbed;health=std::max(0,health-(amount-absorbed));}
 // preview=true 只改变克隆中的战斗数值，不发奖励或抽下一轮牌。
 bool Step(bool preview=false){
  if(!locked||phase!=Phase::Battle||cursor>=int(timeline.size()))return false;
  auto action=timeline[cursor];
  if(action.type==Act::Player){int slot=0;for(int i=0;i<cursor;++i)if(timeline[i].type==Act::Player)++slot;
   int h=slots[slot];if(h>=0){energy=std::max(0,energy-Cost(hand[h]));switch(hand[h]){
    case Card::Slash:{int d=SlashDamage();Hit(d,enemyHp,enemyShield);message="砍杀：造成 "+std::to_string(d)+" 点伤害。";break;}
    case Card::Fireball:{int d=FireballDamage();for(int n=0;n<StackCount(slot);++n)Hit(d,enemyHp,enemyShield);firePlayed+=StackCount(slot);message="火球术：造成 "+std::to_string(d*StackCount(slot))+" 点伤害。";break;}
    case Card::Prayer:{int amount=PrayerAmount();sharpenPending=0;Heal(amount);}message="祷告：恢复生命。";break;
    case Card::Sacrifice:LoseLife(SacrificeAmount());if(hp>0)Heal(sacrificeRecovery);message="自绝：献出生命。";break;
    case Card::Mercy:mercyActive=true;mercyHeal+=MercyAmount();message="悲悯：回合结束时恢复生命。";break;
    case Card::Healing:Heal(6+guardBonus);message="治疗术：恢复生命。";break;
    case Card::Overflow:break; // Resolved immediately during planning.
    case Card::Guard:shield+=6+guardBonus;message="防御：获得 "+std::to_string(6+guardBonus)+" 点护盾。";break;
    case Card::Stand:++parry;message="招架：反制下一次攻击。";break;
    case Card::TwinSlash:for(int n=0;n<2;++n)Hit(SlashDamage()+forgeBonus,enemyHp,enemyShield);break;
    case Card::Temper:shield+=6+guardBonus;forgeBonus+=ForgeStrength();sharpenPending=0;break;
    case Card::ShieldStrike:{int damage=2+shield+forgeBonus;shield=0;Hit(damage,enemyHp,enemyShield);break;}
    case Card::Kindle:++firePower;break;
    case Card::Echo:break;
    case Card::Meteor:Hit(4+2*firePlayed,enemyHp,enemyShield);break;
    case Card::FlameWard:shield+=FlameWardAmount();break;
    case Card::Litany:{int amount=LitanyAmount();Heal(amount/2);mercyHeal+=amount-amount/2;break;}
    case Card::Offering:LoseLife(OfferingLoss());if(hp>0)mercyHeal+=OfferingHeal();break;
    case Card::Communion:Heal(std::min(maxHp-hp,CommunionAmount()));break;
    case Card::Vigil:vigil=1;break;
    case Card::Forge:{int gain=ForgeStrength();forgeBonus+=gain;sharpenPending=0;message="锻造：本战砍杀伤害增加 "+std::to_string(gain)+"。";break;}
   }}else message="空位：剑士等待。";
  }else {
   if(action.type==Act::Attack){if(parry>0){--parry;message="招架：抵消整次攻击。";}else for(int n=0;n<action.hits&&hp>0&&enemyHp>0;++n)EnemyHit(action.value);message="敌人攻击 "+std::to_string(action.value)+(action.hits>1?" × "+std::to_string(action.hits):"")+"。";}
   else {enemyShield+=action.value;message="敌人获得 "+std::to_string(action.value)+" 点护盾。";}
  }
  ++cursor;
  if(cursor==int(timeline.size())&&hp>0&&enemyHp>0){int healing=mercyHeal;mercyHeal=0;mercyActive=false;Heal(healing);spiritPool=0;}

  if(!preview){chronicle.push_back(message);if(chronicle.size()>80)chronicle.erase(chronicle.begin());}
  if(hp<=0){phase=Phase::Defeat;locked=false;sharpenActive=0;spiritCharge2=spiritPool=mercyHeal=0;mercyActive=false;return false;}
  if(enemyHp<=0){
   if(preview){phase=Phase::Reward;return false;}
   ++battles;spiritCharge2=spiritPool=mercyHeal=0;mercyActive=false;sharpenActive=0;locked=false;discard.insert(discard.end(),hand.begin(),hand.end());hand.clear();ClearPlan();spent.clear();
   if(current==Kind::Boss){phase=Phase::Victory;forgeBonus=0;shield=enemyShield=0;return false;}
   Heal(3+healBonus);gold+=eventBounty>0?eventBounty:current==Kind::Elite?15:8;eventBounty=0;phase=Phase::Reward;rewardType=0;eliteCard=current==Kind::Elite;GenerateOffers(4,2);forgeBonus=0;shield=enemyShield=0;return false;
  }
  if(cursor==int(timeline.size())){
   if(preview)return false;
   discard.insert(discard.end(),hand.begin(),hand.end());hand.clear();NextRound();return false;
  }
  return true;
 }
 // 文本格式记录所有决策状态和随机源。只读取本项目 Saved 下的版本匹配存档。
 std::string Save() const {
  std::ostringstream o;o<<"VEILED_V0_3_B "<<seed<<' '<<int(phase)<<' ';
  const int values[]={hp,maxHp,layer,column,lane,round,enemyHp,enemyMax,shield,enemyShield,forgeBonus,forgePower,slashBonus,startShield,healBonus,selected,cursor,energy,enemyId,rewardType,blessingCount,battles,gold,route,guardBonus,int(current),int(locked),int(eliteCard)};
  for(int x:values)o<<x<<' ';o<<sharpenPending<<' '<<sharpenActive<<' ';for(bool x:blessings)o<<x<<' ';for(bool x:bought)o<<x<<' ';
  auto cards=[&](const std::vector<Card>& v){o<<v.size()<<' ';for(auto c:v)o<<int(c)<<' ';};cards(deck);cards(draw);cards(discard);cards(hand);
  for(int x:slots)o<<x<<' ';o<<offers.size()<<' ';for(int x:offers)o<<x<<' ';
  o<<timeline.size()<<' ';for(auto a:timeline)o<<int(a.type)<<' '<<a.value<<' '<<a.hits<<' ';
  o<<int(hero)<<' '<<spent.size()<<' ';for(int h:spent)o<<h<<' ';for(const auto& stack:stacks){o<<stack.size()<<' ';for(int h:stack)o<<h<<' ';}
  o<<spiritCharge2<<' '<<spiritPool<<' '<<spiritBursts<<' '<<mercyHeal<<' '<<int(mercyActive)<<' '<<prayerBonus<<' '<<sacrificeBonus<<' '<<sacrificeRecovery<<' '<<graceRanks<<' '<<bloodRanks<<' ';
  o<<int(legacyMap)<<' ';for(int n:trail)o<<n<<' ';o<<seenEvents.size()<<' ';for(int n:seenEvents)o<<n<<' ';o<<eventId<<' '<<eventFight<<' '<<eventBounty<<' '<<int(eventResolved)<<' '<<std::quoted(eventResult)<<' '<<parry<<' '<<firePower<<' '<<firePlayed<<' '<<vigil<<' ';
  o<<rng;return o.str();
 }
 bool Load(const std::string& data){
  std::istringstream i(data);std::string version;Game g;int p=0,kind=0,l=0,e=0;
  i>>version;if(version!="FORGE_V2_1"&&version!="FORGE_V2_2"&&version!="VEILED_V0_2"&&version!="VEILED_V0_2_P"&&version!="VEILED_V0_3"&&version!="VEILED_V0_3_B")return false;i>>g.seed>>p;
  int* values[]={&g.hp,&g.maxHp,&g.layer,&g.column,&g.lane,&g.round,&g.enemyHp,&g.enemyMax,&g.shield,&g.enemyShield,&g.forgeBonus,&g.forgePower,&g.slashBonus,&g.startShield,&g.healBonus,&g.selected,&g.cursor,&g.energy,&g.enemyId,&g.rewardType,&g.blessingCount,&g.battles,&g.gold,&g.route,&g.guardBonus,&kind,&l,&e};
  for(auto x:values)i>>*x;g.phase=static_cast<Phase>(p);g.current=static_cast<Kind>(kind);g.locked=l!=0;g.eliteCard=e!=0;
  if(version!="FORGE_V2_1")i>>g.sharpenPending>>g.sharpenActive;
  for(auto& x:g.blessings)i>>x;for(auto& x:g.bought)i>>x;
  bool valid=true;auto cards=[&](std::vector<Card>& v){int n=0;i>>n;if(n<0||n>1000000){valid=false;return;}v.clear();for(int z=0;z<n;++z){int c=0;i>>c;if(c<0||c>((version=="VEILED_V0_3"||version=="VEILED_V0_3_B")?20:version=="VEILED_V0_2_P"?9:version=="VEILED_V0_2"?6:3))valid=false;v.push_back(static_cast<Card>(c));}};cards(g.deck);cards(g.draw);cards(g.discard);cards(g.hand);
  for(auto& x:g.slots)i>>x;int count=0;i>>count;if(count<0||count>4)return false;g.offers.clear();for(int z=0;z<count;++z){int x=0;i>>x;if(x<0||x>((version=="VEILED_V0_3"||version=="VEILED_V0_3_B")?20:version=="VEILED_V0_2_P"?9:version=="VEILED_V0_2"?6:3))valid=false;g.offers.push_back(x);}
  i>>count;if(count<0||count>8)return false;g.timeline.clear();for(int z=0;z<count;++z){int a=0,v=0,h=0;i>>a>>v>>h;if(a<0||a>2||v<0||v>100||h<1||h>2)valid=false;g.timeline.push_back({static_cast<Act>(a),v,h});}
  if(version=="VEILED_V0_2"||version=="VEILED_V0_2_P"||(version=="VEILED_V0_3"||version=="VEILED_V0_3_B")){
   int role=0;i>>role;if(role<0||role>(version=="VEILED_V0_2"?1:2))return false;g.hero=static_cast<Hero>(role);
   auto indices=[&](std::vector<int>& v){int n=0;i>>n;if(n<0||n>int(g.hand.size()))return false;v.clear();for(int j=0;j<n;++j){int h=-1;i>>h;v.push_back(h);}return bool(i);};
   if(!indices(g.spent))return false;for(auto& stack:g.stacks)if(!indices(stack))return false;
  }
  if(version=="VEILED_V0_2_P"||(version=="VEILED_V0_3"||version=="VEILED_V0_3_B")){
   int mercy=0;i>>g.spiritCharge2>>g.spiritPool>>g.spiritBursts>>g.mercyHeal>>mercy>>g.prayerBonus>>g.sacrificeBonus>>g.sacrificeRecovery>>g.graceRanks>>g.bloodRanks;
   if(mercy<0||mercy>1||g.spiritCharge2<0||g.spiritCharge2>=80||g.spiritPool<0||g.spiritPool>60||g.spiritBursts<0||g.mercyHeal<0||g.mercyHeal>10000)return false;g.mercyActive=mercy!=0;
   for(int n:{g.prayerBonus,g.sacrificeBonus,g.sacrificeRecovery,g.graceRanks,g.bloodRanks})if(n<0||n>10000)return false;
  }
  if((version=="VEILED_V0_3"||version=="VEILED_V0_3_B")){
   int legacy=0,resolved=0;i>>legacy;g.legacyMap=legacy!=0;for(int& n:g.trail)i>>n;
   int n=0;i>>n;if(n<0||n>EventCount)return false;g.seenEvents.clear();for(int j=0;j<n;++j){int eventIndex=0;i>>eventIndex;if(eventIndex<0||eventIndex>=EventCount)return false;g.seenEvents.push_back(eventIndex);}
   i>>g.eventId>>g.eventFight>>g.eventBounty>>resolved>>std::quoted(g.eventResult)>>g.parry>>g.firePower>>g.firePlayed>>g.vigil;g.eventResolved=resolved!=0;
   if(legacy<0||legacy>1||resolved<0||resolved>1||g.eventId<-1||g.eventId>=EventCount||g.eventFight<-1||g.eventFight>3||g.eventBounty<0||g.eventBounty>100||g.parry<0||g.parry>5||g.firePower<0||g.firePower>10000||g.firePlayed<0||g.firePlayed>1000000||g.vigil<0||g.vigil>1)return false;
   for(int c=0;c<7;++c)if(g.trail[c]<-1||g.trail[c]>=g.Width(c))return false;
  }else {g.legacyMap=true;for(int c=0;c<g.column&&c<4;++c)g.trail[c]=(c==0||c==3)?0:std::max(0,g.route);}
  i>>g.rng;
  if(version=="FORGE_V2_1"){
   int camp=std::max(0,g.slashBonus-(g.blessings[3]?1:0));g.slashBonus=g.blessings[3]?1:0;
   if(camp>0){if(g.phase==Phase::Battle)g.sharpenActive=1;else g.sharpenPending=1;}
   if(g.layer>0&&g.route==1&&g.column>=2)--g.column;
   if(g.route==2)g.route=1;if(g.lane==2)g.lane=1;
   if(g.column==0)g.route=-1;
  }
  if(g.sharpenPending<0||g.sharpenPending>1||g.sharpenActive<0||g.sharpenActive>1)return false;
  if(!i||!valid||p<0||p>5||kind<0||kind>6||g.layer<0||g.layer>2||g.column<0||g.column>=g.RouteLength()||g.route<-1||g.route>=g.RouteCount()||g.hp<0||g.hp>g.maxHp||g.maxHp>10000||g.cursor<0||g.cursor>int(g.timeline.size())||g.enemyId<0||g.enemyId>4)return false;
  // An unlocked pre-balance plan may exceed the new Temper cost. Return cards to hand.
  // Locked old queues finish normally; Step never makes the remaining budget negative.
  if(version=="VEILED_V0_3"&&!g.locked&&g.ValidPlan(false)&&g.PlannedCost()>g.energy)g.ClearPlan();
  if(g.rewardType<0||g.rewardType>2||g.energy<0||g.energy>EnergyLimit||!g.ValidPlan(!g.locked))return false;
  if(g.phase==Phase::Reward&&g.rewardType==1)for(int offer:g.offers)if(offer>3)return false;
  if(g.sharpenActive){g.sharpenPending=1;g.sharpenActive=0;} // Migrate previous battle-wide blessing to one unused forge charge.
  g.message=g.locked?"恢复已锁定的队列，继续自动结算。":"冒险已恢复。";*this=g;return true;
 }
 Game Preview()const{Game g=*this;g.locked=true;g.cursor=0;while(g.Step(true)){}return g;}
};
}
