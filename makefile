# ==============  Compiler Configuration ==============
# C++ compiler for host code
CXX := g++

# CUDA Compiler for device code
NVCC := nvcc 

#Compiler Flags
CXXFLAGS := -Wall 
OMPFLAGS := -fopenmp
CUDAFLAGS := -Xcompiler "-Wall -fopenmp"

# =============Project Structure ================
#Target Executable
TARGET := myapp

#Source files
SEQ_SOURCES := main.cpp JohnsonSequential.cpp Graph.cpp
OMP_SOURCES := JohnsonMultiCore.cpp
CUDA_SOURCES := JohnsonCuda.cu

#Object files
SEQ_OBJS := $(SEQ_SOURCES:.cpp=.o)
OMP_OBJS := $(OMP_SOURCES:.cpp=.o)
CUDA_OBJS := $(CUDA_SOURCES:.cu=.o)

# ===============Build Rules =================

all: $(TARGET)

#Sequential C++ files
$(SEQ_OBJS): %.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

#OpenMP files
$(OMP_OBJS): %.o: %.cpp
	$(CXX) $(CXXFLAGS) $(OMPFLAGS) -c $< -o $@

#CUDA files
$(CUDA_OBJS): %.o: %.cu
	$(NVCC) -c $< -o $@

#Linking
$(TARGET): $(SEQ_OBJS) $(OMP_OBJS) $(CUDA_OBJS)
	$(NVCC)  $(CUDAFLAGS) $(SEQ_OBJS) $(OMP_OBJS) $(CUDA_OBJS) -o $(TARGET)


clean:
	rm -f $(SEQ_OBJS) $(OMP_OBJS) $(CUDA_OBJS) $(TARGET)
	
.PHONY: all clean