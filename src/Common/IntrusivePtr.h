#pragma once

// IntrusivePtr.h: a pointer to a reference-counted object that keeps its count
// itself (an intrusive count), through its members AddRef() and Release().
// Release() deletes the object when the count reaches zero. Unlike
// std::shared_ptr, a reference can be handed over as a raw pointer (as an APC
// or thread parameter, say) and taken over again with AdoptRef.

// Passed to IntrusivePtr's constructor to take over a reference the caller
// already holds, rather than adding one
struct AdoptRef {
	explicit AdoptRef() = default;
};
inline constexpr AdoptRef adoptRef{};

template <class T>
class IntrusivePtr
{
public:
	IntrusivePtr() = default;

	// Adds a reference
	explicit IntrusivePtr( T* p ) : m_pObj( p )
	{
		AddRef();
	}

	// Takes over a reference the caller holds
	IntrusivePtr( T* p, AdoptRef ) : m_pObj( p )
	{
	}

	IntrusivePtr( const IntrusivePtr& other ) : m_pObj( other.m_pObj )
	{
		AddRef();
	}

	IntrusivePtr( IntrusivePtr&& other ) noexcept : m_pObj( other.m_pObj )
	{
		other.m_pObj = nullptr;
	}

	~IntrusivePtr()
	{
		Release();
	}

	IntrusivePtr& operator=( const IntrusivePtr& other )
	{
		if( other.m_pObj )
			other.m_pObj->AddRef();
		Release();
		m_pObj = other.m_pObj;
		return *this;
	}

	IntrusivePtr& operator=( IntrusivePtr&& other ) noexcept
	{
		if( this != &other ) {
			Release();
			m_pObj = other.m_pObj;
			other.m_pObj = nullptr;
		}
		return *this;
	}

	T* operator->() const
	{
		return m_pObj;
	}

	T& operator*() const
	{
		assert( m_pObj );
		return *m_pObj;
	}

	explicit operator bool() const
	{
		return m_pObj != nullptr;
	}

	// The object, without adding a reference
	T* get() const
	{
		return m_pObj;
	}

private:
	void AddRef()
	{
		if( m_pObj )
			m_pObj->AddRef();
	}

	void Release()
	{
		if( m_pObj )
			m_pObj->Release();
	}

	T* m_pObj = nullptr;
};
