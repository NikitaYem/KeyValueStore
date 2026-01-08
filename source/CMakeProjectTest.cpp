//#include <map>
//#include <mutex>
//#include <vector>
//#include <fstream>
//#include <memory>
//#include <new>
//#include <shared_mutex>
//#include <string>
//#include <chrono>
//#include <ctime>
//#include <unordered_map>
//#include <cassert>
//#include <iostream>
//#include "Constants.h"
//
//enum class LogLevel
//{
//	INFO,
//	WARN,
//	ERROR,
//};
//
//enum class LogFormat
//{
//	PLAIN_TEXT,
//	JSON,
//	CSV,
//};
//
//class Logger
//{
//private:
//	std::ofstream log_file{};
//	std::mutex log_mutex{}; // Mutex to ensure thread safe logging
//	LogFormat log_format{};
//
//	// get the current timestamp as a string
//	std::string get_timestamp()
//	{
//		auto now = std::chrono::system_clock::now();
//		auto now_time_t = std::chrono::system_clock::to_time_t(now);
//		std::tm now_tm{};
//		
//		localtime_s(&now_tm, &now_time_t);
//
//		char buffer[80];
//		strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &now_tm);
//		return std::string(buffer);
//	}
//
//	// Convert log level to a string
//	std::string log_level_to_string(LogLevel level)
//	{
//		switch (level)
//		{
//		case LogLevel::INFO: return "INFO";
//		case LogLevel::WARN: return "WARN";
//		case LogLevel::ERROR: return "ERROR";
//		default: return "UNKNOWN";
//		}
//	}
//
//	std::string format_plain_text(LogLevel level, const std::string& message)
//	{
//		return "[" + get_timestamp() + "] [" + log_level_to_string(level) + "] " + message;
//	}
//
//	std::string format_json(LogLevel level, const std::string& message)
//	{
//		return R"({"timestamp:":")" + get_timestamp() + R"(","level":")" + log_level_to_string(level) + R"(","message":")" + message + R"("})";
//	}
//
//	std::string format_csv(LogLevel level, const std::string& message)
//	{
//		return get_timestamp() + "," + log_level_to_string(level) + "," + message;
//	}
//
//public:
//	Logger(const std::string& log_filename = "database.log", LogFormat format = LogFormat::PLAIN_TEXT) : log_format{format}
//	{
//		log_file.open(log_filename, std::ios::app); // Open log file in append mode
//		if (!log_file.is_open())
//		{
//			throw std::runtime_error{ "Failed to open log file: " + log_filename };
//		}
//	}
//
//	~Logger()
//	{
//		if (log_file.is_open())
//		{
//			log_file.close();
//		}
//	}
//
//	void log(LogLevel level, const std::string& message)
//	{
//		std::unique_lock lock{ log_mutex };
//
//		std::string log_entry{};
//		switch (log_format)
//		{
//		case LogFormat::PLAIN_TEXT:
//			log_entry = format_plain_text(level, message);
//			break;
//		case LogFormat::JSON:
//			log_entry = format_json(level, message);
//			break;
//		case LogFormat::CSV:
//			log_entry = format_csv(level, message);
//			break;
//		default:
//			throw std::runtime_error{ "Unsupported log format" };
//		}
//
//		// Write to console
//		std::cout << log_entry << '\n';
//
//		if (log_file.is_open())
//		{
//			log_file << log_entry << '\n';
//		}
//	}
//};
//
//Logger global_logger{ "databse.log", LogFormat::PLAIN_TEXT };
//
//class MemoryError : public std::runtime_error
//{
//public:
//	using std::runtime_error::runtime_error; // Inherit constructors
//};
//
//namespace Utils
//{
//	std::string extract_column_value(const std::string& value, const std::string& column)
//	{
//		size_t column_index{ 0 };
//		std::string token{};
//		std::stringstream ss(value);
//
//		try {
//			size_t column_number = std::stoul(column.substr(6)); // Extract number from "columnX"
//			while (std::getline(ss, token, ',')) {
//				if (column_index == column_number) {
//					return token;
//				}
//				column_index++;
//			}
//		}
//		catch (const std::runtime_error&) {
//			global_logger.log(LogLevel::ERROR, "Invalid column format: " + column);
//			throw std::runtime_error{ "Invalid column format: " + column };
//		}
//
//		return "";
//	}
//	
//	std::string handle_tombstone(const std::string& value)
//	{
//		return (value[0] == Constants::TOMBSTONE) ? "" : value;
//	}
//};
//
//class SSTableReader
//{
//public:
//	struct Entry
//	{
//		std::string key{};
//		std::string value{};
//		uint64_t sequence_number{};
//		std::chrono::system_clock::time_point timestamp{};
//		bool deleted{false};
//
//		Entry() = default;
//
//		Entry(std::string k, std::string v, uint64_t seq, std::chrono::system_clock::time_point ts, bool del)
//			: key{std::move(k)}, value{std::move(v)}, sequence_number{seq}, timestamp{ts}, deleted{del} {}
//	};
//
//	static std::vector<Entry> read_all_entries(const std::string& filename)
//	{
//		std::ifstream file{ filename, std::ios::binary };
//		if (!file)
//		{
//			global_logger.log(LogLevel::ERROR, "Failed to open file: " + filename);
//			throw std::runtime_error{ "Failed to open file: " + filename };
//		}
//		std::vector<Entry> entries{};
//
//		try
//		{
//			while (file)
//			{
//				// Read Key length
//				uint32_t key_length{};
//				file.read(reinterpret_cast<char*>(&key_length), sizeof(key_length));
//				if (!file)
//				{
//					global_logger.log(LogLevel::ERROR, "Failed to read the key length from file: " + filename);
//					throw std::runtime_error{ "Failed to read key length from file: " + filename };
//				}
//
//				// Read key data
//				std::string key(key_length, '\0');
//				file.read(&key[0], key_length);
//				if (!file)
//				{
//					global_logger.log(LogLevel::ERROR, "Failed to read key data from file: " + filename);
//					throw std::runtime_error{ "Failed to read key data from file: " + filename };
//				}
//
//				// Read Sequence number
//				uint64_t sequence_number{};
//				file.read(reinterpret_cast<char*>(&sequence_number), sizeof(sequence_number));
//				if (!file)
//				{
//					global_logger.log(LogLevel::ERROR, "Failed to read sequence number from file: " + filename);
//					throw std::runtime_error{ "Failed to read sequence number from file: " + filename };
//				}
//
//				// Read timestamp
//				int64_t timestamp_ms{};
//				file.read(reinterpret_cast<char*>(&timestamp_ms), sizeof(timestamp_ms));
//				if (!file)
//				{
//					global_logger.log(LogLevel::ERROR, "Failed to read timestamp from file: " + filename);
//					throw std::runtime_error{ "Failed to read timestamp from file: " + filename };
//				}
//				auto timestamp = std::chrono::system_clock::time_point(std::chrono::milliseconds(timestamp_ms));
//
//				// Read tombstone flag
//				char tombstone{};
//				file.read(&tombstone, 1);
//				if (!file)
//				{
//					global_logger.log(LogLevel::ERROR, "Failed to read tombstone flag from file: " + filename);
//					throw std::runtime_error{ "Failed to read tombstone flag from file: " + filename };
//				}
//
//				// Read value (if not deleted)
//				std::string value;
//				if (tombstone != Constants::TOMBSTONE)
//				{
//					value = read_value(file);
//				}
//
//				entries.emplace_back(key, value, sequence_number, timestamp, tombstone == Constants::TOMBSTONE);
//			}
//		}
//		catch (const std::bad_alloc& e)
//		{
//			global_logger.log(LogLevel::ERROR, "Memory allocation failed in SSTableReader::read_all_entries: " + std::string(e.what()));
//			throw MemoryError{ "Memory allocation failed in SSTableReader::read_all_entries: " + std::string(e.what()) };
//		}
//		
//		return entries;
//	}
//
//	static std::string get(const std::string& filename, const std::string& target_key)
//	{
//		std::ifstream file{ filename, std::ios::binary };
//
//		while (file)
//		{
//			// Read key
//			uint32_t key_length{};
//			file.read(reinterpret_cast<char*>(&key_length), sizeof(key_length));
//			std::string key(key_length, '\0');
//			file.read(&key[0], key_length);
//
//			// Read sequence number
//			uint64_t sequence_number{};
//			file.read(reinterpret_cast<char*>(&sequence_number), sizeof(sequence_number));
//
//			// Read timestamp
//			uint64_t timestamp_ms{};
//			file.read(reinterpret_cast<char*>(&timestamp_ms), sizeof(timestamp_ms));
//
//			// Read Tombstone marker
//			char tombstone{};
//			file.read(&tombstone, 1);
//
//			if (key == target_key)
//			{
//				return (tombstone == Constants::TOMBSTONE) ? std::string(1, Constants::TOMBSTONE) : read_value(file);
//			}
//			else
//			{
//				skip_value(file);
//			}
//		}
//
//		return "";
//	}
//
//	static std::string read_value(std::ifstream& file)
//	{
//		uint32_t val_length{};
//		file.read(reinterpret_cast<char*>(&val_length), sizeof(val_length));
//		std::string value(val_length, '\0');
//		file.read(&value[0], val_length);
//		return value;
//	}
//
//	static void skip_value(std::ifstream& file)
//	{
//		uint32_t val_length{};
//		file.read(reinterpret_cast<char*>(&val_length), sizeof(val_length));
//		file.seekg(val_length, std::ios_base::cur);
//	}
//};
//
//class SSTableUtils
//{
//public:
//	static void write_entry(const std::string& filename, std::ofstream& file, const std::string& key, const std::string& value,
//		uint64_t sequence_number, std::chrono::system_clock::time_point timestamp, bool deleted)
//	{
//		try
//		{
//			// Write key length (4 bytes)
//			uint32_t key_length{ static_cast<uint32_t>(key.size()) };
//			file.write(reinterpret_cast<const char*>(&key_length), sizeof(key_length));
//			if (!file)
//			{
//				global_logger.log(LogLevel::ERROR, "Failed to write key length to file: " + filename);
//				throw std::runtime_error{ "Failed to write key length to file: " + filename };
//			}
//			file.write(key.data(), key_length);
//			if (!file)
//			{
//				global_logger.log(LogLevel::ERROR, "Failed to write key data to file: " + filename);
//				throw std::runtime_error{ "Failed to write to key data to file: " + filename };
//			}
//
//			// Write sequence number (8 bytes)
//			file.write(reinterpret_cast<const char*>(&sequence_number), sizeof(sequence_number));
//			if (!file)
//			{
//				global_logger.log(LogLevel::ERROR, "Failed to sequence number to file: " + filename);
//				throw std::runtime_error{ "Failed to write sequence number to file: " + filename };
//			}
//
//			// Write timestamp (8 bytes)
//			auto timestamp_ms = std::chrono::duration_cast<std::chrono::milliseconds>(timestamp.time_since_epoch()).count();
//			file.write(reinterpret_cast<const char*>(&timestamp_ms), sizeof(timestamp_ms));
//			if (!file)
//			{
//				global_logger.log(LogLevel::ERROR, "Failed to timestamp to file: " + filename);
//				throw std::runtime_error{ "Failed to write timestamp to file: " + filename };
//			}
//
//			// Write tomstone flag (1 byte)
//			char tombstone = deleted ? Constants::TOMBSTONE : 0;
//			file.write(&tombstone, 1);
//			if (!file)
//			{
//				global_logger.log(LogLevel::ERROR, "Failed to write tombstone flag to file: " + filename);
//				throw std::runtime_error{ "Failed to write tombstone flag to file: " + filename };
//			}
//
//			// Write value length (4 bytes) only if not deleted
//			if (!deleted)
//			{
//				uint32_t val_length{ static_cast<uint32_t>(value.size()) };
//				file.write(reinterpret_cast<const char*>(&val_length), sizeof(val_length));
//				if (!file)
//				{
//					global_logger.log(LogLevel::ERROR, "Failed to write value length to file: " + filename);
//					throw std::runtime_error{ "Failed to write value length to file: " + filename };
//				}
//				file.write(value.data(), val_length);
//				if (!file)
//				{
//					global_logger.log(LogLevel::ERROR, "Failed to write value data to file: " + filename);
//					throw std::runtime_error{ "Failed to write value data to file: " + filename };
//				}
//			}
//		}
//		catch (const std::exception& e)
//		{
//			global_logger.log(LogLevel::ERROR, "Error in SSTableUtils::write_entry: " + std::string(e.what()));
//			throw;
//		}
//	}
//
//	static SSTableReader::Entry read_entry(std::ifstream& file, const std::string& filename)
//	{
//		// Read key length and key
//		uint32_t key_length;
//		file.read(reinterpret_cast<char*>(&key_length), sizeof(key_length));
//		if (!file)
//		{
//			global_logger.log(LogLevel::ERROR, "Failed to read key length from file: " + filename);
//			throw std::runtime_error{ "Failed to read key length from file: " + filename };
//		}
//		std::string key(key_length, '\0');
//		file.read(&key[0], key_length);
//		if (!file)
//		{
//			global_logger.log(LogLevel::ERROR, "Failed to read key data from file: " + filename);
//			throw std::runtime_error{ "Failed to read key data from file: " + filename };
//		}
//
//		// Read sequence number
//		uint64_t sequence_number;
//		file.read(reinterpret_cast<char*>(&sequence_number), sizeof(sequence_number));
//		if (!file)
//		{
//			global_logger.log(LogLevel::ERROR, "Failed to read sequence number from file: " + filename);
//			throw std::runtime_error{ "Failed to read sequence number from file: " + filename };
//		}
//
//		// Read timestamp
//		int64_t timestamp_ms;
//		file.read(reinterpret_cast<char*>(&timestamp_ms), sizeof(timestamp_ms));
//		if (!file)
//		{
//			global_logger.log(LogLevel::ERROR, "Failed to read timestamp from file: " + filename);
//			throw std::runtime_error{ "Failed to read timestamp from file: " + filename };
//		}
//		auto timestamp = std::chrono::system_clock::time_point(std::chrono::milliseconds(timestamp_ms));
//
//		// Read tombstone flag
//		char tombstone;
//		file.read(&tombstone, 1);
//		if (!file)
//		{
//			global_logger.log(LogLevel::ERROR, "Failed to read tombstone flag from file: " + filename);
//			throw std::runtime_error{ "Failed to read tombstone flag from file: " + filename };
//		}
//
//		// Read value (if not deleted)
//		std::string value;
//		if (tombstone != Constants::TOMBSTONE) {
//			value = SSTableReader::read_value(file);
//		}
//
//		return SSTableReader::Entry{ key, value, sequence_number, timestamp, tombstone == Constants::TOMBSTONE };
//	}
//};
//
//class SecondaryIndex
//{
//private:
//	// Map of column name to index (value -> primary keys)
//	std::unordered_map<std::string, std::multimap<std::string, std::string>> indexes{};
//	mutable std::shared_mutex m_mutex{};
//
//public:
//	// Add a new column to the index
//	void add_column(const std::string& column)
//	{
//		std::unique_lock lock{ m_mutex };
//		if (indexes.find(column) == indexes.end())
//		{
//			indexes[column] = std::multimap<std::string, std::string>{};
//			std::cout << "Added column to secondary index: " << column << '\n';
//		}
//	}
//
//	// Add an entry to the secondary index
//	void add(const std::string& column, const std::string& value, const std::string& primary_key)
//	{
//		std::unique_lock lock{ m_mutex };
//		try
//		{
//			auto it = indexes.find(column);
//			if (it != indexes.end())
//			{
//				it->second.emplace(value, primary_key);
//			}
//			else
//			{
//				global_logger.log(LogLevel::ERROR, "Column not indexed: " + column);
//				throw std::runtime_error{ "Column not indexed: " + column };
//			}
//		}
//		catch (const std::bad_alloc& e)
//		{
//			global_logger.log(LogLevel::ERROR, "Memory allocation failed in SecondaryIndex::add: " + std::string(e.what()));
//			throw MemoryError{ "Memory allocation failed in SecondaryIndex::add:" + std::string(e.what()) };
//		}
//	}
//
//	// Remove an entry from the secondary index
//	void remove(const std::string& column, const std::string& value, const std::string& primary_key)
//	{
//		std::unique_lock lock{ m_mutex };
//		auto it = indexes.find(column);
//		if (it != indexes.end())
//		{
//			auto& index = it->second;
//			auto range = index.equal_range(value);
//			for (auto itr{ range.first }; itr != range.second; ++itr)
//			{
//				if (itr->second == primary_key)
//				{
//					index.erase(itr);
//					break;
//				}
//			}
//		}
//		else
//		{
//			global_logger.log(LogLevel::ERROR, "Column not indexed: " + column);
//			throw std::runtime_error{ "Column not indexed: " + column };
//		}
//	}
//
//	std::vector<std::string> get(const std::string& column, const std::string& value)
//	{
//		std::shared_lock lock{ m_mutex };
//
//		std::vector<std::string> result{};
//		auto it = indexes.find(column);
//		if (it != indexes.end())
//		{
//			auto& index = it->second;
//			auto range = index.equal_range(value);
//			for (auto itr{ range.first }; itr != range.second; ++itr)
//			{
//				result.push_back(itr->second);
//			}
//		}
//		else
//		{
//			global_logger.log(LogLevel::ERROR, "Column not indexed: " + column);
//			throw std::runtime_error{ "Column not indexed: " + column };
//		}
//
//		return result;
//	}
//
//	std::vector<std::string> get_range(const std::string& column, const std::string& start_value, const std::string& end_value)
//	{
//		std::shared_lock lock{ m_mutex };
//		
//		std::vector<std::string> result{};
//		auto it = indexes.find(column);
//		if (it != indexes.end())
//		{
//			auto& index = it->second;
//			auto it_start = index.lower_bound(start_value);
//			auto it_end = index.upper_bound(end_value);
//			for (; it_start != it_end; ++it_start)
//			{
//				result.push_back(it_start->second);
//			}
//		}
//		else
//		{
//			global_logger.log(LogLevel::ERROR, "Column not indexed: " + column);
//			throw std::runtime_error{ "Column not indexed: " + column };
//		}
//
//		return result;
//	}
//
//	std::vector<std::string> get_columns() const
//	{
//		std::shared_lock lock{ m_mutex };
//
//		std::vector<std::string> columns{};
//		for (const auto& pair : indexes)
//		{
//			columns.push_back(pair.first);
//		}
//		return columns;
//	}
//
//	void clear() { indexes.clear(); }
//
//	const std::unordered_map<std::string, std::multimap<std::string, std::string>>& get_indexes() const { return indexes; }
//};
//
//class MemTable
//{
//public:
//	MemTable(size_t flush_threshold = 1024 * 1024) // Default 1MB threshold
//		: m_flush_threshold{flush_threshold} {}
//
//	// Add a column to the secondary index
//	void add_index_column(const std::string& column)
//	{
//		m_secondary_index.add_column(column);
//	}
//
//	std::vector<std::string> get_secondary_index_columns() const
//	{
//		return m_secondary_index.get_columns();
//	}
//	
//	// Thread-safe write
//	void put(const std::string& key, const std::string& value, uint64_t seq, std::chrono::system_clock::time_point timestamp)
//	{
//		if (key.empty() || value.empty())
//		{
//			global_logger.log(LogLevel::ERROR, "Key and value must not be empty");
//			throw std::invalid_argument{ "Key and value must not be empty" };
//		}
//		if (seq == 0)
//		{
//			global_logger.log(LogLevel::ERROR, "Sequence number must be greater than 0");
//			throw std::invalid_argument{ "Sequence number must be greater than 0" };
//		}
//		
//		std::unique_lock lock{ m_mutex };
//		global_logger.log(LogLevel::INFO, "Adding entry: key=" + key + ", value=" + value);
//		// Check if key exists and remove old index entries
//		auto it = m_entries.find(key);
//		if (it != m_entries.end())
//		{
//			const std::string old_value = it->second.value;
//			for (const auto& [column, _] : m_secondary_index.get_indexes())
//			{
//				const std::string old_column_value = Utils::extract_column_value(old_value, column);
//				m_secondary_index.remove("column1", old_column_value, key);
//			}
//		}
//		
//		try
//		{
//			// Proceed with new entry
//			m_entries[key] = { value, seq, timestamp, false }; // Update primary key-value store
//		}
//		catch (const std::bad_alloc& e)
//		{
//			global_logger.log(LogLevel::ERROR, "Memory allocation failed in MemTable::put: " + std::string(e.what()));
//			throw MemoryError{ "Memory allocation failed in MemTable::put:" + std::string(e.what()) };
//		}
//		
//		try
//		{
//			for (const auto& [column, _] : m_secondary_index.get_indexes())
//			{
//				const std::string new_column_value = Utils::extract_column_value(value, column);
//				m_secondary_index.add(column, new_column_value, key); // Update secondary index
//			}
//		}
//		catch (const std::bad_alloc& e)
//		{
//			global_logger.log(LogLevel::ERROR, "Memory allocation failed in secondary index update: " + std::string(e.what()));
//			throw MemoryError{ "Memory allocation failed in secondary index update:" + std::string(e.what()) };
//		}
//		
//		try
//		{
//			m_timestamp_index.emplace(timestamp, key);
//		}
//		catch (const std::bad_alloc& e)
//		{
//			global_logger.log(LogLevel::ERROR, "Memory allocation failed in timestamp index update: " + std::string(e.what()));
//			throw MemoryError{ "Memory allocation failed in timestamp index update:" + std::string(e.what()) };
//		}
//		
//		m_current_size += key.size() + value.size();
//
//		if (m_current_size >= m_flush_threshold)
//		{
//			try
//			{
//				flush_to_disk();
//			}
//			catch (const std::bad_alloc& e)
//			{
//				global_logger.log(LogLevel::ERROR, "Memory allocation failed during flush: " + std::string(e.what()));
//				throw MemoryError{ "Memory allocation failed during flush:" + std::string(e.what()) };
//			}
//			
//			m_entries.clear();
//			m_timestamp_index.clear();
//			m_secondary_index.clear();
//			m_current_size = 0;
//		}
//	}
//
//	std::string get(const std::string& key)
//	{
//		std::shared_lock lock{ m_mutex };
//		auto it{ m_entries.find(key) };
//		if (it != m_entries.end())
//		{
//			return it->second.deleted ? std::string(1, Constants::TOMBSTONE) : it->second.value;
//		}
//
//		return "";
//	}
//
//	// Thread-safe delete
//	void del(const std::string& key, uint64_t seq, std::chrono::system_clock::time_point timestamp)
//	{
//		std::unique_lock lock{ m_mutex };
//
//		// Check if key exists and remove old index entries
//		auto it = m_entries.find(key);
//		if (it != m_entries.end())
//		{
//			const std::string old_value = it->second.value;
//			for (const auto& [column, _] : m_secondary_index.get_indexes())
//			{
//				const std::string old_column_value = Utils::extract_column_value(old_value, column);
//				m_secondary_index.remove(column, old_column_value, key);
//			}
//		}
//
//		try
//		{
//			m_entries[key] = { "", seq, timestamp, true }; // Tombstone entry
//		}
//		catch (const std::bad_alloc& e)
//		{
//			global_logger.log(LogLevel::ERROR, "Memory allocation failed during MemTable::del: " + std::string(e.what()));
//			throw MemoryError{ "Memory allocation failed during in MemTable::del:" + std::string(e.what()) };
//		}
//
//		try
//		{
//			m_timestamp_index.emplace(timestamp, key);
//		}
//		catch (const std::bad_alloc& e)
//		{
//			global_logger.log(LogLevel::ERROR, "Memory allocation failed in timestamp index update: " + std::string(e.what()));
//			throw MemoryError{ "Memory allocation failed in timestmap index update:" + std::string(e.what()) };
//		}
//		
//		m_current_size += key.size(); // Key contributes to size
//		if (m_current_size >= m_flush_threshold)
//		{
//			try
//			{
//				flush_to_disk();
//			}
//			catch (const std::bad_alloc& e)
//			{
//				global_logger.log(LogLevel::ERROR, "Memory allocation failed duirng flush: " + std::string(e.what()));
//				throw MemoryError{ "Memory allocation failed during flush:" + std::string(e.what()) };
//			}
//
//			m_entries.clear();
//			m_secondary_index.clear();
//			m_timestamp_index.clear();
//			m_current_size = 0;
//		}
//	}
//
//	// Fetch primary keys using secondary index
//	std::vector<std::string> get_by_column(const std::string& column, const std::string& value)
//	{
//		std::shared_lock lock{ m_mutex };
//		return m_secondary_index.get(column, value);
//	}
//
//	// Fetch primary keys using secondary index range query
//	std::vector<std::string> get_by_column_range(const std::string& column, const std::string& start_value, const std::string& end_value)
//	{
//		std::shared_lock lock{ m_mutex };
//		return m_secondary_index.get_range(column, start_value, end_value);
//	}
//
//	std::vector<std::string> get_keys_modified_after(std::chrono::system_clock::time_point time)
//	{
//		std::shared_lock lock{ m_mutex };
//		std::vector<std::string> result{};
//		auto it = m_timestamp_index.lower_bound(time);
//		for (; it != m_timestamp_index.end(); ++it)
//		{
//			result.push_back(it->second);
//		}
//		return result;
//	}
//
//	std::vector<std::string> get_keys_modified_in_range(std::chrono::system_clock::time_point start_time, std::chrono::system_clock::time_point end_time)
//	{
//		std::shared_lock lock{ m_mutex };
//		std::vector<std::string> result{};
//		auto it_start = m_timestamp_index.lower_bound(start_time);
//		auto it_end = m_timestamp_index.upper_bound(end_time);
//		for (; it_start != it_end; ++it_start)
//		{
//			result.push_back(it_start->second);
//		}
//		return result;
//	}
//
//	void add_to_secondary_index(const std::string& column, const std::string& value, const std::string& primary_key)
//	{
//		m_secondary_index.add(column, value, primary_key);
//	}
//
//	void add_to_timestamp_index(std::chrono::system_clock::time_point timestamp, const std::string& key) { m_timestamp_index.emplace(timestamp, key); }
//	uint32_t get_fileCounter() const { return m_file_counter; }
//
//private:
//	void flush_to_disk()
//	{
//		global_logger.log(LogLevel::INFO, "Flushing MemTable to disk");
//		// Flush primary key-value store
//		std::string primary_filename{ "sstable_" + std::to_string(m_file_counter) + ".bin" };
//		std::ofstream primary_file{ primary_filename, std::ios::binary };
//
//		if (!primary_file)
//		{
//			global_logger.log(LogLevel::ERROR, "Failed to open file: " + primary_filename);
//			throw std::runtime_error{ "Failed to open file: " + primary_filename };
//		}
//
//		for (const auto& [key, entry] : m_entries)
//		{
//			SSTableUtils::write_entry(primary_filename, primary_file, key, entry.value, entry.sequence_number, entry.timestamp, entry.deleted);
//		}
//
//		// Flush secondary index
//		std::string index_filename{ "sstable_index_" + std::to_string(m_file_counter) + ".bin"};
//		std::ofstream index_file{ index_filename, std::ios::binary };
//		if (!index_file)
//		{
//			global_logger.log(LogLevel::ERROR, "Failed to open file: " + index_filename);
//			throw std::runtime_error{ "Failed to open file: " + index_filename };
//		}
//
//		for (const auto& [column, index_map] : m_secondary_index.get_indexes())
//		{
//			// Write column name
//			uint32_t column_length{ static_cast<uint32_t>(column.size()) };
//			index_file.write(reinterpret_cast<const char*>(&column_length), sizeof(column_length));
//			if (!index_file)
//			{
//				global_logger.log(LogLevel::ERROR, "Failed to write column length to file: " + index_filename);
//				throw std::runtime_error{ "Failed to write column length to file: " + index_filename };
//			}
//			index_file.write(column.data(), column_length);
//			if (!index_file)
//			{
//				global_logger.log(LogLevel::ERROR, "Failed to write column data to file " + index_filename);
//				throw std::runtime_error{ "Failed to write column data to file: " + index_filename };
//			}
//
//			// Write number of entries in the index
//			uint32_t num_entries{ static_cast<uint32_t>(index_map.size()) };
//			index_file.write(reinterpret_cast<const char*>(&num_entries), sizeof(num_entries));
//			if (!index_file)
//			{
//				global_logger.log(LogLevel::ERROR, "Failed to write number of entries to file: " + index_filename);
//				throw std::runtime_error{ "Failed to write number of etnries to file: " + index_filename };
//			}
//
//			// Write Index entries
//			for (const auto& [value, primary_key] : index_map)
//			{
//				// Write value
//				uint32_t val_length{ static_cast<uint32_t>(value.size()) };
//				index_file.write(reinterpret_cast<const char*>(&val_length), sizeof(val_length));
//				if (!index_file)
//				{
//					global_logger.log(LogLevel::ERROR, "Failed to write value length to file: " + index_filename);
//					throw std::runtime_error{ "Failed to write value legnth to file: " + index_filename };
//				}
//				index_file.write(value.data(), val_length);
//				if (!index_file)
//				{
//					global_logger.log(LogLevel::ERROR, "Failed to write value data to file: " + index_filename);
//					throw std::runtime_error{ "Failed to write value data to file: " + index_filename };
//				}
//
//				// Write primary key
//				uint32_t key_length{ static_cast<uint32_t>(primary_key.size()) };
//				index_file.write(reinterpret_cast<const char*>(&key_length), sizeof(key_length));
//				if (!index_file)
//				{
//					global_logger.log(LogLevel::ERROR, "Failed to write primary key length to file: " + index_filename);
//					throw std::runtime_error{ "Failed to write primary key length to file: " + index_filename };
//				}
//				index_file.write(primary_key.data(), key_length);
//				if (!index_file)
//				{
//					global_logger.log(LogLevel::ERROR, "Failed to write primary key data to file: " + index_filename);
//					throw std::runtime_error{ "Failed to write primary key data to file: " + index_filename };
//				}
//			}
//		}
//
//		m_file_counter++;
//		m_sstable_count++;
//		if (m_sstable_count >= m_compaction_threshold)
//		{
//			compact_sstables();
//			m_sstable_count = 0;
//		}
//
//		std::string metadata_filename{ "metadata.bin" };
//		std::ofstream metadata_file(metadata_filename, std::ios::binary);
//		if (metadata_file)
//		{
//			metadata_file.write(reinterpret_cast<const char*>(&m_file_counter), sizeof(m_file_counter));
//			if (!metadata_file)
//			{
//				global_logger.log(LogLevel::ERROR, "Failed to write file counter to metadata file: " + metadata_filename);
//				throw std::runtime_error{ "Failed to write file counter to metadata file: " + metadata_filename };
//			}
//		}
//		else
//		{
//			global_logger.log(LogLevel::ERROR, "Failed write metadata file!\n");
//			throw std::runtime_error{ "Failed to write metadata file!\n" };
//		}
//	}
//
//	void compact_sstables()
//	{
//		std::vector<std::string> input_files{};
//		for (size_t i{ m_file_counter - m_sstable_count }; i < m_file_counter; i++)
//		{
//			input_files.push_back("sstable_" + std::to_string(i) + ".bin");
//		}
//
//		std::string output_file{ "sstable_compacted" + std::to_string(m_file_counter) + ".bin" };
//		merge_sstables(input_files, output_file);
//
//		// Update file counter and remove old SSTables
//		m_file_counter++;
//		for (const auto& file : input_files)
//		{
//			std::remove(file.c_str());
//		}
//	}
//
//	void merge_sstables(const std::vector<std::string>& input_files, const std::string& output_file)
//	{
//		std::ofstream out_file(output_file, std::ios::binary);
//		if (!out_file)
//		{
//			global_logger.log(LogLevel::ERROR, "Failed to open file: " + output_file);
//			throw std::runtime_error{ "Failed to open file: " + output_file };
//		}
//
//		std::map<std::string, SSTableReader::Entry> merged_data{}; // Key-value map for merged data
//
//		for (const auto& file : input_files)
//		{
//			auto entries = SSTableReader::read_all_entries(file);
//			for (const auto& entry : entries)
//			{
//				// Keep the entry with the hihgest sequence number
//				auto it = merged_data.find(entry.key);
//				if (it == merged_data.end() || entry.sequence_number >= it->second.sequence_number)
//				{
//					merged_data[entry.key] = entry;
//				}
//			}
//		}
//
//		// Write merged data to output file
//		for (const auto& [key, entry] : merged_data)
//		{
//			SSTableUtils::write_entry(output_file, out_file, key, entry.value, entry.sequence_number, entry.timestamp, entry.deleted);
//		}
//	}
//
//	struct Entry
//	{
//		std::string value{};
//		uint64_t sequence_number{};
//		std::chrono::system_clock::time_point timestamp{};
//		bool deleted{ false };
//	};
//
//	std::shared_mutex m_mutex{};
//	std::map<std::string, Entry> m_entries{};
//	SecondaryIndex m_secondary_index{};
//	std::multimap<std::chrono::system_clock::time_point, std::string> m_timestamp_index{};
//	size_t m_current_size{ 0 };
//	const size_t m_flush_threshold{1024 * 1024};
//	uint32_t m_file_counter{ 0 };
//	size_t m_sstable_count{ 0 };
//	size_t m_compaction_threshold{ 3 };
//};
//
//class Database
//{
////public:
//	Database() : m_sequence_counter{0} 
//	{
//		// Load the file counter from metadata
//		std::string metadata_filename{ "metadata.bin" };
//		std::ifstream metadata_file(metadata_filename, std::ios::binary);
//		if (metadata_file)
//		{
//			metadata_file.read(reinterpret_cast<char*>(&m_file_counter), sizeof(m_file_counter));
//		}
//		else
//		{
//			m_file_counter = 0;
//		}
//		
//		try
//		{
//			// Rebuild timestamp index from SSTables on startup and rubuild seconsary indexes
//			for (int i{ 0 }; i < m_file_counter; i++)
//			{
//				auto entries = SSTableReader::read_all_entries("sstable_" + std::to_string(i) + ".bin");
//				for (const auto& entry : entries)
//				{
//					m_memtable.add_to_timestamp_index(entry.timestamp, entry.key);
//					for (const auto& column : m_memtable.get_secondary_index_columns())
//					{
//						m_memtable.add_to_secondary_index(column, Utils::extract_column_value(entry.value, column), entry.key);
//					}
//				}
//			}
//		}
//		catch (const std::bad_alloc& e)
//		{
//			global_logger.log(LogLevel::ERROR, "Memory allocation failed in Database constructor: " + std::string(e.what()));
//			throw MemoryError{ "Memory allocation failed in Database constructor: " + std::string(e.what()) };
//		}
//		
//	}
//	
//	std::string get(const std::string& key)
//	{
//		// Check MemTable first
//		std::string mem_value{ m_memtable.get(key) };
//		if (!mem_value.empty())
//			return Utils::handle_tombstone(mem_value);
//
//		// Check SSTables (reverse order for latest values)
//		for (int i{ static_cast<int>(m_memtable.get_fileCounter()) - 1 }; i >= 0; i--)
//		{
//			std::string sst_value = SSTableReader::get("sstable_" + std::to_string(i) + ".bin", key);
//			if (!sst_value.empty())
//				return Utils::handle_tombstone(sst_value);
//		}
//
//		return "Key not found\n";
//	}
//
//	void put(const std::string& key, const std::string& value)
//	{
//		uint64_t seq = ++m_sequence_counter;
//		auto timestamp = std::chrono::system_clock::now(); // get current time
//		m_memtable.put(key, value, seq, timestamp);
//	}
//
//	void del(const std::string& key)
//	{
//		uint64_t seq = ++m_sequence_counter;
//		auto timestamp = std::chrono::system_clock::now(); // get current time
//		m_memtable.del(key, seq, timestamp);
//	}
//
//	void add_index_column(const std::string& column)
//	{
//		m_memtable.add_index_column(column);
//	}
//
//	std::vector<std::string> get_secondary_index_columns() const
//	{
//		return m_memtable.get_secondary_index_columns();
//	}
//
//	std::vector<std::string> get_by_column(const std::string& column, const std::string& value)
//	{
//		return m_memtable.get_by_column(column, value);
//	}
//
//	std::vector<std::string> get_by_column_range(const std::string& column, const std::string& start_value, const std::string& end_value)
//	{
//		return m_memtable.get_by_column_range(column, start_value, end_value);
//	}
//
//	std::vector<std::string> get_keys_modified_after(std::chrono::system_clock::time_point time)
//	{
//		return m_memtable.get_keys_modified_after(time);
//	}
//
//	std::vector<std::string> get_keys_modified_in_range(std::chrono::system_clock::time_point start_time, std::chrono::system_clock::time_point end_time)
//	{
//		return m_memtable.get_keys_modified_in_range(start_time, end_time);
//	}
//
//private:
//	std::string handle_tombstone(const std::string& value)
//	{
//		return (value[0] == Constants::TOMBSTONE) ? "" : value;
//	}
//
//	void add_to_secondary_index(const std::string& column, const std::string& value, const std::string& primary_key)
//	{
//		m_memtable.add_to_secondary_index(column, value, primary_key);
//	}
//
//	MemTable m_memtable;
//	std::atomic<uint64_t> m_sequence_counter{};
//	int m_file_counter{ 0 };
//};