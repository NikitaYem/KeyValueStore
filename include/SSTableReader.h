#pragma once
#include <vector>
#include <string>
#include <chrono>
#include <sstream>

class SSTableReader
{
public:
	struct Entry
	{
		std::string key{};
		std::string value{};
		uint64_t sequence_number{};
		std::chrono::system_clock::time_point timestamp{};
		bool deleted{ false };

		Entry();

		Entry(std::string k, std::string v, uint64_t seq, std::chrono::system_clock::time_point ts, bool del);
			
	};

	static std::vector<Entry> read_all_entries(const std::string& filename);
	static std::string get(const std::string& filename, const std::string& target_key);
	static std::string read_value(std::ifstream& file);
	static void skip_value(std::ifstream& file);
};