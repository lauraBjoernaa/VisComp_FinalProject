# CMake entry point
cmake_minimum_required (VERSION 3.10)


include(CMakePrintHelpers)
project (VisComp_FinalProject)

cmake_print_variables(CMAKE_PREFIX_PATH)
cmake_print_variables(CMAKE_SOURCE_DIR)


find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)
find_package(OpenCV REQUIRED)



include_directories(
	${GLM_INCLUDE_DIRS}
	${OpenCV_INCLUDE_DIRS}
	"external"
	${GLFW_INCLUDE_DIRS}
	.
)
#we use the experimental features of the glm library
add_definitions(-D GLM_ENABLE_EXPERIMENTAL)


set(ALL_LIBS
	${OPENGL_LIBRARY}
	glfw
)

add_definitions(
	-DTW_STATIC
	-DTW_NO_LIB_PRAGMA
	-DTW_NO_DIRECT3D
	-DGLEW_STATIC
	-D_CRT_SECURE_NO_WARNINGS
)

# OpenGL Part Intro
add_executable(Intro
	main.cpp
)
target_link_libraries(Intro PRIVATE
    ${OPENGL_LIBRARY}
    glfw
    ${OpenCV_LIBS}
)



# Calibration 
add_executable(cameraCalibration 
	cameraCalibration.cpp 
)

target_link_libraries(cameraCalibration PRIVATE
    ${OpenCV_LIBS}
)

# Features 
add_executable(Features 
	features.cpp 
)

target_link_libraries(Features PRIVATE
    ${OpenCV_LIBS}
)


# Get the project directory 
target_compile_definitions(cameraCalibration PRIVATE
    PROJECT_DIR="${CMAKE_SOURCE_DIR}"
)
target_compile_definitions(Intro PRIVATE
    PROJECT_DIR="${CMAKE_SOURCE_DIR}"
)
target_compile_definitions(Features PRIVATE
    PROJECT_DIR="${CMAKE_SOURCE_DIR}"
)

