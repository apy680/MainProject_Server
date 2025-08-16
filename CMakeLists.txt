cmake_minimum_required(VERSION 3.10.0)
project(sdf VERSION 0.1.0 LANGUAGES C CXX)

###################

#add_executable(server_epoll server_epoll.cpp)
#target_link_libraries(server_epoll pthread)

# 数据库 
set(MYSQL_INCLUDE_DIRS "/usr/include/mysql")
set(MYSQL_LIBRARIES "/usr/lib/x86_64-linux-gnu/libmysqlcppconn.so")
add_executable(main  apy_MySql/apy_MySql.cpp  Server.cpp  main.cpp)
target_include_directories(main PRIVATE ${MYSQL_INCLUDE_DIRS})
target_link_libraries(main  PRIVATE pthread ${MYSQL_LIBRARIES})

###################

include(CTest)
enable_testing()

set(CPACK_PROJECT_NAME ${PROJECT_NAME})
set(CPACK_PROJECT_VERSION ${PROJECT_VERSION})
include(CPack)
