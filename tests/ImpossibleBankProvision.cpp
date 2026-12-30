#include "ImpossibleBankProvision.h"
#include <cassert>
#include <iostream>
using namespace Poker3D::RecoveryImpossible;
int main(){
 std::string b("WHIQ6\0",6);auto hex=[](char c){return c<='9'?c-'0':c-'a'+10;};for(unsigned i=0;i<64;i+=2)b+=char(hex(editorialPin[i])*16+hex(editorialPin[i+1]));b+=char(24);b+=char(18);
 auto text=[&](std::string_view s){b+=char(s.size()&255);b+=char(s.size()>>8);b+=s;};auto list=[&](std::initializer_list<std::string> v){b+=char(v.size());for(const auto&s:v)text(s);};
 for(unsigned i=0;i<42;++i){const bool mc=i<24;unsigned j=mc?i:i-24;unsigned category=mc?(j<14?1:j<16?2:3):(j<12?1:j<14?2:3);text("Synthetic row "+std::to_string(i));b+=char(category);b+=char(1);list({"fact:"+std::to_string(i)});b+=char(0);if(mc)list({"first","second","third","fourth","fifth","sixth"});else{list({"answer"});list({});}}
 auto bank=Provision::decode(b);assert(bank&&bank->mc.size()==24&&bank->typed.size()==18);for(unsigned i=0;i<b.size();++i)assert(!Provision::decode(std::string_view(b).substr(0,i)));assert(!Provision::decode(b+"x"));auto wrong=b;wrong[11]^=1;assert(!Provision::decode(wrong));wrong=b;wrong[38]=char(23);assert(!Provision::decode(wrong));
 std::cout<<"External bank schema synthetic themed 42 rows, malformed/truncated/wrong-pin rejection PASS\n";
}
