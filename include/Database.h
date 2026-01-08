#pragma once
#include "MemTable.h"
#include "Constants.h"
#include <vector>
#include <chrono>

class Database
{
public:
	Database();
	std::string get(const std::string& key);
	void put(const std::string& key, const std::string& value);
	void del(const std::string& key);
	void add_index_column(const std::string& column);
	std::vector<std::string> get_secondary_index_columns() const;
	std::vector<std::string> get_by_column(const std::string& column, const std::string& value);
	std::vector<std::string> get_by_column_range(const std::string& column, const std::string& start_value, const std::string& end_value);
	std::vector<std::string> get_keys_modified_after(std::chrono::system_clock::time_point time);
	std::vector<std::string> get_keys_modified_in_range(std::chrono::system_clock::time_point start_time, std::chrono::system_clock::time_point end_time);
private:
	std::string handle_tombstone(const std::string& value);
	void add_to_secondary_index(const std::string& column, const std::string& value, const std::string& primary_key);

	MemTable m_memtable{1024 * 1024};
	std::atomic<uint64_t> m_sequence_counter{};
	int m_file_counter{ 0 };
};