/*
 * PocketMiner - Task Manager Implementation
 */

#include "task_manager.h"
#include "../core/config.h"

// Global instance
TaskManager* g_taskManager = nullptr;

TaskManager::TaskManager() : _initialized(false), _totalTasks(0),
                           _taskCreations(0), _taskDeletions(0), _stackOverflows(0),
                           _wdtEnabled(false), _wdtTimeout(30000) {
}

TaskManager::~TaskManager() {
    end();
}

bool TaskManager::begin() {
    if (_initialized) {
        return true;
    }
    
    Serial.println("[TASK] Task manager initialized");
    _initialized = true;
    return true;
}

void TaskManager::end() {
    if (!_initialized) {
        return;
    }
    
    // Delete all tasks
    deleteAllTasks();
    
    _initialized = false;
    Serial.println("[TASK] Task manager stopped");
}

TaskHandle_t TaskManager::createTask(const char* name, 
                                   TaskFunction_t function,
                                   void* parameter,
                                   uint32_t stackSize,
                                   UBaseType_t priority,
                                   BaseType_t coreId,
                                   bool enableWDT) {
    if (!name || !function || !_initialized) {
        return nullptr;
    }
    
    TaskHandle_t handle = nullptr;
    BaseType_t result = xTaskCreate(
        function,
        name,
        stackSize,
        parameter,
        priority,
        &handle
    );
    
    if (result != pdPASS) {
        Serial.printf("[TASK] Failed to create task: %s\\n", name);
        return nullptr;
    }
    
    // Set task affinity if specified
    if (coreId != tskNO_AFFINITY) {
        vTaskCoreAffinitySet(handle, 1ULL << coreId);
    }
    
    // Add to WDT if enabled
    if (enableWDT && _wdtEnabled) {
        esp_task_wdt_add(handle);
    }
    
    // Track task
    TaskInfo info;
    info.handle = handle;
    info.name = name;
    info.function = function;
    info.parameter = parameter;
    info.stackSize = stackSize;
    info.priority = priority;
    info.coreId = coreId;
    info.state = TASK_STATE_RUNNING;
    info.createdTime = millis();
    info.wdtEnabled = enableWDT;
    
    _tasks.push_back(info);
    _totalTasks++;
    _taskCreations++;
    
    Serial.printf("[TASK] Created task: %s\\n", name);
    return handle;
}

bool TaskManager::deleteTask(TaskHandle_t handle) {
    if (!handle) {
        return false;
    }
    
    // Remove from WDT if enabled
    TaskInfo* task = findTask(handle);
    if (task && task->wdtEnabled && _wdtEnabled) {
        esp_task_wdt_delete(handle);
    }
    
    vTaskDelete(handle);
    removeTask(handle);
    _taskDeletions++;
    
    Serial.printf("[TASK] Deleted task\\n");
    return true;
}

bool TaskManager::suspendTask(TaskHandle_t handle) {
    if (!handle) {
        return false;
    }
    
    vTaskSuspend(handle);
    
    TaskInfo* task = findTask(handle);
    if (task) {
        task->state = TASK_STATE_PAUSED;
    }
    
    return true;
}

bool TaskManager::resumeTask(TaskHandle_t handle) {
    if (!handle) {
        return false;
    }
    
    vTaskResume(handle);
    
    TaskInfo* task = findTask(handle);
    if (task) {
        task->state = TASK_STATE_RUNNING;
    }
    
    return true;
}

bool TaskManager::setTaskPriority(TaskHandle_t handle, UBaseType_t priority) {
    if (!handle) {
        return false;
    }
    
    vTaskPrioritySet(handle, priority);
    
    TaskInfo* task = findTask(handle);
    if (task) {
        task->priority = priority;
    }
    
    return true;
}

TaskInfo* TaskManager::getTaskInfo(TaskHandle_t handle) {
    return findTask(handle);
}

TaskInfo* TaskManager::getTaskByName(const char* name) {
    if (!name) {
        return nullptr;
    }
    
    for (auto& task : _tasks) {
        if (task.handle && strcmp(task.name, name) == 0) {
            return &task;
        }
    }
    
    return nullptr;
}

std::vector<TaskInfo*> TaskManager::getAllTasks() {
    std::vector<TaskInfo*> activeTasks;
    
    for (auto& task : _tasks) {
        if (task.handle) {
            activeTasks.push_back(&task);
        }
    }
    
    return activeTasks;
}

void TaskManager::updateTaskStats() {
    for (auto& task : _tasks) {
        if (task.handle) {
            TaskStatus_t status;
            vTaskGetInfo(task.handle, &status, pdTRUE, eInvalid);
            
            task.runTime = status.ulRunTimeCounter;
            task.highWaterMark = status.usStackHighWaterMark;
            
            // Check for stack overflow
            if (status.usStackHighWaterMark == 0) {
                _stackOverflows++;
                Serial.printf("[TASK] Stack overflow detected in task: %s\\n", task.name);
            }
        }
    }
}

void TaskManager::printStats() {
    Serial.println("\\n=== Task Manager Statistics ===");
    Serial.printf("Total Tasks: %u\\n", _totalTasks);
    Serial.printf("Task Creations: %u\\n", _taskCreations);
    Serial.printf("Task Deletions: %u\\n", _taskDeletions);
    Serial.printf("Stack Overflows: %u\\n", _stackOverflows);
    Serial.printf("Free Heap: %u bytes\\n", ESP.getFreeHeap());
    Serial.printf("Min Free Heap: %u bytes\\n", ESP.getMinFreeHeap());
    Serial.println("=================================\\n");
}

void TaskManager::printStackUsage() {
    Serial.println("\\n=== Stack Usage ===");
    for (const auto& task : _tasks) {
        if (task.handle) {
            uint32_t used = task.stackSize - task.highWaterMark;
            uint32_t percent = (used * 100) / task.stackSize;
            
            Serial.printf("%s: %u/%u bytes (%u%%)\\n", 
                        task.name, used, task.stackSize, percent);
        }
    }
    Serial.println("==================\\n");
}

bool TaskManager::addTaskToWDT(TaskHandle_t handle) {
    if (!handle || !_wdtEnabled) {
        return false;
    }
    
    if (esp_task_wdt_add(handle) == ESP_OK) {
        TaskInfo* task = findTask(handle);
        if (task) {
            task->wdtEnabled = true;
        }
        return true;
    }
    
    return false;
}

bool TaskManager::removeTaskFromWDT(TaskHandle_t handle) {
    if (!handle || !_wdtEnabled) {
        return false;
    }
    
    if (esp_task_wdt_delete(handle) == ESP_OK) {
        TaskInfo* task = findTask(handle);
        if (task) {
            task->wdtEnabled = false;
        }
        return true;
    }
    
    return false;
}

void TaskManager::enableGlobalWDT(uint32_t timeoutMs) {
    _wdtEnabled = true;
    _wdtTimeout = timeoutMs;
    
    esp_task_wdt_init(timeoutMs / 1000, true);
    Serial.printf("[TASK] Global WDT enabled (timeout: %u ms)\\n", timeoutMs);
}

void TaskManager::disableGlobalWDT() {
    _wdtEnabled = false;
    esp_task_wdt_deinit();
    Serial.println("[TASK] Global WDT disabled");
}

void TaskManager::delay(uint32_t ms) {
    vTaskDelay(pdMS_TO_TICKS(ms));
}

void TaskManager::yield() {
    taskYIELD();
}

uint32_t TaskManager::getFreeHeap() {
    return ESP.getFreeHeap();
}

uint32_t TaskManager::getMinFreeHeap() {
    return ESP.getMinFreeHeap();
}

uint32_t TaskManager::getUptime() {
    return millis();
}

float TaskManager::getCPUUsage() {
    // Basic CPU usage calculation
    static uint32_t lastIdleTime = 0;
    static uint32_t lastTotalTime = 0;
    
    uint32_t currentTime = xTaskGetTickCount();
    uint32_t idleTime = xTaskGetIdleRunTime();
    
    if (lastTotalTime > 0) {
        uint32_t totalDelta = currentTime - lastTotalTime;
        uint32_t idleDelta = idleTime - lastIdleTime;
        
        if (totalDelta > 0) {
            return 100.0f - (float)(idleDelta * 100) / totalDelta;
        }
    }
    
    lastIdleTime = idleTime;
    lastTotalTime = currentTime;
    
    return 0.0f;
}

uint32_t TaskManager::getTotalRunTime() {
    return xTaskGetTickCount();
}

void TaskManager::resetStats() {
    _taskCreations = 0;
    _taskDeletions = 0;
    _stackOverflows = 0;
}

TaskHandle_t TaskManager::createMiningTask(const char* name, TaskFunction_t function, 
                                         void* param, uint8_t coreId, bool enableWDT) {
    return createTask(name, function, param, STACK_SIZE_MINING_CORE0, 
                     TASK_PRIORITY_MINING, coreId, enableWDT);
}

TaskHandle_t TaskManager::createStratumTask(TaskFunction_t function, void* param) {
    return createTask("stratum", function, param, STACK_SIZE_STRATUM, 
                     TASK_PRIORITY_NETWORK, CORE_ANY, true);
}

TaskHandle_t TaskManager::createDisplayTask(TaskFunction_t function, void* param) {
    return createTask("display", function, param, STACK_SIZE_DISPLAY, 
                     TASK_PRIORITY_DISPLAY, CORE_ANY, false);
}

TaskHandle_t TaskManager::createNetworkTask(TaskFunction_t function, void* param) {
    return createTask("network", function, param, STACK_SIZE_NETWORK, 
                     TASK_PRIORITY_NETWORK, CORE_ANY, true);
}

TaskHandle_t TaskManager::createSystemTask(const char* name, TaskFunction_t function, void* param) {
    return createTask(name, function, param, STACK_SIZE_SYSTEM, 
                     TASK_PRIORITY_SYSTEM, CORE_ANY, false);
}

void TaskManager::deleteAllTasks() {
    // Don't delete the current task
    TaskHandle_t currentTask = xTaskGetCurrentTaskHandle();
    
    for (auto& task : _tasks) {
        if (task.handle && task.handle != currentTask) {
            vTaskDelete(task.handle);
        }
    }
    
    _tasks.clear();
}

void TaskManager::pauseAllTasks() {
    TaskHandle_t currentTask = xTaskGetCurrentTaskHandle();
    
    for (auto& task : _tasks) {
        if (task.handle && task.handle != currentTask) {
            vTaskSuspend(task.handle);
            task.state = TASK_STATE_PAUSED;
        }
    }
}

void TaskManager::resumeAllTasks() {
    for (auto& task : _tasks) {
        if (task.handle && task.state == TASK_STATE_PAUSED) {
            vTaskResume(task.handle);
            task.state = TASK_STATE_RUNNING;
        }
    }
}

TaskManager::Statistics TaskManager::getStatistics() const {
    Statistics stats;
    stats.totalTasks = _totalTasks;
    stats.runningTasks = getAllTasks().size();
    stats.taskCreations = _taskCreations;
    stats.taskDeletions = _taskDeletions;
    stats.stackOverflows = _stackOverflows;
    stats.freeHeap = ESP.getFreeHeap();
    stats.minFreeHeap = ESP.getMinFreeHeap();
    stats.cpuUsage = const_cast<TaskManager*>(this)->getCPUUsage();
    
    return stats;
}

void TaskManager::printStatistics() {
    Statistics stats = getStatistics();
    
    Serial.println("\\n=== Task Manager Statistics ===");
    Serial.printf("Total Tasks Created: %u\\n", stats.totalTasks);
    Serial.printf("Currently Running: %u\\n", stats.runningTasks);
    Serial.printf("Task Creations: %u\\n", stats.taskCreations);
    Serial.printf("Task Deletions: %u\\n", stats.taskDeletions);
    Serial.printf("Stack Overflows: %u\\n", stats.stackOverflows);
    Serial.printf("Free Heap: %u bytes\\n", stats.freeHeap);
    Serial.printf("Min Free Heap: %u bytes\\n", stats.minFreeHeap);
    Serial.printf("CPU Usage: %.1f%%\\n", stats.cpuUsage);
    Serial.println("==============================\\n");
}

TaskInfo* TaskManager::findTask(TaskHandle_t handle) {
    for (auto& task : _tasks) {
        if (task.handle == handle) {
            return &task;
        }
    }
    return nullptr;
}

void TaskManager::removeTask(TaskHandle_t handle) {
    for (auto it = _tasks.begin(); it != _tasks.end(); ++it) {
        if (it->handle == handle) {
            it->state = TASK_STATE_DELETED;
            it->handle = nullptr;
            _tasks.erase(it);
            break;
        }
    }
}

void TaskManager::updateTaskHighWaterMark(TaskInfo* task) {
    if (task && task->handle) {
        task->highWaterMark = uxTaskGetStackHighWaterMark(task->handle);
    }
}

bool TaskManager::isValidTaskHandle(TaskHandle_t handle) {
    if (!handle) {
        return false;
    }
    
    TaskInfo* task = findTask(handle);
    return (task != nullptr && task->state != TASK_STATE_DELETED);
}