#include "actor_command.h"
#include "combat.h"
static uint16_t word(uint8_t lo,uint8_t hi){return (uint16_t)(lo|((uint16_t)hi<<8));}
static int16_t signed_byte(uint8_t x){return x<128?x:(int16_t)x-256;}
uint8_t actor_command(ActorScript *s,uint16_t camera,uint16_t player,uint8_t player_offset,ScriptRead read,void *ctx){
 uint16_t p=(uint16_t)(s->frame.step.cursor+1);uint8_t op,a=0,b=0,c=0,n=0,flags;ActorScript t=*s;
 if(!read(ctx,s->frame.step.cursor,&op)||op<0x50||op>0x66)return 0;
 switch(op){case 0x50:case 0x54:case 0x58:n=2;break;case 0x51:case 0x5a:case 0x5b:case 0x5d:case 0x61:n=1;break;case 0x62:n=3;break;case 0x55:break;default:return 0;}
 if(n>0&&!read(ctx,p,&a))return 0;
 if(n>1&&!read(ctx,(uint16_t)(p+1),&b))return 0;
 if(n>2&&!read(ctx,(uint16_t)(p+2),&c))return 0;
 switch(op){
 case 0x50:p=word(a,b);break;
 case 0x51:p=(uint16_t)(p+signed_byte(a));break;
 case 0x54:t.return_cursor=(uint16_t)(p+2);p=word(a,b);break;
 case 0x55:p=t.return_cursor;break;
 case 0x58:if(!t.repeat)t.repeat=a;--t.repeat;if(t.repeat)p=(uint16_t)(p+1+signed_byte(b));else p=(uint16_t)(p+2);break;
 case 0x5a:
  flags=t.frame.flags;
  if(a<128) t.frame.flags=(uint8_t)((flags&0xfeu)|a);
  else if(a==0xff)t.frame.flags=(uint8_t)((flags&0xfeu)|(t.frame.position.world>=player));
  else if(a==0xfe)t.frame.flags=(uint8_t)((flags&0xfeu)|(t.frame.position.world<player));
  else if(a==0xfc)t.frame.flags^=1;
  else return 0; /* random $fd and unknown negative operands */
  if(flags!=t.frame.flags){int16_t d=signed_byte(t.facing_adjust);if(t.frame.flags&1)d=signed_byte((uint8_t)(0-t.facing_adjust));actor_move(&t.frame.position,camera,(int8_t)d,(uint8_t)(t.frame.flags&0x80u));}++p;break;
 case 0x5b:t.field_2718=a;++p;break;
 case 0x5d:t.kind_flags=a;++p;break;
 case 0x61:++p;break;
 case 0x62:p=combat_distance_class(player,player_offset,t.frame.position.world)==a?word(b,c):(uint16_t)(p+3);break;
 default:return 0;
 }
 t.frame.step.cursor=p;*s=t;return 1;
}
uint8_t actor_script_next(ActorScript *s,uint16_t camera,uint16_t player,uint8_t player_offset,ScriptRead read,void *ctx){
 uint8_t i,r[3],n;uint16_t p;ActorScript t=*s;
 for(i=0;i<32;i++){
  p=t.frame.step.cursor;if(!read(ctx,p,r))return 0;
  if((r[0]&0x7f)<0x50){n=(r[0]&0x80)?3:2;if(!read(ctx,(uint16_t)(p+1),r+1)||(n==3&&!read(ctx,(uint16_t)(p+2),r+2)))return 0;if(!actor_frame(&t.frame,camera,r,n))return 0;*s=t;return 1;}
  if(!actor_command(&t,camera,player,player_offset,read,ctx))return 0;
 }
 return 0;
}
