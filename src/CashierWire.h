#pragma once
#include "LocalWallet.h"
#include "CashierAmount.h"
#include "PokerWire.h"
#include <optional>

namespace Poker3D::CashierWire {
inline constexpr auto requestMsg=static_cast<Net::Msg>(16), stateMsg=static_cast<Net::Msg>(17);
// Cashier payload V2 is intentionally incompatible with fixed-lot clients.
// Both directions carry this version and exact lengths; use matching room builds.
inline constexpr unsigned payloadVersion=2;
struct Receipt {
    std::uint64_t sequence{};
    ExchangeResult result=ExchangeResult::InvalidRequest;
    bool operator==(const Receipt&) const=default;
};
// Send only to the authenticated recipient, never in a public room broadcast.
struct State {
    unsigned recipient{};
    int money{},chips{};
    Receipt receipt;
    bool operator==(const State&) const=default;
};

namespace Detail {
inline void num(std::string& out,std::uint64_t value,unsigned bytes) {
    for(unsigned i=0;i<bytes;++i) out.push_back(static_cast<char>((value>>(8*i))&255));
}
inline std::uint64_t num(std::string_view& in,unsigned bytes) {
    std::uint64_t out=0;
    for(unsigned i=0;i<bytes;++i) out|=std::uint64_t(static_cast<unsigned char>(in[i]))<<(8*i);
    in.remove_prefix(bytes);
    return out;
}
}
inline bool valid(CashierRequest r) {
    return r.sequence && r.lots>0 && r.lots<=cashierMaxLots &&
           (r.direction==ExchangeDirection::BuyChips || r.direction==ExchangeDirection::SellChips);
}
inline std::string encodeRequest(CashierRequest r) {
    if(!valid(r)) return {};
    auto out=Net::begin(requestMsg);
    Detail::num(out,payloadVersion,1);
    Detail::num(out,r.sequence,8);
    Detail::num(out,static_cast<unsigned>(r.direction),1);
    Detail::num(out,static_cast<unsigned>(r.lots),4);
    return out;
}
inline std::optional<CashierRequest> decodeRequest(std::string_view s) {
    if(!Net::type(s,requestMsg)||s.size()!=14 || Detail::num(s,1)!=payloadVersion) return {};
    CashierRequest out{Detail::num(s,8),static_cast<ExchangeDirection>(Detail::num(s,1)),0};
    const auto lots=Detail::num(s,4);
    if(lots>cashierMaxLots) return {};
    out.lots=static_cast<int>(lots);
    return valid(out)?std::optional<CashierRequest>{out}:std::nullopt;
}
inline bool valid(State s) {
    const CashierRules bounds;
    return s.recipient<Net::capacity && s.money>=0 && s.money<=bounds.maxBalance &&
           s.chips>=0 && s.chips<=bounds.maxBalance &&
           static_cast<unsigned>(s.receipt.result)<=static_cast<unsigned>(ExchangeResult::BalanceLimit) &&
           (s.receipt.sequence || s.receipt.result==ExchangeResult::InvalidRequest);
}
inline std::string encodeState(State s) {
    if(!valid(s)) return {};
    auto out=Net::begin(stateMsg);
    Detail::num(out,payloadVersion,1);
    Detail::num(out,s.recipient,1);
    Detail::num(out,static_cast<unsigned>(s.money),4);
    Detail::num(out,static_cast<unsigned>(s.chips),4);
    Detail::num(out,s.receipt.sequence,8);
    Detail::num(out,static_cast<unsigned>(s.receipt.result),1);
    return out;
}
inline std::optional<State> decodeState(std::string_view s) {
    if(!Net::type(s,stateMsg)||s.size()!=19 || Detail::num(s,1)!=payloadVersion) return {};
    State out;
    out.recipient=static_cast<unsigned>(Detail::num(s,1));
    const auto money=Detail::num(s,4), chips=Detail::num(s,4);
    if(money>CashierRules{}.maxBalance || chips>CashierRules{}.maxBalance) return {};
    out.money=static_cast<int>(money); out.chips=static_cast<int>(chips);
    out.receipt.sequence=Detail::num(s,8);
    out.receipt.result=static_cast<ExchangeResult>(Detail::num(s,1));
    return valid(out)?std::optional<State>{out}:std::nullopt;
}
}
