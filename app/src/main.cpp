#include "Application.hpp"

#include <cstdlib>
#include <exception>
#include <iostream>

int main(int argc, char** argv) {
    try {
        nexus::app::Application application(argc, argv);
        return application.run();
    } catch (const std::exception& ex) {
        std::cerr << "NexusAI terminated due to an unhandled exception: " << ex.what()
                  << std::endl;
        return EXIT_FAILURE;
    } catch (...) {
        std::cerr << "NexusAI terminated due to an unknown fatal error." << std::endl;
        return EXIT_FAILURE;
    }
}
