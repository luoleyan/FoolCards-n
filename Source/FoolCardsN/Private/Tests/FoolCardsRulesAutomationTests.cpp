#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Tests/FoolCardsRulesTestCases.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	bool ReportCaseResult(FAutomationTestBase* Test, const FoolCards::Tests::FTestCaseResult& Res)
	{
		for (const std::string& Err : Res.Errors)
		{
			Test->AddError(FString::Printf(TEXT("[%s] %s"),
				UTF8_TO_TCHAR(Res.TestId.c_str()), UTF8_TO_TCHAR(Err.c_str())));
		}
		return Res.bPassed;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFoolCardsG2FullRuleSuiteTest,
	"FoolCardsN.Rules.G2.FullBoundarySuite",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FFoolCardsG2FullRuleSuiteTest::RunTest(const FString& Parameters)
{
	bool bAllPassed = true;
	for (const FoolCards::Tests::FTestCaseResult& Res : FoolCards::Tests::RunAllG2RuleTests())
	{
		if (!ReportCaseResult(this, Res))
		{
			bAllPassed = false;
		}
	}
	return bAllPassed;
}

#endif // WITH_DEV_AUTOMATION_TESTS
