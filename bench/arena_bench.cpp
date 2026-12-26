#include <arena/LinearAllocator.hpp>
#include <benchmark/benchmark.h>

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
BENCHMARK(BM_ArenaAlloc)->Arg(16)->Arg(64)->Arg(256);
BENCHMARK_MAIN();