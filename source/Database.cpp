#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\Constants.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\Logger.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\SSTableReader.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\Utils.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\MemTable.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\Database.h"


Database::Database() : m_sequence_counter{ 0 }
{
	// Load the file counter from metadata
	std::string metadata_filename{ "metadata.bin" };
	std::ifstream metadata_file(metadata_filename, std::ios::binary);
	if (metadata_file)
	{
		metadata_file.read(reinterpret_cast<char*>(&m_file_counter), sizeof(m_file_counter));
	}
	else
	{
		m_file_counter = 0;
	}

	try
	{
		// Rebuild timestamp index from SSTables on startup and rubuild seconsary indexes
		for (int i{ 0 }; i < m_file_counter; i++)
		{
			auto entries = SSTableReader::read_all_entries("sstable_" + std::to_string(i) + ".bin");
			for (const auto& entry : entries)
			{
				m_memtable.add_to_timestamp_index(entry.timestamp, entry.key);
				for (const auto& column : m_memtable.get_secondary_index_columns())
				{
					m_memtable.add_to_secondary_index(column, Utils::extract_column_value(entry.value, column), entry.key);
				}
			}
		}
	}
	catch (const std::bad_alloc& e)
	{
		global_logger.log(LogLevel::ERROR, "Memory allocation failed in Database constructor: " + std::string(e.what()));
		throw MemoryError{ "Memory allocation failed in Database constructor: " + std::string(e.what()) };
	}

}

std::string Database::get(const std::string& key)
{
	// Check MemTable first
	std::string mem_value{ m_memtable.get(key) };
	if (!mem_value.empty())
		return Utils::handle_tombstone(mem_value);

	// Check SSTables (reverse order for latest values)
	for (int i{ static_cast<int>(m_memtable.get_fileCounter()) - 1 }; i >= 0; i--)
	{
		std::string sst_value = SSTableReader::get("sstable_" + std::to_string(i) + ".bin", key);
		if (!sst_value.empty())
			return Utils::handle_tombstone(sst_value);
	}

	return "Key not found\n";
}

void Database::put(const std::string& key, const std::string& value)
{
	uint64_t seq = ++m_sequence_counter;
	auto timestamp = std::chrono::system_clock::now(); // get current time
	m_memtable.put(key, value, seq, timestamp);
}

void Database::del(const std::string& key)
{
	uint64_t seq = ++m_sequence_counter;
	auto timestamp = std::chrono::system_clock::now(); // get current time
	m_memtable.del(key, seq, timestamp);
}

void Database::add_index_column(const std::string& column)
{
	m_memtable.add_index_column(column);
}

std::vector<std::string> Database::get_secondary_index_columns() const
{
	return m_memtable.get_secondary_index_columns();
}

std::vector<std::string> Database::get_by_column(const std::string& column, const std::string& value)
{
	return m_memtable.get_by_column(column, value);
}

std::vector<std::string> Database::get_by_column_range(const std::string& column, const std::string& start_value, const std::string& end_value)
{
	return m_memtable.get_by_column_range(column, start_value, end_value);
}

std::vector<std::string> Database::get_keys_modified_after(std::chrono::system_clock::time_point time)
{
	return m_memtable.get_keys_modified_after(time);
}

std::vector<std::string> Database::get_keys_modified_in_range(std::chrono::system_clock::time_point start_time, std::chrono::system_clock::time_point end_time)
{
	return m_memtable.get_keys_modified_in_range(start_time, end_time);
}

std::string Database::handle_tombstone(const std::string& value)
{
	return (value[0] == Constants::TOMBSTONE) ? "" : value;
}

void Database::add_to_secondary_index(const std::string& column, const std::string& value, const std::string& primary_key)
{
	m_memtable.add_to_secondary_index(column, value, primary_key);
}

	
