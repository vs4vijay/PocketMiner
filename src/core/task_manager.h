/*
 * PocketMiner - Task Manager
 * Centralized FreeRTOS task management with priorities and core assignment
 * 
 * Features:
 * - Automatic task creation and deletion
 * - Priority-based scheduling
 * - Core pinning for performance
 * - Stack usage monitoring
 * - Task lifecycle management
 */

#ifndef TASK_MANAGER_H
#define TASK_MANAGER_H

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_task_wdt.h>
#include <vector>

// Basic type definitions for compatibility
#ifndef uint8_t
#define uint8_t unsigned char
#endif
#ifndef uint16_t
#define uint16_t unsigned short
#endif
#ifndef uint32_t
#define uint32_t unsigned int
#endif
#ifndef uint64_t
#define uint64_t unsigned long long
#endif

// Task priorities (FreeRTOS: 0=lowest, 24=highest)
#define TASK_PRIORITY_IDLE       0
#define TASK_PRIORITY_LOW        1
#define TASK_PRIORITY_NORMAL     2
#define TASK_PRIORITY_HIGH       3
#define TASK_PRIORITY_CRITICAL   4
#define TASK_PRIORITY_MINING     19  // Near maximum for mining
#define TASK_PRIORITY_DISPLAY    5
#define TASK_PRIORITY_NETWORK    4
#define TASK_PRIORITY_SYSTEM     3

// Core assignments
#define CORE_0 0
#define CORE_1 1
#define CORE_ANY tskNO_AFFINITY

// Task stack sizes (bytes)
#define STACK_SIZE_MINING_CORE0    8192
#define STACK_SIZE_MINING_CORE1    8192
#define STACK_SIZE_STRATUM         12288
#define STACK_SIZE_DISPLAY          10000
#define STACK_SIZE_NETWORK         10000
#define STACK_SIZE_SYSTEM          4096
#define STACK_SIZE_BUTTON          4096

// Task states
typedef enum {
    TASK_STATE_CREATED,
    TASK_STATE_RUNNING,
    TASK_STATE_PAUSED,
    TASK_STATE_DELETED
} TaskState;

// Task information
struct TaskInfo {
    TaskHandle_t handle;
    const char* name;
    TaskFunction_t function;
    void* parameter;
    uint32_t stackSize;
    UBaseType_t priority;
    BaseType_t coreId;
    TaskState state;
    uint32_t createdTime;
    uint32_t runTime;
    uint32_t highWaterMark;
    bool wdtEnabled;
    
    TaskInfo() : handle(nullptr), name(nullptr), function(nullptr), 
                  parameter(nullptr), stackSize(0), priority(0), coreId(CORE_ANY),
                  state(TASK_STATE_CREATED), createdTime(0), runTime(0), 
                  highWaterMark(0), wdtEnabled(false) {}
};

// Task manager class
class TaskManager {
private:
    std::vector<TaskInfo> _tasks;
    bool _initialized;
    uint32_t _totalTasks;
    
    // Statistics
    uint32_t _taskCreations;
    uint32_t _taskDeletions;
    uint32_t _stackOverflows;
    
    // WDT configuration
    bool _wdtEnabled;
    uint32_t _wdtTimeout;

public:
    TaskManager();
    ~TaskManager();
    
    // Initialization
    bool begin();
    void end();
    bool isInitialized() const { return _initialized; }
    
    // Task creation
    TaskHandle_t createTask(const char* name, 
                         TaskFunction_t function,
                         void* parameter = nullptr,
                         uint32_t stackSize = STACK_SIZE_SYSTEM,
                         UBaseType_t priority = TASK_PRIORITY_NORMAL,
                         BaseType_t coreId = CORE_ANY,
                         bool enableWDT = false);
    
    // Task management
    bool deleteTask(TaskHandle_t handle);
    bool suspendTask(TaskHandle_t handle);
    bool resumeTask(TaskHandle_t handle);
    bool setTaskPriority(TaskHandle_t handle, UBaseType_t priority);
    
    // Task queries
    TaskInfo* getTaskInfo(TaskHandle_t handle);
    TaskInfo* getTaskByName(const char* name);
    std::vector<TaskInfo*> getAllTasks();
    size_t getTaskCount() const { return _tasks.size(); }
    
    // Task monitoring
    void updateTaskStats();
    void printTaskStats();
    void printStackUsage();
    
    // WDT management
    bool addTaskToWDT(TaskHandle_t handle);
    bool removeTaskFromWDT(TaskHandle_t handle);
    void enableGlobalWDT(uint32_t timeoutMs = 30000);
    void disableGlobalWDT();
    
    // System utilities
    void delay(uint32_t ms);
    void yield();
    uint32_t getFreeHeap();
    uint32_t getMinFreeHeap();
    uint32_t getUptime();
    
    // Performance monitoring
    float getCPUUsage();
    uint32_t getTotalRunTime();
    void resetStats();
    
    // Pre-configured task creators
    TaskHandle_t createMiningTask(const char* name, TaskFunction_t function, 
                               void* param, uint8_t coreId, bool enableWDT = true);
    TaskHandle_t createStratumTask(TaskFunction_t function, void* param);
    TaskHandle_t createDisplayTask(TaskFunction_t function, void* param);
    TaskHandle_t createNetworkTask(TaskFunction_t function, void* param);
    TaskHandle_t createSystemTask(const char* name, TaskFunction_t function, void* param);
    
    // Task cleanup
    void deleteAllTasks();
    void pauseAllTasks();
    void resumeAllTasks();
    
    // Statistics
    struct Statistics {
        uint32_t totalTasks;
        uint32_t runningTasks;
        uint32_t taskCreations;
        uint32_t taskDeletions;
        uint32_t stackOverflows;
        uint32_t freeHeap;
        uint32_t minFreeHeap;
        float cpuUsage;
    };
    
    Statistics getStatistics() const;
    void printStatistics();

private:
    TaskInfo* findTask(TaskHandle_t handle);
    void removeTask(TaskHandle_t handle);
    void updateTaskHighWaterMark(TaskInfo* task);
    bool isValidTaskHandle(TaskHandle_t handle);
};

// Global task manager instance
extern TaskManager* g_taskManager;

// Convenience macros for task creation
#define CREATE_MINING_TASK(name, func, core) \
    g_taskManager.createMiningTask(name, func, nullptr, core)

#define CREATE_STRATUM_TASK(func, param) \
    g_taskManager.createStratumTask(func, param)

#define CREATE_DISPLAY_TASK(func, param) \
    g_taskManager.createDisplayTask(func, param)

#define CREATE_NETWORK_TASK(func, param) \
    g_taskManager.createNetworkTask(func, param)

#define CREATE_SYSTEM_TASK(name, func, param) \
    g_taskManager.createSystemTask(name, func, param)

// Task delay with monitoring
#define TASK_DELAY(ms) \
    do { \
        g_taskManager.delay(ms); \
    } while(0)

// Task yield with monitoring
#define TASK_YIELD() \
    do { \
        g_taskManager.yield(); \
    } while(0)

#endif // TASK_MANAGER_H