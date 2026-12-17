#pragma once

// TextMap.h: class TextMap, one entry of the text map the compiler builds for
// the debugger: the source text range of the instruction at m_ip. Compiler keeps
// them in instruction order (Compiler.h).

#include "Bytecode.h"
#include "TextRange.h"

class TextMap
{
public:
	explicit TextMap( const ip_t ip, const textpos_t start, const textpos_t stop );
	TextMap();

	ip_t m_ip;
	textpos_t m_start;
	textpos_t m_stop;
};
