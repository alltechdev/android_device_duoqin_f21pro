// SPDX-License-Identifier: Apache-2.0
#include <array>
#include "F21Profile.h"
#include "F21FrameLight.h"
#include "F21SensorControls.h"
#include <cassert>
#include <condition_variable>
#include <cstdio>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>
#include <unistd.h>
using namespace std::chrono;
using nsecs_t = int64_t;
#define SYSTEM_TIME_MONOTONIC 1
nsecs_t systemTime(int){return duration_cast<nanoseconds>(steady_clock::now().time_since_epoch()).count();}
#define ATRACE_CALL() ((void)0)
#define ALOGE(...) ((void)0)
enum : uint8_t {
    ANDROID_FLASH_STATE_UNAVAILABLE, ANDROID_FLASH_STATE_CHARGING,
    ANDROID_FLASH_STATE_READY, ANDROID_FLASH_STATE_FIRED, ANDROID_FLASH_STATE_PARTIAL
};
int ends[2];
std::atomic<unsigned> queued{0};
int dequeued = 0, current = -1;
bool defer = false, bad = false;
void ready(){assert(write(ends[1],"x",1)==1);}
int mockIoctl(int fd, unsigned long req, v4l2_buffer* b) {
    assert(b->type == V4L2_BUF_TYPE_VIDEO_CAPTURE && b->memory == V4L2_MEMORY_MMAP);
    if (req==VIDIOC_QBUF){
        assert(current==-1);
        current=b->index;
        ++queued;
        if (!defer) ready();
        return 0;
    }
    assert(req==VIDIOC_DQBUF && current>=0);
    ++dequeued;
    char data;
    assert(read(fd,&data,1)==1);
    b->index=current;
    current=-1;
    b->bytesused=bad?100:2400000;
    b->flags=V4L2_BUF_FLAG_TIMESTAMP_MONOTONIC;
    auto now=systemTime(1);
    b->timestamp.tv_sec=now/1000000000;
    b->timestamp.tv_usec=now/1000%1000000;
    return 0;
}
f21::ae::Pair applied{};
bool rejectControls = false;
int mockIoctl(int, unsigned long req, v4l2_ext_controls* c) {
    assert(current == -1 && c->count == 2);
    if (rejectControls) return -1;
    if (req == VIDIOC_S_EXT_CTRLS) {
        applied = {c->controls[0].value, c->controls[1].value};
    } else {
        assert(req == VIDIOC_G_EXT_CTRLS);
        c->controls[0].value = applied.lines;
        c->controls[1].value = applied.gain;
    }
    return 0;
}
struct V4L2Frame {
    int getData(uint8_t** data, size_t* size) {
        static uint8_t dark[2400000];
        *data = dark;
        *size = sizeof(dark);
        return 0;
    }
    int mBufferIndex;
    bool unmapped=false;
    V4L2Frame(int,int,int,int i,int,int,int):mBufferIndex(i){}
    void unmap(){assert(!unmapped);unmapped=true;}
};
struct ExternalCameraDeviceSession {
    struct Rate{uint32_t durationNumerator=2383,durationDenominator=1000;};
    struct {std::array<Rate,1> frameRates;int width=1600,height=1200,fourcc=V4L2_PIX_FMT_SBGGR10P;} mV4l2StreamingFmt;
    struct {int get(){return ends[0];}} mV4l2Fd;
    std::mutex mV4l2BufferLock;
    std::condition_variable mV4L2BufferReturned;
    std::deque<uint32_t> mAvailable{0,1};
    std::atomic<unsigned> mCancelling{0};
    int mPendingIndex=-1,mNumDequeuedV4l2Buffers=0,kBufferWaitTimeoutSec=3;
    nsecs_t mCaptureStart=0;
    bool mFirstCapture=true;
    bool mDarkLimit=false;
    std::string mCameraId="1";
    f21::ae::Pair mExposure=f21::ae::defaults(f21::ae::front);
    unsigned mMaxV4L2BufferSize=2400000;
    std::unique_ptr<V4L2Frame> dequeueV4l2FrameLocked(nsecs_t*, bool, f21::ae::State*,
                                                     f21::CaptureLight&, uint8_t*);
    std::unique_ptr<V4L2Frame> dequeueV4l2FrameLocked(nsecs_t* stamp, bool automatic,
                                                     f21::ae::State* state) {
        f21::CaptureLight unlit(nullptr, false, false);
        uint8_t flash = 255;
        auto frame = dequeueV4l2FrameLocked(stamp, automatic, state, unlit, &flash);
        assert(!frame || flash == ANDROID_FLASH_STATE_UNAVAILABLE);
        return frame;
    }
    void enqueueV4l2Frame(const std::shared_ptr<V4L2Frame>&);
};
#define ioctl mockIoctl
#include "queue.inc"
#undef ioctl
int main(){
    for (uint32_t n:{1626,2193,2383}) assert(f21::durationNs(n,1000)==n*1000000LL);
    assert(!f21::durationNs(0,1000) && !f21::durationNs(1,0) && !f21::durationNs(1,121));
    v4l2_buffer b{};
    b.timestamp.tv_sec=1;
    assert(!f21::captureTime(b,0,2000000000));
    b.flags=V4L2_BUF_FLAG_TIMESTAMP_MONOTONIC;
    assert(f21::captureTime(b,1000000999,2000000000)==1000000000);
    assert(!f21::captureTime(b,1000001000,2000000000));
    assert(!f21::captureTime(b,0,999999999));
    b.timestamp.tv_usec=1000000;
    assert(!f21::captureTime(b,0,2000000000));
    assert(f21::frameWait(1930ms, true) == 8s);
    assert(f21::frameWait(1930ms, false) == 4360ms);
    assert(f21::frameWait(1905ms, true) == 8s);
    assert(f21::frameWait(1864ms, true) == 8s);
    assert(f21::frameWait(1905ms, false) == 4310ms);
    assert(f21::frameWait(1864ms, false) == 4228ms);
    assert(f21::frameWait(4s, true) == 8500ms);
    assert(pipe(ends)==0);
    ExternalCameraDeviceSession s;
    assert(f21::waitForFrame(ends[0],s.mCancelling,steady_clock::now()+5ms)==-ETIMEDOUT);
    nsecs_t t=0;
    f21::ae::State state{};
    rejectControls=true;
    assert(!s.dequeueV4l2FrameLocked(&t, true, &state) && !queued && s.mAvailable.size()==2);
    rejectControls=false;
    defer=true;
    auto start=steady_clock::now();
    std::thread cancel([&]{
        while(!queued.load())std::this_thread::yield();
        std::this_thread::sleep_for(30ms);
        ++s.mCancelling;
    });
    assert(!s.dequeueV4l2FrameLocked(&t, true, &state));
    cancel.join();
    assert(steady_clock::now()-start<300ms);
    assert(!t && queued==1 && !dequeued && s.mPendingIndex==0);
    assert(s.mFirstCapture);
    --s.mCancelling;
    defer=false;
    ready();
    auto fresh=s.dequeueV4l2FrameLocked(&t, true, &state);
    assert(!s.mFirstCapture);
    assert(state == f21::ae::State::Increasing && s.mExposure.lines == 1076);
    assert(t && fresh && fresh->mBufferIndex==1 && queued==2 && dequeued==2);
    s.enqueueV4l2Frame(std::move(fresh));
    assert(queued==2 && s.mAvailable.size()==2 && !s.mNumDequeuedV4l2Buffers);
    bad=true;
    assert(!s.dequeueV4l2FrameLocked(&t, true, &state) && !t && s.mAvailable.size()==2);
    bad=false;
    defer=true;
    for(int ms:{1626,2193,2383}){
        s.mV4l2StreamingFmt.frameRates[0].durationNumerator=ms;
        std::thread complete([&]{std::this_thread::sleep_for(milliseconds(ms));ready();});
        auto frame=s.dequeueV4l2FrameLocked(&t, true, &state);
        complete.join();
        assert(frame && t>0);
        s.enqueueV4l2Frame(std::move(frame));
        std::printf("%d ms delayed frame passed\n",ms);
    }
    assert(queued==6 && dequeued==6);
    defer=false;
    assert(state == f21::ae::State::DarkLimit && applied.lines == 1212);
    auto fixed=s.dequeueV4l2FrameLocked(&t, false, &state);
    assert(fixed && applied == f21::ae::defaults(f21::ae::front));
    s.enqueueV4l2Frame(std::move(fixed));
    close(ends[1]);
    assert(f21::waitForFrame(ends[0],s.mCancelling,steady_clock::now()+5ms)==-EIO);
    close(ends[0]);
    puts("PASS");
}
