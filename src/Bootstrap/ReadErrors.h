#pragma once

// ReadErrors.h: the errors that the readers of the sources find, each with its
// file and line (ReadErrors.cpp)

#include <filesystem>
#include <string>
#include <vector>

class ReadErrors
{
public:
	void Add( const std::filesystem::path& file, int line, const std::string& message );

	size_t Count() const;

	// Each error as "file(line): message"
	const std::vector<std::string>& Messages() const;

private:
	std::vector<std::string> m_messages;
};
