#pragma once
#include "../experiments/impossible-v006/src/RecoveryImpossible.h"
#include <filesystem>
#include <fstream>
#include <cstdlib>
#include "QuizProvisionHealth.h"
namespace Poker3D::RecoveryImpossible {
inline constexpr std::string_view editorialPin="1c7a5c56a7ee84de8469b8028e333391a70dde3196ce09b6db73481bc21a27fd";
namespace Provision {
struct Reader {
    std::string_view bytes;bool good=true;
    unsigned byte(){if(bytes.empty()){good=false;return 0;}auto n=static_cast<unsigned char>(bytes.front());bytes.remove_prefix(1);return n;}
    std::string text(unsigned max){unsigned n=byte();n|=byte()<<8;if(!good||!n||n>max||bytes.size()<n){good=false;return{};}auto v=bytes.substr(0,n);bytes.remove_prefix(n);if(!std::all_of(v.begin(),v.end(),[](unsigned char c){return c>=32&&c<=126;})){good=false;return{};}return std::string(v);}
    std::vector<std::string> list(unsigned max,unsigned chars){unsigned n=byte();if(n>max){good=false;return{};}std::vector<std::string> out;for(unsigned i=0;i<n&&good;++i)out.push_back(text(chars));return out;}
};
inline std::optional<Bank> decode(std::string_view data,QuizProvisionHealth::Health* health=nullptr){
    using namespace QuizProvisionHealth;
    reset(health);const auto accepted=data;
    set(health,Status::SizeRejected);
    if(data.size()>128*1024||data.size()<40)return{};
    set(health,Status::SchemaRejected);
    if(data.substr(0,6)!=std::string_view("WHIQ6\0",6))return{};
    data.remove_prefix(6);constexpr char hex[]="0123456789abcdef";std::string digest;for(unsigned i=0;i<32;++i){auto b=static_cast<unsigned char>(data[i]);digest+=hex[b>>4];digest+=hex[b&15];}if(digest!=editorialPin){set(health,Status::PinRejected);return{};}data.remove_prefix(32);
    Reader r{data};if(r.byte()!=24||r.byte()!=18)return{};Bank bank;set(health,Status::ContentRejected);
    std::array<unsigned,4> m{},t{};
    for(unsigned i=0;i<42&&r.good;++i){auto prompt=r.text(360);auto cat=r.byte(),notes=r.byte();if(cat<1||cat>3||notes>1)return{};auto facts=r.list(32,120);if(facts.empty())return{};
        const auto category=Category(cat);
        if(i<24){auto correct=r.byte();auto choices=r.list(6,120);if(correct>=6||choices.size()!=6)return{};Mc q{};q.prompt=std::move(prompt);q.correct=correct;q.category=category;q.notesBacked=notes!=0;q.facts=std::move(facts);std::move(choices.begin(),choices.end(),q.choices.begin());bank.mc.push_back(std::move(q));++m[cat];}
        else{auto match=r.byte();if(match>2)return{};auto aliases=r.list(12,96),excluded=r.list(30,96);bank.typed.push_back({std::move(prompt),std::move(aliases),Match(match),std::move(excluded),category,std::move(facts),notes!=0});++t[cat];}
    }
    if(!r.good||!r.bytes.empty()||m!=std::array<unsigned,4>{0,14,2,8}||t!=std::array<unsigned,4>{0,12,2,4}||!validBank(bank))return{};
    std::mt19937_64 probe(1);if(!choose(bank,probe))return{};
    const auto archived=std::count_if(bank.mc.begin(),bank.mc.end(),[](const Mc& q){return q.notesBacked;})+
        std::count_if(bank.typed.begin(),bank.typed.end(),[](const auto& q){return q.notesBacked;});
    validated(health,accepted,static_cast<unsigned>(bank.mc.size()+bank.typed.size()),0,
        static_cast<unsigned>(bank.mc.size()),static_cast<unsigned>(bank.typed.size()),static_cast<unsigned>(archived));
    return bank;
}
inline std::optional<Bank> fromEnvironment(QuizProvisionHealth::Health* health=nullptr){
    using namespace QuizProvisionHealth;
    reset(health);
    const char* path=std::getenv("POKER3D_IMPOSSIBLE_BANK");if(!path||!*path)return{};
    try{const std::filesystem::path p(path);set(health,Status::PathRejected);
        if(!p.is_absolute()||p.extension()!=".whiq"||std::filesystem::is_symlink(p))return{};
        if(!std::filesystem::exists(p)){set(health,Status::Missing);return{};}
        if(!std::filesystem::is_regular_file(p))return{};
        const auto canonical=std::filesystem::canonical(p),cwd=std::filesystem::canonical(std::filesystem::current_path());
        auto rel=canonical.lexically_relative(cwd);if(!rel.empty()&&*rel.begin()!="..")return{};
        const auto accepted=bytes(canonical,40,128*1024,health);if(!accepted)return{};
        return decode(*accepted,health);
    }catch(...){set(health,Status::ReadFailed);return{};}
}
}
}
