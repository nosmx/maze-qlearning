// custom exceptions for maze related errors.
#pragma once
#include <stdexcept>
#include <string>


class MazeFormatError : public std::runtime_error {
public:
    explicit MazeFormatError(const std::string& message) : std::runtime_error(message) {}
    
};

class MazeFileError : public std::runtime_error {
public:
    explicit MazeFileError(const std::string& message) : std::runtime_error(message) {}
};

class NotConvergedError : public std::runtime_error {
    public:
        explicit NotConvergedError(const std::string& message) : std::runtime_error(message) {}
};


