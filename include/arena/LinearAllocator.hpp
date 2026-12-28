#pragma once
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <new>
#include <type_traits>
#include <utility>

namespace arena
{
	class LinearAllocator
	{
	public:
		explicit LinearAllocator(std::size_t capacity);

		LinearAllocator(LinearAllocator&& o) noexcept;
		LinearAllocator& operator=(LinearAllocator&& o) noexcept;

		LinearAllocator(const LinearAllocator&) = delete;
		LinearAllocator& operator=(const LinearAllocator&) = delete;

		~LinearAllocator();

		void* allocate(std::size_t size, std::size_t alignment = alignof(std::max_align_t));

		void* try_allocate(std::size_t size, std::size_t alignment = alignof(std::max_align_t)) noexcept;

		void reset() noexcept;

		std::size_t save() const noexcept;

		void restore(std::size_t marker);

		std::size_t used() const noexcept;
		std::size_t remaining() const noexcept;
		std::size_t capacity() const noexcept;
#ifndef NDEBUG
		std::size_t peak() const noexcept;
#endif // !NDEBUG



		template<typename T, typename... Args>
		T* make(Args&&... args)
		{
			static_assert(std::is_trivially_destructible_v <T>, "use make_tracked, or a trivially destructible type");

			void* mem = allocate(sizeof(T), alignof(T));
			return new (mem) T(std::forward<Args>(args)...);
		}

		template<typename T, typename... Args>
		T* make_tracked(Args&&... args)
		{
			void* recordMem = allocate(sizeof(Record), alignof(Record));
			Record* record = new (recordMem) Record();

			void* mem = allocate(sizeof(T), alignof(T));
			T* obj = new (mem) T(std::forward<Args>(args)...);

			record->func = &destroy<T>;
			record->obj = obj;
			record->prev = m_head;

			m_head = record;

			return obj;
		}

		template<typename T>
		T* make_array(std::size_t count)
		{
			static_assert(std::is_trivially_destructible_v <T>, "use make_tracked, or a trivially destructible type");

			if (count > (std::numeric_limits<std::size_t>::max() / sizeof(T)))
			{
				throw std::bad_alloc();
			}

			void* mem = allocate(sizeof(T) * count, alignof(T));
			T* arr = static_cast<T*>(mem);
			for (std::size_t i = 0; i < count; ++i)
				new (arr + i) T();
			return arr;
		}
	private:
		static constexpr unsigned char DEBUG_FILL_BYTE = 0xCD;

		struct Record
		{
			void* obj;
			void(*func)(void*);
			Record* prev;
		};

		std::byte* m_buffer;
		std::size_t     m_capacity;
		std::size_t     m_offset;
		std::size_t m_peak = 0;


		Record* m_head = nullptr;

		template<typename T>
		static void destroy(void* p)
		{
			static_cast<T*>(p)->~T();
		}

		void clear_objects() noexcept;
		static void fill_memory(std::byte* start, std::byte* end) noexcept;
	};

	inline LinearAllocator::LinearAllocator(std::size_t capacity) : m_capacity(capacity), m_offset(0)
	{
		m_buffer = static_cast<std::byte*>(::operator new(m_capacity));
	}

	inline LinearAllocator::LinearAllocator(LinearAllocator&& o) noexcept : m_buffer(o.m_buffer), m_capacity(o.m_capacity), m_offset(o.m_offset), m_head(o.m_head)
	{
		o.m_head = nullptr;
		o.m_buffer = nullptr;
#ifndef NDEBUG
		m_peak = o.m_peak;
		o.m_peak = 0;
#endif // !NDEBUG

		o.m_capacity = o.m_offset = 0;
	}

	inline LinearAllocator& LinearAllocator::operator=(LinearAllocator&& o) noexcept
	{
		if (&o == this)
		{
			return *this;
		}

		this->clear_objects();

		::operator delete(m_buffer);

		m_buffer = o.m_buffer;
		m_capacity = o.m_capacity;
		m_offset = o.m_offset;
		m_head = o.m_head;
#ifndef NDEBUG
		m_peak = o.m_peak;
#endif // !NDEBUG

		o.m_buffer = nullptr;
		o.m_head = nullptr;
#ifndef NDEBUG
		o.m_peak = 0;
#endif // !NDEBUG
		o.m_capacity = o.m_offset = 0;

		return *this;
	}

	inline LinearAllocator::~LinearAllocator()
	{
		clear_objects();

		::operator delete(m_buffer);
	}

	inline void* LinearAllocator::try_allocate(std::size_t size, std::size_t alignment) noexcept
	{
		assert(alignment != 0 && "alignment must be non zero");
		assert((alignment & (alignment - 1)) == 0 && "alignment must be power of two");

		std::uintptr_t current = reinterpret_cast<std::uintptr_t>(m_buffer) + m_offset;

		std::uintptr_t aligned = (current + alignment - 1) & ~(alignment - 1);

		std::size_t padding = aligned - current;

		if (padding > remaining() || size > remaining() - padding)
		{
			return nullptr;
		}

		m_offset += padding + size;

#ifndef NDEBUG
		if (m_peak < used())
		{
			m_peak = used();
		}
#endif // !NDEBUG

		return reinterpret_cast<void*>(aligned);
	}

	inline void* LinearAllocator::allocate(std::size_t size, std::size_t alignment)
	{
		void* ptr = try_allocate(size, alignment);

		if (ptr == nullptr)
		{
			throw std::bad_alloc();
		}

		return ptr;
	}

	inline void LinearAllocator::reset() noexcept
	{
		clear_objects();

#ifndef NDEBUG
		fill_memory(m_buffer, m_buffer + used());
#endif // !NDEBUG

		m_offset = 0;
	}

	inline std::size_t LinearAllocator::save() const noexcept
	{
		return m_offset;
	}

	inline void LinearAllocator::restore(std::size_t marker)
	{
		assert(marker <= m_offset);

		while (m_head != nullptr)
		{
			std::byte* recordptr = reinterpret_cast<std::byte*>(m_head);

			if (recordptr >= (m_buffer + marker))
			{
				m_head->func(m_head->obj);
				m_head = m_head->prev;
				continue;
			}

			break;
		}

#ifndef NDEBUG
		fill_memory(m_buffer + marker, m_buffer + m_offset);
#endif // !NDEBUG

		m_offset = marker;
	}

	inline std::size_t LinearAllocator::used()      const noexcept { return m_offset; }
	inline std::size_t LinearAllocator::remaining() const noexcept { return m_capacity - m_offset; }
	inline std::size_t LinearAllocator::capacity()  const noexcept { return m_capacity; }

#ifndef NDEBUG
	inline std::size_t LinearAllocator::peak() const noexcept
	{
		return m_peak;
	}
#endif // !NDEBUG


	inline void LinearAllocator::clear_objects() noexcept
	{
		while (m_head != nullptr)
		{
			m_head->func(m_head->obj);
			m_head = m_head->prev;
		}
	}

	inline void LinearAllocator::fill_memory(std::byte* start, std::byte* end) noexcept
	{
		assert(end >= start && "end cannot be less than start");

		if (start == nullptr || end == nullptr)
		{
			return;
		}

		std::size_t size = end - start;

		std::memset(start, DEBUG_FILL_BYTE, size);
	}
}
