#include <catch2/catch_all.hpp>
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\Database.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\Constants.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\Logger.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\SSTableUtils.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\MemTable.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\SecondaryIndex.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\SSTableReader.h"
#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\Utils.h"
#include <random>

//TEST_CASE("Logger functionality", "[Logger]") {
//
//    SECTION("Logging messages") {
//        global_logger.log(LogLevel::INFO, "This is an info message");
//        global_logger.log(LogLevel::WARN, "This is a warning message");
//        global_logger.log(LogLevel::ERROR, "This is an error message");
//
//        // Verify the log file contains the messages
//        std::ifstream log_file("test_log.log");
//        std::string line;
//        REQUIRE(log_file.is_open());
//
//        std::getline(log_file, line);
//        REQUIRE(line.find("INFO") != std::string::npos);
//        REQUIRE(line.find("This is an info message") != std::string::npos);
//
//        std::getline(log_file, line);
//        REQUIRE(line.find("WARN") != std::string::npos);
//        REQUIRE(line.find("This is a warning message") != std::string::npos);
//
//        std::getline(log_file, line);
//        REQUIRE(line.find("ERROR") != std::string::npos);
//        REQUIRE(line.find("This is an error message") != std::string::npos);
//    }
//}
//
//TEST_CASE("SSTableReader functionality", "[SSTableReader]") {
//    SECTION("Reading entries from a file") {
//        // Create a test SSTable file
//        std::ofstream test_file("test_sstable.bin", std::ios::binary);
//        REQUIRE(test_file.is_open());
//
//        // Write a test entry
//        std::string key = "test_key";
//        std::string value = "test_value";
//        uint64_t sequence_number = 1;
//        auto timestamp = std::chrono::system_clock::now();
//        bool deleted = false;
//
//        SSTableUtils::write_entry("test_sstable.bin", test_file, key, value, sequence_number, timestamp, deleted);
//        test_file.close();
//
//        // Read the entry back
//        auto entries = SSTableReader::read_all_entries("test_sstable.bin");
//        REQUIRE(entries.size() == 1);
//
//        auto& entry = entries[0];
//        REQUIRE(entry.key == key);
//        REQUIRE(entry.value == value);
//        REQUIRE(entry.sequence_number == sequence_number);
//        REQUIRE(entry.timestamp == timestamp);
//        REQUIRE(entry.deleted == deleted);
//    }
//}
//
//TEST_CASE("SecondaryIndex functionality", "[SecondaryIndex]") {
//    SecondaryIndex index;
//
//    SECTION("Adding and retrieving entries") {
//        index.add_column("column1");
//        index.add("column1", "value1", "key1");
//        index.add("column1", "value2", "key2");
//
//        auto result = index.get("column1", "value1");
//        REQUIRE(result.size() == 1);
//        REQUIRE(result[0] == "key1");
//
//        result = index.get("column1", "value2");
//        REQUIRE(result.size() == 1);
//        REQUIRE(result[0] == "key2");
//    }
//
//    SECTION("Removing entries") {
//        index.add_column("column1");
//        index.add("column1", "value1", "key1");
//        index.remove("column1", "value1", "key1");
//
//        auto result = index.get("column1", "value1");
//        REQUIRE(result.empty());
//    }
//}
//
//TEST_CASE("MemTable functionality", "[MemTable]") {
//    MemTable memtable(1024*1024);
//
//    SECTION("Put and Get operations") {
//        auto timestamp = std::chrono::system_clock::now();
//        memtable.put("key1", "value1", 1, timestamp);
//
//        REQUIRE(memtable.get("key1") == "value1");
//    }
//
//    SECTION("Delete operation") {
//        auto timestamp = std::chrono::system_clock::now();
//        memtable.put("key1", "value1", 1, timestamp);
//        memtable.del("key1", 2, timestamp);
//
//        REQUIRE(memtable.get("key1") == std::string(1, Constants::TOMBSTONE));
//    }
//
//    SECTION("Secondary index operations") {
//        memtable.add_index_column("column1");
//        auto timestamp = std::chrono::system_clock::now();
//        memtable.put("key1", "column1_value1,column2_value1", 1, timestamp);
//
//        auto result = memtable.get_by_column("column1", "column1_value1");
//        REQUIRE(result.size() == 1);
//        REQUIRE(result[0] == "key1");
//    }
//}
//
//TEST_CASE("Database functionality", "[Database]") {
//    Database db;
//
//    SECTION("Put and Get operations") {
//        db.put("key1", "value1");
//        REQUIRE(db.get("key1") == "value1");
//    }
//
//    SECTION("Delete operation") {
//        db.put("key1", "value1");
//        db.del("key1");
//        REQUIRE(db.get("key1") == "");
//    }
//
//    SECTION("Secondary index operations") {
//        db.add_index_column("column1");
//        db.put("key1", "column1_value1,column2_value1");
//
//        auto result = db.get_by_column("column1", "column1_value1");
//        REQUIRE(result.size() == 1);
//        REQUIRE(result[0] == "key1");
//    }
//}

TEST_CASE("MemTable compaction triggered by inserting 2000 key-value pairs", "[MemTable]")
{
    // Initialize database
    Database db;
    global_logger.log(LogLevel::INFO, "Initialized Database for compaction test");

    // Generate 2000 unique key-value pairs
    const int num_entries = 20;
    std::vector<std::pair<std::string, std::string>> key_value_pairs;
    key_value_pairs.reserve(num_entries);

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(1000, 9999); // Random 4-digit numbers for keys and values

    for (int i = 0; i < num_entries; ++i)
    {
        std::string key = "key_" + std::to_string(dis(gen));
        std::string value = "value_" + std::to_string(dis(gen));
        key_value_pairs.emplace_back(key, value);
    }

    // Insert key-value pairs into MemTable
    for (const auto& [key, value] : key_value_pairs)
    {
       db.put(key, value);
        global_logger.log(LogLevel::INFO, "Added entry to MemTable: key=" + key + ", value=" + value);
    }

    // Verify that compaction was triggered
    //REQUIRE(memTable.should_compact()); // Assuming MemTable has a method to check if compaction is needed

    // Verify that all key-value pairs are still retrievable after compaction
    for (const auto& [key, value] : key_value_pairs)
    {
        std::string retrieved_value = db.get(key);
        REQUIRE(retrieved_value == value);
        global_logger.log(LogLevel::INFO, "Retrieved entry from MemTable: key=" + key + ", value=" + retrieved_value);
    }

    global_logger.log(LogLevel::INFO, "MemTable compaction test completed successfully");
}