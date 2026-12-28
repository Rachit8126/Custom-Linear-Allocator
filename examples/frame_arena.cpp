#include <arena/LinearAllocator.hpp>
#include <cstddef>
#include <iostream>

struct Particle
{
	float x, y, vx, vy;

	Particle() = default;

	Particle(float x, float y, float vx, float vy) : x(x), y(y), vx(vx), vy(vy)
	{

	}
};

int main()
{
	const std::size_t count = 10000;

	arena::LinearAllocator allocator(count * sizeof(Particle));

	for (std::size_t frame = 0; frame < 10; frame++)
	{
		Particle* particles = allocator.make_array<Particle>(count);

		for (std::size_t i = 0; i < count; i++)
		{
			particles[i].vx = 1;
			particles[i].vy = 1;
		}

		for (std::size_t j = 0; j < count; j++)
		{
			particles[j].x += particles[j].vx;
			particles[j].y += particles[j].vy;
		}

		std::cout << "Frame Number: " << frame << "; " << "Used: " << allocator.used() << "\n";

		allocator.reset();

		std::cout << "Frame Number: " << frame << "; " << "Used after reset: " << allocator.used() << "\n";
	}
}