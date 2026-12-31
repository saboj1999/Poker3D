#pragma once
// Small standalone SHA-256 verifier for the exact developer provision, without
// new packages, native SDK, network, or platform-specific cryptography.
#include <array>
#include <bit>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <system_error>
namespace GoldenReturnPrivateAssets {
struct Entry{const char* path;std::uintmax_t bytes;const char* sha;};
inline std::string sha256(std::vector<std::uint8_t> bytes){
 constexpr std::array<std::uint32_t,64> k{
  0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
  0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
  0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
  0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
  0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
  0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
  0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
  0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u};
 std::array<std::uint32_t,8> h{0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u};
 const std::uint64_t length=static_cast<std::uint64_t>(bytes.size())*8u;
 bytes.push_back(0x80u);while(bytes.size()%64!=56)bytes.push_back(0);
 for(int i=7;i>=0;--i)bytes.push_back(static_cast<std::uint8_t>(length>>(i*8)));
 for(std::size_t i=0;i<bytes.size();i+=64){
  std::array<std::uint32_t,64> w{};
  for(unsigned j=0;j<16;++j)for(unsigned q=0;q<4;++q)w[j]=(w[j]<<8)|bytes[i+4*j+q];
  for(unsigned j=16;j<64;++j){auto x=w[j-15],y=w[j-2];auto s0=std::rotr(x,7)^std::rotr(x,18)^(x>>3);auto s1=std::rotr(y,17)^std::rotr(y,19)^(y>>10);w[j]=w[j-16]+s0+w[j-7]+s1;}
  auto [a,b,c,d,e,f,g,z]=h;
  for(unsigned j=0;j<64;++j){auto s1=std::rotr(e,6)^std::rotr(e,11)^std::rotr(e,25);auto ch=(e&f)^(~e&g);auto t1=z+s1+ch+k[j]+w[j];auto s0=std::rotr(a,2)^std::rotr(a,13)^std::rotr(a,22);auto maj=(a&b)^(a&c)^(b&c);auto t2=s0+maj;z=g;g=f;f=e;e=d+t1;d=c;c=b;b=a;a=t1+t2;}
  h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=z;
 }
 constexpr char hex[]="0123456789abcdef";std::string out;
 for(auto a:h)for(int n=7;n>=0;--n)out.push_back(hex[(a>>(4*n))&15]);
 return out;
}
template<std::size_t N> bool verifyFiles(const std::filesystem::path& root,const Entry(&entries)[N]){
 std::error_code ec;if(root.empty()||!std::filesystem::is_directory(root,ec)||ec)return false;
 for(const auto& e:entries){
  const auto path=root/e.path;auto current=root;
  for(const auto& component:std::filesystem::path(e.path)){current/=component;if(std::filesystem::is_symlink(current,ec)||ec)return false;}
  if(!std::filesystem::is_regular_file(path,ec)||ec||std::filesystem::file_size(path,ec)!=e.bytes||ec)return false;
  std::ifstream f(path,std::ios::binary);std::vector<std::uint8_t> data(static_cast<std::size_t>(e.bytes));
  if(!f.read(reinterpret_cast<char*>(data.data()),static_cast<std::streamsize>(data.size()))||f.peek()!=std::char_traits<char>::eof())return false;
  if(sha256(std::move(data))!=e.sha)return false;
 }
 return N==130;
}
}
