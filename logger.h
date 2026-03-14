#pragma once
#include<iostream>
#include<fstream>
#include<sstream>
#include<string>
#include<mutex>
#include<ctime>

enum LogLevel{INFO,WARNING,ERROR};

class Logger{
public:
	static Logger& instance(){
		static Logger logger;
		return logger;
	}

	void set_log_file(const std::string& filepath){
		std::unique_lock<std::mutex> lock(mutex_);
		file_.open(filepath,std::ios::app);
		if(!file_.is_open())
			std::cerr<<"日志文件打开失败："<<filepath<<std::endl;
	}

	void log(LogLevel level,const std::string& msg){
		std::unique_lock<std::mutex> lock(mutex_);
		std::string entry=timestamp()+"["+level_str(level)+"]"+msg;
		std::cout<<entry<<std::endl;
		if(file_.is_open())
			file_<<entry<<std::endl;
	}

private:
	Logger()=default;
	~Logger(){if (file_.is_open()) file_.close();}
	Logger(const Logger&)=delete;
	Logger& operator=(const Logger&)=delete;

	std::string timestamp(){
		time_t now=time(nullptr);
		char buf[20];
		strftime(buf,sizeof(buf),"%Y-%m-%d %H:%M:%S",localtime(&now));
		return std::string(buf);
	}

	std::string level_str(LogLevel level){
		if(level==INFO) return "INFO";
		if(level==WARNING) return "WARNING";
		if(level==ERROR) return "ERROR";
		return "UNKNOWN";
	}

	std::mutex mutex_;
	std::ofstream file_;
};

//方便调用的宏
#define LOG_INFO(msg) Logger::instance().log(INFO,msg);
#define LOG_WARNING(msg) Logger::instance().log(WARNING,msg)
#define LOG_ERROR(msg) Logger::instance().log(ERROR,msg)
