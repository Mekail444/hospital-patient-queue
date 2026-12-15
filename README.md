# Hospital Patient Queue Management System

A C++17 console project for the DS & OOP lab. It manages three predefined doctors, separate urgent and normal FIFO queues, patient search/cancellation/transfer, LIFO undo, history, reports, and local text-file storage.

## Build and run

```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude src\main.cpp src\Patient.cpp src\PatientQueue.cpp src\Doctor.cpp src\UndoManager.cpp src\PatientHistory.cpp src\FileManager.cpp src\ClinicSystem.cpp -o hospital_queue.exe
.\hospital_queue.exe
```

Or use CMake:

```powershell
cmake -S . -B build
cmake --build build
.\build\hospital_queue.exe
```

The supplied CMake configuration was reviewed, but CMake must be installed and on `PATH` to use these commands.

## Example

Register Ali as normal for Doctor 2, then Sara as urgent for Doctor 2. Selecting Call Next for Doctor 2 serves Sara first. Use menu option 8 immediately to undo the call.

## Project structure

- `include/` - class interfaces
- `src/` - implementations and console menu
- `data/` - runtime records; do not edit while the program is running

## Storage

`data/waiting_patients.txt`, `data/patient_history.txt`, and `data/metadata.txt` are automatically saved after successful changes and at normal exit. They use `|` as a field separator, so names cannot contain `|`.
