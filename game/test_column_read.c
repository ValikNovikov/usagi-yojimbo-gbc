#include "area_assets.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
int main(void){
 unsigned id,col,n=0;uint8_t actual[34],expected[34],idx[2];
 for(id=0;id<AREA_COUNT;++id){
  const AreaMeta *a=area_meta(id);unsigned count=area_columns(id);
  if(!count)continue;
  for(col=0;col<=count;++col){
   unsigned c=col<count?col:count-1u;
   unsigned i;
   assert(area_read(id,a->order_offset+c*2u,idx,2));
   i=idx[0]|((unsigned)idx[1]<<8);
   assert(area_read(id,a->column_offset+i*34u,expected,34));
   area_read_column(id,col,actual);
   assert(!memcmp(actual,expected,34));++n;
  }
 }
 area_read_column(255,0,actual);memset(expected,0,34);assert(!memcmp(actual,expected,34));
 printf("%u map columns match original accessor, including end clamp\n",n);
 return 0;
}
