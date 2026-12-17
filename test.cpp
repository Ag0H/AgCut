#include "edit.hpp"
#include <cassert>
#include <iostream>
int main(){
    Edit e{4000};
    assert(e.duration()==4000);
    assert(e.markIn(1000) && e.markOut(3000));
    assert(!e.markIn(3000) && !e.markOut(500) && !e.markOut(4001));
    assert(e.duration()==2000 && e.start()==1000);
    assert(stamp(3723456)==L"01:02:03.456");
    assert(stretch(1920,1080)==L"scale=1920:1080,setsar=1");
    std::cout<<"edit tests passed\n";
}
