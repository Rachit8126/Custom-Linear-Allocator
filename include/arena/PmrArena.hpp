#pragma once

#include <memory_resource>

#include "LinearAllocator.hpp"

namespace arena
{
	class PmrArena : public std::pmr::memory_resource
	{
	public:
		explicit PmrArena(LinearAllocator& allocator);
	private:
		LinearAllocator& m_allocator;

		void* do_allocate(std::size_t size, std::size_t alignment) override;
		void do_deallocate(void*, std::size_t, std::size_t) override;
		bool do_is_equal(const memory_resource& that) const noexcept override;
	};

	inline PmrArena::PmrArena(LinearAllocator& allocator) : m_allocator(allocator)
	{}

	inline void* PmrArena::do_allocate(std::size_t size, std::size_t alignment)
	{
		return m_allocator.allocate(size, alignment);
	}

	inline void PmrArena::do_deallocate(void*, std::size_t, std::size_t)
	{}

	inline bool PmrArena::do_is_equal(const memory_resource& that) const noexcept
	{
		return this == &that;
	}
}