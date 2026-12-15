#ifndef HTTP_PARSER_H
#define HTTP_PARSER_H

#include <map>
#include <string>

struct HttpRequest{
    std::string version;
    int statuscode = 0;
    std::string statusMessage;
    std::string Host="http://127.0.0.1:8080";
    std::map<std::string ,std::string> headers;
    std::string Body;

};

HttpRequest httpparserclient (
    const std::string& rawrequest,
    const std::string& requestmethod


);

#endif