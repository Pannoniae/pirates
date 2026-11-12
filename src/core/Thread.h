#ifndef CORE_THREAD_H
#define CORE_THREAD_H

#include "game/GameGlobals.h"
#include "game/GameTypes.h"

// ---- Threads: a Win32 thread object that knows the thread that created it, and the locks it waits on

// A thread-local storage index, freed with the object.
class TlsSlot {
public:
    virtual ~TlsSlot();

    void* GetValue() const {
        return m_index != TLS_OUT_OF_INDEXES ? TlsGetValue(m_index) : NULL;
    }
    void SetValue(void* value) {
        if (m_index != TLS_OUT_OF_INDEXES) {
            TlsSetValue(m_index, value);
        }
    }

    DWORD m_index;
};

class Mutex {
public:
    Mutex() : m_handle(NULL) {
        m_handle = CreateMutexA(NULL, FALSE, NULL);
        if (m_handle == NULL) {
            throw -1;
        }
    }
    virtual ~Mutex() {
        CloseHandle(m_handle);
    }

    // Waits for the mutex; on a game thread the wait also ends when the thread is told to stop.
    DWORD Lock();

    HANDLE m_handle;
};

// The semaphore a thread releases when it exits.
class Semaphore {
public:
    Semaphore() {}
    virtual ~Semaphore() {
        CloseHandle(m_handle);
    }

    HANDLE m_handle;
};

enum eThreadState {
    TS_Created = 0,
    TS_Running = 1,
    TS_NotResumed = 2,  // resumed without Start: the thread returned without running
    TS_Exiting = 3,
};

enum {
    THREAD_EXIT_SEMAPHORE_MAX = 1000000,
};

// A thread created suspended; Start resumes it. Run is the body; the thread ends through Exit, which tells the
// creating thread (the owner) and releases m_exitSemaphore.
class Thread {
public:
    Thread(int priority, unsigned int stackSize);
    virtual ~Thread();

    virtual void Run() {}
    virtual void OnExit() {}
    virtual void OnStart() {}
    virtual bool Unk4() {
        return false;
    }
    virtual void OnChildExit(Thread* child) {}

    static Thread* Current() {
        return static_cast<Thread*>(g_threadSlot.GetValue());
    }
    bool IsCurrent() const {
        return m_id == GetCurrentThreadId();
    }
    void Start(Mutex* startAfter) {
        m_startAfter = startAfter;
        if (!m_resumed) {
            m_resumed = 1;
            ResumeThread(m_handle);
        }
    }

    void StopAndWait();
    void ExitIfCurrent();
    void Exit();
    // Gives up the time slice; a game thread that has been told to stop exits here.
    static void Idle();
    void SetPriority(int priority);
    DWORD Wait(HANDLE handle, DWORD milliseconds);
    static unsigned int __stdcall Entry(void* thread);

    bool m_exited;
    Semaphore m_exitSemaphore;
    Thread* m_owner;  // the thread that created this one, or this one
    int m_state;      // eThreadState
    Mutex* m_startAfter;
    bool m_stopRequested;
    HANDLE m_stopEvent;  // manual reset: set to make the thread exit at its next wait
    unsigned char m_resumed : 1;
    unsigned char m_unk24Bit1 : 1;
    int m_unk28;
    HANDLE m_handle;
    unsigned int m_id;
};

// Inline at its callers in the original.
inline DWORD Mutex::Lock() {
    HANDLE handle = m_handle;
    Thread* current = Thread::Current();
    if (current != NULL) {
        return current->Wait(handle, INFINITE);
    }
    return WaitForSingleObject(handle, INFINITE);
}

#endif
