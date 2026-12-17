// Primitive.cpp: the primitives' calling convention (Primitive.h)

#include "pch.h"
#include "Ist.h"

#include "Primitive.h"

#ifdef _DEBUG
#include "Interpreter.h"
#include "ObjectPrinter.h"
#endif

Oop* Primitive::Failure( _PrimitiveFailureCode failureCode )
{
	const Oop code = static_cast<Oop>( failureCode );
	ASSERT( IsIntegerObject( code ) );
	return reinterpret_cast<Oop*>( static_cast<uintptr_t>( code ) );
}

Oop Primitive::FailureCode( Oop* result )
{
	ASSERT( IsIntegerObject( result ) );
	return static_cast<Oop>( reinterpret_cast<uintptr_t>( result ) );
}

Oop* Primitive::Unused( Oop* const, primargcount_t )
{
#ifdef _DEBUG
	auto primitiveIndex = Interpreter::m_registers.m_oopNewMethod->m_location->m_header.primitiveIndex;
	Trace() << L"Unused primitive " << primitiveIndex << " in " << Interpreter::m_registers.m_oopNewMethod << std::endl;
#endif

	return Failure( _PrimitiveFailureCode::NotImplemented );
}
