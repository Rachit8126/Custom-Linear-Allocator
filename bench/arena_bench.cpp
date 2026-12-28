#include <algorithm>
#include <arena/LinearAllocator.hpp>
#include <benchmark/benchmark.h>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory_resource>
#include <random>
#include <vector>

static std::vector<std::size_t> make_sizes(std::size_t length)
{
	const std::size_t pattern[] = { 16, 64, 256 };
	std::vector<std::size_t> result(1000);

	if (length == 0)
	{
		for (std::size_t i = 0; i < result.size(); i++)
		{
			result[i] = pattern[i % 3];
		}

		return result;
	}

	for (std::size_t i = 0; i < result.size(); i++)
	{
		result[i] = length;
	}

	return result;
}

static std::size_t total_of(const std::vector<std::size_t>& sizes)
{
	std::size_t total = 0;

	for (auto& size : sizes)
	{
		total += size;
	}

	return total;
}

static void BM_ArenaAlloc(benchmark::State& state)
{
	const auto length = state.range(0);

	std::vector<std::size_t> sizes = make_sizes(length);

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

	std::vector<std::size_t> sizes = make_sizes(length);

	for (auto _ : state)
	{
		for (std::size_t i = 0; i < 1000; i++)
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

	std::vector<std::size_t> sizes = make_sizes(length);

	for (auto _ : state)
	{
		for (std::size_t i = 0; i < 1000; i++)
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

	std::vector<std::size_t> sizes = make_sizes(length);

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

	std::vector<std::size_t> sizes = make_sizes(length);

	for (auto _ : state)
	{
		for (int i = 0; i < 1000; i++)
		{
			std::size_t size = sizes[i];
			benchmark::DoNotOptimize(size);
		}
	}
}

struct Node
{
	int value;
	Node* next;

	Node(int value) : value(value)
	{
		next = nullptr;
	}
};

static int TraverseAndSum(Node* start)
{
	int sum = 0;
	Node* node = start;

	while (node != nullptr)
	{
		sum += node->value;
		node = node->next;
	}

	return sum;
}

static void LinkNodes(std::vector<Node*>& nodes)
{
	for (std::size_t i = 1; i < nodes.size(); i++)
	{
		nodes[i - 1]->next = nodes[i];
	}
}

static void BM_TraverseArena(benchmark::State& state)
{
	const auto count = state.range(0);

	arena::LinearAllocator allocator(count * sizeof(Node));

	std::vector<Node*> nodes;

	for (std::int64_t i = 0; i < count; i++)
	{
		Node* node = allocator.make<Node>(10);
		nodes.push_back(node);
	}

	LinkNodes(nodes);

	for (auto _ : state)
	{
		int sum = TraverseAndSum(nodes[0]);

		benchmark::DoNotOptimize(sum);
	}

	state.SetItemsProcessed(state.iterations() * count);
}

static void BM_TraverseHeap(benchmark::State& state)
{
	const auto count = state.range(0);

	std::vector<Node*> nodes;

	for (std::int64_t i = 0; i < count; i++)
	{
		Node* node = new Node(10);
		nodes.push_back(node);
	}

	LinkNodes(nodes);

	for (auto _ : state)
	{
		int sum = TraverseAndSum(nodes[0]);

		benchmark::DoNotOptimize(sum);
	}

	for (auto& node : nodes)
	{
		delete node;
	}

	state.SetItemsProcessed(state.iterations() * count);
}

static void BM_TraverseHeapScattered(benchmark::State& state)
{
	const auto count = state.range(0);

	std::vector<Node*> nodes;

	for (std::int64_t i = 0; i < count; i++)
	{
		Node* node = new Node(10);
		nodes.push_back(node);
	}

	std::mt19937 rng(45);
	std::shuffle(nodes.begin(), nodes.end(), rng);

	LinkNodes(nodes);

	for (auto _ : state)
	{
		int sum = TraverseAndSum(nodes[0]);

		benchmark::DoNotOptimize(sum);
	}

	for (auto& node : nodes)
	{
		delete node;
	}

	state.SetItemsProcessed(state.iterations() * count);
}

struct Particle
{
	float x, y, vx, vy;

	Particle(float x, float y, float vx, float vy)
	{
		this->x = x;
		this->y = y;
		this->vx = vx;
		this->vy = vy;
	}
};

static void SetTimeCounters(std::vector<double>& frameTimes, benchmark::State& state)
{
	std::sort(frameTimes.begin(), frameTimes.end());

	double p50_us = frameTimes[frameTimes.size() / 2];
	double p99_us = frameTimes[frameTimes.size() * 99 / 100];
	double max_us = frameTimes.back();

	state.counters["p50_us"] = p50_us;
	state.counters["p99_us"] = p99_us;
	state.counters["max_us"] = max_us;
}

static void BM_FrameArena(benchmark::State& state)
{
	arena::LinearAllocator allocator(10000 * sizeof(Particle));

	std::vector<Particle*> particles(10000);
	std::vector<double> frameTimes;
	frameTimes.reserve(10000);

	for (auto _ : state)
	{
		float sum = 0;
		auto start = std::chrono::steady_clock::now();

		for (std::size_t i = 0; i < particles.size(); i++)
		{
			particles[i] = allocator.make<Particle>(0, 0, 5, 5);
		}

		for (std::size_t i = 0; i < particles.size(); i++)
		{
			particles[i]->x += particles[i]->vx;
			particles[i]->y += particles[i]->vy;

			sum += particles[i]->x;
		}

		benchmark::DoNotOptimize(sum);
		allocator.reset();

		auto end = std::chrono::steady_clock::now();

		frameTimes.push_back(std::chrono::duration<double, std::micro>(end - start).count());
	}

	SetTimeCounters(frameTimes, state);
}

static void BM_FrameHeap(benchmark::State& state)
{
	std::vector<Particle*> particles(10000);
	std::vector<double> frameTimes;
	frameTimes.reserve(10000);

	for (auto _ : state)
	{
		float sum = 0;
		auto start = std::chrono::steady_clock::now();

		for (std::size_t i = 0; i < particles.size(); i++)
		{
			particles[i] = new Particle(0, 0, 5, 5);
		}

		for (std::size_t i = 0; i < particles.size(); i++)
		{
			particles[i]->x += particles[i]->vx;
			particles[i]->y += particles[i]->vy;

			sum += particles[i]->x;
		}

		benchmark::DoNotOptimize(sum);

		for (auto& particle : particles)
		{
			delete particle;
		}

		auto end = std::chrono::steady_clock::now();

		frameTimes.push_back(std::chrono::duration<double, std::micro>(end - start).count());
	}

	SetTimeCounters(frameTimes, state);
}

BENCHMARK(BM_ArenaAlloc)->Arg(0)->Arg(16)->Arg(64)->Arg(256);
BENCHMARK(BM_Monotonic)->Arg(0)->Arg(16)->Arg(64)->Arg(256);
BENCHMARK(BM_NewDelete)->Arg(0)->Arg(16)->Arg(64)->Arg(256);
BENCHMARK(BM_Malloc)->Arg(0)->Arg(16)->Arg(64)->Arg(256);
BENCHMARK(BM_Control)->Arg(0)->Arg(16)->Arg(64)->Arg(256);

BENCHMARK(BM_TraverseArena)->Arg(1000)->Arg(10000)->Arg(100000)->Arg(1000000);
BENCHMARK(BM_TraverseHeap)->Arg(1000)->Arg(10000)->Arg(100000)->Arg(1000000);
BENCHMARK(BM_TraverseHeapScattered)->Arg(1000)->Arg(10000)->Arg(100000)->Arg(1000000);

BENCHMARK(BM_FrameArena)->Iterations(10000);
BENCHMARK(BM_FrameHeap)->Iterations(10000);

BENCHMARK_MAIN();