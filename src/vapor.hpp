#pragma once
#include "base.hpp"
// A baked light volume is shared by all instances of a cloud. Each voxel stores
// water content, direct transmittance, sky visibility and a wider scatter lobe.
constexpr int CQ=224;
struct Cell{u8 den,light,sky,scatter;};
inline string cloudFile(int k){return "bake/cumulus_"+to_string(k)+".vol";}
constexpr int NCLOUD=9;
struct Vapor{
 vector<Cell> grid;
 void load(int i){
   if(!grid.empty())return;
   string name=cloudFile(i);FILE*f=fopen(name.c_str(),"rb");
   if(!f){cerr<<"Missing "<<name<<endl;exit(4);}
   grid.resize(CQ*CQ*CQ);if(fread(grid.data(),sizeof(Cell),grid.size(),f)!=grid.size())exit(5);fclose(f);
 }
};
Vapor vapor[NCLOUD];
struct Puff{V center,radius;int index;float thick,shade,luster,flip;};

