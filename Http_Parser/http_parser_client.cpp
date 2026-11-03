#include <http_parser_client.h>
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cctype>

size_t HextoDecimal(const std::string& hexstr){
        size_t x;
        std::stringstream ss;
        ss << std::hex << hexstr;
        ss >> x;
        return x;
}

HttpRequest httpparserclient (const std::string &rawrequest){
        HttpRequest response;
        size_t headerend = rawrequest.find("\r\n\r\n");
        if (headerend == std::string::npos){
                return response;
        }
        
        std::string headersection = rawrequest.substr(0,headerend);
        std::string rawBody = rawrequest.substr(headerend + 4);

        size_t pos =0;
        size_t lineEnd;
        bool isFirstLine = true;

        while((lineEnd = headersection.find("\r\n",pos) ) != std::string::npos){
                std::string line = headersection.substr(pos, lineEnd - pos);
                pos = lineEnd + 2;
                if (line.empty()) continue;


                if(isFirstLine){
                        std::stringstream ss(line);
                        ss >> response.version;
                        ss >> response.statuscode;

                        std::getline(ss,response.statusMessage);
                        if (!response.statusMessage.empty() && response.statusMessage[0]== ' ')
                        {
                                response.statusMessage.erase(0 ,1);
                        }
                        isFirstLine = false;
                }
                else{
                        size_t colon = line.find(':');
                        if (colon!=std::string::npos)
                        {
                               std::string key = line.substr(0,colon);
                               std::string value = line.substr(colon + 1);
                               key.erase(key.find_last_not_of(" \t")); 
                               size_t firstnotspace = value.find_first_not_of(" \t");
                               if (firstnotspace != std::string::npos)
                               {
                                        value = value.substr(firstnotspace);
                               }
                               std::transform(key.begin(),key.end(),key.begin(),[](unsigned char c){
                                return std::tolower(c);
                               });
                               response.headers[key] = value;
                               
                        }
                        
                }
        }
        if (response.headers.count("transfer-encoding") && response.headers["transfer-encoding"] == "chunked")
        {       
                size_t bodypos=0;

                while(bodypos < rawBody.size()){
                        size_t nextcrlf = rawBody.find("\r\n",bodypos);
                        if (nextcrlf == std::string::npos) break;
                        
                        std::string hexsize = rawBody.substr(bodypos, nextcrlf - bodypos);
                        size_t chunksize = HextoDecimal(hexsize);

                        if(chunksize == 0) break;

                        bodypos = nextcrlf + 2;
                        response.Body.append(rawBody.substr(bodypos,chunksize));
                        bodypos += chunksize +2;
                }
                
        }
        else if(response.headers.count("content-length")){
                size_t expectedlength = std::stoull(response.headers["content-length"]);
                response.Body = rawBody.substr(0,expectedlength);
        }
        else{
                response.Body = rawBody;
        }

        return response;
}