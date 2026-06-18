cmake_minimum_required(VERSION 3.15 FATAL_ERROR)

# 1. 项目基础定义
project(MemoryPoolWar
    VERSION 1.0.0
    LANGUAGES CXX
)

# 2. 核心配置：强制生成编译命令数据库
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 3. 强制规定 C++ 17 现代标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 4. 严苛的编译器警告设置
# if(MSVC)
# add_compile_options(/W4 /WX)
# else()
# add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -O3)
# endif()

# 5. 定义可执行文件目标
add_executable(memory_pool_test main.cpp)

# 6. 指定头文件搜索路径（当前目录 "."）
target_include_directories(memory_pool_test
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

# 7. 多线程防御配置：显式链接系统标准线程库
find_package(Threads REQUIRED)
target_link_libraries(memory_pool_test
    PRIVATE
        Threads::Threads
)
