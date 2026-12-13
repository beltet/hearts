add_library(hearts_core STATIC
    card.h
    game.h
    game.cpp
    ai.h
    ai.cpp)

target_compile_features(hearts_core PUBLIC cxx_std_20)
target_include_directories(hearts_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})