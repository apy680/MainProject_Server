#include "apy_MySql.h"

//构造函数，第一个参数是数据库名，需要填写，其他参数有默认值
apy_MySql::apy_MySql()
{
}

apy_MySql::~apy_MySql() //析构时指针变量会销毁，但是指针指向的内容不会销毁，必须delete
{
    delete driver;
    delete con;
    delete stmt;
    delete pstmt;
    delete res;
}

//连接MySQL，进入数据库
bool apy_MySql::Connect_to_MySQL(sql::SQLString Catalog, sql::SQLString Hostname, 
    sql::SQLString Username, sql::SQLString Password)  //注意参数默认值都写在声明处
{    
    try {
        driver = sql::mysql::get_mysql_driver_instance();
        con = driver->connect(Hostname, Username, Password); //连接MySql
        con->setSchema(Catalog);  // 选择数据库
        stmt = con->createStatement(); //创建一个SQL语句执行对象stmt
        return true;
    }
    catch(sql::SQLException &e){
        std::cerr<<"连接Myql失败"<<std::endl;
        return false;
    }
}

bool apy_MySql::Table_Create(sql::SQLString SQLText) //创建表
{
    try{
        stmt->execute(SQLText);
        return true;
    }
    catch (sql::SQLException &e) {  //捕获到异常
        std::cerr << "创建表失败，错误信息: " << e.what() << std::endl;
        return false; // 执行失败
    }

}

int apy_MySql::Tabel_In_De_Up(sql::SQLString SQLText) //增删改表
{
    try{
        std::cout<< std::string(SQLText)<<std::endl;
        int num= stmt->executeUpdate(SQLText);   //返回被影响的行数
        return num;
    }
    catch (sql::SQLException &e){
        std::cerr << "对表进行增删改失败，错误信息："<< e.what() <<std::endl; 
        if(e.getErrorCode() == 1062 && std::string(e.getSQLState()) == "23000") //违反唯一约束
        {
            return -2;
        }
        return -1;
    }
}

sql::ResultSet* apy_MySql::Tabel_Selete(sql::SQLString SQLText) //查表
{
    try{
        sql::ResultSet* r = stmt->executeQuery(SQLText);
        return r;
    }
    catch(sql::SQLException &e){
        std::cerr << "查表失败，错误信息："<< e.what() <<std::endl; 
        return NULL;
    } 
}