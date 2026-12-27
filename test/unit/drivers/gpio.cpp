#include <CppUTest/TestHarness.h>

extern "C" {
#include <drivers/gpio.h>
}

TEST_GROUP(gpio)
{
    void setup() {}
    void teardown() {}
};

TEST(gpio, StartsEmpty)
{
	// nothing
}
