#include<iostream>
#include<cstring>
#include<unistd.h>
#include<fcntl.h>
#include<sys/socket.h>
#include<sys/epoll.h>
#include<netinet/in.h>
#include<thread>
#include"thread_pool.h"
#include"http_handler.h"
#include"logger.h"

const int PORT=8080;
const int BACKLOG=10;
const int MAX_EVENTS=64;
const int THREAD_NUM=4;//线程池大小

void set_nonblocking(int fd){
	int flags=fcntl(fd,F_GETFL,0);
	fcntl(fd,F_SETFL,flags|O_NONBLOCK);
}

int main(){
	Logger::instance().set_log_file("server.log");
	LOG_INFO("服务器启动，监听端口 "+std::to_string(PORT));

	int server_fd=socket(AF_INET,SOCK_STREAM,0);
	if(server_fd<0){
		std::cerr<<"socket 创建失败"<<std::endl;
		return 1;
	}

	int opt=1;
	setsockopt(server_fd,SOL_SOCKET,SO_REUSEADDR,&opt,sizeof(opt));

	sockaddr_in addr{};
	addr.sin_family=AF_INET;
	addr.sin_addr.s_addr=INADDR_ANY;
	addr.sin_port=htons(PORT);

	if(bind(server_fd,(sockaddr*)&addr,sizeof(addr))<0){
		std::cerr<<"bind 失败"<<std::endl;
		return 1;
	}

	listen(server_fd,BACKLOG);
	set_nonblocking(server_fd);

	//创建epoll实例
	int epoll_fd=epoll_create1(0);
	if(epoll_fd<0){
		std::cerr<<"epoll_create1 失败"<<std::endl;
		return 1;
	}

	epoll_event ev{};
	ev.events=EPOLLIN;
	ev.data.fd=server_fd;
	epoll_ctl(epoll_fd,EPOLL_CTL_ADD,server_fd,&ev);

	//创建线程池
	ThreadPool pool(THREAD_NUM);

	//std::cout<<"服务器启动！（epoll+线程池），监听端口"<<PORT<<std::endl;

	epoll_event events[MAX_EVENTS];

	while(true){
		int n=epoll_wait(epoll_fd,events,MAX_EVENTS,-1);

		for(int i=0;i<n;i++){
			int fd=events[i].data.fd;

			if(fd==server_fd){
				//有新连接
				sockaddr_in client_addr{};
				socklen_t client_len=sizeof(client_addr);
				int client_fd=accept(server_fd,(sockaddr*)&client_addr,&client_len);
				if(client_fd<0) continue;

				set_nonblocking(client_fd);

				epoll_event client_ev{};
				client_ev.events=EPOLLIN;
				client_ev.data.fd=client_fd;
				epoll_ctl(epoll_fd,EPOLL_CTL_ADD,client_fd,&client_ev);

				std::cout<<"新连接：fd="<<client_fd<<std::endl;
			}
			else {
				//有数据可读，从epoll摘除，扔给线程池处理
				epoll_ctl(epoll_fd,EPOLL_CTL_DEL,fd,nullptr);
				pool.submit([fd](){
					handle_client(fd);
				});
			}
		}
	}

	close(server_fd);
	close(epoll_fd);
	return 0;
}

