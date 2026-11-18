#include "../Source/ForgeTheBlade/ForgeChecks.h"
#include <iostream>
int main(){int count=0,failed=0;Forge::Checks([&](const char* n,bool ok){++count;if(!ok)++failed;std::cout<<(ok?"PASS ":"FAIL ")<<n<<"\n";});std::cout<<count<<" checks, "<<failed<<" failed\n";return failed?1:0;}
