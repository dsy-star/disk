#include "cmysql.h"

CMysql::CMysql() {
    mysql = mysql_init(nullptr);
    result = nullptr;
    connected = false;
    if(mysql == nullptr) return;
    //解决中文乱码 设置字符集
    mysql_set_character_set(mysql,"utf8");
}

CMysql::~CMysql()
{
    DisConnect();
    if(result != nullptr){
        mysql_free_result(result);
        result = nullptr;
    }
}

bool CMysql::ConnectMySql(const char* ip,const char* user,const char* password,const char* db)
{
    /*
        mysql_real_connect()
        参数
        MYSQL* mysql变量
        const char* host 服务器地址
        const char* user 用户
        const char* password 密码
        const char* db 数据库
        unsigned int port 端口号
        0
        NULL
        0
    */
    if(mysql == nullptr || NULL == mysql_real_connect(mysql,ip,user,password,db,0,NULL,0))
        return false;
    connected = true;
    return true;
}

void CMysql::DisConnect()
{
    if(mysql != nullptr){
        mysql_close(mysql);
        mysql = nullptr;
    }
    connected = false;
}

bool CMysql::SelectMysql(const char* sql,int nColumn,std::list<std::string>& lst)
{
    /*
        mysql_query()
        MYSQL* mysql 对象
        const char* query 需要执行的SQL语句
    */
    if(mysql == nullptr || mysql_query(mysql,sql)){
        std::cerr<<"mysql query failed: "<<(mysql ? mysql_error(mysql) : "not connected")<<std::endl;
        return false;
    }
    /*
        MYSQL_RES* mysql_store_result(MYSQL*)   获取查询到的结果 存储到一个MYSQL_RES 对象中
        返回值 取到的表格
        MYSQL_RES 对象就代表查到的表格
    */
    result = mysql_store_result(mysql);
    if(result==NULL){
        std::cerr<<"mysql result failed: "<<mysql_error(mysql)<<std::endl;
        return false;
    }else{
        while((row = mysql_fetch_row(result))!=NULL){
            for(int i=0;i<nColumn;i++){
                lst.push_back(row[i] == nullptr ? "null" : row[i]);
            }
        }
        mysql_free_result(result);
        result = nullptr;
    }
    return true;
}

bool CMysql::UpdateMysql(const char* sql)
{
    if(sql == NULL || mysql == nullptr)
        return false;
    if(mysql_query(mysql,sql)){
        std::cerr<<"mysql update failed: "<<mysql_error(mysql)<<std::endl;
        return false;
    }
    return true;
}
