#include <arena/LinearAllocator.hpp>
#include <benchmark/benchmark.h>
#include <cstddef>
#include <cstdlib>
#include <memory_resource>
#include <vector>

static std::vector<size_t> make_sizes(size_t length)
{
	const size_t pattern[] = { 16, 64, 256 };
	std::vector<size_t> result(1000);

	if (length == 0)
	{
		for (size_t i = 0; i < result.size(); i++)
		{
			result[i] = pattern[i % 3];
		}

		return result;
	}

	for (size_t i = 0; i < result.size(); i++)
	{
		result[i] = length;
	}

	return result;
}

static size_t total_of(const std::vector<size_t>& sizes)
{
	size_t total = 0;

	for (auto& size : sizes)
	{
		total += size;
	}

	return total;
}

static void BM_ArenaAlloc(benchmark::State& state)
{
	const auto length = state.range(0);

	std::vector<size_t> sizes = make_sizes(length);

	arena::LinearAllocator allocator(total_of(sizes));

	for (auto _ : state)
	{
		for (int i = 0; i < 1000; i++)
		{
			void* p = allocator.allocate(sizes[i]);
			benchmark::DoNotOptimize(p);
		}

		allocator.reset();
	}
}

static void BM_NewDelete(benchmark::State& state)
{
	const auto length = state.range(0);

	std::vector<void*> v(1000);

	std::vector<size_t> sizes = make_sizes(length);

	for (auto _ : state)
	{
		for (size_t i = 0; i < 1000; i++)
		{
			void* ptr = ::operator new(sizes[i]);
			v[i] = ptr;
			benchmark::DoNotOptimize(ptr);
		}

		for (auto ptr : v)
		{
			::operator delete(ptr);
		}
	}
}

static void BM_Malloc(benchmark::State& state)
{
	const auto length = state.range(0);

	std::vector<void*> v(1000);

	std::vector<size_t> sizes = make_sizes(length);

	for (auto _ : state)
	{
		for (size_t i = 0; i < 1000; i++)
		{
			void* ptr = std::malloc(sizes[i]);
			v[i] = ptr;
			benchmark::DoNotOptimize(ptr);
		}

		for (auto ptr : v)
		{
			std::free(ptr);
		}
	}
}

static void BM_Monotonic(benchmark::State& state)
{
	const auto length = state.range(0);

	std::vector<size_t> sizes = make_sizes(length);

	std::vector<std::byte> buffer_v(total_of(sizes));

	for (auto _ : state)
	{
		std::pmr::monotonic_buffer_resource pool(buffer_v.data(), buffer_v.size(), std::pmr::null_memory_resource());

		for (int i = 0; i < 1000; i++)
		{
			void* p = pool.allocate(sizes[i]);
			benchmark::DoNotOptimize(p);
		}

		pool.release();
	}

}

static void BM_Control(benchmark::State& state)
{
	const auto length = state.range(0);

	std::vector<size_t> sizes = make_sizes(length);

	for (auto _ : state)
	{
		for (int i = 0; i < 1000; i++)
		{
			size_t size = sizes[i];
			benchmark::DoNotOptimize(size);
		}
	}
}

BENCHMARK(BM_ArenaAlloc)->Arg(0)->Arg(16)->Arg(64)->Arg(256);
BENCHMARK(BM_Monotonic)->Arg(0)->Arg(16)->Arg(64)->Arg(256);
BENCHMARK(BM_NewDelete)->Arg(0)->Arg(16)->Arg(64)->Arg(256);
BENCHMARK(BM_Malloc)->Arg(0)->Arg(16)->Arg(64)->Arg(256);
BENCHMARK(BM_Control)->Arg(0)->Arg(16)->Arg(64)->Arg(256);
BENCHMARK_MAIN();