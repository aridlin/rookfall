#pragma once
enum class Delivery : uint8_t {None,Moving,Intercepted,Escaped};
// Stored as a fixed-size trailer in v38 solo checkpoints.
struct FieldState {
 std::array<float,fixtureCount> fall{};
 float travelled=0,braked=0,notice=0;
 Delivery delivery{};
 uint8_t escorts=0,cut=0,plate=0;
 bool valid(uint32_t broken)const{
  for(size_t i=0;i<fall.size();i++)
   if(!(fall[i]>=0&&fall[i]<=.64f)||(fall[i]>0&&!(broken&(1u<<i))))return false;
  return delivery<=Delivery::Escaped&&escorts<=31&&cut<=1&&
   travelled>=0&&travelled<=Dungeon::area*Dungeon::tile&&braked>=0&&braked<=5&&
   notice>=0&&notice<=4&&(!plate||delivery==Delivery::Escaped)&&
   (delivery==Delivery::Moving||(!escorts&&!braked));
 }
};
static FieldState field;
static bool fieldPreview=false;
static_assert(sizeof(FieldState)==fixtureCount*4+16);
static void resetField();
static bool startConvoy();
static void strikeSwitch(vec2,float);
static bool fieldEnabled(){return (fieldPreview||night.campaign)&&!coopActive&&!debt.active&&court.floor>=2;}
