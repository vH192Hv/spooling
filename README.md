# SPOOLing

#### 介绍
本次课程设计旨在模拟实现一个简单的文件打印服务系统，通过运用进程间通信和同步机制，实现多个用户进程向打印守护进程提交文件打印请求，打印守护进程依次读取并打印文件内容。此系统主要运用了共享内存和信号量等技术，模拟实现类似 SPOOLing 的功能，提高文件打印服务的效率和可靠性。

#### 软件架构
软件架构说明
![alt text](image.png)

#### 模块功能
1.	共享内存与循环队列定义（在多个源文件中使用）
在User.cpp、PrintDeamon.cpp和ProcessManager.cpp中均包含以下定义：
```c++
    #include <windows.h>
    #include <iostream>
    // 定义程序中使用的常量
    #define MAX_FILES 10           // 定义循环队列的最大容量为10
    #define FILE_NAME_LENGTH 256    // 定义每个文件名的最大长度为256字符
    // 定义用于进程间通信的循环队列结构体
    typedef struct {
        char files[MAX_FILES][FILE_NAME_LENGTH];  // 二维字符数组，用于存储文件名
        int front;    // 队列的前端（读取位置）指针
        int rear;     // 队列的后端（写入位置）指针
        HANDLE mutex; // 互斥锁句柄
        HANDLE empty; // 空位信号量句柄
        HANDLE full;  // 满位信号量句柄
    }CircularQueue;
```
2.	用户进程模块（User.cpp）
功能：用户进程负责创建文件并将文件名写入共享内存的循环队列中，模拟用户提交文件打印请求。

3.	打印守护进程模块（PrintDeamon.cpp）
功能：打印守护进程从共享内存的循环队列中读取文件名，然后读取并打印文件内容，模拟文件打印服务。


4.	进程管理模块（ProcessManager.cpp）
功能：负责创建共享内存、初始化循环队列和相关同步对象（互斥锁和信号量），并创建用户进程和打印守护进程。


#### 使用说明
1.	运行进程管理程序（ProcessManager.exe）
进程管理程序首先创建共享内存区域，并初始化循环队列的指针和相关同步对象（互斥锁和信号量）。
然后创建两个用户进程（User.exe），并传递不同的进程 ID 作为参数。

2.	用户进程操作
每个用户进程在运行时，会根据进程 ID 创建 5 个带有进程 ID 标识的文件，例如 “process0_file0.txt”、“process0_file1.txt” 等。
用户进程将文件名写入共享内存的循环队列中，在写入过程中，会先等待队列中有空位（通过WaitForSingleObject(queue->empty, INFINITE)），获取互斥锁（WaitForSingleObject(queue->mutex, INFINITE)），写入文件名后更新写指针，释放互斥锁（ReleaseMutex(queue->mutex)），并增加满位信号量（ReleaseSemaphore(queue->full, 1, NULL)）。
可以在控制台看到用户进程输出创建文件的提示信息 
 
3.	打印守护进程操作
打印守护进程（PrintDeamon.exe）启动后，不断从共享内存的循环队列中读取文件名。
它首先等待队列中有数据可读（WaitForSingleObject(queue->full, INFINITE)），获取互斥锁，读取文件名并更新读指针，释放互斥锁，增加空位信号量。然后根据文件名打开文件，读取并打印文件内容到控制台，见图 3 打印守护进程运行结果。可以观察到打印守护进程依次读取并打印用户进程创建的文件内容，并且每个文件的打印之间会暂停 1 秒（Sleep(1000)），模拟打印操作的耗时。

```mermaid
    sequenceDiagram
    participant PM as ProcessManager.exe
    participant U1 as User.exe (ID: 0)
    participant U2 as User.exe (ID: 1)
    participant PD as PrintDeamon.exe
    participant SM as 共享内存循环队列

    Note over PM: 初始化共享内存和同步对象
    PM->>U1: 创建，传递 ID 0
    PM->>U2: 创建，传递 ID 1

    loop 创建 5 个文件
        U1->>U1: 创建 process0_fileX.txt
        U1->>U1: 输出创建文件提示
        U1->>SM: 等待空位
        U1->>SM: 获取互斥锁
        U1->>SM: 写入文件名
        U1->>SM: 更新写指针
        U1->>SM: 释放互斥锁
        U1->>SM: 增加满位信号量
    end

    loop 创建 5 个文件
        U2->>U2: 创建 process1_fileX.txt
        U2->>U2: 输出创建文件提示
        U2->>SM: 等待空位
        U2->>SM: 获取互斥锁
        U2->>SM: 写入文件名
        U2->>SM: 更新写指针
        U2->>SM: 释放互斥锁
        U2->>SM: 增加满位信号量
    end

    loop 读取文件
        PD->>SM: 等待有数据
        PD->>SM: 获取互斥锁
        PD->>SM: 读取文件名
        PD->>SM: 更新读指针
        PD->>SM: 释放互斥锁
        PD->>SM: 增加空位信号量
        PD->>PD: 打开文件
        PD->>PD: 读取文件内容
        PD->>PD: 打印文件内容
        PD->>PD: Sleep(1000)
    end    
```
#### 参与贡献

1.  Fork 本仓库
2.  新建 Feat_xxx 分支
3.  提交代码
4.  新建 Pull Request


#### 特技

1.  使用 Readme\_XXX.md 来支持不同的语言，例如 Readme\_en.md, Readme\_zh.md
2.  Gitee 官方博客 [blog.gitee.com](https://blog.gitee.com)
3.  你可以 [https://gitee.com/explore](https://gitee.com/explore) 这个地址来了解 Gitee 上的优秀开源项目
4.  [GVP](https://gitee.com/gvp) 全称是 Gitee 最有价值开源项目，是综合评定出的优秀开源项目
5.  Gitee 官方提供的使用手册 [https://gitee.com/help](https://gitee.com/help)
6.  Gitee 封面人物是一档用来展示 Gitee 会员风采的栏目 [https://gitee.com/gitee-stars/](https://gitee.com/gitee-stars/)
