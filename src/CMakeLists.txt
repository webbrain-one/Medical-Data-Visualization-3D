cmake_minimum_required(VERSION 3.10)
project(MedicalDataVisualization3D)

# Set C++ standard
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find packages
find_package(VTK REQUIRED)
find_package(ITK REQUIRED)

# Include directories
include(${VTK_USE_FILE})
include(${ITK_USE_FILE})

# Handle ITK-VTK glue
if(ITKVtkGlue_LOADED)
    find_package(VTK REQUIRED)
    include(${VTK_USE_FILE})
else()
    find_package(ItkVtkGlue REQUIRED)
    include(${ItkVtkGlue_USE_FILE})
    set(Glue ItkVtkGlue)
endif()

# Add executable
add_executable(MedicalDataVisualization3D PROJECT.cxx)

# Set target properties
set_target_properties(MedicalDataVisualization3D PROPERTIES
    OUTPUT_NAME "PROJECT"
    MACOSX_BUNDLE TRUE
)

# Link libraries
target_link_libraries(MedicalDataVisualization3D 
    ${Glue} 
    ${ITK_LIBRARIES} 
    ${VTK_LIBRARIES}
)

# Platform-specific configurations
if(WIN32)
    set_target_properties(MedicalDataVisualization3D PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()

# Install target
install(TARGETS MedicalDataVisualization3D
    RUNTIME DESTINATION bin
    BUNDLE DESTINATION .
)
