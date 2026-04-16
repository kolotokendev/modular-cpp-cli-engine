cmake_minimum_required(VERSION 3.24)
project(untitled135)

set(CMAKE_CXX_STANDARD 17)

add_executable(untitled135
	cpp/main.cpp
	cpp/LexicAnalysis.cpp
	cpp/Command.cpp
	cpp/Commands.cpp
	cpp/InputStream.cpp
	cpp/OutputSink.cpp
	cpp/ErrorSink.cpp
	cpp/PromptState.cpp
	cpp/Executor.cpp)

target_include_directories(untitled135 PRIVATE
	h
)
