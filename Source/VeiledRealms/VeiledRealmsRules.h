#pragma once
// 与界面、引擎无关的确定性规则。预览和正式结算复用同一个 Step。
#include <algorithm>
#include <array>
#include <random>
#include <string>
#include <vector>
#include <cstdint>
#include <sstream>
namespace VeiledRealms {
enum class Card { Slash, Guard, Forge, Stand };
enum class Phase { Map, Battle, Reward, Event, Victory, Defeat };
enum class Kind { Combat, Rest, Event, Elite, Blessing, Boss, Shop };
enum class Act { Player, Attack, Shield };
struct Action { Act type; int value; int hits=1; };
struct Node { Kind kind; int lane; };
struct Game {
 static constexpr int HandLimit=5, EnergyLimit=3;
 uint32_t seed=0; std::mt19937 rng;
 Phase phase=Phase::Map;
 int hp=60,maxHp=60,layer=0,column=0,lane=-1,round=0,enemyHp=0,enemyMax=0;
 int shield=0,enemyShield=0,forgeBonus=0,forgePower=1,slashBonus=0,startShield=0,healBonus=0;
 int gold=12,route=-1,guardBonus=0;
 int sharpenPending=0,sharpenActive=0;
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
 void Reset(uint32_t s) {
  seed=s; rng.seed(s); phase=Phase::Map;hp=maxHp=60;layer=column=0;lane=-1;
  sharpenPending=sharpenActive=0;forgePower=1;slashBonus=startShield=healBonus=blessingCount=battles=guardBonus=0;gold=12;route=-1;blessings.fill(false);offers.clear();
  locked=false;selected=-1;cursor=0;energy=EnergyLimit;round=0;shield=enemyShield=forgeBonus=enemyHp=enemyMax=0;eliteCard=false;current=Kind::Combat;slots.fill(-1);timeline.clear();bought.fill(false);
  deck={Card::Slash,Card::Slash,Card::Slash,Card::Slash,Card::Slash,Card::Guard,Card::Guard,Card::Forge};
  draw.clear();discard.clear();hand.clear();chronicle.clear();message=""; GenerateMap();
 }
 bool CanResume() const{return phase!=Phase::Victory&&phase!=Phase::Defeat;}
 int RouteCount() const{return 2;}
 int RouteLength(int r)const{return 4;}
 void GenerateMap() {} // v0.2 固定邻接链，随机性来自牌序及候选。
 Kind NodeKind(int c,int r) const {
  if(c==RouteLength(r)-1)return layer==2?Kind::Boss:layer==1?Kind::Elite:Kind::Combat;
  if(c==0)return Kind::Combat;
  if(c==RouteLength(r)-2)return Kind::Rest;
  return r==0?Kind::Event:layer==1?Kind::Blessing:Kind::Shop;
 }
 int NodeEnemy(int c,int r)const {
  if(c==RouteLength(r)-1)return layer==2?4:layer==1?3:1;
  if(layer==0)return 0;
  if(layer==1)return r==1?(c==0?1:0):2;
  return r==0?1:c==1?3:2;
 }
 bool Reachable(int c,int r)const {
  return phase==Phase::Map && r>=0&&r<RouteCount()&&c==column&&(route<0||r==route);
 }
 bool Enter(int c,int r) {
  if(!Reachable(c,r))return false;
  route=(c==0)?-1:r;lane=r;current=NodeKind(c,r);enemyId=NodeEnemy(c,r);bought.fill(false);
  if(current==Kind::Combat||current==Kind::Elite||current==Kind::Boss) StartBattle();
  else if(current==Kind::Blessing) PrepareBlessing();
  else {phase=Phase::Event;if(current==Kind::Shop) GenerateOffers(4,3);}
  return true;
 }
 void FinishNode() {
  if(column==0)route=-1; // Shared opening encounter, including older saves.
  ++column;message="";
  if(column==RouteLength(route)){++layer;column=0;lane=-1;route=-1;if(layer>=3){phase=Phase::Victory;return;}GenerateMap();}
  phase=Phase::Map;
 }
 void Heal(int n){if(hp>0)hp=std::min(maxHp,hp+n);}
 bool EventChoice(int choice) {
  if(phase!=Phase::Event||choice<0||choice>1||current==Kind::Shop)return false;
  if(current==Kind::Rest){if(choice==0)Heal(18);else sharpenPending=1;}
  else if(layer==0){if(choice==0)forgePower=2;else gold+=8;}
  else if(layer==1){if(choice==0)Heal(10);else gold+=12;}
  else {if(choice==0)Heal(10);else {maxHp+=4;Heal(4);}}
  FinishNode();return true;
 }
 void GenerateOffers(int pool,int count){offers.clear();std::vector<int> options;for(int i=0;i<pool;++i)options.push_back(i);for(int i=0;i<count&&!options.empty();++i){int n=int(rng()%options.size());offers.push_back(options[n]);options.erase(options.begin()+n);}}
 void PrepareBlessing(){phase=Phase::Reward;rewardType=1;offers.clear();std::vector<int> options;for(int i=0;i<4;++i)if(!blessings[i])options.push_back(i);while(!options.empty()&&offers.size()<2){int n=int(rng()%options.size());offers.push_back(options[n]);options.erase(options.begin()+n);}}
 bool Reward(int choice) {
  if(phase!=Phase::Reward || choice<0||choice>int(offers.size()))return false;
  if(choice<int(offers.size())){
   int item=offers[choice];
   if(rewardType==0)deck.push_back(static_cast<Card>(item));
   else if(!blessings[item]){blessings[item]=true;++blessingCount;if(item==0){maxHp+=8;Heal(8);}else if(item==1)healBonus=3;else if(item==2)guardBonus=2;else slashBonus=1;}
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
  phase=Phase::Battle;
  const int healths[]={18,26,24,36,65};enemyMax=healths[enemyId];
  enemyHp=enemyMax;forgeBonus=0;round=0;draw=deck;discard.clear();hand.clear();Shuffle(draw);NextRound();
 }
 void NextRound() {
  ++round;shield=startShield;enemyShield=0;energy=EnergyLimit;cursor=0;locked=false;selected=-1;
  slots.fill(-1);DrawHand();timeline.clear();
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
 int Assigned()const{int n=0;for(int a:slots)if(a>=0)++n;return n;}
 static int Cost(Card c){return c==Card::Stand?2:1;}
 int PlannedCost()const{int n=0;for(int a:slots)if(a>=0)n+=Cost(hand[a]);return n;}
 bool Place(int h,int slot){
  if(phase!=Phase::Battle||locked||h<0||h>=int(hand.size())||slot<0||slot>=5)return false;
  int old=-1;for(int i=0;i<5;++i)if(slots[i]==h)old=i;
  if(old<0 && PlannedCost()-(slots[slot]<0?0:Cost(hand[slots[slot]]))+Cost(hand[h])>energy)return false;
  if(old>=0)std::swap(slots[old],slots[slot]);else slots[slot]=h;
  selected=-1;return true;
 }
 bool Remove(int slot){if(locked||slot<0||slot>=5)return false;slots[slot]=-1;return true;}
 bool ValidPlan()const {std::array<bool,5> used{{false,false,false,false,false}};int cost=0;for(int h:slots){if(h<-1||h>=int(hand.size()))return false;if(h>=0){if(used[h])return false;used[h]=true;cost+=Cost(hand[h]);}}return cost<=energy;}
 bool Lock(){if(phase!=Phase::Battle||locked||!ValidPlan())return false;locked=true;cursor=0;return true;}
 int ForgeStrength()const{return forgePower+(sharpenPending?1:0);}
 int SlashDamage()const{return 5+slashBonus+forgeBonus;}
 void Hit(int amount,int& health,int& armor){int absorbed=std::min(armor,amount);armor-=absorbed;health=std::max(0,health-(amount-absorbed));}
 // preview=true 只改变克隆中的战斗数值，不发奖励或抽下一轮牌。
 bool Step(bool preview=false){
  if(!locked||phase!=Phase::Battle||cursor>=int(timeline.size()))return false;
  auto action=timeline[cursor];
  if(action.type==Act::Player){int slot=0;for(int i=0;i<cursor;++i)if(timeline[i].type==Act::Player)++slot;
   int h=slots[slot];if(h>=0){energy-=Cost(hand[h]);switch(hand[h]){
    case Card::Slash:{int d=SlashDamage();Hit(d,enemyHp,enemyShield);message="砍杀：造成 "+std::to_string(d)+" 点伤害。";break;}
    case Card::Guard:shield+=6+guardBonus;message="防御：获得 "+std::to_string(6+guardBonus)+" 点护盾。";break;
    case Card::Stand:shield+=13;message="坚守：获得 13 点护盾。";break;
    case Card::Forge:{int gain=ForgeStrength();forgeBonus+=gain;sharpenPending=0;message="锻造：本战砍杀伤害增加 "+std::to_string(gain)+"。";break;}
   }}else message="空位：剑士等待。";
  }else {
   if(action.type==Act::Attack){for(int n=0;n<action.hits&&hp>0;++n)Hit(action.value,hp,shield);message="敌人攻击 "+std::to_string(action.value)+(action.hits>1?" × "+std::to_string(action.hits):"")+"。";}
   else {enemyShield+=action.value;message="敌人获得 "+std::to_string(action.value)+" 点护盾。";}
  }
  ++cursor;
  if(!preview){chronicle.push_back(message);if(chronicle.size()>80)chronicle.erase(chronicle.begin());}
  if(hp<=0){phase=Phase::Defeat;locked=false;sharpenActive=0;return false;}
  if(enemyHp<=0){
   if(preview){phase=Phase::Reward;return false;}
   ++battles;sharpenActive=0;locked=false;discard.insert(discard.end(),hand.begin(),hand.end());hand.clear();slots.fill(-1);
   if(current==Kind::Boss){phase=Phase::Victory;forgeBonus=0;shield=enemyShield=0;return false;}
   Heal(3+healBonus);gold+=current==Kind::Elite?15:8;phase=Phase::Reward;rewardType=0;eliteCard=current==Kind::Elite;GenerateOffers(4,2);forgeBonus=0;shield=enemyShield=0;return false;
  }
  if(cursor==int(timeline.size())){
   if(preview)return false;
   discard.insert(discard.end(),hand.begin(),hand.end());hand.clear();NextRound();return false;
  }
  return true;
 }
 // 文本格式记录所有决策状态和随机源。只读取本项目 Saved 下的版本匹配存档。
 std::string Save() const {
  std::ostringstream o;o<<"FORGE_V2_2 "<<seed<<' '<<int(phase)<<' ';
  const int values[]={hp,maxHp,layer,column,lane,round,enemyHp,enemyMax,shield,enemyShield,forgeBonus,forgePower,slashBonus,startShield,healBonus,selected,cursor,energy,enemyId,rewardType,blessingCount,battles,gold,route,guardBonus,int(current),int(locked),int(eliteCard)};
  for(int x:values)o<<x<<' ';o<<sharpenPending<<' '<<sharpenActive<<' ';for(bool x:blessings)o<<x<<' ';for(bool x:bought)o<<x<<' ';
  auto cards=[&](const std::vector<Card>& v){o<<v.size()<<' ';for(auto c:v)o<<int(c)<<' ';};cards(deck);cards(draw);cards(discard);cards(hand);
  for(int x:slots)o<<x<<' ';o<<offers.size()<<' ';for(int x:offers)o<<x<<' ';
  o<<timeline.size()<<' ';for(auto a:timeline)o<<int(a.type)<<' '<<a.value<<' '<<a.hits<<' ';
  o<<rng;return o.str();
 }
 bool Load(const std::string& data){
  std::istringstream i(data);std::string version;Game g;int p=0,kind=0,l=0,e=0;
  i>>version;if(version!="FORGE_V2_1"&&version!="FORGE_V2_2")return false;i>>g.seed>>p;
  int* values[]={&g.hp,&g.maxHp,&g.layer,&g.column,&g.lane,&g.round,&g.enemyHp,&g.enemyMax,&g.shield,&g.enemyShield,&g.forgeBonus,&g.forgePower,&g.slashBonus,&g.startShield,&g.healBonus,&g.selected,&g.cursor,&g.energy,&g.enemyId,&g.rewardType,&g.blessingCount,&g.battles,&g.gold,&g.route,&g.guardBonus,&kind,&l,&e};
  for(auto x:values)i>>*x;g.phase=static_cast<Phase>(p);g.current=static_cast<Kind>(kind);g.locked=l!=0;g.eliteCard=e!=0;
  if(version=="FORGE_V2_2")i>>g.sharpenPending>>g.sharpenActive;
  for(auto& x:g.blessings)i>>x;for(auto& x:g.bought)i>>x;
  bool valid=true;auto cards=[&](std::vector<Card>& v){int n=0;i>>n;if(n<0||n>256){valid=false;return;}v.clear();for(int z=0;z<n;++z){int c=0;i>>c;if(c<0||c>3)valid=false;v.push_back(static_cast<Card>(c));}};cards(g.deck);cards(g.draw);cards(g.discard);cards(g.hand);
  for(auto& x:g.slots)i>>x;int count=0;i>>count;if(count<0||count>4)return false;g.offers.clear();for(int z=0;z<count;++z){int x=0;i>>x;if(x<0||x>3)valid=false;g.offers.push_back(x);}
  i>>count;if(count<0||count>8)return false;g.timeline.clear();for(int z=0;z<count;++z){int a=0,v=0,h=0;i>>a>>v>>h;if(a<0||a>2||v<0||v>100||h<1||h>2)valid=false;g.timeline.push_back({static_cast<Act>(a),v,h});}
  i>>g.rng;
  if(version=="FORGE_V2_1"){
   int camp=std::max(0,g.slashBonus-(g.blessings[3]?1:0));g.slashBonus=g.blessings[3]?1:0;
   if(camp>0){if(g.phase==Phase::Battle)g.sharpenActive=1;else g.sharpenPending=1;}
   if(g.layer>0&&g.route==1&&g.column>=2)--g.column;
   if(g.route==2)g.route=1;if(g.lane==2)g.lane=1;
   if(g.column==0)g.route=-1;
  }
  if(g.sharpenPending<0||g.sharpenPending>1||g.sharpenActive<0||g.sharpenActive>1)return false;
  if(!i||!valid||p<0||p>6||kind<0||kind>6||g.layer<0||g.layer>2||g.column<0||g.column>3||g.route<-1||g.route>=g.RouteCount()||g.hand.size()>5||g.hp<0||g.hp>g.maxHp||g.maxHp>10000||g.cursor<0||g.cursor>int(g.timeline.size())||g.enemyId<0||g.enemyId>4)return false;
  std::array<bool,5> used{{false,false,false,false,false}};for(int h:g.slots){if(h<-1||h>=int(g.hand.size()))return false;if(h>=0){if(used[h])return false;used[h]=true;}}
  if(g.sharpenActive){g.sharpenPending=1;g.sharpenActive=0;} // Migrate previous battle-wide blessing to one unused forge charge.
  g.message=g.locked?"恢复已锁定的队列，继续自动结算。":"冒险已恢复。";*this=g;return true;
 }
 Game Preview()const{Game g=*this;g.locked=true;g.cursor=0;while(g.Step(true)){}return g;}
};
}
