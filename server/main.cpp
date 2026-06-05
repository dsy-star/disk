#include <QCoreApplication>
#include "Kernel/kernel.h"
int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    //IKernel* pKernel = new Kernel;
    if(Kernel::GetKernel()->open()){
        cout<<"server is running"<<endl;
    }

    return a.exec();
}
