// Step 1 tests: prove the build, the library and the test framework are wired together.
#include "doctest.h"

#include "physics_core/version.h"

#include <string>

TEST_CASE("the library builds and reports its version")
{
	CHECK(std::string(physics_core::version()) == "0.1.0");
}

TEST_CASE("the default physics rate suits every planned flight-computer rate")
{
	// A flight computer must tick on a whole number of physics steps, or its timing would wobble.
	for (int computerRateHz : {20, 100, 400})
	{
		CHECK(physics_core::kDefaultPhysicsRateHz % computerRateHz == 0);
	}
	CHECK(physics_core::kDefaultTimeStepSeconds == doctest::Approx(0.0025));
}
