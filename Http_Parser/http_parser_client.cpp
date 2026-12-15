#include "http_parser_client.h"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cctype>

size_t HextoDecimal(const std::string& hexstr)
{
    if (hexstr.empty())
        throw std::runtime_error("Empty chunk size");

    size_t x = 0;
    std::stringstream ss(hexstr);

    ss >> std::hex >> x;

    if (ss.fail() || !ss.eof())
        throw std::runtime_error("Invalid hexadecimal chunk size");

    return x;
}

HttpRequest httpparserclient (const std::string &rawrequest,const std::string &requestmethod){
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

        while (pos < headersection.size())
        {
                lineEnd = headersection.find("\r\n", pos);

                 std::string line;

                if (lineEnd == std::string::npos)
                {
                        line = headersection.substr(pos);
                        pos = headersection.size();
                }
                else
                {
                        line = headersection.substr(pos, lineEnd - pos);
                        pos = lineEnd + 2;
                }
                if(isFirstLine){
                        std::stringstream ss(line);
                        std::string firstToken;
                        ss >> firstToken;

                        if (firstToken.rfind("HTTP/", 0) == 0)
                        {
                                response.version = firstToken;
                                if (!(ss >> response.statuscode))
                                {
                                        return response;
                                }

                                std::getline(ss, response.statusMessage);
                                if (!response.statusMessage.empty() && response.statusMessage[0] == ' ')
                                {
                                        response.statusMessage.erase(0, 1);
                                }
                        }

                        isFirstLine = false;
                }
                else{
                        size_t colon = line.find(':');
                        if (colon!=std::string::npos)
                        {
                               std::string key = line.substr(0,colon);
                               std::string value = line.substr(colon + 1);

                               size_t end = key.find_last_not_of(" \t");
                               if (end == std::string::npos)
                               {
                                       key.clear();
                               }
                               else
                               {
                                       key.erase(end + 1);
                               }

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
        if (requestmethod=="HEAD" || (response.statuscode >= 100 && response.statuscode < 200) || response.statuscode == 204 || response.statuscode == 304) {
                response.Body.clear();
        }
        else if (response.headers.count("transfer-encoding") && response.headers["transfer-encoding"] == "chunked")
        {
                size_t bodypos = 0;
                while (true)
                {
                        size_t nextcrlf = rawBody.find("\r\n", bodypos);
                        if (nextcrlf == std::string::npos)
                        {
                        
                                throw std::runtime_error("Incomplete chunk size");
                        }
                        std::string hexsize = rawBody.substr(bodypos, nextcrlf - bodypos);
                        size_t extension = hexsize.find(';');
                        if (extension != std::string::npos)
                        {
                                hexsize = hexsize.substr(0, extension);
                        }
                        size_t chunksize = HextoDecimal(hexsize);
                        // Move past the chunk-size line
                        bodypos = nextcrlf + 2;
                        // Last chunk
                        if (chunksize == 0)
                        {
                                // No trailer headers
                                if (rawBody.compare(bodypos, 2, "\r\n") == 0) break;
                                // Trailer headers exist
                                size_t trailerEnd = rawBody.find("\r\n\r\n", bodypos);
                                 if (trailerEnd == std::string::npos)
                                 {
                                        throw std::runtime_error("Incomplete chunk trailers");
                                        
                                }
                                break;
                        }
                        // Validate that the complete chunk data exist
                        if (chunksize > rawBody.size() - bodypos)
                        {
                                throw std::runtime_error("Incomplete chunk data");
                        }
                        if (rawBody.size() - bodypos - chunksize < 2)
                        {
                                throw std::runtime_error("Missing chunk terminator");
                        }
                        // Validate CRLF after chunk data
                        if (rawBody.compare(bodypos + chunksize, 2, "\r\n") != 0)
                        {
                                throw std::runtime_error("Invalid chunk terminator");
                        }
                        // Append exactly chunksize bytes
                        response.Body.append(rawBody, bodypos, chunksize);

                        // Move to the next chunk
                        bodypos += chunksize + 2;
                }
        }
        else if (response.headers.count("content-length"))
        {
        size_t expectedlength = std::stoull(response.headers["content-length"]);

        if (rawBody.size() < expectedlength)
        {
                throw std::runtime_error("Incomplete response body");
        }
        response.Body = rawBody.substr(0, expectedlength);
        }
        else
        {
                // Connection-close body
                response.Body = rawBody;
        }

        return response;
}