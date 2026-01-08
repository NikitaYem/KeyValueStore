#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\Constants.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\Logger.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\MemTable.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\SSTableUtils.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\Utils.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\SecondaryIndex.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\Database.h"

MemTable::MemTable(size_t flush_threshold = 1024 * 1024) : m_flush_threshold{flush_threshold} {}

// Add a column to the secondary index
void MemTable::add_index_column(const std::string& column)
{
	m_secondary_index.add_column(column);
}

std::vector<std::string> MemTable::get_secondary_index_columns() const
{
	return m_secondary_index.get_columns();
}

// Thread-safe write
void MemTable::put(const std::string& key, const std::string& value, uint64_t seq, std::chrono::system_clock::time_point timestamp)
{
	if (key.empty() || value.empty())
	{
		global_logger.log(LogLevel::ERROR, "Key and value must not be empty");
		throw std::invalid_argument{ "Key and value must not be empty" };
	}
	if (seq == 0)
	{
		global_logger.log(LogLevel::ERROR, "Sequence number must be greater than 0");
		throw std::invalid_argument{ "Sequence number must be greater than 0" };
	}

	std::unique_lock lock{ m_mutex };
	global_logger.log(LogLevel::INFO, "Adding entry: key=" + key + ", value=" + value);
	// Check if key exists and remove old index entries
	auto it = m_entries.find(key);
	if (it != m_entries.end())
	{
		const std::string old_value = it->second.value;
		for (const auto& [column, _] : m_secondary_index.get_indexes())
		{
			const std::string old_column_value = Utils::extract_column_value(old_value, column);
			m_secondary_index.remove("column1", old_column_value, key);
		}
	}

	try
	{
		// Proceed with new entry
		m_entries[key] = { value, seq, timestamp, false }; // Update primary key-value store
	}
	catch (const std::bad_alloc& e)
	{
		global_logger.log(LogLevel::ERROR, "Memory allocation failed in MemTable::put: " + std::string(e.what()));
		throw MemoryError{ "Memory allocation failed in MemTable::put:" + std::string(e.what()) };
	}

	try
	{
		for (const auto& [column, _] : m_secondary_index.get_indexes())
		{
			const std::string new_column_value = Utils::extract_column_value(value, column);
			m_secondary_index.add(column, new_column_value, key); // Update secondary index
		}
	}
	catch (const std::bad_alloc& e)
	{
		global_logger.log(LogLevel::ERROR, "Memory allocation failed in secondary index update: " + std::string(e.what()));
		throw MemoryError{ "Memory allocation failed in secondary index update:" + std::string(e.what()) };
	}

	try
	{
		m_timestamp_index.emplace(timestamp, key);
	}
	catch (const std::bad_alloc& e)
	{
		global_logger.log(LogLevel::ERROR, "Memory allocation failed in timestamp index update: " + std::string(e.what()));
		throw MemoryError{ "Memory allocation failed in timestamp index update:" + std::string(e.what()) };
	}

	m_current_size += key.size() + value.size();

	if (m_current_size >= m_flush_threshold)
	{
		try
		{
			flush_to_disk();
		}
		catch (const std::bad_alloc& e)
		{
			global_logger.log(LogLevel::ERROR, "Memory allocation failed during flush: " + std::string(e.what()));
			throw MemoryError{ "Memory allocation failed during flush:" + std::string(e.what()) };
		}

		m_entries.clear();
		m_timestamp_index.clear();
		m_secondary_index.clear();
		m_current_size = 0;
	}
}

std::string MemTable::get(const std::string& key)
{
	std::shared_lock lock{ m_mutex };
	auto it{ m_entries.find(key) };
	if (it != m_entries.end())
	{
		return it->second.deleted ? std::string(1, Constants::TOMBSTONE) : it->second.value;
	}

	return "";
}

// Thread-safe delete
void MemTable::del(const std::string& key, uint64_t seq, std::chrono::system_clock::time_point timestamp)
{
	std::unique_lock lock{ m_mutex };

	// Check if key exists and remove old index entries
	auto it = m_entries.find(key);
	if (it != m_entries.end())
	{
		const std::string old_value = it->second.value;
		for (const auto& [column, _] : m_secondary_index.get_indexes())
		{
			const std::string old_column_value = Utils::extract_column_value(old_value, column);
			m_secondary_index.remove(column, old_column_value, key);
		}
	}

	try
	{
		m_entries[key] = { "", seq, timestamp, true }; // Tombstone entry
	}
	catch (const std::bad_alloc& e)
	{
		global_logger.log(LogLevel::ERROR, "Memory allocation failed during MemTable::del: " + std::string(e.what()));
		throw MemoryError{ "Memory allocation failed during in MemTable::del:" + std::string(e.what()) };
	}

	try
	{
		m_timestamp_index.emplace(timestamp, key);
	}
	catch (const std::bad_alloc& e)
	{
		global_logger.log(LogLevel::ERROR, "Memory allocation failed in timestamp index update: " + std::string(e.what()));
		throw MemoryError{ "Memory allocation failed in timestmap index update:" + std::string(e.what()) };
	}

	m_current_size += key.size(); // Key contributes to size
	if (m_current_size >= m_flush_threshold)
	{
		try
		{
			flush_to_disk();
		}
		catch (const std::bad_alloc& e)
		{
			global_logger.log(LogLevel::ERROR, "Memory allocation failed duirng flush: " + std::string(e.what()));
			throw MemoryError{ "Memory allocation failed during flush:" + std::string(e.what()) };
		}

		m_entries.clear();
		m_secondary_index.clear();
		m_timestamp_index.clear();
		m_current_size = 0;
	}
}

// Fetch primary keys using secondary index
std::vector<std::string> MemTable::get_by_column(const std::string& column, const std::string& value)
{
	std::shared_lock lock{ m_mutex };
	return m_secondary_index.get(column, value);
}

// Fetch primary keys using secondary index range query
std::vector<std::string> MemTable::get_by_column_range(const std::string& column, const std::string& start_value, const std::string& end_value)
{
	std::shared_lock lock{ m_mutex };
	return m_secondary_index.get_range(column, start_value, end_value);
}

std::vector<std::string> MemTable::get_keys_modified_after(std::chrono::system_clock::time_point time)
{
	std::shared_lock lock{ m_mutex };
	std::vector<std::string> result{};
	auto it = m_timestamp_index.lower_bound(time);
	for (; it != m_timestamp_index.end(); ++it)
	{
		result.push_back(it->second);
	}
	return result;
}

std::vector<std::string> MemTable::get_keys_modified_in_range(std::chrono::system_clock::time_point start_time, std::chrono::system_clock::time_point end_time)
{
	std::shared_lock lock{ m_mutex };
	std::vector<std::string> result{};
	auto it_start = m_timestamp_index.lower_bound(start_time);
	auto it_end = m_timestamp_index.upper_bound(end_time);
	for (; it_start != it_end; ++it_start)
	{
		result.push_back(it_start->second);
	}
	return result;
}

void MemTable::add_to_secondary_index(const std::string& column, const std::string& value, const std::string& primary_key)
{
	m_secondary_index.add(column, value, primary_key);
}

void MemTable::add_to_timestamp_index(std::chrono::system_clock::time_point timestamp, const std::string& key) { m_timestamp_index.emplace(timestamp, key); }
uint32_t MemTable::get_fileCounter() const { return m_file_counter; }

void MemTable::flush_to_disk()
{
	global_logger.log(LogLevel::INFO, "Flushing MemTable to disk");
	// Flush primary key-value store
	std::string primary_filename{ "sstable_" + std::to_string(m_file_counter) + ".bin" };
	std::ofstream primary_file{ primary_filename, std::ios::binary };

	if (!primary_file)
	{
		global_logger.log(LogLevel::ERROR, "Failed to open file: " + primary_filename);
		throw std::runtime_error{ "Failed to open file: " + primary_filename };
	}

	for (const auto& [key, entry] : m_entries)
	{
		SSTableUtils::write_entry(primary_filename, primary_file, key, entry.value, entry.sequence_number, entry.timestamp, entry.deleted);
	}

	// Flush secondary index
	std::string index_filename{ "sstable_index_" + std::to_string(m_file_counter) + ".bin" };
	std::ofstream index_file{ index_filename, std::ios::binary };
	if (!index_file)
	{
		global_logger.log(LogLevel::ERROR, "Failed to open file: " + index_filename);
		throw std::runtime_error{ "Failed to open file: " + index_filename };
	}

	for (const auto& [column, index_map] : m_secondary_index.get_indexes())
	{
		// Write column name
		uint32_t column_length{ static_cast<uint32_t>(column.size()) };
		index_file.write(reinterpret_cast<const char*>(&column_length), sizeof(column_length));
		if (!index_file)
		{
			global_logger.log(LogLevel::ERROR, "Failed to write column length to file: " + index_filename);
			throw std::runtime_error{ "Failed to write column length to file: " + index_filename };
		}
		index_file.write(column.data(), column_length);
		if (!index_file)
		{
			global_logger.log(LogLevel::ERROR, "Failed to write column data to file " + index_filename);
			throw std::runtime_error{ "Failed to write column data to file: " + index_filename };
		}

		// Write number of entries in the index
		uint32_t num_entries{ static_cast<uint32_t>(index_map.size()) };
		index_file.write(reinterpret_cast<const char*>(&num_entries), sizeof(num_entries));
		if (!index_file)
		{
			global_logger.log(LogLevel::ERROR, "Failed to write number of entries to file: " + index_filename);
			throw std::runtime_error{ "Failed to write number of etnries to file: " + index_filename };
		}

		// Write Index entries
		for (const auto& [value, primary_key] : index_map)
		{
			// Write value
			uint32_t val_length{ static_cast<uint32_t>(value.size()) };
			index_file.write(reinterpret_cast<const char*>(&val_length), sizeof(val_length));
			if (!index_file)
			{
				global_logger.log(LogLevel::ERROR, "Failed to write value length to file: " + index_filename);
				throw std::runtime_error{ "Failed to write value legnth to file: " + index_filename };
			}
			index_file.write(value.data(), val_length);
			if (!index_file)
			{
				global_logger.log(LogLevel::ERROR, "Failed to write value data to file: " + index_filename);
				throw std::runtime_error{ "Failed to write value data to file: " + index_filename };
			}

			// Write primary key
			uint32_t key_length{ static_cast<uint32_t>(primary_key.size()) };
			index_file.write(reinterpret_cast<const char*>(&key_length), sizeof(key_length));
			if (!index_file)
			{
				global_logger.log(LogLevel::ERROR, "Failed to write primary key length to file: " + index_filename);
				throw std::runtime_error{ "Failed to write primary key length to file: " + index_filename };
			}
			index_file.write(primary_key.data(), key_length);
			if (!index_file)
			{
				global_logger.log(LogLevel::ERROR, "Failed to write primary key data to file: " + index_filename);
				throw std::runtime_error{ "Failed to write primary key data to file: " + index_filename };
			}
		}
	}

	m_file_counter++;
	m_sstable_count++;
	if (m_sstable_count >= m_compaction_threshold)
	{
		compact_sstables();
		m_sstable_count = 0;
	}

	std::string metadata_filename{ "metadata.bin" };
	std::ofstream metadata_file(metadata_filename, std::ios::binary);
	if (metadata_file)
	{
		metadata_file.write(reinterpret_cast<const char*>(&m_file_counter), sizeof(m_file_counter));
		if (!metadata_file)
		{
			global_logger.log(LogLevel::ERROR, "Failed to write file counter to metadata file: " + metadata_filename);
			throw std::runtime_error{ "Failed to write file counter to metadata file: " + metadata_filename };
		}
	}
	else
	{
		global_logger.log(LogLevel::ERROR, "Failed write metadata file!\n");
		throw std::runtime_error{ "Failed to write metadata file!\n" };
	}
}

void MemTable::compact_sstables()
{
	std::vector<std::string> input_files{};
	for (size_t i{ m_file_counter - m_sstable_count }; i < m_file_counter; i++)
	{
		input_files.push_back("sstable_" + std::to_string(i) + ".bin");
	}

	std::string output_file{ "sstable_compacted" + std::to_string(m_file_counter) + ".bin" };
	merge_sstables(input_files, output_file);

	// Update file counter and remove old SSTables
	m_file_counter++;
	for (const auto& file : input_files)
	{
		std::remove(file.c_str());
	}
}

void MemTable::merge_sstables(const std::vector<std::string>& input_files, const std::string& output_file)
{
	std::ofstream out_file(output_file, std::ios::binary);
	if (!out_file)
	{
		global_logger.log(LogLevel::ERROR, "Failed to open file: " + output_file);
		throw std::runtime_error{ "Failed to open file: " + output_file };
	}

	std::map<std::string, SSTableReader::Entry> merged_data{}; // Key-value map for merged data

	for (const auto& file : input_files)
	{
		auto entries = SSTableReader::read_all_entries(file);
		for (const auto& entry : entries)
		{
			// Keep the entry with the hihgest sequence number
			auto it = merged_data.find(entry.key);
			if (it == merged_data.end() || entry.sequence_number >= it->second.sequence_number)
			{
				merged_data[entry.key] = entry;
			}
		}
	}

	// Write merged data to output file
	for (const auto& [key, entry] : merged_data)
	{
		SSTableUtils::write_entry(output_file, out_file, key, entry.value, entry.sequence_number, entry.timestamp, entry.deleted);
	}
}