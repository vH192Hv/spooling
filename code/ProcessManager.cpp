#include <windows.h>
#include <iostream>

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

// 创建一个全局事件句柄名称
//const char* EVENT_NAME = "Global\\ReadCompleteEvent";

void CreateWriterProcess(int processId) {
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));


    // 修改命令行，传递事件名称
    char cmdLine[256];
    sprintf(cmdLine, "User.exe %d %s", processId);
    // 创建新的写入进程，移除 CREATE_NEW_CONSOLE 标志
    if (!CreateProcessA(NULL,    // 应用程序名称
        cmdLine,                 // 命令行参数
        NULL,                    // 进程安全属性
        NULL,                    // 线程安全属性
        FALSE,                   // 是否继承句柄
        CREATE_NEW_CONSOLE,      // 创建新控制台窗口
        NULL,                    // 环境变量
        NULL,                    // 当前目录
        &si,                     // 启动信息
        &pi)) {                  // 进程信息
        std::cout << "Failed to create process " << processId << std::endl;
        return;
    }
}

int main() {

	// 创建并初始化共享内存
    HANDLE lhShareMemory = CreateFileMapping(
        INVALID_HANDLE_VALUE,
        NULL,
        PAGE_READWRITE,
        0,
        sizeof(CircularQueue),
        "mySharedMemory"
    );

    if (lhShareMemory == NULL) {
        std::cout << "Failed to create shared memory" << std::endl;
        return 1;
    }

    // 映射共享内存
    CircularQueue* queue = (CircularQueue*)MapViewOfFile(
        lhShareMemory,
        FILE_MAP_ALL_ACCESS,
        0, 0,
        sizeof(CircularQueue)
    );

    if (queue == NULL) {
        std::cout << "Failed to map shared memory" << std::endl;
        CloseHandle(lhShareMemory);
        return 1;
    }
    
    // 初始化循环队列的指针
    queue->front = 0;          // 读指针初始化为0
    queue->rear = 0;   
	// 创建进程间同步所需的对象
    queue->mutex = CreateMutex(
        NULL,                  // 使用默认安全属性
        FALSE,                 // 初始状态为未占用
        "SharedQueueMutex"     // 互斥锁的唯一标识名
    );
    
    queue->empty = CreateSemaphore(
        NULL,                  // 使用默认安全属性
        MAX_FILES,            // 初始值为最大文件数
        MAX_FILES,            // 最大值为最大文件数
        "SharedQueueEmpty"     // 空位信号量的唯一标识名
    );
    
    queue->full = CreateSemaphore(
        NULL,                  // 使用默认安全属性
        0,                     // 初始值为0
        MAX_FILES,            // 最大值为最大文件数
        "SharedQueueFull"      // 满位信号量的唯一标识名
    );

    // 创建写进程
    for (int i = 0; i < 2; i++) {
        CreateWriterProcess(i);
        Sleep(500);
    }

    // 创建读进程
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));

    // 修改读进程命令行，传递事件名称
    char readerCmdLine[256];
    sprintf(readerCmdLine, "PrintDeamon.exe %s");
    
    if (!CreateProcessA(NULL, readerCmdLine, NULL, NULL, FALSE, 
        CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi)) {
        std::cout << "Failed to create reader process" << std::endl;
        return 1;
    }


    // 清理句柄
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return 0;
}
