#pragma once
#include <string>

namespace Utils
{
	std::string extract_column_value(const std::string& value, const std::string& column);
	std::string handle_tombstone(const std::string& value);
}