cmake_minimum_required(VERSION 3.24)
project(untitled135)

set(CMAKE_CXX_STANDARD 17)

add_executable(untitled135
	main.cpp
	LexicAnalysis.h
	LexicAnalysis.cpp
	Command.h
	Command.cpp
	Commands.h
	Commands.cpp
	InputStream.h
	InputStream.cpp
	OutputSink.h
	OutputSink.cpp
	ErrorSink.h
	ErrorSink.cpp
	PromptState.h
	PromptState.cpp
	Executor.h
	Executor.cpp)
