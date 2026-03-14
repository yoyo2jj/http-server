#pragma once
#include<string>
#include<fstream>
#include<sstream>
#include<unistd.h>
#include<thread>
#include"logger.h"

std::string parse_path(const std::string& request){
	int first_line_end=request.find("\r\n");
	if(first_line_end==std::string::npos) return "/";
	std::string first_line=request.substr(0,first_line_end);
	int first_space=first_line.find(' ');
	int second_space=first_line.find(' ',first_space+1);
	if(first_space==std::string::npos||second_space==std::string::npos)
		return "/";
	return first_line.substr(first_space+1,second_space-first_space-1);
}

std::string read_file(const std::string& filepath){
	std::ifstream file(filepath);
	if(!file.is_open()) return "";
	std::stringstream ss;
	ss<<file.rdbuf();
	return ss.str();
}

std::string make_response(int status_code,const std::string& body){
	std::string status_line;
	if(status_code==200) status_line="HTTP/1.1 200 OK";
	else if(status_code==404) status_line="HTTP/1.1 404 Not Found";
	else status_line="HTTP/1.1 500 Internal Server Error";

	std::string response=status_line+"\r\n";
	response+="Content-Type: text/html\r\n";
	response+="Content-Length: "+std::to_string(body.size())+"\r\n";
	response+="\r\n";
	response+=body;
	return response;
}

void handle_client(int client_fd){
	char buffer[4096]={};
	int bytes=read(client_fd,buffer,sizeof(buffer)-1);
	if(bytes<=0){
		close(client_fd);
		return;
	}

	std::string path=parse_path(std::string(buffer));
	std::ostringstream oss;
	oss<<"[线程"<<std::this_thread::get_id()<<"] 请求路径："<<path;
	LOG_INFO(oss.str());

	if(path=="/") path="/index.html";
	std::string filepath="./www"+path;
	std::string body=read_file(filepath);

	std::string response;
	if(body.empty()){
		body="<h1>404 Not Found</h1>";
		response=make_response(404,body);
	}
	else {
		response=make_response(200,body);
	}

	write(client_fd,response.c_str(),response.size());
	close(client_fd);
}
