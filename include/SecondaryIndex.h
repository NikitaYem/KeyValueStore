#pragma once
#include "Logger.h"
#include <vector>
#include <unordered_map>
#include <map>
#include <shared_mutex>

class SecondaryIndex
{
private:
	// Map of column name to index (value -> primary keys)
	std::unordered_map<std::string, std::multimap<std::string, std::string>> indexes{};
	mutable std::shared_mutex m_mutex{};
public:
	void add_column(const std::string& column);
	void add(const std::string& column, const std::string& value, const std::string& primary_key);
	void remove(const std::string& column, const std::string& value, const std::string& primary_key);
	std::vector<std::string> get(const std::string& column, const std::string& value);
	std::vector<std::string> get_range(const std::string& column, const std::string& start_value, const std::string& end_value);
	std::vector<std::string> get_columns() const;
	void clear();
	const std::unordered_map<std::string, std::multimap<std::string, std::string>>& get_indexes() const;
};