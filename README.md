# C Project Builder (CPB) v1.0

[![Version](https://img.shields.io/badge/version-1.0-blue.svg)](https://github.com/your-username/c-project-builder)
[![License](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20macOS-lightgrey.svg)](README.md)

C Project Builder is a comprehensive framework for creating, managing, and building different types of C projects with batteries included. Create professional C projects with proper structure, dependencies, and testing frameworks in seconds.

**🎯 Perfect for:** Students, researchers, developers, and teams who want to focus on coding rather than project setup.

## 🆕 **What's New in v1.0**

**Major Feature Updates:**
- 🔧 **No-sudo installation** - Install without administrator privileges
- 🎯 **Multi-template support** - Combine multiple templates in one project
- ⚙️ **Configuration system** - Customize compiler and library paths
- 📊 **Comprehensive logging** - Debug and track all operations
- 📚 **Enhanced documentation** - Professional code documentation throughout
- 🛠️ **Improved reliability** - Better error handling and user experience

## 📋 Table of Contents

- [🚀 Quick Start](#-quick-start)
- [📁 Project Structure](#-project-structure)
- [🎯 Multi-Template System](#-multi-template-system-new)
- [🎯 Available Templates](#-available-templates)
- [⚙️ Configuration System](#️-configuration-system-new)
- [📊 Logging & Debugging](#-logging--debugging-new)
- [🛠️ Core Features](#️-core-features)
- [🚀 Installation](#-installation)
- [💡 Advanced Examples](#-advanced-examples)
- [🎉 Why CPB?](#-why-cpb)
- [🤝 Contributing](#-contributing)

## 🚀 Quick Start

### **Basic Project Creation**
```bash
# Create a simple project
cpb create MyProject --template=basic
cd MyProject && make
```

### **Multi-Template Projects (NEW!)**
```bash
# Combine multiple templates for advanced projects
cpb create DataVizApp --template=data-science,sdl2
cpb create ParallelCompute --templates=openmp,mpi
cpb create VisionProject --template=computer-vision,data-science
```

### **Complete Development Workflow**
```bash
# Create project with multiple capabilities
cpb create AdvancedProject --template=basic,data-science

# Navigate to project
cd AdvancedProject

# Add custom libraries
cpb add library math_utils
cpb add library data_processor

# Add comprehensive tests
cpb add test-file math_utils_test --for=math_utils
cpb add test-file integration_test

# Update Makefile for new structure
cpb update makefile

# Build and test
make test
```

### **Configuration & Debugging**
```bash
# View and customize configuration
cpb config show
cpb config set min_gcc_version 11

# Check recent operations
cpb config log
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

## 🎯 Multi-Template System (NEW!)

CPB now supports combining multiple templates to create projects with features from different domains:

### **Multi-Template Syntax**
```bash
# Comma-separated templates
cpb create MyProject --template=template1,template2,template3

# Alternative syntax
cpb create MyProject --templates=template1,template2,template3
```

### **Smart Template Combinations**
- **Graphics + Data Science**: `sdl2,data-science` - Visualize data with SDL2 graphics
- **Parallel Computing**: `openmp,mpi` - Hybrid parallel programming
- **Computer Vision + Analytics**: `computer-vision,data-science` - AI with statistical analysis
- **Image Processing + Graphics**: `image-processing,sdl2` - Real-time image manipulation

### **Template Compatibility**
- ✅ Most templates can be combined freely
- ❌ SDL2 and SDL3 cannot be used together (conflicting APIs)
- ⚠️ HPC template already includes OpenMP, MPI, and CUDA (redundant templates ignored)

### **Intelligent Makefile Generation**
When combining templates, CPB automatically:
- Merges compiler flags from all templates
- Combines library dependencies
- Resolves conflicts and duplications
- Generates optimized build targets

### Demo behavior in multi-template projects

- The initial demo (what runs when you execute `./build/<ProjectName>`) comes from a single primary template.
- Primary selection rules:
  - If `hpc` is present, it becomes primary (contains OpenMP + MPI + CUDA)
  - Else if both `openmp` and `mpi` are present, `hpc` behavior is used
  - Else the primary is the first template you list (e.g., `sdl3,image-processing,data-science` → primary is `sdl3`)
- The primary template’s demo code is generated into `src/main.c`.
- Additional templates contribute build flags, libraries, and sometimes extra Makefile targets (e.g., `data-science` adds `make demo` and `make plot`).
- To change the demo focus, put the desired primary template first, or customize the generated `src/main.c`.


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

## ⚙️ Configuration System (NEW!)

CPB now includes a comprehensive configuration system for customizing behavior and paths:

### **Configuration File Location**
- **User Config**: `~/.config/cpb/config.ini` (automatically created)
- **Log File**: `~/.config/cpb/cpb.log` (automatic logging)

### **Configuration Commands**
```bash
# View current configuration
cpb config show

# View configuration file locations
cpb config path

# Set configuration values
cpb config set min_gcc_version 11
cpb config set verbose_output true
cpb config set gnuplot_path /usr/local/bin/gnuplot

# Get specific configuration values
cpb config get min_gcc_version
cpb config get cpb_data_dir

# Initialize default configuration
cpb config init

# View recent log entries
cpb config log
```

### **Configurable Settings**

#### **Compiler Settings**
- `min_gcc_version` - Minimum required GCC version (default: 10)
- Custom GCC and MPI compiler search paths

#### **Library Paths**
- SDL2/SDL3 include and library directories
- Configurable search paths for different platforms

#### **Tool Paths**
- `gnuplot_path` - Path to gnuplot executable
- `pkg_config_path` - Path to pkg-config tool

#### **Behavioral Flags**
- `verbose_output` - Enable detailed output (true/false)
- `skip_validation` - Skip compiler validation (true/false)

### **Automatic Path Detection**
CPB automatically searches common installation locations:
- `/usr/local/bin`, `/opt/homebrew/bin`, `/usr/bin`
- User-specific paths: `~/.local/bin`, `~/.local/share`
- Platform-specific locations (macOS Homebrew, Linux package managers)

## 📊 Logging & Debugging (NEW!)

### **Comprehensive Logging**
- **Automatic logging** of all operations to `~/.config/cpb/cpb.log`
- **Multiple log levels**: DEBUG, INFO, WARNING, ERROR
- **Timestamped entries** for precise debugging
- **Operation tracking** for troubleshooting

### **Log Management**
```bash
# View recent log entries
cpb config log

# Log file location
cpb config path
```

### **What Gets Logged**
- All command executions with arguments
- Project creation steps and validation
- Compiler detection and validation results
- Configuration changes and file operations
- Error conditions and warnings

## 🛠️ Core Features

### **Project Creation**
```bash
# Single template projects
cpb create BasicProject --template=basic
cpb create GraphicsApp --template=sdl2
cpb create DataAnalysis --template=data-science
cpb create HPCProject --template=hpc

# Multi-template projects (NEW!)
cpb create HybridApp --template=sdl2,data-science
cpb create ParallelVision --templates=computer-vision,openmp
cpb create AdvancedHPC --template=hpc,data-science
cpb create GameAnalytics --templates=sdl2,data-science,image-processing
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

### **Prerequisites**
- GCC compiler (version 10 or later recommended)
- Make build system
- Git (for cloning the repository)

### **Build CPB**
```bash
git clone <repository-url>
cd c-project-builder
make
```

### **🎯 Installation Options**

#### **Recommended: User Installation (No Sudo Required)**
```bash
# Install to user directory (~/.local/bin)
make install-user

# Add to PATH if not already done
echo 'export PATH="$HOME/.local/bin:$PATH"' >> ~/.bashrc
source ~/.bashrc
```
**Benefits:**
- ✅ No administrator privileges required
- ✅ User-specific installation
- ✅ Easy to uninstall: `make uninstall-user`

#### **System-wide Installation**
```bash
# Install system-wide (requires sudo)
sudo make install
```
**Benefits:**
- ✅ Available to all users
- ✅ Standard system location (`/usr/local/bin`)
- ✅ Uninstall: `sudo make uninstall`

#### **Development Mode**
```bash
# Run directly from build directory
./build/cpb help
```

### **Installation Help**
```bash
# View all installation options
make help
```

### **Verify Installation**
```bash
# Check CPB is working
cpb help
cpb config show
cpb create TestProject --template=basic
```

## ✅ Recent Improvements (v1.0)

All major TODO items have been completed! Here's what's new:

### **🔧 Installation Improvements**
- **✅ No-sudo installation**: Added `make install-user` for installation without sudo privileges
- **✅ Fixed test framework copying**: Resolved path issues during system-wide installation
- **✅ Comprehensive installation help**: Added `make help` with detailed installation guidance

### **🎯 Multi-Template Support**
- **✅ Template combination**: Create projects with multiple templates using comma-separated syntax
  ```bash
  cpb create MyProject --template=basic,openmp,data-science
  cpb create GraphicsApp --templates=sdl2,image-processing
  ```
- **✅ Template compatibility validation**: Prevents conflicting template combinations
- **✅ Intelligent Makefile merging**: Combines compiler flags and dependencies from multiple templates
- **✅ Enhanced documentation**: Multi-template README generation with feature descriptions

### **⚙️ Configuration System**
- **✅ Comprehensive config management**: Full configuration system with INI-style format
- **✅ Configurable paths**: Customize compiler, library, and tool paths
- **✅ Configuration commands**:
  ```bash
  cpb config show                    # View current configuration
  cpb config set min_gcc_version 11  # Set configuration values
  cpb config get gnuplot_path        # Get specific values
  cpb config path                    # Show config file locations
  ```
- **✅ Auto-initialization**: Sensible defaults with automatic configuration creation

### **📊 Logging System**
- **✅ Comprehensive logging**: Multi-level logging (DEBUG, INFO, WARNING, ERROR)
- **✅ Timestamped entries**: All log entries include precise timestamps
- **✅ Error tracking**: Complete operation logging for debugging and troubleshooting
- **✅ Log viewing**: `cpb config log` command to view recent log entries
- **✅ Automatic management**: Log file creation and cleanup

### **📚 Documentation & Code Quality**
- **✅ Comprehensive documentation**: Added detailed Doxygen-style comments throughout codebase
- **✅ Function documentation**: All public functions documented with parameters and return values
- **✅ Structure documentation**: Detailed documentation for all data structures
- **✅ Code organization**: Improved code organization with logical grouping and clear naming
- **✅ Error handling**: Enhanced error handling and user feedback

## 🎯 Installation Options

### **Recommended: User Installation (No Sudo Required)**
```bash
make install-user
```
This installs CPB to `~/.local/bin/cpb` and data files to `~/.local/share/cpb/`

### **System-wide Installation**
```bash
sudo make install
```
This installs CPB to `/usr/local/bin/cpb` and data files to `/usr/local/share/cpb/`

### **Installation Help**
```bash
make help
```
Shows detailed installation options and requirements.




## 🤝 Contributing

CPB is designed to be extensible. To add new templates or features:

1. **Templates**: Add new template functions in `src/templates.c`
2. **Commands**: Extend command handling in `src/commands.c`
3. **Build System**: Enhance Makefile generation in `src/makefile_gen.c`

## 📄 License

This project is open source. See LICENSE file for details.

## 💡 Advanced Examples

### **Real-World Multi-Template Projects**

#### **Data Visualization Dashboard**
```bash
# Combine data science with graphics
cpb create DataDashboard --template=data-science,sdl2
cd DataDashboard

# Project includes:
# - GSL for statistical analysis
# - SDL2 for real-time graphics
# - gnuplot integration
# - CSV data processing
```

#### **High-Performance Image Processing**
```bash
# Parallel image processing with visualization
cpb create ImageProcessor --templates=image-processing,openmp,sdl2
cd ImageProcessor

# Features:
# - STB image library
# - OpenMP parallel processing
# - SDL2 real-time display
# - Multi-threaded pipeline
```

#### **Scientific Computing Platform**
```bash
# Full HPC stack with data analysis
cpb create ScientificApp --template=hpc,data-science
cd ScientificApp

# Includes:
# - OpenMP + MPI + CUDA support
# - GSL mathematical libraries
# - Data visualization tools
# - Distributed computing ready
```

### **Configuration Customization**

#### **Custom Development Environment**
```bash
# Set up for specific compiler versions
cpb config set min_gcc_version 12
cpb config set verbose_output true

# Configure custom library paths
cpb config set gnuplot_path /opt/homebrew/bin/gnuplot

# Verify configuration
cpb config show
```

#### **Debugging and Troubleshooting**
```bash
# Enable verbose logging
cpb config set verbose_output true

# Create project and check logs
cpb create DebugProject --template=openmp
cpb config log

# Check configuration paths
cpb config path
```

## 🎉 Why CPB?

- **⚡ Fast**: Create professional C projects in seconds
- **🏗️ Professional**: Industry-standard project structure and build systems
- **🧪 Tested**: Built-in Unity testing framework integration
- **🔧 Flexible**: Supports everything from basic programs to HPC applications
- **📚 Educational**: Learn best practices through generated examples
- **🚀 Productive**: Focus on coding, not project setup
- **🎯 Multi-Template**: Combine features from different domains (NEW!)
- **⚙️ Configurable**: Customize paths and behavior for your environment (NEW!)
- **📊 Debuggable**: Comprehensive logging for troubleshooting (NEW!)

## 🤝 Contributing

We welcome contributions! Please feel free to submit a Pull Request.

Start building amazing C projects today with CPB! 🎯
