cmake_minimum_required(VERSION 2.8)

# 
# 编译用户态使用，内核态不使用，直接用makefile
# 

project (myQQ CXX C) # 这里可以不写CXX和C，但不能只写一个，否则只会编译指定语言
set (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11")  #设置c++的编译选项
set (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -std=c99")  #设置c的编译选项

# 设置默认构建类型为Debug（如果未指定）
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# 为Debug构建添加GDB友好选项
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options(
        -g               # 生成调试信息
        -O0              # 禁用优化以便调试
        -fno-omit-frame-pointer  # 保留帧指针
        -fno-inline      # 禁用内联函数
    )
endif()

include_directories(./include)
include_directories(../include)
include_directories(.)

#模块
#服务器模块
set( MYSERVER 
    ./newServerQQ.c)

# link_directories(${PROJECT_SOURCE_DIR}/lib)
# link_directories("/usr/local/psqlodbc/lib")

set(MAINFILE newServerQQ.c)
set(MAINNAME Ser)

add_executable(${MAINNAME} ${MYSERVER})
# add_executable(main main.cpp ${SRC_LISTS} ${CONNECTDB} ${MYOBJINFO} 
#     ${COMMANDOBJ} ${DATAOBJ} ${MYSERVER} ${MYCLIENT})

target_link_libraries(${MAINNAME} -lpthread)

add_compile_options("< <<<CXX_COMPILER_ID:MSVC>:/source-charset:utf-8>")
add_compile_options("< <<<C_COMPILER_ID:MSVC>:/source-charset:utf-8>")
# add_compile_options(" /utf-8 ")

set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)

