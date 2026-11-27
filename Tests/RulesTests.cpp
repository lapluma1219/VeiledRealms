#include "../Source/VeiledRealms/VeiledRealmsChecks.h"
#include <iostream>
int main(){int count=0,failed=0;VeiledRealms::Checks([&](const char* n,bool ok){++count;if(!ok)++failed;std::cout<<(ok?"PASS ":"FAIL ")<<n<<"\n";});std::cout<<count<<" checks, "<<failed<<" failed\n";return failed?1:0;}
