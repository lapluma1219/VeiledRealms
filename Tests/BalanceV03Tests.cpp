// Paired 12-seed comparisons: random ordering, one-card greedy, full-round search.
// These policies are diagnostic agents, not estimates of human win rates.
// Compile with BALANCE_RULES pointing to the header from db4b037 for the pre-balance baseline.
#ifndef BALANCE_RULES
#define BALANCE_RULES "../Source/VeiledRealms/VeiledRealmsRules.h"
#endif
#include BALANCE_RULES
#include <iostream>
#include <functional>
using namespace VeiledRealms;
static double Value(const Game& before,const Game& after){if(after.hp<=0)return -1e8;double v=(before.enemyHp-after.enemyHp)*2.5+(after.hp-before.hp)*2.7+(after.forgeBonus-before.forgeBonus)*5+(after.firePower-before.firePower)*7+(after.spiritCharge2-before.spiritCharge2)*.8;if(after.enemyHp<=0)v+=10000;return v;}
static Game Plan(const Game& origin){Game chosen=origin;double best=-1e20;
 auto evaluate=[&](const Game& state){double value=Value(origin,state.Preview());if(value>best){best=value;chosen=state;}};
 std::function<void(Game,int)> search=[&](Game g,int slot){evaluate(g);if(slot==5)return;search(g,slot+1);bool seen[Game::CardCount]={};for(int h=0;h<int(g.hand.size());++h){Card card=g.hand[h];if(g.IsAssigned(h)||g.IsSpent(h)||Game::Immediate(card)||seen[int(card)])continue;seen[int(card)]=true;Game candidate=g;if(!candidate.Place(h,slot))continue;if(card==Card::Fireball)for(int j=0;j<int(candidate.hand.size());++j)if(candidate.hand[j]==card&&!candidate.IsAssigned(j)&&!candidate.IsSpent(j))candidate.Place(j,slot);search(candidate,slot+1);}};
 search(origin,0);Game generated=origin;for(int n=0;n<2;++n){bool used=false;for(int h=0;h<int(generated.hand.size());++h)if(generated.hand[h]==Card::Overflow&&generated.UseImmediate(h)){used=true;break;}if(!used)break;search(generated,0);}
 Game echoed=chosen;for(int h=0;h<int(echoed.hand.size());++h)if(echoed.hand[h]==Card::Echo){int count=int(echoed.hand.size());if(echoed.UseImmediate(h)){for(int j=count;j<int(echoed.hand.size());++j)for(int slot=0;slot<5;++slot)if(echoed.slots[slot]>=0&&echoed.hand[echoed.slots[slot]]==Card::Fireball){echoed.Place(j,slot);break;}evaluate(echoed);break;}}
 return chosen;
}
// One-step greedy policy: evaluates one card at a time, never searches combinations.
static Game Greedy(const Game& origin){Game g=origin;auto score=[&](const Game& state){double value=Value(origin,state.Preview());for(int h=int(origin.hand.size());h<int(state.hand.size());++h)if(!state.IsAssigned(h)&&!state.IsSpent(h))value+=1.2;return value;};
 for(int turn=0;turn<8;++turn){Game best=g;double value=score(g);for(int h=0;h<int(g.hand.size());++h){if(g.IsAssigned(h)||g.IsSpent(h))continue;if(Game::Immediate(g.hand[h])){Game candidate=g;if(candidate.UseImmediate(h)&&score(candidate)>value+.001){value=score(candidate);best=candidate;}continue;}for(int slot=0;slot<5;++slot){if(g.slots[slot]>=0)continue;Game candidate=g;if(!candidate.Place(h,slot))continue;if(g.hand[h]==Card::Fireball)for(int j=0;j<int(candidate.hand.size());++j)if(candidate.hand[j]==Card::Fireball&&!candidate.IsAssigned(j)&&!candidate.IsSpent(j))candidate.Place(j,slot);double v=score(candidate);if(v>value+.001){value=v;best=candidate;}}}if(best.Save()==g.Save())break;g=best;}return g;
}
static Game Choose(Game g,int mode){
 if(mode==2)return Plan(g);
 if(mode==1)return Greedy(g);
 std::vector<int> order;for(int h=0;h<int(g.hand.size());++h)order.push_back(h);
 std::mt19937 policy(g.seed*31+g.battles*997+g.round*1337);
 for(int n=int(order.size())-1;n>0;--n)std::swap(order[n],order[policy()%(n+1)]);
 int slot=0,pile=-1;for(int h:order){Card c=g.hand[h];if(Game::Immediate(c)){int old=int(g.hand.size());if(g.UseImmediate(h))for(int j=old;j<int(g.hand.size());++j){if(pile<0&&slot<5&&g.Place(j,slot)){pile=slot++;}else if(pile>=0)g.Place(j,pile);}continue;}

 if(c==Card::Fireball&&pile>=0){g.Place(h,pile);continue;}if(slot<5&&g.Place(h,slot)){if(c==Card::Fireball)pile=slot;++slot;}}
 return g;
}
int main(){int failures=0,wins[3][3]={},hpTotal[3][3]={};for(int mode=0;mode<3;++mode)for(int role=0;role<3;++role)for(int seed=1;seed<=12;++seed){Game g;g.Reset(seed,Hero(role));int steps=0,eventVisits=0;while(g.CanResume()&&++steps<2500){Game loaded;if(!loaded.Load(g.Save())||loaded.Save()!=g.Save()){std::cerr<<"save mismatch role "<<role<<" phase "<<int(g.phase)<<"\n";++failures;break;}g=loaded;
 if(g.phase==Phase::Map){int target=-1,best=-999;for(int r=0;r<g.Width(g.column);++r)if(g.Reachable(g.column,r)){Kind kind=g.NodeKind(g.column,r);int score=kind==Kind::Rest?5:kind==Kind::Event?4:kind==Kind::Blessing?3:kind==Kind::Shop?2:0;if(seed%2==0&&kind==Kind::Elite)score=6;if(score>best){best=score;target=r;}}if(target<0||!g.Enter(g.column,target)){++failures;break;}}
 else if(g.phase==Phase::Event){if(g.current==Kind::Shop){if(g.hp<g.maxHp-8)g.Purchase(3);if(g.deck.size()<13)g.Purchase(0);g.LeaveShop();}else if(g.eventResolved)g.ContinueEvent();else{int choice=0;if(g.current==Kind::Rest)choice=g.hp>=g.maxHp?1:0;else{++eventVisits;choice=(seed+g.eventId)%2;if(g.hp<20&&(g.eventId==4||g.eventId==6||g.eventId==13||g.eventId==17||g.eventId==20))choice=1;}if(!g.CanEventChoice(choice))choice=1-choice;if(!g.EventChoice(choice)){++failures;break;}}}
 else if(g.phase==Phase::Reward){int choice=int(g.offers.size());if(g.rewardType==1&&!g.offers.empty())choice=0;else if(g.deck.size()<13)for(int j=0;j<int(g.offers.size());++j)if(std::find(g.deck.begin(),g.deck.end(),Card(g.offers[j]))==g.deck.end()){choice=j;break;}g.Reward(choice);}
 else if(g.phase==Phase::Battle){if(!g.locked){g=Choose(g,mode);if(!g.Lock()){++failures;break;}}g.Step();}}
 if(g.CanResume()){++failures;}if(g.phase==Phase::Victory){++wins[mode][role];hpTotal[mode][role]+=g.hp;}std::cout<<"mode="<<mode<<" role="<<role<<" seed="<<seed<<" result="<<int(g.phase)<<" layer="<<g.layer+1<<" hp="<<g.hp<<" deck="<<g.deck.size()<<" events="<<eventVisits<<" steps="<<steps<<std::endl;}
 for(int mode=0;mode<3;++mode)for(int role=0;role<3;++role)std::cout<<"SUMMARY mode="<<mode<<" role="<<role<<" wins="<<wins[mode][role]<<"/12 meanWinHP="<<(wins[mode][role]?hpTotal[mode][role]/wins[mode][role]:0)<<"\n";return failures?1:0;
}
