# C Project Builder (CPB)

C Project Builder is a comprehensive framework for creating, managing, and building different types of C projects with batteries included. Create professional C projects with proper structure, dependencies, and testing frameworks in seconds.

## 🚀 Quick Start

```bash
# Create a new project
cpb create MyProject --template=basic

# Navigate to project
cd MyProject

# Add a library
cpb add library math_utils

# Add tests for the library
cpb add test-file math_utils_test --for=math_utils

# Update Makefile to handle new structure
cpb update makefile

# Build and test
make test
```

## 📁 Project Structure

Every CPB project follows a consistent, professional structure:

```
MyProject/
├── README.md              # Project documentation
├── Makefile               # Build configuration
├── src/                   # Source files
│   └── main.c            # Main program entry point
├── include/               # Header files
├── test/                  # Test files
│   └── test-framework/   # Unity testing framework
└── build/                # Compiled objects and executables
```

## 🎯 Available Templates

CPB supports multiple project templates for different use cases:

### **Basic Development**
- **`basic`** - Standard C project with essential structure
- **`openmp`** - OpenMP parallel computing with multi-threading
- **`mpi`** - MPI message passing for distributed computing

### **Graphics & Multimedia**
- **`sdl2`** - SDL2 graphics and game development
- **`sdl3`** - SDL3 next-generation graphics (latest SDL)
- **`image-processing`** - Image manipulation with STB library
- **`computer-vision`** - Computer vision and image analysis

### **High Performance Computing**
- **`cuda`** - NVIDIA CUDA GPU computing
- **`hpc`** - High Performance Computing (OpenMP + MPI + CUDA)

### **Data Science & Analytics**
- **`data-science`** - Data analysis with GSL, libcsv, and gnuplot
  - Automatic CSV data generation and processing
  - Statistical analysis with GNU Scientific Library
  - Professional visualizations with gnuplot
  - Organized data/, output/, and script structure

## 🛠️ Core Features

### **Project Creation**
```bash
# Create different types of projects
cpb create BasicProject --template=basic
cpb create GraphicsApp --template=sdl2
cpb create DataAnalysis --template=data-science
cpb create HPCProject --template=hpc
```

### **Library Management**
```bash
# Add a new library to existing project
cpb add library utils
# Creates: include/utils.h and src/utils.c

cpb add library math_operations  
# Creates: include/math_operations.h and src/math_operations.c
```

**Generated library features:**
- Professional header templates with documentation
- C++ compatibility with `extern "C"` blocks
- Proper header guards and initialization functions
- State management and error handling examples

### **Test File Management**
```bash
# Add general test file
cpb add test-file general_test

# Add test file specifically for a library
cpb add test-file utils_test --for=utils
```

**Generated test features:**
- Unity testing framework integration
- Library-specific test templates
- Automatic library initialization/cleanup tests
- Comprehensive assertion examples and documentation

### **Intelligent Makefile Updates**
```bash
# Analyze project and update Makefile accordingly
cpb update makefile
```

**Smart analysis includes:**
- 📊 Source file counting and categorization
- 📚 Library detection and separation from main.c
- 🧪 Test file discovery and Unity framework detection
- 🔗 Automatic linking configuration for libraries and tests

### **Project Management**
```bash
cpb run          # Build and run the project
cpb clean        # Clean build files
cpb help         # Show comprehensive help
```

## 📋 Template Details

### **Basic Template**
Perfect for learning C or simple applications:
- Standard C project structure
- Unity testing framework
- Basic Makefile with common targets
- Example main.c with "Hello, World!"

### **OpenMP Template**
Parallel computing with shared memory:
- OpenMP compiler flags and linking
- Multi-threaded example code
- Performance timing utilities
- Thread-safe programming examples

### **MPI Template**
Distributed computing across multiple processes:
- MPI compiler detection (mpicc)
- Message passing examples
- Process rank and size handling
- Collective communication patterns

### **SDL2/SDL3 Templates**
Graphics and game development:
- SDL2/SDL3 library detection and linking
- Window creation and event handling
- Graphics rendering examples
- Cross-platform compatibility

### **Image Processing Template**
Computer vision and image manipulation:
- STB image library integration
- Image loading, processing, and saving
- Filter and transformation examples
- Memory management for image data

### **Computer Vision Template**
Advanced image analysis:
- STB image + SDL2 for display
- Real-time image processing
- Feature detection examples
- Interactive visualization

### **CUDA Template**
GPU computing with NVIDIA CUDA:
- CUDA compiler detection (nvcc)
- GPU memory management
- Parallel kernel examples
- Performance optimization patterns

### **HPC Template**
High Performance Computing combination:
- OpenMP + MPI + CUDA integration
- Hybrid parallel programming
- Performance benchmarking
- Scalable algorithm examples

### **Data Science Template**
Statistical analysis and visualization:
- GNU Scientific Library (GSL) integration
- CSV data processing with libcsv
- Gnuplot visualization generation
- Organized data/output/script structure
- Statistical analysis examples

## 🔧 Advanced Workflows

### **Complete Library Development Workflow**
```bash
# 1. Create project
cpb create MathLibrary --template=basic
cd MathLibrary

# 2. Add multiple libraries
cpb add library vector_math
cpb add library matrix_ops
cpb add library statistics

# 3. Add comprehensive tests
cpb add test-file vector_test --for=vector_math
cpb add test-file matrix_test --for=matrix_ops
cpb add test-file stats_test --for=statistics
cpb add test-file integration_test

# 4. Update build system
cpb update makefile

# 5. Build and test
make test
```

### **Data Science Project Workflow**
```bash
# 1. Create data science project
cpb create DataAnalysis --template=data-science
cd DataAnalysis

# 2. Run the demo
make demo

# 3. Generate custom plots
make plot

# 4. View results
ls data/     # CSV datasets
ls output/   # Generated plots
ls *.gp      # Gnuplot scripts
```

### **Graphics Development Workflow**
```bash
# 1. Create SDL2 project
cpb create GameEngine --template=sdl2
cd GameEngine

# 2. Add game components
cpb add library renderer
cpb add library input_handler
cpb add library game_logic

# 3. Add tests
cpb add test-file renderer_test --for=renderer
cpb add test-file input_test --for=input_handler

# 4. Update and build
cpb update makefile
make
```

## 🎯 Command Reference

### **Project Creation**
```bash
cpb create <project_name> --template=<template>
```

**Available templates:**
- `basic`, `openmp`, `mpi`
- `sdl2`, `sdl3`, `image-processing`, `computer-vision`
- `cuda`, `hpc`, `data-science`

### **Library Management**
```bash
# Add new library
cpb add library <library_name>

# Examples
cpb add library utils
cpb add library math_operations
cpb add library data_structures
```

### **Test Management**
```bash
# Add general test file
cpb add test-file <test_name>

# Add library-specific test file
cpb add test-file <test_name> --for=<library_name>

# Examples
cpb add test-file general_test
cpb add test-file utils_test --for=utils
cpb add test-file integration_test
```

### **Project Management**
```bash
cpb update makefile    # Intelligent Makefile regeneration
cpb run               # Build and run project
cpb clean             # Clean build files
cpb help              # Show help information
```

## 🏗️ Build System Features

### **Automatic Dependency Detection**
- **Library separation**: Automatically separates main.o from library objects
- **Test linking**: Links tests with required libraries and Unity framework
- **Framework integration**: Detects and configures external frameworks

### **Smart Makefile Generation**
- **Project analysis**: Scans source, test, and library files
- **Optimized targets**: Generates appropriate build targets based on project structure
- **Professional output**: Clean, well-documented Makefiles with helpful messages

### **Cross-Platform Support**
- **Compiler detection**: Automatically finds appropriate compilers (gcc, mpicc, nvcc)
- **Library detection**: Uses pkg-config and system-specific paths
- **Fallback mechanisms**: Provides robust fallbacks for missing dependencies

## 🚀 Installation

### **From Source**
```bash
git clone <repository-url>
cd CProjectBuilder
make
sudo make install
```

### **Usage**
```bash
# CPB is now available system-wide
cpb help
cpb create MyProject --template=basic
```

## ToDo List
 - [ ] When I install the cpb with "make install", it requires sudo priviledge for using "cpb" command. How can we solve this?
 - [ ] When I install the cpb with "make install", creating a new project with a template, it doesn't copy the test framework. Because the test framework copy path is "../test/test-framework". Fix this issue.
 - [ ] We should support multiple template project creation.
 - [ ] There should be config file for cpb. This config file should have all the paths of softwares and libraries that we use in the framework for project creation.
 - [ ] There should be a log file in the same folder of config file. This log file should log all the steps therefore, if there is any error occur, we can track this and fix it easily.
 - [ ] Revisit codebase and add documentation, comments, and improve code quality.




## 🤝 Contributing

CPB is designed to be extensible. To add new templates or features:

1. **Templates**: Add new template functions in `src/templates.c`
2. **Commands**: Extend command handling in `src/commands.c`
3. **Build System**: Enhance Makefile generation in `src/makefile_gen.c`

## 📄 License

This project is open source. See LICENSE file for details.

## 🎉 Why CPB?

- **⚡ Fast**: Create professional C projects in seconds
- **🏗️ Professional**: Industry-standard project structure and build systems
- **🧪 Tested**: Built-in Unity testing framework integration
- **🔧 Flexible**: Supports everything from basic programs to HPC applications
- **📚 Educational**: Learn best practices through generated examples
- **🚀 Productive**: Focus on coding, not project setup

Start building amazing C projects today with CPB! 🎯
