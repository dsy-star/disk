#include "kernel.h"
Kernel* Kernel::m_pKernel = new Kernel;
Kernel::Kernel()
{
    m_pNet = new TCPNet;
    m_pSql = new CMysql;
    strcpy(m_szSystemPath,"E:/Files/Study/Qt/Project/FILe/");
}

Kernel::~Kernel()
{
    delete m_pNet;
    m_pNet = NULL;

    delete m_pSql;
    m_pSql = NULL;
}

Kernel *Kernel::GetKernel()
{
    return m_pKernel;
}

bool Kernel::open()
{
    if(!m_pNet->InitNetWork()){
        qDebug()<<"net error";
        return false;
    }
    if(!m_pSql->ConnectMySql("127.0.0.1","root","123456","3-22disk")){
        qDebug()<<"mysql error";
        return false;
    }
    return true;
}

void Kernel::close()
{
    m_pNet->UnitNetWork();
    m_pSql->DisConnect();
}

void Kernel::dealData(SOCKET sockettWaiter, const char *szbuf)
{
    switch(*szbuf){
    case _default_protocol_register_rq:
        //客户端产生的是注册请求
        RegisterRq(sockettWaiter, szbuf);
        break;
    case _default_protocol_login_rq:
        LoginRq(sockettWaiter, szbuf);
        break;
    case _default_protocol_getfilelist_rq:
        GetFileListRq(sockettWaiter,szbuf);
        break;
    case _default_protocol_uploadfileinfo_rq:
        UploadFileInfoRq(sockettWaiter,szbuf);
        break;
    case _default_protocol_uploadfilecontent_rq:
        UploadFileContentRq(sockettWaiter,szbuf);
        break;
    case _default_protocol_selectfile_rq:
        SelectFileRq(sockettWaiter,szbuf);
        break;
    case _default_protocol_deletefile_rq:
        DeleteFileRq(sockettWaiter,szbuf);
        break;
    case _default_protocol_sharelink_rq:
        SharedLinkRq(sockettWaiter,szbuf);
        break;
    case _default_protocol_getlink_rq:
        GetLinkRq(sockettWaiter,szbuf);
        break;
    case _default_protocol_downloadfileinfo_rq:
        DownloadFileRq(sockettWaiter,szbuf);
        break;
    }
}

void Kernel::RegisterRq(SOCKET sockettWaiter, const char *szbuf)
{
    //解析请求包中用户名与密码，手机号
    //写到数据库中。
        //成功与失败 通过注册回复包，返还给客户端
    STRU_REGISTER_RQ* srr = (STRU_REGISTER_RQ*)szbuf;
    STRU_REGISTER_RS srs;

    srs.szResult = _register_res_failed;
    //srs.m_nType = _default_protocol_register_rs;

    list<string> lsStr;

    char szsql[SQLLEN];
    char FilePath[FILE_PATH];

    sprintf(szsql,"insert into user(u_name,u_password,u_tel) values('%s','%s',%lld)",
            srr->szName,srr->szPassword,srr->szTel);
    if(m_pSql->UpdateMysql(szsql)){
        //注册成功
        srs.szResult = _register_res_success;
        //获取用户ID 为当前用户创建文件夹
        sprintf(szsql,"select u_id from user where u_name = '%s' and u_password = '%s'",
                srr->szName,srr->szPassword);
        m_pSql->SelectMysql(szsql,1,lsStr);
        if(lsStr.size()>0){
            string UserId = lsStr.front();
            lsStr.pop_front();

            sprintf(FilePath,"%s%s",m_szSystemPath,UserId.c_str());
            CreateDirectoryA(FilePath,0);
        }
    }
    m_pNet->sendData(sockettWaiter,(char*)&srs,sizeof(srs));
}



void Kernel::LoginRq(SOCKET sockettWaiter, const char *szbuf)
{
    //根据用户名查询密码，三种
    STRU_LOGIN_RQ* slr = (STRU_LOGIN_RQ*)szbuf;
    STRU_LOGIN_RS sls;
    sls.szResult = _login_res_noexist;
    char szsql[SQLLEN] = {0};
    list<string> lsStr;
    sprintf(szsql,"select u_id,u_password from user where u_name = '%s'",slr->szName);
    m_pSql->SelectMysql(szsql,2,lsStr);
    if(lsStr.size() > 0){
        //证明用户是存在的
        //密码比较

        string UserId = lsStr.front();
        lsStr.pop_front();

        string passWord = lsStr.front();
        lsStr.pop_front();
        sls.szResult = _login_res_failed;
        if(strcmp(passWord.c_str(),slr->szPassword) == 0){
            //用户存在且密码正确
            sls.szResult = _login_res_success;
            sls.szUserId = _atoi64(UserId.c_str());
        }
    }
    m_pNet->sendData(sockettWaiter,(char*)&sls,sizeof(sls));
}

void Kernel::GetFileListRq(SOCKET sockettWaiter, const char *szbuf)
{
    STRU_GETFILELIST_RQ* sgr = (STRU_GETFILELIST_RQ*)szbuf;
    STRU_GETFILELIST_RS sgrs;
    char szsql[SQLLEN] = {0};
    int index = 0;
    list<string> lsStr;
    //看是哪个人获取文件信息
    sprintf(szsql,"select f_name,f_size,f_uploadtime from ufile where u_id = %lld",sgr->szUserId);
    //数据库查询此人上传过的文件
    m_pSql->SelectMysql(szsql,3,lsStr);
    //封装进GetFileListRS结构体中
    while(lsStr.size()>0){
        string fileName = lsStr.front();
        lsStr.pop_front();

        string fileSize = lsStr.front();
        lsStr.pop_front();

        string fileTime = lsStr.front();
        lsStr.pop_front();

        strcpy(sgrs.arrFileInfo[index].szFileName, fileName.c_str());
        strcpy(sgrs.arrFileInfo[index].szFileUploadTime, fileTime.c_str());
        sgrs.arrFileInfo[index].szFileSize = atoll(fileSize.c_str());
        index++;
        if(index == FILE_NUM || lsStr.size() == 0){
            sgrs.szFileNum = index;
            //返还给客户端
            m_pNet->sendData(sockettWaiter,(char*)&sgrs,sizeof(sgrs));
            ZeroMemory(sgrs.arrFileInfo,sizeof(sgrs.arrFileInfo));//内存清空
            index = 0;
        }
    }
    //返还给客户端
}

void Kernel::UploadFileInfoRq(SOCKET sockettWaiter, const char *szbuf)
{
    //1、校验数据库中是否有文件
    STRU_UPLOADFILEINFO_RQ* sur = (STRU_UPLOADFILEINFO_RQ*)szbuf;
    char szsql[SQLLEN] = {0};
    list<string> lsStr;
    STRU_UPLOADFILEINFO_RS surs;
    surs.m_Pos = 0;
    strcpy(surs.szFileMD5,sur->szFileMD5);
    sprintf(szsql,"select u_id, f_id from ufile where f_MD5 = '%s'",sur->szFileMD5);
    m_pSql->SelectMysql(szsql,2,lsStr);
    bool flag = false;
    string FileId;
    auto ite = lsStr.begin();
    while(ite != lsStr.end()){
        string UserId = *ite;
        long long Uid = atoll(UserId.c_str());
        ite++;
        FileId = *ite;
        ite++;
        if(Uid == sur->UserId){
            flag = true;
            //①、自己传的 重复上传
            surs.m_Result = _uploadfileinfo_repeat;
            surs.fileId = atoll(FileId.c_str());
            //链表
            auto fileite = m_lstFileInfo.begin();
            while(fileite!= m_lstFileInfo.end()){
                if((*fileite)->fileId == atoll(FileId.c_str()) && sur->UserId == (*fileite)->userId){
                    //断点续传
                    surs.m_Pos = (*fileite)->pos;
                    surs.m_Result = _uploadfileinfo_continue;
                    break;
                }
                fileite++;
            }
        }
    }
    if(lsStr.size()>0 && flag == false){
        surs.m_Result = _uploadfileinfo_flashtrans;
        //②、别人传的 基于引用计数实现的 秒传 计数+1
        sprintf(szsql,"update file set f_count = f_count+1 where f_id = %lld",atoll(FileId.c_str()));
        m_pSql->UpdateMysql(szsql);

        //修改映射
        sprintf(szsql,"insert into user_file(u_id,f_id,time) values(%lld,%lld,'%s')",
                sur->UserId,atoll(FileId.c_str()),sur->szFileUploadTime);
        m_pSql->UpdateMysql(szsql);

    }
    if(lsStr.size() == 0){
        surs.m_Result = _uploadfileinfo_normal;
        //3、如果文件不存在 正常传输 记录文件信息到数据库，映射表做映射
        //记录到数据库中
        char szFilePath[FILE_PATH] = {0};
        sprintf(szFilePath,"%s%lld/%s",m_szSystemPath,sur->UserId,sur->szFileName);
        sprintf(szsql,"insert into file(f_name,f_uploadtime,f_path,f_md5,f_size) values('%s','%s','%s','%s',%lld)",
            sur->szFileName,sur->szFileUploadTime,szFilePath,sur->szFileMD5,sur->szfileSize);
        m_pSql->UpdateMysql(szsql);

        //查找f_id
        sprintf(szsql,"select f_id from file where f_md5 = '%s'",sur->szFileMD5);
        m_pSql->SelectMysql(szsql,1,lsStr);
        if(lsStr.size()>0){
            string FileId = lsStr.front();
            lsStr.pop_front();
            surs.fileId = atoll(FileId.c_str());
            //修改映射
            sprintf(szsql,"insert into user_file(u_id,f_id,time) values(%lld,%lld,'%s')",
                    sur->UserId,atoll(FileId.c_str()),sur->szFileUploadTime);
            m_pSql->UpdateMysql(szsql);
        }
        FILE* pFile = fopen(szFilePath,"ab");
        //记录文件指针，文件ID,userid,filesize,pos
        fileinfo *p = new fileinfo;
        p->userId = sur->UserId;
        p->fileId = surs.fileId;
        p->fileSize = sur->szfileSize;
        p->pos = 0;
        p->pFile = pFile;

        m_lstFileInfo.push_back(p);
    }
    //4、发送回复
    m_pNet->sendData(sockettWaiter,(char*)&surs,sizeof(surs));
}

void Kernel::UploadFileContentRq(SOCKET sockettWaiter, const char *szbuf)
{
    //接收到的某一个文件的内容
    STRU_UPLOADFILECONTENT_RQ* psus = (STRU_UPLOADFILECONTENT_RQ*)szbuf;
    //接收到的 某一个文件的内容怎么能找到这个文件？
    //遍历链表找到文件
    fileinfo* p = NULL;
    auto ite = m_lstFileInfo.begin();
    while(ite!= m_lstFileInfo.end()){
        if((*ite)->fileId == psus->FileId && (*ite)->userId == psus->UserId){
            //找到了当前文件内容的归属
            p = *ite;
            break;
        }
        ite++;
        //根据文件指针写入内容

    }
    size_t WriteNum = fwrite(psus->m_FIleContent,sizeof(char),psus->m_FileNum,p->pFile);
    if(WriteNum > 0){
        p->pos += WriteNum;
        if(p->pos == p->fileSize){
            //当前文件的内容书写完毕
            fclose(p->pFile);
            delete p;
            m_lstFileInfo.erase(ite);
        }
    }
}

void Kernel::SelectFileRq(SOCKET sockettWaiter, const char *szbuf)
{
    STRU_SELECTFILE_RQ* ssr = (STRU_SELECTFILE_RQ*)szbuf;
    STRU_SELECTFILE_RS sss;
    char szsql[SQLLEN] = {0};
    int index = 0;
    list<string> lsStr;
    //看是哪个人获取文件信息
    sprintf(szsql,"select f_name,f_size,f_uploadtime from ufile where u_id = %lld and f_name like '%%%s%%'",ssr->userid, ssr->m_KeyWord);
    //数据库查询此人上传过的文件
    m_pSql->SelectMysql(szsql,3,lsStr);
    //封装进GetFileListRS结构体中
    while(lsStr.size()>0){
        string fileName = lsStr.front();
        lsStr.pop_front();

        string fileSize = lsStr.front();
        lsStr.pop_front();

        string fileTime = lsStr.front();
        lsStr.pop_front();

        strcpy(sss.arrFileInfo[index].szFileName, fileName.c_str());
        strcpy(sss.arrFileInfo[index].szFileUploadTime, fileTime.c_str());
        sss.arrFileInfo[index].szFileSize = atoll(fileSize.c_str());
        index++;
        if(index == FILE_NUM || lsStr.size() == 0){
            sss.szFileNum = index;
            //返还给客户端
            m_pNet->sendData(sockettWaiter,(char*)&sss,sizeof(sss));
            ZeroMemory(sss.arrFileInfo,sizeof(sss.arrFileInfo));//内存清空
            index = 0;
        }
    }
    //返还给客户端
}

void Kernel::DeleteFileRq(SOCKET sockettWaiter, const char *szbuf)
{
    //从数据库找到这个文件信息  文件引用计数  >1  修改引用计数值  =1  删除文件信息  删除文件本身
    //删除文件信息?
    STRU_DELETEFILE_RQ* sdr = (STRU_DELETEFILE_RQ*)szbuf;
    char szsql[SQLLEN] = {0};
    list<string> lsStr;

    //看是哪个人获取文件信息
    sprintf(szsql,"select f_count, f_id, f_path from ufile where u_id = %lld and f_name = '%s'",sdr->UserId, sdr->szFileName);
    //数据库查询此人上传过的文件
    m_pSql->SelectMysql(szsql,3,lsStr);
    if(lsStr.size() > 0){
        string f_count = lsStr.front();
        lsStr.pop_front();
        string f_id = lsStr.front();
        lsStr.pop_front();
        string f_path = lsStr.front();
        lsStr.pop_front();

        long long fcount  = atoll(f_count.c_str());
        long long fid = atoll(f_id.c_str());
        //文件引用计数  >1
        if(fcount > 1){
            //修改引用计数值
            sprintf(szsql,"update file set f_count = f_count -1 where f_id = %lld",fid);
            m_pSql->UpdateMysql(szsql);
        }else {     //文件引用计数 =1
            //删除文件信息
            sprintf(szsql,"delete from file where f_id = %lld",fid);
            m_pSql->UpdateMysql(szsql);
            //删除文件本身
            DeleteFileA(f_path.c_str());
        }
        //修改映射
        sprintf(szsql,"delete from user_file where u_id = %lld and f_id = %lld",sdr->UserId,fid);
        m_pSql->UpdateMysql(szsql);
    }




}

void Kernel::SharedLinkRq(SOCKET socketWaiter, const char *szbuf)
{
    STRU_SHARELINK_RQ* pssr = (STRU_SHARELINK_RQ*)szbuf;
    STRU_SHARELINK_RS sss;
    char szsql[SQLLEN] = {0};
    list<string> lsStr;
    strcpy(sss.szFileName,pssr->szFileName) ;
    srand(time(NULL));
    //先生成4位随机码
    char szCode[MAX_SIZE];
    char c;
    for(int i=0;i<4;i++){
        int num = rand()%36;   //θ-9数字10-35 字母
        if(num < 10)
            c = num + '0';
        else
            c = num - 10 + 'A';
        szCode[i] = c;
    }
    strcpy(sss.szCode,szCode) ;
    //user_shared表中插入数据
    sprintf(szsql,"select f_id from ufile where u_id = %lld and f_name = '%s'; ",pssr->userId,pssr->szFileName);
    m_pSql->SelectMysql(szsql,1,lsStr);
    if(lsStr.size() > 0){
        string fileId = lsStr.front();
        lsStr.pop_front();
        sprintf(szsql ,"insert into user_shared(uid,fid,code) values(%lld,%lld,'%s');",pssr->userId,atoll(fileId.c_str()),szCode);
            m_pSql->UpdateMysql(szsql);
        if(m_pSql->UpdateMysql(szsql)){
                strcpy(sss.szCode,szCode);
        }else{
            sprintf(szsql,"select code from user_shared where uid = %lld and fid = %lld; ",pssr->userId,atoll(fileId.c_str()));
            m_pSql->SelectMysql(szsql,1,lsStr);
            string code = lsStr.front();
            lsStr.pop_front();
            strcpy(sss.szCode,code.c_str());
        }
    }
    //返还给客户端一个回复
    m_pNet->sendData(socketWaiter,(char*)&sss,sizeof(sss));

}

void Kernel::GetLinkRq(SOCKET socketWaiter, const char *szbuf)
{
    STRU_GETLINK_RQ* sgr = (STRU_GETLINK_RQ*)szbuf;
    STRU_GETLINK_RS sgs;
    //code码值查询数据
    char szsql[SQLLEN] = {0};
    list<string>lsStr;
    sprintf(szsql,"select uid,fid from user_shared where code - '%s'",sgr->szCode);
    m_pSql->SelectMysql(szsql,2,lsStr);
    if(lsStr.size() > 0){
        //判断uid
        string Uid = lsStr.front();
        lsStr.pop_front();
        string Fid = lsStr.front();
        lsStr.pop_front();
        if(stoll(Uid.c_str()) == sgr->userId){
            sgs.szResult = _getlink_failed;
        }else{
            sgs.szResult = _getlink_success;
            //查询文件信息
            sprintf(szsql,"select f_name,f_size from ufile where f_id = %lld;",atoll(Fid.c_str()));
            m_pSql->SelectMysql(szsql,2,lsStr);
            if(lsStr.size()>0){
                strcpy(sgs.szFileName,lsStr.front().c_str());
                lsStr.pop_front();

                sgs.szFilesize = atoll(lsStr.front().c_str());
                lsStr.pop_front();

                strcpy(sgs.szFileUploadTime,sgr->szFileUploadTime);

            }
            //修改文件的引用计数。向用户与文件映射表插入一条数据
            sprintf(szsql,"insert into user_file(f_id,u_id,time) values(%lld,%lld,'%s');",atoll(Fid.c_str()),sgr->userId,sgr->szFileUploadTime);
            if(m_pSql->UpdateMysql(szsql)){
                sprintf(szsql,"update file set f_count = f_count + 1 where f_id = %lld",atoll(Fid.c_str()));
                m_pSql->UpdateMysql(szsql);
            }
        }
    }
    //返还给客户端
    m_pNet->sendData(socketWaiter,(char*)&sgs,sizeof(sgs));
}

void Kernel::DownloadFileRq(SOCKET socketWaiter, const char *szbuf)
{
    STRU_DOWNLOADFILE_RQ* psdr = (STRU_DOWNLOADFILE_RQ*)szbuf;
    STRU_DOWNLOADFILE_RS sdrs;
    list<string> lsStr;
    //根据psdr中的文件明与用户id去视图中查找指定文件的存储路径
    char szsql[SQLLEN] = {0};
    sprintf(szsql,"select f_path from ufile where u_id = %lld and f_name = '%s';",psdr->userId,psdr->szFileName);
    m_pSql->SelectMysql(szsql,1,lsStr);
    if(lsStr.size() > 0){
        //向客户端返还文件内容
        string filePath = lsStr.front();
        lsStr.pop_front();

        FILE* pFile = fopen(filePath.c_str(),"rb");
        int num;
        while((num = fread(sdrs.m_FileContent,1,ONE_PAGE,pFile)) > 0){
            sdrs.m_fileNum = num;
            m_pNet->sendData(socketWaiter,(char*)&sdrs,sizeof(sdrs));
        }
        fclose(pFile);
    }
}
