cmake_minimum_required(VERSION 3.21)
project(quoridor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Threads REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Widgets Test)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Model: plain C++, no Qt
add_library(quoridor_model STATIC
    Common/Types.h
    Common/Move.h
    Exceptions/QuoridorExceptions.h
    Model/QuoridorBoard.h
    Model/QuoridorBoard.cpp
)
target_include_directories(quoridor_model PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
set_target_properties(quoridor_model PROPERTIES AUTOMOC OFF)

# AI: plain C++, no Qt
add_library(quoridor_ai STATIC
    Common/Move.h
    AI/IAIPlayer.h
    AI/GreedyAI.h
    AI/GreedyAI.cpp
    AI/MinimaxAI.h
    AI/MinimaxAI.cpp
    AI/AlphaBetaAI.h
    AI/AlphaBetaAI.cpp
    AI/Evaluator.h
    AI/Evaluator.cpp
    AI/MoveGenerator.h
    AI/MoveGenerator.cpp
    AI/WallMap.h
    AI/WallMap.cpp
    AI/VisitMemory.h
    AI/VisitMemory.cpp
)
target_link_libraries(quoridor_ai PUBLIC quoridor_model Threads::Threads)
set_target_properties(quoridor_ai PROPERTIES AUTOMOC OFF)

# Saved games: plain C++, no Qt
add_library(quoridor_storage STATIC
    View/ViewTypes.h
    Storage/GameStorage.h
    Storage/GameStorage.cpp
)
target_link_libraries(quoridor_storage PUBLIC quoridor_model)
set_target_properties(quoridor_storage PROPERTIES AUTOMOC OFF)

# The search is far too slow unoptimised, so optimise it in Debug builds too
if(NOT MSVC)
    target_compile_options(quoridor_model PRIVATE $<$<CONFIG:Debug>:-O2>)
    target_compile_options(quoridor_ai PRIVATE $<$<CONFIG:Debug>:-O2>)
endif()

# The game
add_executable(quoridor
    main.cpp
    View/ViewTypes.h
    View/Theme.h
    View/IGameView.h
    View/IViewListener.h
    View/QtGameView.h
    View/QtGameView.cpp
    View/MenuScreen.h
    View/MenuScreen.cpp
    View/GameScreen.h
    View/GameScreen.cpp
    View/BoardWidget.h
    View/BoardWidget.cpp
    View/ThinkingBar.h
    View/ThinkingBar.cpp
    View/PawnPainter.h
    View/PawnPainter.cpp
    Controller/GameController.h
    Controller/GameController.cpp
)
target_link_libraries(quoridor PRIVATE quoridor_model quoridor_ai quoridor_storage Qt6::Widgets)
set_target_properties(quoridor PROPERTIES WIN32_EXECUTABLE ON)

# Model tests
enable_testing()
add_executable(quoridor_tests Tests/QuoridorBoardTest.cpp)
target_link_libraries(quoridor_tests PRIVATE quoridor_model quoridor_storage Qt6::Test)
add_test(NAME quoridor_tests COMMAND quoridor_tests)

# Let CTest find the Qt DLLs without changing PATH by hand
set_tests_properties(quoridor_tests PROPERTIES
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
