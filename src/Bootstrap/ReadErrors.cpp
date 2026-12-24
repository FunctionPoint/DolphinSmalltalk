// ReadErrors.cpp: the errors that the readers of the sources find (ReadErrors.h)

#include "pch.h"
#include "Ist.h"
#include "ReadErrors.h"

void ReadErrors::Add( const std::filesystem::path& file, int line, const std::string& message )
{
	std::u8string path = file.u8string();
	std::string text( path.begin(), path.end() );
	if( line > 0 )
		text += "(" + std::to_string( line ) + ")";
	text += ": " + message;
	m_messages.push_back( text );
}

size_t ReadErrors::Count() const
{
	return m_messages.size();
}

const std::vector<std::string>& ReadErrors::Messages() const
{
	return m_messages;
}
