#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <arena/LinearAllocator.hpp>
#include <arena/ScopedMarker.hpp>
#include <doctest/doctest.h>

TEST_CASE("Creates a valid allocator and checks default values")
{
	arena::LinearAllocator allocator(1024 * 1024);

	CHECK(allocator.capacity() == 1024 * 1024);
	CHECK(allocator.used() == 0);
	CHECK(allocator.remaining() == 1024 * 1024);
}

TEST_CASE("Allocator Alignment Test")
{
	arena::LinearAllocator allocator(1024);

	for (auto alignment : { 8, 16, 64 })
	{
		CAPTURE(alignment);

		allocator.try_allocate(1, 1);

		void* ptr = allocator.try_allocate(alignment, alignment);

		REQUIRE(ptr != nullptr);

		std::uintptr_t address = reinterpret_cast<std::uintptr_t>(ptr);

		CHECK(address % alignment == 0);
	}
}

TEST_CASE("Arena Exhaustion Test")
{
	arena::LinearAllocator allocator(64);

	void* ptr = allocator.try_allocate(64, 1);

	REQUIRE(ptr != nullptr);

	CHECK(allocator.remaining() == 0);

	ptr = allocator.try_allocate(1, 1);

	CHECK(ptr == nullptr);
	CHECK(allocator.used() == 64);

	CHECK_THROWS_AS(allocator.allocate(1, 1), std::bad_alloc);
}

TEST_CASE("oversized requests are rejected")
{
	arena::LinearAllocator allocator(64);

	allocator.try_allocate(1, 1);

	size_t used = allocator.used();

	size_t count = (std::numeric_limits<size_t>::max() / 4) + 2;

	CHECK_THROWS_AS(allocator.make_array<int>(count), std::bad_alloc);

	CHECK(allocator.used() == used);

	void* ptr = allocator.try_allocate(std::numeric_limits<size_t>::max(), 1);

	CHECK(ptr == nullptr);
	CHECK(allocator.used() == used);
}

TEST_CASE("restore or exceptions restores arena offset")
{
	arena::LinearAllocator allocator(1024);

	allocator.try_allocate(1, 1);
	size_t offset = allocator.save();
	allocator.try_allocate(1, 1);

	allocator.restore(offset);

	CHECK(allocator.used() == offset);

	{
		arena::ScopedMarker marker_outer(allocator);
		allocator.try_allocate(1, 1);

		{
			arena::ScopedMarker marker_midddle(allocator);
			allocator.try_allocate(1, 1);

			{
				arena::ScopedMarker marker_inner(allocator);
				allocator.try_allocate(1, 1);
			}

			CHECK(allocator.used() == 3);
		}
		CHECK(allocator.used() == 2);
	}

	CHECK(allocator.used() == 1);

	try
	{
		arena::ScopedMarker marker(allocator);
		allocator.try_allocate(1, 1);
		throw 1;
	}
	catch (int)
	{

	}

	CHECK(allocator.used() == 1);
}