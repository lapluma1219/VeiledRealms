#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "VeiledRealmsChecks.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVeiledRealmsRulesTest,"VeiledRealms.Rules.CompleteSuite",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FVeiledRealmsRulesTest::RunTest(const FString& Parameters){VeiledRealms::Checks([this](const char* N,bool B){TestTrue(UTF8_TO_TCHAR(N),B);});return true;}
#endif
