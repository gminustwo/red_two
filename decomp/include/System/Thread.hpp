#pragma once

#include "Sdk/OS.hpp"
#include "types.h"

// A message queue with room for one message: whoever takes it out has the lock.
struct Mutex {
    OSMessageQueue mQueue;
    OSMessage mMessage;     // +0x20
};
CHECK_SIZEOF(Mutex, 0x24);

Mutex* MutexCreate(bool taken);
void MutexLock(Mutex* mutex);
void MutexUnlock(Mutex* mutex);
void MutexDelete(Mutex* mutex);

// How to send a message.
enum {
    kSendWait = 0x1,        // for room in the queue
    kSendUrgent = 0x8000,   // in front of the others
};

// A thread with its queue of messages, and its stack behind that, in one piece of memory.
struct Thread {
    typedef void* (*Entry)(void* argument);
    enum State { kCreated = 1, kStarted };

    u8 mThread[0x310];      // the SDK's: an OSThread
    Entry mEntry;           // +0x310
    void* mArgument;        // +0x314
    u32 mStackSize;         // +0x318
    volatile u32 mStackTop; // +0x31C: volatile is a guess, it is loaded again right after it was set
    u32 mStackEnd;          // +0x320
    u16 mQueueSize;         // +0x324
    u8 mPriority;           // +0x326
    u8 mState;              // +0x327: a State
    OSMessageQueue mQueue;  // +0x328
    OSMessage* mMessages;   // +0x348
    u8 x34c_[4];
};
CHECK_OFFSETOF(Thread, mQueue, 0x328);
CHECK_SIZEOF(Thread, 0x350);

struct ThreadState {
    Mutex mLocks[1];
    s16 mCount;             // +0x24: threads created
    bool mReady;            // +0x26
};
CHECK_SIZEOF(ThreadState, 0x28);

extern ThreadState gThreads;

u32 ThreadInit();
Thread* ThreadCreate(u16 queueSize, u32 stackSize, u8 priority, Thread::Entry entry);  // null for a queue of 0
Thread* ThreadCurrent();
bool ThreadStart(Thread* thread, void* argument);
void ThreadYield();
void* ThreadArgument();                                     // the running thread's
bool ThreadSend(Thread* thread, OSMessage message, u16 flags);
OSMessage ThreadReceive();                                  // waits for the next message to the running thread

// A queue without a thread.
struct MessageQueue {
    s16 mSize;
    u8 x02_;
    OSMessageQueue mQueue;  // +0x04
    OSMessage mMessages[1]; // +0x24: mSize of them
};
CHECK_OFFSETOF(MessageQueue, mMessages, 0x24);

MessageQueue* MessageQueueCreate(int size);
bool MessageQueueSend(MessageQueue* queue, OSMessage message, u16 flags);
OSMessage MessageQueuePoll(MessageQueue* queue);            // null if there is no message
OSMessage MessageQueueReceive(MessageQueue* queue);
