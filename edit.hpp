#pragma once
#include <string>
#include <cwchar>
using Ms = long long;

// 保持 0 <= 起点 < 终点 <= 总长（加载了视频时）。
class Edit {
    Ms first=0, last, total;
public:
    explicit Edit(Ms length): last(length), total(length) {}
    bool markIn(Ms t){
        if(t<0 || t>=last) return false;
        first=t;
        return true;
    }
    bool markOut(Ms t){
        if(t<=first || t>total) return false;
        last=t;
        return true;
    }
    Ms start() const {return first;}
    Ms end() const {return last;}
    Ms duration() const {return last-first;}
};
inline std::wstring stamp(Ms t){
    wchar_t text[48];
    std::swprintf(text,48,L"%02lld:%02lld:%02lld.%03lld",t/3600000,t/60000%60,t/1000%60,t%1000);
    return text;
}
inline std::wstring stretch(int w,int h){
    return L"scale="+std::to_wstring(w)+L":"+std::to_wstring(h)+L",setsar=1";
}
