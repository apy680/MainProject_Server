#ifndef __APY_MYSQL_H
#define __APY_MYSQL_H

#include <mysql_driver.h>
#include <mysql_connection.h>
#include <cppconn/driver.h>
#include <cppconn/statement.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <iostream>
#include <iomanip>

class apy_MySql
{
private:

    sql::mysql::MySQL_Driver *driver;
    sql::Connection *con;
    sql::Statement *stmt;
    sql::PreparedStatement *pstmt;
    sql::ResultSet *res;

public:
    apy_MySql();
    ~apy_MySql();

    //Connect_to_MySQL：连接MySQL，进入数据库
    bool Connect_to_MySQL(sql::SQLString Catalog, sql::SQLString Hostname="tcp://127.0.0.1:3306", 
    sql::SQLString Username="root", sql::SQLString Password="123698745An!");  //连接MySQL，进入一个数据库。成功返回ture，失败返回false
    //后面是表操作
    bool Table_Create(sql::SQLString SQLText); //创建表。成功返回ture，失败返回false
    int Tabel_In_De_Up(sql::SQLString SQLText); //增删改表。成功返回被影响的行数，失败返回-1
    sql::ResultSet* Tabel_Selete(sql::SQLString SQLText); //查表。成功返回内容，失败返回NULL

};

#endif
