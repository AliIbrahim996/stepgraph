cmake_minimum_required(VERSION 3.16)
project(Stepgraph VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# --- The algorithm core: plain C++17, no dependencies, builds with any compiler ---------------
add_library(stepgraph_core STATIC
  core/src/Graph.cpp
  core/src/Trace.cpp
  core/src/FlowNetwork.cpp
  core/src/Registry.cpp
  core/src/algorithms/Bfs.cpp
  core/src/algorithms/Dfs.cpp
  core/src/algorithms/CycleDetection.cpp
  core/src/algorithms/BestFirst.cpp
  core/src/algorithms/MaxFlow.cpp
  core/src/algorithms/VertexDisjointPaths.cpp
  core/src/algorithms/EightQueens.cpp
  core/src/algorithms/Foundations.cpp
  core/src/algorithms/FirstSteps.cpp
  core/src/algorithms/NumbersAndLearning.cpp
  core/src/algorithms/Sorting.cpp
  core/src/algorithms/DataStructures.cpp
  core/src/algorithms/TravellingSalesman.cpp
  core/src/algorithms/Ciphers.cpp
  core/src/algorithms/Xor.cpp
  core/src/algorithms/Sha256.cpp
  core/src/algorithms/Hmac.cpp
  core/src/algorithms/PasswordHashing.cpp
  core/src/algorithms/Rsa.cpp
  core/src/algorithms/DiffieHellman.cpp
  core/src/algorithms/Signatures.cpp
  core/src/algorithms/Aes.cpp
  core/src/algorithms/MerkleTree.cpp
  core/src/algorithms/KMeans.cpp
  core/src/algorithms/Perceptron.cpp
  core/src/algorithms/Minimax.cpp
  core/src/algorithms/NeuralNetwork.cpp
  core/src/algorithms/QLearning.cpp
  core/src/algorithms/DecisionTree.cpp)
target_include_directories(stepgraph_core PUBLIC core/include)
if(MSVC)
  target_compile_options(stepgraph_core PRIVATE /W4 /utf-8)
else()
  target_compile_options(stepgraph_core PRIVATE -Wall -Wextra)
endif()

# --- Tests (native, or run through node when built with Emscripten) ----------------------------
enable_testing()
add_executable(stepgraph_tests tests/tests.cpp)
target_link_libraries(stepgraph_tests PRIVATE stepgraph_core)
add_test(NAME stepgraph_tests COMMAND stepgraph_tests)

# --- The WebAssembly module used by the web app ------------------------------------------------
if(EMSCRIPTEN)
  add_executable(stepgraph wasm/api.cpp)
  target_link_libraries(stepgraph PRIVATE stepgraph_core)
  target_link_options(stepgraph PRIVATE
    -sMODULARIZE=1
    -sEXPORT_NAME=createStepgraph
    -sENVIRONMENT=web,node
    -sSINGLE_FILE=1
    -sALLOW_MEMORY_GROWTH=1
    # The searches recurse once per vertex and ccall puts the request text on the stack;
    # the 64KB default is too small for the largest graphs the core accepts.
    -sSTACK_SIZE=1048576
    -sEXPORTED_RUNTIME_METHODS=ccall
    --no-entry)
  set_target_properties(stepgraph PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/web/wasm)
endif()
