// TextMap.cpp: class TextMap, one entry of the compiler's text map.

#include "pch.h"
#include "TextMap.h"

TextMap::TextMap( const ip_t ip, const textpos_t start, const textpos_t stop ) :
	m_ip( ip ), m_start( start ), m_stop( stop )
{
}

TextMap::TextMap() :
	m_ip( ip_t::npos ), m_start( textpos_t::npos ), m_stop( textpos_t::npos )
{
}
