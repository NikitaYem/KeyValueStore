#pragma once
#include "SSTableReader.h"
#include "Constants.h"
#include "Logger.h"

class SSTableUtils
{
public:
	static void write_entry(const std::string& filename, std::ofstream& file, const std::string& key, const std::string& value,
		uint64_t sequence_number, std::chrono::system_clock::time_point timestamp, bool deleted)
	{
		try
		{
			// Write key length (4 bytes)
			uint32_t key_length{ static_cast<uint32_t>(key.size()) };
			file.write(reinterpret_cast<const char*>(&key_length), sizeof(key_length));
			if (!file)
			{
				global_logger.log(LogLevel::ERROR, "Failed to write key length to file: " + filename);
				throw std::runtime_error{ "Failed to write key length to file: " + filename };
			}
			file.write(key.data(), key_length);
			if (!file)
			{
				global_logger.log(LogLevel::ERROR, "Failed to write key data to file: " + filename);
				throw std::runtime_error{ "Failed to write to key data to file: " + filename };
			}

			// Write sequence number (8 bytes)
			file.write(reinterpret_cast<const char*>(&sequence_number), sizeof(sequence_number));
			if (!file)
			{
				global_logger.log(LogLevel::ERROR, "Failed to sequence number to file: " + filename);
				throw std::runtime_error{ "Failed to write sequence number to file: " + filename };
			}

			// Write timestamp (8 bytes)
			auto timestamp_ms = std::chrono::duration_cast<std::chrono::milliseconds>(timestamp.time_since_epoch()).count();
			file.write(reinterpret_cast<const char*>(&timestamp_ms), sizeof(timestamp_ms));
			if (!file)
			{
				global_logger.log(LogLevel::ERROR, "Failed to timestamp to file: " + filename);
				throw std::runtime_error{ "Failed to write timestamp to file: " + filename };
			}

			// Write tomstone flag (1 byte)
			char tombstone = deleted ? Constants::TOMBSTONE : 0;
			file.write(&tombstone, 1);
			if (!file)
			{
				global_logger.log(LogLevel::ERROR, "Failed to write tombstone flag to file: " + filename);
				throw std::runtime_error{ "Failed to write tombstone flag to file: " + filename };
			}

			// Write value length (4 bytes) only if not deleted
			if (!deleted)
			{
				uint32_t val_length{ static_cast<uint32_t>(value.size()) };
				file.write(reinterpret_cast<const char*>(&val_length), sizeof(val_length));
				if (!file)
				{
					global_logger.log(LogLevel::ERROR, "Failed to write value length to file: " + filename);
					throw std::runtime_error{ "Failed to write value length to file: " + filename };
				}
				file.write(value.data(), val_length);
				if (!file)
				{
					global_logger.log(LogLevel::ERROR, "Failed to write value data to file: " + filename);
					throw std::runtime_error{ "Failed to write value data to file: " + filename };
				}
			}
		}
		catch (const std::exception& e)
		{
			global_logger.log(LogLevel::ERROR, "Error in SSTableUtils::write_entry: " + std::string(e.what()));
			throw;
		}
	}

	static SSTableReader::Entry read_entry(std::ifstream& file, const std::string& filename)
	{
		// Read key length and key
		uint32_t key_length;
		file.read(reinterpret_cast<char*>(&key_length), sizeof(key_length));
		if (!file)
		{
			global_logger.log(LogLevel::ERROR, "Failed to read key length from file: " + filename);
			throw std::runtime_error{ "Failed to read key length from file: " + filename };
		}
		std::string key(key_length, '\0');
		file.read(&key[0], key_length);
		if (!file)
		{
			global_logger.log(LogLevel::ERROR, "Failed to read key data from file: " + filename);
			throw std::runtime_error{ "Failed to read key data from file: " + filename };
		}

		// Read sequence number
		uint64_t sequence_number;
		file.read(reinterpret_cast<char*>(&sequence_number), sizeof(sequence_number));
		if (!file)
		{
			global_logger.log(LogLevel::ERROR, "Failed to read sequence number from file: " + filename);
			throw std::runtime_error{ "Failed to read sequence number from file: " + filename };
		}

		// Read timestamp
		int64_t timestamp_ms;
		file.read(reinterpret_cast<char*>(&timestamp_ms), sizeof(timestamp_ms));
		if (!file)
		{
			global_logger.log(LogLevel::ERROR, "Failed to read timestamp from file: " + filename);
			throw std::runtime_error{ "Failed to read timestamp from file: " + filename };
		}
		auto timestamp = std::chrono::system_clock::time_point(std::chrono::milliseconds(timestamp_ms));

		// Read tombstone flag
		char tombstone;
		file.read(&tombstone, 1);
		if (!file)
		{
			global_logger.log(LogLevel::ERROR, "Failed to read tombstone flag from file: " + filename);
			throw std::runtime_error{ "Failed to read tombstone flag from file: " + filename };
		}

		// Read value (if not deleted)
		std::string value;
		if (tombstone != Constants::TOMBSTONE) {
			value = SSTableReader::read_value(file);
		}

		return SSTableReader::Entry{ key, value, sequence_number, timestamp, tombstone == Constants::TOMBSTONE };
	}
};