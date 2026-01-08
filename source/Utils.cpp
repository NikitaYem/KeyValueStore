#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\Utils.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\Logger.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\Constants.h"
#include <sstream>


std::string Utils::extract_column_value(const std::string& value, const std::string& column)
{
	size_t column_index{ 0 };
	std::string token{};
	std::stringstream ss(value);

	try {
		size_t column_number = std::stoul(column.substr(6)); // Extract number from "columnX"
		while (std::getline(ss, token, ',')) {
			if (column_index == column_number) {
				return token;
			}
			column_index++;
		}
	}
	catch (const std::runtime_error&) {
		global_logger.log(LogLevel::ERROR, "Invalid column format: " + column);
		throw std::runtime_error{ "Invalid column format: " + column };
	}

	return "";
}

std::string Utils::handle_tombstone(const std::string& value)
{
	return (value[0] == Constants::TOMBSTONE) ? "" : value;
}
