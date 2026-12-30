// Included by SlotGame.h after Symbol/Reels. One public profile for each
// designed cabinet, independent equal symbols; no hidden state or adaptive odds.
enum class Pattern:std::uint8_t{Cherry,TripleOnly,ReserveGilt,Mirror,Chain,Orbit,AnyPair,ReserveComet,Reef,Rail,Serpent,Vault,ReserveVault};
struct Profile {
    const char* name;
    std::array<int,6> triple;
    Pattern pattern;
    const char* special;
    const char* detail;
};
inline constexpr std::array<Profile,13> profiles{{
 {"Cherry Circuit",{4,10,14,18,24,32},Pattern::Cherry,"Adjacent cherries 3x; other adjacent pair 1x","Otherwise cherry in first reel 1x"},
 {"Gilt Heritage",{12,18,25,35,45,55},Pattern::TripleOnly,"Only three matching symbols pay","No pair or other bonus"},
 {"Gilt Heritage Reserve",{4,16,27,38,49,60},Pattern::ReserveGilt,"BAR at both ends, different middle 1x","Otherwise only triples pay"},
 {"Mesa Mirage",{10,14,18,24,30,38},Pattern::Mirror,"Matching outer reels, different middle 2x","Adjacent pairs alone do not pay"},
 {"Emerald Chain",{5,8,10,12,14,20},Pattern::Chain,"Three consecutive symbols in either direction 8x","Adjacent pair 1x; no wrap"},
 {"Prism Orbit",{8,12,14,18,22,26},Pattern::Orbit,"One from each pair of families (any order) 2x","Families: Cherry/Lemon, Plum/Bell, Diamond/BAR"},
 {"Neon Comet",{8,10,14,18,24,30},Pattern::AnyPair,"Any two identical symbols 1x","Middle can differ; all three must match for a win"},
 {"Neon Comet Reserve",{12,16,20,28,38,46},Pattern::ReserveComet,"Two BAR symbols anywhere 2x","Other pairs do not pay"},
 {"Pearl Reef",{8,12,14,18,22,26},Pattern::Reef,"Two Diamonds anywhere 3x","Other adjacent pair 1x"},
 {"Copper Rail",{8,12,14,18,24,28},Pattern::Rail,"Left + middle pair 2x","Middle + right pair 1x; outer pair no payout"},
 {"Ember Serpent",{8,12,14,18,22,26},Pattern::Serpent,"Three consecutive symbols forward 6x","Wrap BAR to Cherry; adjacent pair 1x"},
 {"Diamond Vault",{8,10,15,20,25,40},Pattern::Vault,"Two BAR symbols anywhere 5x","Other pairs do not pay"},
 {"Diamond Vault Reserve",{12,16,20,25,42,55},Pattern::ReserveVault,"Diamonds at both ends, different middle 5x","Other pairs do not pay"}
}};
inline constexpr std::array<unsigned,machineCount> machineProfiles{{
 0,6,3,1,4,5,8,9,10,11,0,6,3,5,8,4,9,11,10,1,0,2,12,7,12,7,2,2,12,7,12,7,2
}};
constexpr const Profile& profile(unsigned machine){return profiles[machineProfiles[machine]];}
constexpr int maxReturn(unsigned machine){return *std::max_element(profile(machine).triple.begin(),profile(machine).triple.end());}
struct Award {int multiple;const char* reason;};
constexpr Award award(const Profile& p,Reels r){
    const int a=int(r[0]),b=int(r[1]),c=int(r[2]);
    if(a==b&&b==c)return {p.triple[a],"Three matching"};
    const bool left=a==b,right=b==c,outer=a==c,adjacent=left||right;
    const int bars=(a==5)+(b==5)+(c==5),diamonds=(a==4)+(b==4)+(c==4);
    const auto pair=Award{1,"Stake returned"};
    switch(p.pattern){
      case Pattern::Cherry: if((left&&a==0)||(right&&b==0))return {3,"Adjacent cherries"};if(adjacent||a==0)return pair;break;
      case Pattern::TripleOnly: break;
      case Pattern::ReserveGilt: if(outer&&a==5)return pair;break;
      case Pattern::Mirror: if(outer)return {2,"Mirrored pair"};break;
      case Pattern::Chain: if((b-a==1&&c-b==1)||(b-a==-1&&c-b==-1))return {8,"Emerald chain"};if(adjacent)return pair;break;
      case Pattern::Orbit: if(a/2!=b/2&&a/2!=c/2&&b/2!=c/2)return {2,"Three families"};break;
      case Pattern::AnyPair: if(adjacent||outer)return pair;break;
      case Pattern::ReserveComet: if(bars==2)return {2,"BAR pair"};break;
      case Pattern::Reef: if(diamonds==2)return {3,"Diamond pair"};if(adjacent)return pair;break;
      case Pattern::Rail: if(left)return {2,"Left rail pair"};if(right)return pair;break;
      case Pattern::Serpent: if((a+1)%6==b&&(b+1)%6==c)return {6,"Forward chain"};if(adjacent)return pair;break;
      case Pattern::Vault: if(bars==2)return {5,"Vault BAR pair"};break;
      case Pattern::ReserveVault: if(outer&&a==4)return {5,"Vault diamond mirror"};break;
    }
    return {0,"No matching award"};
}
constexpr std::optional<int> grossReturn(unsigned machine,Reels r,int stake){
    if(machine>=machineCount||!valid(r)||stake<=0||stake>5000)return {};
    const auto gross=std::int64_t(stake)*award(profile(machine),r).multiple;
    return gross<=cap?std::optional<int>(static_cast<int>(gross)):std::nullopt;
}
