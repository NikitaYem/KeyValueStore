#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\SSTableReader.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\Constants.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\Logger.h"
#include <filesystem>

SSTableReader::Entry::Entry() = default;
SSTableReader::Entry::Entry(std::string k, std::string v, uint64_t seq, std::chrono::system_clock::time_point ts, bool del)
	: key{ std::move(k) }, value{ std::move(v) }, sequence_number{ seq }, timestamp{ ts }, deleted{ del } {
}

std::vector<SSTableReader::Entry> SSTableReader::read_all_entries(const std::string& filename)
{
	if (!std::filesystem::exists(filename)) 
	{
		global_logger.log(LogLevel::ERROR, "File does not exist: " + filename);
		throw std::runtime_error{ "File does not exist: " + filename };
	}
	
	std::ifstream file{ filename, std::ios::binary };
	if (!file)
	{
		global_logger.log(LogLevel::ERROR, "Failed to open file: " + filename);
		throw std::runtime_error{ "Failed to open file: " + filename };
	}
	std::vector<Entry> entries{};

	try
	{
		while (file.peek() != EOF)
		{
			// Read Key length
			uint32_t key_length{};
			file.read(reinterpret_cast<char*>(&key_length), sizeof(key_length));
			if (!file)
			{
				global_logger.log(LogLevel::ERROR, "Failed to read the key length from file: " + filename);
				throw std::runtime_error{ "Failed to read key length from file: " + filename };
			}

			// Read key data
			std::string key(key_length, '\0');
			file.read(&key[0], key_length);
			if (!file)
			{
				global_logger.log(LogLevel::ERROR, "Failed to read key data from file: " + filename);
				throw std::runtime_error{ "Failed to read key data from file: " + filename };
			}

			// Read Sequence number
			uint64_t sequence_number{};
			file.read(reinterpret_cast<char*>(&sequence_number), sizeof(sequence_number));
			if (!file)
			{
				global_logger.log(LogLevel::ERROR, "Failed to read sequence number from file: " + filename);
				throw std::runtime_error{ "Failed to read sequence number from file: " + filename };
			}

			// Read timestamp
			int64_t timestamp_ms{};
			file.read(reinterpret_cast<char*>(&timestamp_ms), sizeof(timestamp_ms));
			if (!file)
			{
				global_logger.log(LogLevel::ERROR, "Failed to read timestamp from file: " + filename);
				throw std::runtime_error{ "Failed to read timestamp from file: " + filename };
			}
			auto timestamp = std::chrono::system_clock::time_point(std::chrono::milliseconds(timestamp_ms));

			// Read tombstone flag
			char tombstone{};
			file.read(&tombstone, 1);
			if (!file)
			{
				global_logger.log(LogLevel::ERROR, "Failed to read tombstone flag from file: " + filename);
				throw std::runtime_error{ "Failed to read tombstone flag from file: " + filename };
			}

			// Read value (if not deleted)
			std::string value;
			if (tombstone != Constants::TOMBSTONE)
			{
				value = read_value(file);
			}

			entries.emplace_back(key, value, sequence_number, timestamp, tombstone == Constants::TOMBSTONE);
		}
	}
	catch (const std::bad_alloc& e)
	{
		global_logger.log(LogLevel::ERROR, "Memory allocation failed in SSTableReader::read_all_entries: " + std::string(e.what()));
		throw MemoryError{ "Memory allocation failed in SSTableReader::read_all_entries: " + std::string(e.what()) };
	}

	return entries;
}

std::string SSTableReader::get(const std::string& filename, const std::string& target_key)
{
	std::ifstream file{ filename, std::ios::binary };

	while (file.peek() != EOF)
	{
		// Read key
		uint32_t key_length{};
		file.read(reinterpret_cast<char*>(&key_length), sizeof(key_length));
		std::string key(key_length, '\0');
		file.read(&key[0], key_length);

		// Read sequence number
		uint64_t sequence_number{};
		file.read(reinterpret_cast<char*>(&sequence_number), sizeof(sequence_number));

		// Read timestamp
		uint64_t timestamp_ms{};
		file.read(reinterpret_cast<char*>(&timestamp_ms), sizeof(timestamp_ms));

		// Read Tombstone marker
		char tombstone{};
		file.read(&tombstone, 1);

		if (key == target_key)
		{
			return (tombstone == Constants::TOMBSTONE) ? std::string(1, Constants::TOMBSTONE) : read_value(file);
		}
		else
		{
			skip_value(file);
		}
	}

	return "";
}

std::string SSTableReader::read_value(std::ifstream& file)
{
	uint32_t val_length{};
	file.read(reinterpret_cast<char*>(&val_length), sizeof(val_length));
	std::string value(val_length, '\0');
	file.read(&value[0], val_length);
	return value;
}

void SSTableReader::skip_value(std::ifstream& file)
{
	uint32_t val_length{};
	file.read(reinterpret_cast<char*>(&val_length), sizeof(val_length));
	file.seekg(val_length, std::ios_base::cur);
}
