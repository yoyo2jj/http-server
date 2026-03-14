#pragma once
#include<vector>
#include<queue>
#include<thread>
#include<mutex>
#include<condition_variable>
#include<functional>
#include<iostream>

class ThreadPool{
public:
	//创建线程池，启动num_threads个工作线程
	ThreadPool(int num_threads):stop(false){
		for(int i=0;i<num_threads;i++){
			workers.emplace_back([this]{
				while(true){
					std::function<void()>task;
					{
						//加锁，等待任务
						std::unique_lock<std::mutex> lock(queue_mutex);
						condition.wait(lock,[this]{
							return stop||!task_queue.empty();
						});

						if(stop&&task_queue.empty()) return;

						//从队列取出一个任务
						task=std::move(task_queue.front());
						task_queue.pop();
					}
					//解锁后执行任务
					task();
				}
			});
		}
		std::cout<<"线程池启动！线程数："<<num_threads<<std::endl;
	}

	//往线程池提交一个任务
	void submit(std::function<void()> task){
		{
			std::unique_lock<std::mutex> lock(queue_mutex);
			task_queue.push(std::move(task));
		}
		//唤醒一个等待的线程
		condition.notify_one();
	}

	//析构时关闭所有线程
	~ThreadPool(){
		{
			std::unique_lock<std::mutex> lock(queue_mutex);
			stop=true;
		}
		condition.notify_all();
		for(auto& t:workers) t.join();
		
	}

private:
	std::vector<std::thread> workers;//工作线程
	std::queue<std::function<void()>> task_queue;//任务队列
	std::mutex queue_mutex;//保护队列的锁
	std::condition_variable condition;//用于线程等待/唤醒
	bool stop;
};
