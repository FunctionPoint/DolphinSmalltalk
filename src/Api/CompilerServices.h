#pragma once

// CompilerServices.h: the questions that the compiler asks Smalltalk, as an
// interface. While the VM builds the kernel there is no Smalltalk to ask, so
// the kernel builder answers them, through VmApi::SetServices. Each function
// is that of VmApi with the same name, which describes it.

#include "ObjectLayouts.h"

class CompilerServices
{
public:
	virtual ~CompilerServices() = default;

	virtual ObjectPtr InternSymbol( const char* name ) = 0;
	virtual Oop FullBindingFor( Oop scope, const char* name ) = 0;
	virtual Oop LookupKey( Oop dictionary, const char* name ) = 0;
	virtual Oop AtPut( Oop dictionary, const char* name, Oop value ) = 0;
	virtual Oop AllInstVarNames( Oop behavior ) = 0;
	virtual bool CanUnderstand( Oop behavior, Oop selector ) = 0;
	virtual Oop NewNumber( const char* text ) = 0;
	virtual bool UnderstandsArithmetic( Oop literal ) = 0;
	virtual bool IsNegative( Oop number ) = 0;
	virtual Oop EvaluateExpression( Oop method, const char* text, Oop context, Oop pools ) = 0;
	virtual Oop Notify( Oop compiler, Oop arguments ) = 0;
};
