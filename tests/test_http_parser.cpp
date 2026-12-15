#include "../Http_Parser/http_parser_client.h"
#include <iostream>
#include <cassert>
#include <stdexcept>
using namespace std;
void test_content_length(){
    string raw=
        "HTTP/1.1 200 OK\r\n"
        "Content-Length: 5\r\n"
        "\r\n"
        "Hello";
    auto response = httpparserclient(raw,"GET");
    assert(response.statuscode==200);
    assert(response.Body=="Hello");

    cout<<"[200]:Content-Length\n";
}
void test_chunked(){
    string raw = 
        "HTTP/1.1 200 OK\r\n"
        "Transfer-Encoding: chunked\r\n"
        "\r\n"
        "4\r\n"
        "Wiki\r\n"
        "5\r\n"
        "pedia\r\n"
        "0\r\n"
        "\r\n";
    auto response = httpparserclient(raw,"GET");
    assert(response.statuscode==200);
    assert(response.Body=="Wikipedia");
    cout<<"[200]:Chunked-encoding\n";

}
void test_connection_close(){
    string raw=
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/plain\r\n"
        "\r\n"
        "Hello from server";
    auto response = httpparserclient(raw,"GET");
    
    assert(response.Body=="Hello from server");
    cout<<"[200]:Connection-closed\n";

}
void test_nocontent(){
    string raw = 
        "HTTP/1.1 204 No Content\r\n"
        "Content-Length: 0\r\n"
        "\r\n";
    auto response= httpparserclient(raw,"GET");
    assert(response.statuscode==204);
    assert(response.Body.empty());

    cout<<"[200]:No-content\n";

}
void test_head(){
    string raw=
        "HTTP/1.1 200 OK\r\n"
        "Content-Length: 100\r\n"
        "\r\n";
    auto response=httpparserclient(raw,"GET");
    assert(response.statuscode==200);
    assert(response.Body.empty());

    cout<<"[200]:Head response\n";

}
void test_invalidchunk(){
    string raw=
        "HTTP/1.1 200 OK\r\n"
        "Transfer-Encoding: chunked\r\n"
        "\r\n"
        "XYZ\r\n"
        "Hello\r\n"
        "0\r\n"
        "\r\n";
    bool exceptionthrow = false;
    try {
        httpparserclient(raw,"HEAD");
    }
    catch(const exception&){
        exceptionthrow=true;
    }
    assert(exceptionthrow);


    cout<<"[Pass]:Invalid chunk detected\n";
}
int main(){
    test_content_length();
    test_chunked();
    test_connection_close();
    test_nocontent();
    test_head();
    test_invalidchunk();

    cout<<"All test Cases Completed";




}
