#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\SecondaryIndex.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\Constants.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\Logger.h"

// Add a new column to the index
void SecondaryIndex::add_column(const std::string& column)
{
	std::unique_lock lock{ m_mutex };
	if (indexes.find(column) == indexes.end())
	{
		indexes[column] = std::multimap<std::string, std::string>{};
		std::cout << "Added column to secondary index: " << column << '\n';
	}
	else
	{
		global_logger.log(LogLevel::WARN, "Column already exists in secondary index: " + column);
	}
}

// Add an entry to the secondary index
void SecondaryIndex::add(const std::string& column, const std::string& value, const std::string& primary_key)
{
	std::unique_lock lock{ m_mutex };
	try
	{
		auto it = indexes.find(column);
		if (it != indexes.end())
		{
			it->second.emplace(value, primary_key);
			global_logger.log(LogLevel::INFO, "Added entry to secondary index: column=" + column + ", value=" + value + ", primary_key=" + primary_key);
		}
		else
		{
			global_logger.log(LogLevel::ERROR, "Column not indexed: " + column);
			throw std::runtime_error{ "Column not indexed: " + column };
		}
	}
	catch (const std::bad_alloc& e)
	{
		global_logger.log(LogLevel::ERROR, "Memory allocation failed in SecondaryIndex::add: " + std::string(e.what()));
		throw MemoryError{ "Memory allocation failed in SecondaryIndex::add:" + std::string(e.what()) };
	}
}

// Remove an entry from the secondary index
void SecondaryIndex::remove(const std::string& column, const std::string& value, const std::string& primary_key)
{
	std::unique_lock lock{ m_mutex };
	auto it = indexes.find(column);
	if (it != indexes.end())
	{
		auto& index = it->second;
		auto range = index.equal_range(value);
		for (auto itr{ range.first }; itr != range.second; ++itr)
		{
			if (itr->second == primary_key)
			{
				index.erase(itr);
				global_logger.log(LogLevel::INFO, "Removed entry from secondary index: column=" + column + ", value=" + value + ", primary_key=" + primary_key);
				break;
			}
		}
	}
	else
	{
		global_logger.log(LogLevel::ERROR, "Column not indexed: " + column);
		throw std::runtime_error{ "Column not indexed: " + column };
	}
}

std::vector<std::string> SecondaryIndex::get(const std::string& column, const std::string& value)
{
	std::shared_lock lock{ m_mutex };

	std::vector<std::string> result{};
	auto it = indexes.find(column);
	if (it != indexes.end())
	{
		auto& index = it->second;
		auto range = index.equal_range(value);
		for (auto itr{ range.first }; itr != range.second; ++itr)
		{
			result.push_back(itr->second);
		}
		global_logger.log(LogLevel::INFO, "Retirived " + std::to_string(result.size()) + " entries from secondary index: column=" + column + ", value=" + value);
	}
	else
	{
		global_logger.log(LogLevel::ERROR, "Column not indexed: " + column);
		throw std::runtime_error{ "Column not indexed: " + column };
	}

	return result;
}

std::vector<std::string> SecondaryIndex::get_range(const std::string& column, const std::string& start_value, const std::string& end_value)
{
	std::shared_lock lock{ m_mutex };

	std::vector<std::string> result{};
	auto it = indexes.find(column);
	if (it != indexes.end())
	{
		auto& index = it->second;
		auto it_start = index.lower_bound(start_value);
		auto it_end = index.upper_bound(end_value);
		for (; it_start != it_end; ++it_start)
		{
			result.push_back(it_start->second);
		}
	}
	else
	{
		global_logger.log(LogLevel::ERROR, "Column not indexed: " + column);
		throw std::runtime_error{ "Column not indexed: " + column };
	}

	return result;
}

std::vector<std::string> SecondaryIndex::get_columns() const
{
	std::shared_lock lock{ m_mutex };

	std::vector<std::string> columns{};
	for (const auto& pair : indexes)
	{
		columns.push_back(pair.first);
	}
	return columns;
}

void SecondaryIndex::clear() { indexes.clear(); }

const std::unordered_map<std::string, std::multimap<std::string, std::string>>& SecondaryIndex::get_indexes() const { return indexes; }
