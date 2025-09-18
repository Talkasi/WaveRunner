#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H
#include <stdexcept>

class HomogeneousCoordinateException : public std::runtime_error {
public:
    HomogeneousCoordinateException() : std::runtime_error("Homogeneous w is too close to zero.") {}
};

class OutOfCameraException : public std::runtime_error {
public:
    OutOfCameraException() : std::runtime_error("Point is not in camera range.") {}
};

class OpenFileException : public std::runtime_error {
public:
    OpenFileException() : std::runtime_error("Error while opening a file.") {}
};

class WrongFileFormatException : public std::runtime_error {
public:
    WrongFileFormatException() : std::runtime_error("Can't parse this file format. Supported formats: STL and OBJ.") {}
};

#endif // EXCEPTIONS_H
