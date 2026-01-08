#ifndef CONSTANTS_H
#define CONSTANTS_H

#include <iostream>
#include <shared_mutex>

namespace Constants
{
	constexpr char TOMBSTONE = '\x01'; // ASCII 1 as deletion marker
}

class MemoryError : public std::runtime_error
{
public:
	using std::runtime_error::runtime_error; // Inherit constructors
};

#endif
