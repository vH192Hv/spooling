#include <windows.h>    // 包含Windows API函数的头文件，提供共享内存和同步对象的功能
#include <iostream>     // 包含标准输入输出流，用于控制台输出
#include <fstream>      // 包含文件流操作，用于读取文件内容
#include <string>       // 包含字符串类，用于存储文件内容
// 定义程序中使用的常量
#define MAX_FILES 10            // 定义循环队列的最大容量为10
#define FILE_NAME_LENGTH 256    // 定义每个文件名的最大长度为256字符
// 定义用于进程间通信的循环队列结构体
typedef struct {
   char files[MAX_FILES][FILE_NAME_LENGTH];  // 二维字符数组，用于存储文件名
                                            // MAX_FILES=10表示最多存10个文件
                                            // FILE_NAME_LENGTH=256表示每个文件名最长256字符
   
   int front;    // 队列的前端（读取位置）指针
                 // 指示下一个要被读取的文件名的位置
   
   int rear;     // 队列的后端（写入位置）指针
                 // 指示下一个文件名应该被写入的位置
   
   HANDLE mutex; // 互斥锁句柄
                 // 用于确保同一时间只有一个进程可以访问队列
   
   HANDLE empty; // 空位信号量句柄
                 // 用于跟踪队列中的空位数量
                 // 初始值为MAX_FILES，每写入一个减1，每读出一个加1
   
   HANDLE full;  // 满位信号量句柄
                 // 用于跟踪队列中已使用的位置数量
                 // 初始值为0，每写入一个加1，每读出一个减1
}CircularQueue;
int main(int argc, char* argv[]) {


    // 声明程序使用的关键句柄和指针
    HANDLE lhShareMemory;      // 共享内存的句柄
    CircularQueue* queue;       // 指向共享内存中循环队列的指针
    // 打开已存在的共享内存对象
    lhShareMemory = OpenFileMapping(
        FILE_MAP_ALL_ACCESS,    // 申请所有访问权限
        FALSE,                  // 不继承句柄
        "mySharedMemory"        // 要打开的共享内存的名称
    );
    // 检查共享内存是否打开成功
    if (lhShareMemory == NULL) {
        std::cout << "Open shared memory unsuccessfully!" << std::endl;
        return 0;
    }
    // 将共享内存映射到当前进程的地址空间
    queue = (CircularQueue*)MapViewOfFile(
        lhShareMemory,         // 共享内存句柄
        FILE_MAP_ALL_ACCESS,   // 申请所有访问权限
        0, 0,                  // 映射起始位置为0
        sizeof(CircularQueue)  // 映射大小为循环队列结构体的大小
    );
    // 检查内存映射是否成功
    if (queue == NULL) {
        std::cout << "Map view of file failed! Error code: " << GetLastError() << std::endl;
        CloseHandle(lhShareMemory);
        return 0;
    }
    // 循环读取5个文件名并处理
    while(1) {
    	// 检查队列指针有效性
		if (queue->front < 0 || queue->front >= MAX_FILES || queue->rear < 0 || queue->rear >= MAX_FILES) {
		    std::cout << "Invalid queue pointers. Front: " << queue->front << ", Rear: " << queue->rear << std::endl;
		    // 可以根据实际情况进行错误处理，如返回错误码或尝试重新初始化队列指针
		    return 1;
		}

    	// 等待获取互斥锁，确保独占访问
        //WaitForSingleObject(queue->mutex, INFINITE);
        // 等待队列中有数据可读
        WaitForSingleObject(queue->full, INFINITE);
        // 等待获取互斥锁，确保独占访问
        WaitForSingleObject(queue->mutex, INFINITE);
        // 读取文件名并更新读指针
        char file_name[FILE_NAME_LENGTH];
        //std::cout<<queue->files[queue->front]<<std::endl;
        strcpy(file_name, queue->files[queue->front]);
        queue->front = (queue->front +1) % MAX_FILES;  // 循环更新读指针
        // 释放互斥锁，允许其他进程访问
        ReleaseMutex(queue->mutex);
        // 增加空位信号量，表示释放了一个位置
        ReleaseSemaphore(queue->empty, 1, NULL);
        // 读取并显示文件内容
        
        std::ifstream file(file_name);
        std::string line;
        
        std::cout << "Printing from " << file_name << ":" << std::endl;
        while (std::getline(file, line)) {
            std::cout << line << std::endl;
        }
        file.close();
        Sleep(1000);  // 暂停1秒，模拟读取操作的耗时
    }
    getchar();

    // 清理资源
    UnmapViewOfFile(queue);
    CloseHandle(lhShareMemory);
    return 0;
}
