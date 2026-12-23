#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <arena/LinearAllocator.hpp>
#include <doctest/doctest.h>

TEST_CASE("Creates a valid allocator and checks default values") {
	arena::LinearAllocator allocator(1024 * 1024);

	CHECK(allocator.capacity() == 1024 * 1024);
	CHECK(allocator.used() == 0);
	CHECK(allocator.remaining() == 1024 * 1024);
}