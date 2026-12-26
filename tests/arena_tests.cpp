#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <arena/LinearAllocator.hpp>
#include <arena/PmrArena.hpp>
#include <arena/ScopedMarker.hpp>
#include <doctest/doctest.h>
#include <unordered_map>
#include <vector>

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

struct Spy
{
	int id;
	std::vector<int>& tracker;

	Spy(int id, std::vector<int>& tracker) : id(id), tracker(tracker)
	{

	}

	~Spy()
	{
		tracker.push_back(id);
	}
};

TEST_CASE("make_tracked destructors runs in reverse order")
{
	std::vector<int> tracker = {};

	{
		arena::LinearAllocator allocator(1024);

		for (int i = 1; i <= 3; i++)
		{
			allocator.make_tracked<Spy>(i, tracker);
		}

		REQUIRE(tracker.size() == 0);

		allocator.reset();

		REQUIRE(tracker.size() == 3);

		for (int i = 3; i > 0; i--)
		{
			CHECK(tracker[3 - i] == i);
		}

		tracker.clear();

		allocator.make_tracked<Spy>(0, tracker);
		size_t marker = allocator.save();

		allocator.make_tracked<Spy>(1, tracker);
		allocator.make_tracked<Spy>(2, tracker);
		allocator.restore(marker);

		REQUIRE(tracker.size() == 2);
		CHECK(tracker[0] == 2);
		CHECK(tracker[1] == 1);

		tracker.clear();
	}

	REQUIRE(tracker.size() == 1);
	CHECK(tracker[0] == 0);
}

TEST_CASE("move constructor")
{
	std::vector<int> tracker = {};

	{
		arena::LinearAllocator allocator_a(1024);

		allocator_a.make_tracked<Spy>(0, tracker);

		allocator_a.try_allocate(1, 1);

		size_t capacity = allocator_a.capacity();
		size_t used = allocator_a.used();

		arena::LinearAllocator allocator_b = std::move(allocator_a);

		CHECK(allocator_a.capacity() == 0);
		CHECK(allocator_a.used() == 0);

		CHECK(allocator_b.capacity() == capacity);
		CHECK(allocator_b.used() == used);

		REQUIRE(tracker.size() == 0);
	}

	REQUIRE(tracker.size() == 1);
}

TEST_CASE("Move assignment")
{
	std::vector<int> tracker = {};

	{
		arena::LinearAllocator allocator_a(1024);
		arena::LinearAllocator allocator_b(1024);

		allocator_a.make_tracked<Spy>(0, tracker);
		allocator_b.make_tracked<Spy>(1, tracker);

		allocator_b = std::move(allocator_a);

		REQUIRE(tracker.size() == 1);
		CHECK(tracker[0] == 1);

		CHECK(allocator_a.capacity() == 0);
		CHECK(allocator_a.used() == 0);
	}

	REQUIRE(tracker.size() == 2);
	CHECK(tracker[0] == 1);
	CHECK(tracker[1] == 0);
}

#ifndef NDEBUG
TEST_CASE("peak after move")
{
	arena::LinearAllocator allocator_a(1024);

	allocator_a.try_allocate(2, 1);

	allocator_a.reset();
	CHECK(allocator_a.used() == 0);

	size_t peak = allocator_a.peak();
	REQUIRE(peak == 2);

	arena::LinearAllocator allocator_b = std::move(allocator_a);

	CHECK(allocator_b.peak() == peak);
	CHECK(allocator_a.peak() == 0);
}
#endif // !NDEBUG

TEST_CASE("pmr arena test")
{
	arena::LinearAllocator allocator(1024);

	arena::PmrArena arena(allocator);

	std::pmr::vector<int> v(&arena);
	v.reserve(10);

	for (int i = 0; i < 10; i++)
	{
		v.push_back(i);
	}

	size_t used = allocator.used();
	REQUIRE(used > 0);

	for (int i = 0; i < 10; i++)
	{
		CHECK(v[i] == i);
	}

	std::pmr::unordered_map<int, int> map(&arena);
	map.reserve(10);

	for (int i = 0; i < 10; i++)
	{
		map[i] = i * 2;
	}

	REQUIRE(allocator.used() > used);

	for (int i = 0; i < 10; i++)
	{
		CHECK(map[i] == i * 2);
	}

	std::pmr::vector<int> v2(&arena);

	CHECK_THROWS_AS(v2.reserve(1000), std::bad_alloc);
}

TEST_CASE("temp")
{
	int* arr = new int[] {1, 2, 3, 4};

	int temp = arr[4];

	CHECK(temp == temp);

	delete[] arr;
}
