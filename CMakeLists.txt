cmake_minimum_required(VERSION 3.16)

project(HospitalPatientQueueSystem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(hospital_queue
    src/main.cpp
    src/Patient.cpp
    src/PatientQueue.cpp
    src/Doctor.cpp
    src/UndoManager.cpp
    src/PatientHistory.cpp
    src/FileManager.cpp
    src/ClinicSystem.cpp
)

target_include_directories(hospital_queue PRIVATE include)
target_compile_options(hospital_queue PRIVATE -Wall -Wextra -Wpedantic)
