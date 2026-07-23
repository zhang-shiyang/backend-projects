#include<iostream>
#include<functional>
#include<memory>
#include<vector>
#include<unordered_map>

using TaskFunc = std::function<void()>;
using ReleaseFunc = std::function<void()>;
class TimerTask
{
    private:
        uint64_t _id; // 定时器任务对象ID
        uint32_t _timeout;//定时任务的超时时间
        bool _canceled; // false-表示没有被取消， true-表示被取消
        TaskFunc _task_cb; //定时器对象要执行的定时任务
        ReleaseFunc _release;//用于删除TimerWheel中保存的定时器对象信息
    public:
        TimerTask(uint64_t id,uint32_t delay,const TaskFunc& cb):
        _id(id),_timeout(delay),_task_cb(cb),_canceled(false) {}

        ~TimerTask()
        {
            if(_canceled==false)
                _task_cb();
            _release();
        }

        void Cancel() { _canceled = true; }
        void setRelease(const ReleaseFunc &cb) { _release = cb; }
        uint32_t DelayTime() { return _timeout; }
};

class TimerWheel
{
    private:
        using WeakTask = std::weak_ptr<TimerTask>;
        using PtrTask = std::shared_ptr<TimerTask>;
        int _tick;
        int _capacity;
        std::vector<std::vector<PtrTask>> _wheel;
        std::unordered_map<uint64_t, WeakTask> _timers;
    private:
        void RemoveTimer(uint64_t id)
        {
            auto it = _timers.find(id);
            if(it!=_timers.end())
            {
                _timers.erase(it);
            }
        }
    public:
        
};