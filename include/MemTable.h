#pragma once
#include "SecondaryIndex.h"
#include "Constants.h"
#include <chrono>
#include <vector>
#include <map>

class MemTable
{
public:
	MemTable(size_t flush_threshold);
	void add_index_column(const std::string& column);
	std::vector<std::string> get_secondary_index_columns() const;
	void put(const std::string& key, const std::string& value, uint64_t seq, std::chrono::system_clock::time_point timestamp);
	std::string get(const std::string& key);
	void del(const std::string& key, uint64_t seq, std::chrono::system_clock::time_point timestamp);
	std::vector<std::string> get_by_column(const std::string& column, const std::string& value);
	std::vector<std::string> get_by_column_range(const std::string& column, const std::string& start_value, const std::string& end_value);
	std::vector<std::string> get_keys_modified_after(std::chrono::system_clock::time_point time);
	std::vector<std::string> get_keys_modified_in_range(std::chrono::system_clock::time_point start_time, std::chrono::system_clock::time_point end_time);
	void add_to_secondary_index(const std::string& column, const std::string& value, const std::string& primary_key);
	void add_to_timestamp_index(std::chrono::system_clock::time_point timestamp, const std::string& key);
	uint32_t get_fileCounter() const;
private:
	void flush_to_disk();
	void compact_sstables();
	void merge_sstables(const std::vector<std::string>& input_files, const std::string& output_file);
	
	struct Entry
	{
		std::string value{};
		uint64_t sequence_number{};
		std::chrono::system_clock::time_point timestamp{};
		bool deleted{ false };
	};

	std::shared_mutex m_mutex{};
	std::map<std::string, Entry> m_entries{};
	SecondaryIndex m_secondary_index{};
	std::multimap<std::chrono::system_clock::time_point, std::string> m_timestamp_index{};
	size_t m_current_size{ 0 };
	const size_t m_flush_threshold{ 1024 * 1024 };
	uint32_t m_file_counter{ 0 };
	size_t m_sstable_count{ 0 };
	size_t m_compaction_threshold{ 10 };
};