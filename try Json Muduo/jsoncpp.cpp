#include <iostream>
#include <jsoncpp/json/json.h>
#include <string.h>
#include <memory>

bool serialize(const Json::Value &val, std::string &body)
{
    
    std::stringstream ss;
    Json::StreamWriterBuilder swb;
    std::unique_ptr<Json::StreamWriter> sw(swb.newStreamWriter());
    int ret=sw->write(val, &ss);
    if(ret!=0){
        std::cout<<"serialize write error!"<<std::endl;
        return false;
    }
    return true;
    
}

int main()
{
    const char *name = "LiHao";
    const char *sex = "male";
    int age = 18;
    float score[3] = {60, 91, 66.6f};

    Json::Value fav;
    fav["book"] = "golden bottle plum ";

    Json::Value student;
    student["name"] = name;
    student["sex"] = sex;
    student["age"] = age;
    for (float a : score)
    {
        student["scores"].append(a);
    }
    student["fav"] = fav;

    std::string body;
    serialize(student,body);
    std::cout<<body<<std::endl;
    return 0;
}