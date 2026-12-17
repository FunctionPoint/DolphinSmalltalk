#pragma once

// TextRange.h: positions in the source text being compiled. textpos_t is a
// position (an index into the text, with npos for none), and TextRange a range
// of them. The lexer gives each token a range, and the compiler records them in
// its scopes, temporaries, errors and the text map that links each instruction
// to its source for the debugger.

#include "EnumHelpers.h"

enum class textpos_t : intptr_t {
	npos = -1,
	start
};
ENABLE_INT_OPERATORS( textpos_t )

// A range of positions in the source text, from m_start to m_stop inclusive. An empty range has m_stop before
// m_start; the default range starts at the beginning of the text and is empty (m_stop is npos).

class TextRange
{
public:
	explicit TextRange( textpos_t start = textpos_t::start, textpos_t stop = textpos_t::npos );

	// The number of positions in the range: 0 or less if it's empty
	intptr_t Span() const;

	textpos_t m_start;
	textpos_t m_stop;
};
