#include <arena/LinearAllocator.hpp>
#include <arena/PmrArena.hpp>
#include <arena/ScopedMarker.hpp>
#include <iostream>
#include <unordered_map>

class TestClass
{
private:
	int value = 0;
	bool shouldPrint = false;
public:
	TestClass(int n, bool shouldPrint)
	{
		value = n;
		this->shouldPrint = shouldPrint;
	}

	void CalculateFactorial() const
	{
		long long factorial = 1;

		for (int i = 1; i <= value; i++)
		{
			factorial *= i;
		}

		if (shouldPrint)
		{
			std::cout << "Factorial of " << value << " is: " << factorial << std::endl;
		}
	}
};

static void DefaultAllocatorExample()
{
	arena::LinearAllocator allocator(1024 * 1024 * 100); // 100 MB

	for (int i = 0; i < 100000; i++)
	{
		TestClass* test = allocator.make<TestClass>(10, false);
		test->CalculateFactorial();
	}

	size_t usageBefore = allocator.used();
	std::cout << "Usage before: " << usageBefore << "\n";

	allocator.reset();

	size_t usageAfter = allocator.used();
	std::cout << "Usage after: " << usageAfter << "\n";
}

int main()
{
	DefaultAllocatorExample();
}