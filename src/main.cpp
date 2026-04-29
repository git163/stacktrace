#include <iostream>
#include <stdexcept>
#include "exception_handler.h"

void level3_function() {
    throw std::runtime_error("deep exception");
}

void level2_function() {
    level3_function();
}

void level1_function() {
    level2_function();
}

int main() {
    ExceptionHandler::init("stacktrace.log");

    std::cout << "Testing exception stack trace logging..." << std::endl;
    std::cout << "Log file: " << ExceptionHandler::get_log_filename() << std::endl;

    level1_function();

    return 0;
}
