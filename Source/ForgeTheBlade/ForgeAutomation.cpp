#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "ForgeChecks.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FForgeRulesTest,"ForgeTheBlade.Rules.CompleteSuite",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FForgeRulesTest::RunTest(const FString& Parameters){Forge::Checks([this](const char* N,bool B){TestTrue(UTF8_TO_TCHAR(N),B);});return true;}
#endif
