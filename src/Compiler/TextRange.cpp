// TextRange.cpp: class TextRange, a range of positions in the source text.

#include "pch.h"
#include "TextRange.h"

TextRange::TextRange( textpos_t start, textpos_t stop ) :
	m_start( start ), m_stop( stop )
{
}

intptr_t TextRange::Span() const
{
	return static_cast<intptr_t>( m_stop ) - static_cast<intptr_t>( m_start ) + 1;
}
