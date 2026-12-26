#include <arena/LinearAllocator.hpp>
#include <benchmark/benchmark.h>
#include <cstdlib>
#include <vector>

static void BM_ArenaAlloc(benchmark::State& state)
{
	const auto length = state.range(0);

	arena::LinearAllocator allocator(length * 1000);

	for (auto _ : state)
	{
		for (int i = 0; i < 1000; i++)
		{
			void* p = allocator.allocate(length);
			benchmark::DoNotOptimize(p);
		}

		allocator.reset();
	}

}

static void BM_NewDelete(benchmark::State& state)
{
	const auto length = state.range(0);

	std::vector<void*> v(1000);

	for (auto _ : state)
	{
		for (size_t i = 0; i < 1000; i++)
		{
			void* ptr = ::operator new(length);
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

	for (auto _ : state)
	{
		for (size_t i = 0; i < 1000; i++)
		{
			void* ptr = std::malloc(length);
			v[i] = ptr;
			benchmark::DoNotOptimize(ptr);
		}

		for (auto ptr : v)
		{
			std::free(ptr);
		}
	}
}

BENCHMARK(BM_ArenaAlloc)->Arg(16)->Arg(64)->Arg(256);
BENCHMARK(BM_NewDelete)->Arg(16)->Arg(64)->Arg(256);
BENCHMARK(BM_Malloc)->Arg(16)->Arg(64)->Arg(256);
BENCHMARK_MAIN();