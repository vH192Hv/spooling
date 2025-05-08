#include <windows.h>    // 包含Windows API函数的头文件，提供共享内存和同步对象的功能
#include <iostream>     // 包含标准输入输出流，用于控制台输出
#include <string.h>     // 包含字符串处理函数，用于文件名操作
#include <fstream>      // 包含文件流操作函数，用于文件写入

// 定义程序中使用的常量
#define MAX_FILES 10           // 定义循环队列的最大容量为10
#define FILE_NAME_LENGTH 256    // 定义每个文件名的最大长度为256字符

// 定义用于进程间通信的循环队列结构体
typedef struct {
    // 存储文件名的二维字符数组
    // 第一维表示最多存储的文件数量(10个)
    // 第二维表示每个文件名的最大长度(256字符)
    char files[MAX_FILES][FILE_NAME_LENGTH];  
    
    int front;    // 队列的读取位置指针
                  // 指向下一个要被读取的文件名位置
    
    int rear;     // 队列的写入位置指针
                  // 指向下一个可以写入文件名的位置
    
    HANDLE mutex; // 互斥锁句柄
                  // 保证同一时刻只有一个进程能访问共享内存
    
    HANDLE empty; // 空位信号量
                  // 记录队列中的空位数量
                  // 初值为MAX_FILES(10)，写入时减1，读取时加1
    
    HANDLE full;  // 满位信号量
                  // 记录队列中已使用的位置数量
                  // 初值为0，写入时加1，读取时减1
} CircularQueue;




int main(int argc, char* argv[]) {


    int processId = atoi(argv[1]);
    const char* eventName = argv[2];
    // 声明程序使用的关键句柄和指针
    HANDLE lhShareMemory;      // 共享内存的句柄
    CircularQueue* queue;       // 指向共享内存中循环队列的指针

    // 打开已存在的共享内存
    lhShareMemory = OpenFileMapping(
        FILE_MAP_ALL_ACCESS,
        FALSE,
        "mySharedMemory"
    );

    if (lhShareMemory == NULL) {
        std::cout << "Failed to open shared memory" << std::endl;
        return 1;
    }

    // 将共享内存映射到当前进程的地址空间
    queue = (CircularQueue*)MapViewOfFile(
        lhShareMemory,         // 共享内存句柄
        FILE_MAP_WRITE,        // 申请写入权限
        0, 0,                  // 映射起始位置为0
        sizeof(CircularQueue)  // 映射大小为循环队列结构体的大小
    );

        // 写指针初始化为0
    
		    // 创建进程间同步所需的对象
    queue->mutex = OpenMutex(
        MUTEX_ALL_ACCESS,                  // 使用默认安全属性
        TRUE,                 // 初始状态为未占用
        "SharedQueueMutex"     // 互斥锁的唯一标识名
    );
    
    queue->empty = OpenSemaphore(
        SEMAPHORE_ALL_ACCESS,                  // 使用默认安全属性
        TRUE,            // 初始值为最大文件数
                  // 最大值为最大文件数
        "SharedQueueEmpty"     // 空位信号量的唯一标识名
    );
    
    queue->full = OpenSemaphore(
         SEMAPHORE_ALL_ACCESS,                  // 使用默认安全属性
        TRUE,            // 初始值为最大文件数
                  // 最大值为最大文件数
        "SharedQueueFull"      // 满位信号量的唯一标识名
    );

    // 验证同步对象是否创建成功
    if (queue->mutex == NULL || queue->empty == NULL || queue->full == NULL) {
        std::cout << "Failed to create synchronization objects!" << std::endl;
        UnmapViewOfFile(queue);        // 解除内存映射
        CloseHandle(lhShareMemory);    // 关闭共享内存句柄
        return 0;
    }
    
    

    // 写入文件循环
    for (int i = 0; i < 5; i++) {
        char file_name[FILE_NAME_LENGTH];
        // 文件名加入进程ID标识
        snprintf(file_name, FILE_NAME_LENGTH, "process%d_file%d.txt", processId, i);

        // 创建并写入文件内容
        std::ofstream outFile(file_name);
        outFile << "This is process " << processId << " writing file " << i << std::endl;
        outFile.close();
        queue->mutex=0;

        // 等待队列中有空位可写
        WaitForSingleObject(queue->empty, INFINITE);
        // 等待获取互斥锁，确保独占访问
        WaitForSingleObject(queue->mutex, INFINITE);
		if(!file_name) continue;
		
        // 将文件名写入队列并更新写指针
        strcpy(queue->files[queue->rear], file_name);
        //std::cout<<queue->rear<<std::endl;
        
        queue->rear = (queue->rear+1) % MAX_FILES;  // 循环更新写指针
		
        // 释放互斥锁，允许其他进程访问
        ReleaseMutex(queue->mutex);
        // 增加满位信号量，表示新增了一个文件名
        ReleaseSemaphore(queue->full, 1, NULL);

        // 输出提示信息
        std::cout << "Process " << processId << " created file: " << file_name << std::endl;
        Sleep(1000);  // 暂停1秒，模拟写入操作的耗时
    }


    // 清理资源
    UnmapViewOfFile(queue);
    CloseHandle(lhShareMemory);
    return 0;
}

