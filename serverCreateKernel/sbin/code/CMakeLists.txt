include_directories(./include)
include_directories(./src/include)

link_directories(${PROJECT_SOURCE_DIR}/lib)


#服务器模块
set( MYSERVER 
    ./src/myServer/sbin_server_init.c)

set(MAINFILE main.c)
set(MAINNAME ser)

add_executable(${MAINNAME} ${MAINFILE} ${MYSERVER} )

target_link_libraries(${MAINNAME} /usr/local/psqlodbc/lib/psqlodbca.so)
target_link_libraries(${MAINNAME} -lpthread -lrt)

add_compile_options("< <<<CXX_COMPILER_ID:MSVC>:/source-charset:utf-8>")
add_compile_options("< <<<C_COMPILER_ID:MSVC>:/source-charset:utf-8>")
# add_compile_options(" /utf-8 ")

set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)