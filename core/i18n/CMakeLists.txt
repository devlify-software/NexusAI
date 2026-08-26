set(CMAKE_AUTOMOC ON)

add_library(nexus_i18n STATIC
    src/LocalizationManager.cpp
    include/nexus/core/i18n/LocalizationManager.hpp
)

add_library(NexusAI::I18n ALIAS nexus_i18n)

target_include_directories(nexus_i18n
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(nexus_i18n
    PUBLIC
        Qt6::Core
        NexusAI::Config
    PRIVATE
        nexus_compiler_options
)
