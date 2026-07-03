# riscv64-toolchain.cmake
# 目标系统和架构
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR riscv64)

# ########## 工具链路径配置 ##########
set(TOOLCHAIN_ROOT /home/sunhan/develop/toolchain/riscv-rvv-linux)

# 交叉编译器
set(CMAKE_C_COMPILER ${TOOLCHAIN_ROOT}/bin/riscv64-unknown-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_ROOT}/bin/riscv64-unknown-linux-gnu-g++)

# RVV 编译标志
set(CMAKE_C_FLAGS "-march=rv64gcv -mabi=lp64d -O3")
set(CMAKE_CXX_FLAGS "-march=rv64gcv -mabi=lp64d -O3")

# ########## Sysroot 配置 ##########
# set(CMAKE_SYSROOT ${TOOLCHAIN_ROOT}/sysroot)
# set(CMAKE_FIND_ROOT_PATH ${CMAKE_SYSROOT})

# 依赖查找规则
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)