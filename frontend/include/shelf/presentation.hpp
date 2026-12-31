#pragma once
#include <ps5rt/input.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
namespace shelf {
inline std::uint32_t menu_buttons(const ps5rt::InputSnapshot& input) noexcept {
 std::uint32_t buttons=0; for(const auto& pad:input.controllers)if(pad.connected){
  buttons|=pad.buttons;
  if(pad.left.x<-.55f)buttons|=static_cast<unsigned>(ps5rt::Button::left);
  if(pad.left.x>.55f)buttons|=static_cast<unsigned>(ps5rt::Button::right);
  if(pad.left.y<-.55f)buttons|=static_cast<unsigned>(ps5rt::Button::up);
  if(pad.left.y>.55f)buttons|=static_cast<unsigned>(ps5rt::Button::down);
 } return buttons;
}
struct Presentation {
 float focus{},reveal{1.f}; unsigned controllers{},last_buttons{}; bool input_known{},reduced_motion{}; std::string status;
 void advance(float target,float seconds) noexcept {
  if(reduced_motion){focus=target;reveal=1.f;return;}
  const float dt=std::clamp(seconds,0.f,.1f);focus+=(target-focus)*(1.f-std::exp(-14.f*dt));
  if(std::abs(focus-target)<.002f)focus=target;reveal=std::min(1.f,reveal+dt/.22f);
 }
 bool moving(float target)const noexcept{return std::abs(focus-target)>.002f||reveal<1.f;}
};
}
