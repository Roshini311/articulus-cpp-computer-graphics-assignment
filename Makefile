ifeq ($(OS),Windows_NT)
SHELL := cmd.exe
endif

CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Werror -O2
MINGW_PREFIX ?= C:/msys64/ucrt64
COMMON_INC := -ICommon
GLUT_INC := -I$(MINGW_PREFIX)/include
GLUT_LIBS := -L$(MINGW_PREFIX)/lib -lfreeglut -lopengl32 -lglu32

BUILD_DIR := build

COMMON_SRCS := \
	Common/Canvas.cpp \
	Common/CoordinateMapper.cpp \
	Common/GridModel.cpp \
	Common/GeometryUtils.cpp

COMMON_MATH_SRCS := \
	Common/CoordinateMapper.cpp \
	Common/GridModel.cpp \
	Common/GeometryUtils.cpp

P1_SRCS := $(COMMON_SRCS) \
	Problem1_CircleRasterization/CircleRasterizer.cpp \
	Problem1_CircleRasterization/MyCanvas.cpp \
	Problem1_CircleRasterization/main.cpp

P2_SRCS := $(COMMON_SRCS) \
	Problem2_BestFitCircle/CircleFitter.cpp \
	Problem2_BestFitCircle/EllipseFitter.cpp \
	Problem2_BestFitCircle/MyCanvas.cpp \
	Problem2_BestFitCircle/main.cpp

.PHONY: all problem1 problem2 test clean

all: problem1 problem2

$(BUILD_DIR):
	if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"

problem1: $(BUILD_DIR)/Problem1_CircleRasterization.exe

$(BUILD_DIR)/Problem1_CircleRasterization.exe: $(P1_SRCS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(COMMON_INC) -IProblem1_CircleRasterization $(GLUT_INC) $(P1_SRCS) $(GLUT_LIBS) -o $@

problem2: $(BUILD_DIR)/Problem2_BestFitCircle.exe

$(BUILD_DIR)/Problem2_BestFitCircle.exe: $(P2_SRCS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(COMMON_INC) -IProblem2_BestFitCircle $(GLUT_INC) $(P2_SRCS) $(GLUT_LIBS) -o $@

test: $(BUILD_DIR)/UnitTests.exe
	$(BUILD_DIR)\UnitTests.exe

$(BUILD_DIR)/UnitTests.exe: Tests/UnitTests.cpp $(COMMON_MATH_SRCS) Problem1_CircleRasterization/CircleRasterizer.cpp Problem2_BestFitCircle/CircleFitter.cpp Problem2_BestFitCircle/EllipseFitter.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(COMMON_INC) -IProblem1_CircleRasterization -IProblem2_BestFitCircle $^ -o $@

clean:
	if exist "$(BUILD_DIR)" rmdir /s /q "$(BUILD_DIR)"
