#pragma once
#include "LinearAllocator.hpp"

namespace arena
{
	class ScopedMarker
	{
	public:
		explicit ScopedMarker(LinearAllocator& allocator);

		~ScopedMarker() noexcept;

		ScopedMarker(const ScopedMarker&) = delete;
		ScopedMarker& operator=(const ScopedMarker&) = delete;
	private:
		LinearAllocator& m_allocator;
		const std::size_t m_offset;
	};

	inline ScopedMarker::ScopedMarker(LinearAllocator& allocator) : m_allocator(allocator), m_offset(m_allocator.save())
	{}

	inline ScopedMarker::~ScopedMarker() noexcept
	{
		assert(m_offset <= m_allocator.used() && "marker is past the current offset (was reset() called in this scope?)");

		m_allocator.restore(m_offset);
	}
}