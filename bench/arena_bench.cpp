#include <benchmark/benchmark.h>
#include <string>

static void BM_MakeString(benchmark::State& state)
{
	for (auto _ : state)                 // only this loop is timed
	{
		std::string s(100, 'x');         // the work being measured
		char* p = s.data();
		benchmark::DoNotOptimize(p);     // "someone may use this"
	}
}
BENCHMARK(BM_MakeString);                // register the benchmark
BENCHMARK_MAIN();