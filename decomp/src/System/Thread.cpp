#include "System/Thread.hpp"
#include "Sdk/OSThread.hpp"

#include "System/Heap.hpp"
#include "System/Memory.hpp"

ThreadState gThreads;

// The SDK's thread is the first member.
static inline Thread* Current() { return reinterpret_cast<Thread*>(OSGetCurrentThread()); }

static inline void MutexInit(Mutex* mutex, bool taken) {
    OSInitMessageQueue(&mutex->mQueue, &mutex->mMessage, 1);
    if (!taken) OSSendMessage(&mutex->mQueue, nullptr, 0);
}

static inline bool Send(OSMessageQueue* queue, OSMessage message, u16 flags) {
    return !(flags & kSendUrgent) ? OSSendMessage(queue, message, flags & kSendWait ? 1 : 0)
                                  : OSJamMessage(queue, message, flags & kSendWait ? 1 : 0);
}

u32 ThreadInit() {
    MemSet(&gThreads, 0, sizeof(gThreads));
    for (int i = 0; i < 1; i++) MutexInit(&gThreads.mLocks[i], false);
    gThreads.mReady = true;
    return 1;
}

Thread* ThreadCreate(u16 queueSize, u32 stackSize, u8 priority, Thread::Entry entry) {
    if (queueSize == 0) return nullptr;
    OSReceiveMessage(&gThreads.mLocks[0].mQueue, nullptr, 1);
    stackSize = (stackSize + 7) & ~7;
    const u32 messages = queueSize * sizeof(OSMessage);
    u32 size = (stackSize + 31) & ~31;
    size += sizeof(Thread);
    size += messages;
    Thread* thread = static_cast<Thread*>(HeapAlloc(size, 0x30002));
    thread->mPriority = priority;
    thread->mStackSize = stackSize;
    thread->mState = Thread::kCreated;
    thread->mEntry = entry;
    thread->mQueueSize = queueSize;
    thread->mMessages = reinterpret_cast<OSMessage*>(thread + 1);
    thread->mStackTop = (reinterpret_cast<u32>(thread) + size - 8) & ~7;
    thread->mStackEnd = thread->mStackTop - stackSize;
    thread->mArgument = nullptr;
    OSInitMessageQueue(&thread->mQueue, thread->mMessages, thread->mQueueSize);
    OSCreateThread(reinterpret_cast<OSThread*>(thread->mThread), thread->mEntry, thread->mArgument, reinterpret_cast<void*>(thread->mStackTop),
                   thread->mStackSize, thread->mPriority, OSThread::kDetached);
    gThreads.mCount++;
    OSSendMessage(&gThreads.mLocks[0].mQueue, nullptr, 0);
    return thread;
}

Thread* ThreadCurrent() { return Current(); }

bool ThreadStart(Thread* thread, void* argument) {
    OSReceiveMessage(&gThreads.mLocks[0].mQueue, nullptr, 1);
    thread->mArgument = argument;
    thread->mState = Thread::kStarted;
    OSResumeThread(reinterpret_cast<OSThread*>(thread->mThread));
    OSSendMessage(&gThreads.mLocks[0].mQueue, nullptr, 0);
    return true;
}

void ThreadYield() { OSYieldThread(); }

void* ThreadArgument() { return Current()->mArgument; }

bool ThreadSend(Thread* thread, OSMessage message, u16 flags) { return Send(&thread->mQueue, message, flags); }

OSMessage ThreadReceive() {
    OSMessage message;
    OSReceiveMessage(&Current()->mQueue, &message, 1);
    return message;
}

Mutex* MutexCreate(bool taken) {
    Mutex* mutex = static_cast<Mutex*>(HeapAlloc(sizeof(Mutex), 0x30002));
    MutexInit(mutex, taken);
    return mutex;
}

void MutexLock(Mutex* mutex) { OSReceiveMessage(&mutex->mQueue, nullptr, 1); }

void MutexUnlock(Mutex* mutex) { OSSendMessage(&mutex->mQueue, nullptr, 0); }

void MutexDelete(Mutex* mutex) { HeapFree(mutex); }

MessageQueue* MessageQueueCreate(int size) {
    MessageQueue* queue = static_cast<MessageQueue*>(HeapAlloc(size * sizeof(OSMessage) + 0x24, 0));
    if (queue) {
        queue->mSize = size;
        queue->x02_ = 0;
        OSInitMessageQueue(&queue->mQueue, queue->mMessages, size);
    }
    return queue;
}

bool MessageQueueSend(MessageQueue* queue, OSMessage message, u16 flags) { return Send(&queue->mQueue, message, flags); }

OSMessage MessageQueuePoll(MessageQueue* queue) {
    OSMessage message;
    return OSReceiveMessage(&queue->mQueue, &message, 0) ? message : nullptr;
}

OSMessage MessageQueueReceive(MessageQueue* queue) {
    OSMessage message;
    OSReceiveMessage(&queue->mQueue, &message, 1);
    const OSMessage result = message;
    return result;
}
