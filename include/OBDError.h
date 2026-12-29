#ifndef OBDERROR_H
#define OBDERROR_H

#include <iostream>
#include <stdexcept>
#include <string>

/**
 * @brief Whatever the engine cannot do: a file that is missing, a shader that does not compile... Catch it to go on
 * without it. Otherwise the program ends, and not with 0.
 * 
 * The loads without waiting throw it from OBDEngine::draw().
 */
class OBDError : public std::runtime_error {
	public:
		// It is also printed because not every system shows the exceptions that nobody catches
		explicit OBDError(const std::string &message) : std::runtime_error(message) {
			std::cerr << "Error: " << message << std::endl;
		}
};

#endif
