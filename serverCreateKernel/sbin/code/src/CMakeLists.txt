include_directories(../include)

link_directories(${PROJECT_SOURCE_DIR}/lib)


#服务器模块
set( MYSERVER 
    ./myServer/sbin_server_init)

set(MAINFILE main.c)
set(MAINNAME ser)

add_executable(${MAINNAME} ${MAINFILE} ${SRC_LISTS} ${CONNECTDB} ${MYOBJINFO} 
    ${COMMANDOBJ} ${DATAOBJ} ${MYSERVER} ${MYCLIENT})

target_link_libraries(${MAINNAME} /usr/local/psqlodbc/lib/psqlodbca.so)
target_link_libraries(${MAINNAME} -lpthread)

add_compile_options("< <<<CXX_COMPILER_ID:MSVC>:/source-charset:utf-8>")
add_compile_options("< <<<C_COMPILER_ID:MSVC>:/source-charset:utf-8>")
# add_compile_options(" /utf-8 ")

set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)